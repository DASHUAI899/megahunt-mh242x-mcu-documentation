#include "usbh_usr.h"
#include "camera_lcd.h"
#include "psram.h"
#include <string.h>
#include "mh242x.h"
#include "tusb.h"

uint8_t *const uvc_host_frame_buf = (uint8_t *)OSPI_XIP_ADDR;
volatile uint32_t uvc_host_frame_len;
volatile uint16_t uvc_host_frame_w, uvc_host_frame_h;
volatile uint8_t uvc_host_frame_ready;

#if defined(__CC_ARM)
#pragma push
#pragma O3
#pragma Otime
#endif
typedef struct { int32_t luma, rv, bu; int16_t gu, gv; } YUY2_ColorTerms;
static YUY2_ColorTerms yuy2_terms[256];
static void YUY2_InitTables(void)
{
    unsigned i;
    for (i = 0; i < 256U; i++) {
        int c = (int)i - 128;
        yuy2_terms[i].luma = 298 * (i < 16U ? 0 : (int)i - 16) + 128;
        yuy2_terms[i].rv = 409 * c;
        yuy2_terms[i].bu = 516 * c;
        yuy2_terms[i].gu = (int16_t)(-100 * c);
        yuy2_terms[i].gv = (int16_t)(-208 * c);
    }
}
static inline uint16_t YUY2_PackRGB565(int luma, int rv, int guv, int bu)
{
    uint32_t r = __USAT((luma + rv) >> 11, 5);
    uint32_t g = __USAT((luma + guv) >> 10, 6);
    uint32_t b = __USAT((luma + bu) >> 11, 5);
    return (uint16_t)((r << 11) | (g << 5) | b);
}
static inline void YUY2_PairRGB565(const uint8_t *src, uint16_t *dst, int step)
{
    int y0 = yuy2_terms[src[0]].luma, y1 = yuy2_terms[src[2]].luma;
    const YUY2_ColorTerms *u = &yuy2_terms[src[1]], *v = &yuy2_terms[src[3]];
    int rv = v->rv;
    int guv = u->gu + v->gv;
    int bu = u->bu;
    dst[0] = YUY2_PackRGB565(y0, rv, guv, bu);
    dst[step] = YUY2_PackRGB565(y1, rv, guv, bu);
}

static __attribute__((noinline)) void YUY2_RunRGB565(const uint8_t *src, uint16_t *dst,
                                                   uint32_t count, uint32_t stride)
{
    while (count) {
        YUY2_PairRGB565(src, dst, -(int)stride);
        src += 4;
        if (--count) dst -= stride * 2U;
    }
}

#if defined(__CC_ARM)
#pragma pop
#endif

#if defined(__CC_ARM)
#define CAMERA_DMA_ALIGN __align(16)
#elif defined(__GNUC__)
#define CAMERA_DMA_ALIGN __attribute__((aligned(16)))
#else
#define CAMERA_DMA_ALIGN
#pragma data_alignment=16
#endif
#define CAMERA_TILE_ROWS UVC_FRAME_TILE_ROWS
#define CAMERA_TILE_WIDTH 480U
CAMERA_DMA_ALIGN static uint16_t uvc_sram_tiles[2][CAMERA_TILE_WIDTH * CAMERA_TILE_ROWS];
#define FRAME_COPY_FLAGS (DMA_FLAG_TE | DMA_FLAG_DME | DMA_FLAG_FE | DMA_FLAG_TC | DMA_FLAG_HT)
typedef enum {
    FRAME_COPY_IDLE,
    FRAME_COPY_ACTIVE,
    FRAME_COPY_ABORT
} UVC_FrameCopyState;
static UVC_FrameCopyState frame_copy_state;
static struct { uint16_t y; uint8_t state; } frame_tiles[2];
static uint8_t framebuffer_ready, frame_active, copying_tile;
static uint16_t crop_width, crop_height;
static uint32_t frame_copy_since, frame_copy_errors, frame_copy_count;
volatile uint8_t uvc_host_frame_locked;

