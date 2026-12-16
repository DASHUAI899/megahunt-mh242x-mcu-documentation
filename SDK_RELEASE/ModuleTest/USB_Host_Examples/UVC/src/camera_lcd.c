#include "camera_lcd.h"
#include "bsp_ST7796_lcd.h"
#include "usbh_usr.h"
#include "mh242x_dma.h"
#include "tusb.h"
#include <string.h>

#define CAMERA_LCD_WIDTH  320U
#define CAMERA_LCD_HEIGHT 480U

static Camera_LCD_Stats lcd_stats;
const Camera_LCD_Stats *Camera_LCD_GetStats(void) { return &lcd_stats; }

void Camera_LCD_Init(void)
{
    rcc_ahb1_clock_enable(RCC_AHB1_DMA2);
    dma_deinit(DMA2_Stream1);
    ST7796_Init();
    ST7796_BackLed_Control(ENABLE);
    LCD_SetBackColor(BLACK);
    ST7796_Clear(0, 0, CAMERA_LCD_WIDTH, CAMERA_LCD_HEIGHT);
}

#define SRAM_LCD_FLAGS (DMA_FLAG_TE | DMA_FLAG_DME | DMA_FLAG_FE | DMA_FLAG_TC | DMA_FLAG_HT)

#define SRAM_LCD_SCAN_ROWS 16U
#if defined(__CC_ARM)
__align(16)
#elif defined(__GNUC__)
__attribute__((aligned(16)))
#endif
static uint16_t sram_lcd_scan_buffers[2][CAMERA_LCD_WIDTH * SRAM_LCD_SCAN_ROWS];
static struct { uint16_t line; uint8_t rows, state; } sram_lcd_scan[2];