/* Reserve the first 480 x 320 RGB565 pixels for the LCD. */
static uint8_t *const raw = (uint8_t *)(OSPI_XIP_ADDR + 480U * 320U * 2U);
static uint16_t raw_width, x, y;
static bool capturing, pending;

uint8_t UVC_SRAM_Payload(const uint8_t *data, uint32_t length, uint32_t offset,
                         uint16_t width, uint16_t height)
{
    if (!((width == 320 && height == 240) || (width == 640 && height == 480)) ||
        offset > width * height * 2U || length > width * height * 2U - offset) return 0;
    if (!offset) {
        capturing = framebuffer_ready && !pending && !frame_active;
        if (capturing) raw_width = width;
    }
    if (capturing) memcpy(raw + offset, data, length);
    return 1;
}

void UVC_FrameEnded(bool valid)
{
    if (capturing && valid) {
        pending = true;
        x = y = 0;
    }
    capturing = false;
}

/* Convert part of a line per main loop to service USB between blocks. */
static void convert_block(void)
{
    enum { BLOCK = 40 };
    static uint32_t pixels[BLOCK / 2];
    uint8_t tile = (y / CAMERA_TILE_ROWS) & 1U;
    uint16_t line = y % CAMERA_TILE_ROWS;
    if (frame_tiles[tile].state) return;
    uint32_t offset = (raw_width == 640 ? 80U * 640U + 80U : 0U) + y * raw_width + x;
    memcpy(pixels, raw + offset * 2U, sizeof(pixels));
    uint32_t dest = (crop_width - x) * CAMERA_TILE_ROWS - 1U - line;
    YUY2_RunRGB565((uint8_t *)pixels, &uvc_sram_tiles[tile][dest], BLOCK / 2, CAMERA_TILE_ROWS);
    x += BLOCK;
    if (x == crop_width) {
        x = 0;
        ++y;
        if (line + 1U == CAMERA_TILE_ROWS) {
            frame_tiles[tile].y = y - CAMERA_TILE_ROWS;
            __DMB();
            frame_tiles[tile].state = 2;
        }
        if (y == crop_height) pending = false;
    }
}

uint8_t UVC_FrameBuffer_Init(void)
{
    volatile uint32_t *pixels = (volatile uint32_t *)OSPI_XIP_ADDR;
    uint32_t i;
    framebuffer_ready = 0;
    YUY2_InitTables();
    OSPI_Configuration();
    PSRAM_Configuration();
    for (i = 0; i < 16U; i++) pixels[i] = 0xA55A0000UL ^ i;
    __DSB();
    for (i = 0; i < 16U; i++)
        if (pixels[i] != (0xA55A0000UL ^ i)) return 0;
    rcc_ahb1_clock_enable(RCC_AHB1_DMA2);
    dma_deinit(DMA2_Stream0);
    frame_copy_state = FRAME_COPY_IDLE;
    frame_tiles[0].state = frame_tiles[1].state = 0;
    framebuffer_ready = 1;
    return 1;
}

static void UVC_FrameCopy_Cancel(void)
{
    uint8_t n;
    if (!frame_active && frame_copy_state == FRAME_COPY_IDLE) return;
    frame_active = pending = 0;
    for (n = 0; n < 2; n++) if (frame_tiles[n].state != 3) frame_tiles[n].state = 0;
    if (frame_copy_state != FRAME_COPY_IDLE) {
        dma_disable(DMA2_Stream0);
        frame_copy_state = FRAME_COPY_ABORT;
    } else uvc_host_frame_locked = 0;
}

#if defined(__CC_ARM)
#pragma push
#pragma O3
#pragma Otime
#endif
void UVC_FrameBuffer_Process(void)
{
    dma_cfg_t transfer;
    uint32_t status = DMA2->lisr;
    uint8_t n;
    if (frame_copy_state == FRAME_COPY_ACTIVE) {
        if ((status & (MH_BIT(3U) | MH_BIT(2U) | MH_BIT(0U))) ||
            (uint32_t)(tusb_time_millis_api() - frame_copy_since) >= 1000U) {
            frame_copy_errors++;
            UVC_FrameCopy_Cancel();
        } else {
            if (!(status & MH_BIT(5U)) ||
                (DMA2_Stream0->cr & DMA_CR_EN_MASK)) return;
            dma_flag_clear(DMA2_Stream0, FRAME_COPY_FLAGS);
            frame_tiles[copying_tile].state = 0;
            frame_copy_state = FRAME_COPY_IDLE;
        }
    }
    if (frame_copy_state == FRAME_COPY_ABORT) {
        if (DMA2_Stream0->cr & DMA_CR_EN_MASK) return;
        dma_flag_clear(DMA2_Stream0, FRAME_COPY_FLAGS);
        frame_tiles[copying_tile].state = 0;
        frame_copy_state = FRAME_COPY_IDLE;
        uvc_host_frame_ready = 0;
        uvc_host_frame_locked = 0;
    }
    if (pending && !frame_active && !uvc_host_frame_locked && !uvc_host_frame_ready) {
        crop_width = raw_width == 640 ? 480 : 320;
        crop_height = raw_width == 640 ? 320 : 240;
        frame_active = uvc_host_frame_locked = 1;
    }
    if (frame_active && y < crop_height) convert_block();
    if (frame_copy_state != FRAME_COPY_IDLE || !frame_active) return;
    n = 0xFF;
    if (frame_tiles[0].state == 2) n = 0;
    if (frame_tiles[1].state == 2 && (n == 0xFF || frame_tiles[1].y < frame_tiles[0].y)) n = 1;
    if (n != 0xFF) {
        uint32_t dest = (uint32_t)frame_tiles[n].y * crop_width;
        dma_cfg_default(&transfer);
        transfer.channel = 0U;
        transfer.periph_addr = (uint32_t)uvc_sram_tiles[n];
        transfer.mem0_addr = (uint32_t)((uint16_t *)uvc_host_frame_buf + dest);
        transfer.dir = DMA_DIR_MEM_TO_MEM;
        transfer.buffer_size = (uint32_t)crop_width * CAMERA_TILE_ROWS / 2U;
        transfer.periph_inc = true;
        transfer.mem_inc = true;
        transfer.periph_size = DMA_DATA_SIZE_WORD;
        transfer.mem_size = DMA_DATA_SIZE_WORD;
        transfer.mode = DMA_MODE_NORMAL;
        transfer.priority = DMA_PRIO_LOW;
        transfer.fifo_enable = true;
        transfer.fifo_thresh = DMA_FIFO_THRESH_FULL;
        transfer.periph_burst = DMA_BURST_INCR4;
        transfer.mem_burst = DMA_BURST_INCR4;
        dma_flag_clear(DMA2_Stream0, FRAME_COPY_FLAGS);
        dma_init(DMA2_Stream0, &transfer);
        copying_tile = n;
        frame_tiles[n].state = 3;
        frame_copy_since = tusb_time_millis_api();
        frame_copy_state = FRAME_COPY_ACTIVE;
        __DMB();
        dma_enable(DMA2_Stream0);
    } else if (y == crop_height && !frame_tiles[0].state && !frame_tiles[1].state) {
        frame_active = 0;
        frame_copy_count++;
        uvc_host_frame_len = (uint32_t)crop_width * crop_height * 2U;
        uvc_host_frame_w = crop_height;
        uvc_host_frame_h = crop_width;
        __DMB();
        uvc_host_frame_locked = 0;
        uvc_host_frame_ready = 1;
    }
}

#if defined(__CC_ARM)
#pragma pop
#endif

void UVC_DisplayStop(void)
{
    UVC_FrameCopy_Cancel();
    pending = capturing = false;
    Camera_LCD_DiscardPending();
}