typedef enum {
    LCD_IDLE,
    LCD_PREPARE,
    LCD_WAIT_DATA,
    LCD_DMA_ACTIVE,
    LCD_DMA_ABORT
} Camera_LCD_State;
static Camera_LCD_State sram_lcd_state;
static uint32_t sram_lcd_pixels, sram_lcd_since;
static uint32_t sram_lcd_total;
static uint16_t sram_lcd_width, sram_lcd_height, sram_lcd_next_line;
static uint8_t sram_lcd_filling = 0xFF, sram_lcd_fill_row, sram_lcd_active;
#if defined(__CC_ARM)
#pragma push
#pragma O3
#pragma Otime
#endif
static void SRAM_LCD_Release(void)
{
    uvc_host_frame_ready = 0;
    uvc_host_frame_locked = 0;
    sram_lcd_scan[0].state = sram_lcd_scan[1].state = 0;
    sram_lcd_filling = 0xFF;
    sram_lcd_state = LCD_IDLE;
}
static void SRAM_LCD_Prepare(void)
{
    uint32_t x = 0, source_y, tile_y, rows, begin, count, offset;
    if (sram_lcd_filling == 0xFF) {
        uint8_t n;
        if (sram_lcd_next_line >= sram_lcd_height) return;
        for (n = 0; n < 2; n++) if (!sram_lcd_scan[n].state) break;
        if (n == 2) return;
        sram_lcd_filling = n;
        sram_lcd_scan[n].line = sram_lcd_next_line;
        rows = sram_lcd_height - sram_lcd_next_line;
        if (rows > SRAM_LCD_SCAN_ROWS) rows = SRAM_LCD_SCAN_ROWS;
        sram_lcd_scan[n].rows = (uint8_t)rows;
        sram_lcd_scan[n].state = 1;
        sram_lcd_next_line += rows;
        sram_lcd_fill_row = 0;
    }
    while (x < sram_lcd_width) {
        source_y = sram_lcd_width - 1U - x;
        tile_y = source_y / UVC_FRAME_TILE_ROWS * UVC_FRAME_TILE_ROWS;
        rows = sram_lcd_width - tile_y;
        if (rows > UVC_FRAME_TILE_ROWS) rows = UVC_FRAME_TILE_ROWS;
        begin = sram_lcd_width - tile_y - rows;
        count = rows - (x - begin);
        offset = tile_y * sram_lcd_height +
                 (sram_lcd_scan[sram_lcd_filling].line + sram_lcd_fill_row) * rows +
                 x - begin;
        memcpy(&sram_lcd_scan_buffers[sram_lcd_filling][sram_lcd_fill_row * sram_lcd_width + x],
               (const uint16_t *)uvc_host_frame_buf + offset, count * sizeof(uint16_t));
        x += count;
    }
    if (++sram_lcd_fill_row == sram_lcd_scan[sram_lcd_filling].rows) {
        __DMB();
        sram_lcd_scan[sram_lcd_filling].state = 2;
        sram_lcd_filling = 0xFF;
    }
}
static void SRAM_LCD_StartDMA(uint8_t buffer)
{
    dma_cfg_t transfer;
    uint32_t count = (uint32_t)sram_lcd_scan[buffer].rows * sram_lcd_width;
    dma_cfg_default(&transfer);
    transfer.channel = 0U;
    transfer.periph_addr = (uint32_t)sram_lcd_scan_buffers[buffer];
    transfer.mem0_addr = (uint32_t)FSMC_Addr_ST7796_DATA;
    transfer.dir = DMA_DIR_MEM_TO_MEM;
    transfer.buffer_size = count;
    transfer.periph_inc = true;
    transfer.mem_inc = false;
    transfer.periph_size = DMA_DATA_SIZE_HALF;
    transfer.mem_size = DMA_DATA_SIZE_HALF;
    transfer.mode = DMA_MODE_NORMAL;
    transfer.priority = DMA_PRIO_LOW;
    transfer.fifo_enable = true;
    transfer.fifo_thresh = DMA_FIFO_THRESH_1_2;
    dma_flag_clear(DMA2_Stream1, SRAM_LCD_FLAGS);
    dma_init(DMA2_Stream1, &transfer);
    sram_lcd_active = buffer;
    sram_lcd_scan[buffer].state = 3;
    sram_lcd_pixels += count;
    sram_lcd_since = tusb_time_millis_api();
    sram_lcd_state = LCD_DMA_ACTIVE;
    __DMB();
    dma_enable(DMA2_Stream1);
}
void Camera_LCD_Process(void)
{
    if (sram_lcd_state == LCD_IDLE) {
        if (!uvc_host_frame_ready ||
            !((uvc_host_frame_w == 240 && uvc_host_frame_h == 320) ||
              (uvc_host_frame_w == 320 && uvc_host_frame_h == 480)) ||
            uvc_host_frame_len != (uint32_t)uvc_host_frame_w * uvc_host_frame_h * 2U) return;
        sram_lcd_width = uvc_host_frame_w;
        sram_lcd_height = uvc_host_frame_h;
        sram_lcd_total = (uint32_t)sram_lcd_width * sram_lcd_height;
        uvc_host_frame_locked = 1;
        uvc_host_frame_ready = 0;
        sram_lcd_next_line = 0;
        sram_lcd_pixels = 0;
        sram_lcd_since = tusb_time_millis_api();
        sram_lcd_state = LCD_PREPARE;
    }
    if (sram_lcd_state == LCD_DMA_ACTIVE) {
        if (dma_flag_get(DMA2_Stream1, DMA_FLAG_TE) ||
            dma_flag_get(DMA2_Stream1, DMA_FLAG_DME) ||
            dma_flag_get(DMA2_Stream1, DMA_FLAG_FE) ||
            (uint32_t)(tusb_time_millis_api() - sram_lcd_since) >= 1000U) {
            lcd_stats.dma_errors++;
            dma_disable(DMA2_Stream1);
            sram_lcd_state = LCD_DMA_ABORT;
        } else if (dma_flag_get(DMA2_Stream1, DMA_FLAG_TC) &&
                   dma_is_enabled(DMA2_Stream1) == DISABLE) {
            dma_flag_clear(DMA2_Stream1, SRAM_LCD_FLAGS);
            sram_lcd_scan[sram_lcd_active].state = 0;
            if (sram_lcd_pixels == sram_lcd_total) {
                lcd_stats.frames_sent++;
                lcd_stats.rows_sent += sram_lcd_height;
                SRAM_LCD_Release();
                return;
            }
            sram_lcd_state = LCD_WAIT_DATA;
        }
    }
    if (sram_lcd_state == LCD_DMA_ABORT) {
        if (dma_is_enabled(DMA2_Stream1) == DISABLE) {
            dma_flag_clear(DMA2_Stream1, SRAM_LCD_FLAGS);
            SRAM_LCD_Release();
        }
        return;
    }
    SRAM_LCD_Prepare();
    if (sram_lcd_state == LCD_PREPARE) {
        if (sram_lcd_scan[0].state != 2 || sram_lcd_scan[1].state != 2) {
            if ((uint32_t)(tusb_time_millis_api() - sram_lcd_since) >= 1000U) {
                lcd_stats.dma_errors++;
                SRAM_LCD_Release();
            }
            return;
        }
        ST7796_OpenWindow((320U - sram_lcd_width) / 2U, (480U - sram_lcd_height) / 2U,
                          sram_lcd_width, sram_lcd_height);
        *(volatile uint16_t *)FSMC_Addr_ST7796_CMD = CMD_SetPixel;
        sram_lcd_state = LCD_WAIT_DATA;
    }
    if (sram_lcd_state == LCD_WAIT_DATA) {
        uint8_t n;
        for (n = 0; n < 2; n++)
            if (sram_lcd_scan[n].state == 2 &&
                sram_lcd_scan[n].line == sram_lcd_pixels / sram_lcd_width) break;
        if (n < 2) SRAM_LCD_StartDMA(n);
        else if ((uint32_t)(tusb_time_millis_api() - sram_lcd_since) >= 1000U) {
            lcd_stats.dma_errors++;
            SRAM_LCD_Release();
        }
    }
}
#if defined(__CC_ARM)
#pragma pop
#endif
void Camera_LCD_DiscardPending(void)
{
    if (sram_lcd_state == LCD_PREPARE) SRAM_LCD_Release();
    if (sram_lcd_state == LCD_IDLE) uvc_host_frame_ready = 0;
}

void Camera_LCD_Clear(void)
{
    if (sram_lcd_state != LCD_IDLE) return;
    LCD_SetBackColor(BLACK);
    ST7796_Clear(0, 0, CAMERA_LCD_WIDTH, CAMERA_LCD_HEIGHT);
}
