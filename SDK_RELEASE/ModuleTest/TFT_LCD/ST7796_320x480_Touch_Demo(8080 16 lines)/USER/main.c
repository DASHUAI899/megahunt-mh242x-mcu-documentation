#include <stdio.h>
#include "mh242x.h"
#include "bsp_delay.h"
#include "bsp_log.h"
#include "bsp_ST7796_lcd.h"
#include "fonts.h"
#include "touch.h"

#define BG      0x1082
#define PANEL   0x2124
#define MUTED   0x9492
#define ACCENT  0x05FF
#define INK_BG  0xFFFF

extern uint32_t GetTick(void);
static void Hardware_Configuration(void);
static TouchPoint touch;
static uint8_t page, enabled = 1, level = 50, pen, online;
static uint8_t captured, previousDown, previousId;
static uint16_t oldX, oldY;
static uint32_t taps;
static const uint16_t inks[3] = {0x025F, 0xF900, 0x0420};

/* Static elements are painted only on page entry. Interactive regions are
 * updated only when their value or pressed state changes. */
static void box(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    LCD_SetTextColor(color);
    ST7796_DrawRectangle(x, y, w, h, 1);
}

static void text(uint16_t x, uint16_t y, char *s, uint16_t fg, uint16_t bg)
{
    LCD_SetFont(&Font8x16);
    LCD_SetTextColor(fg); LCD_SetBackColor(bg);
    ST7796_DispString_EN(x, y, s);
}

static int inside(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    return touch.x >= x && touch.x < x + w && touch.y >= y && touch.y < y + h;
}

static void button(uint16_t x, uint16_t y, uint16_t w, char *label, uint8_t active)
{
    uint16_t color = active ? ACCENT : PANEL;
    box(x, y, w, 32, color);
    text(x + 12, y + 8, label, active ? BG : WHITE, color);
}

/* Compose the final slider pixels in SRAM before flushing one changed window.
 * 408 x 22 x 2 = 17,952 bytes; no erase-then-redraw of a visible knob. */
static uint16_t sliderPixels[408 * 22];
extern void ST7796_Write_Cmd(uint16_t command);
extern void ST7796_Write_Data(uint16_t data);
static void slider(uint8_t force)
{
    static uint16_t previousEnd;
    char value[8];
    uint16_t end = (uint16_t)level * 4;
    uint16_t left, right, x, y, width;
    uint32_t n = 0, i;
    left = force ? 0 : (end < previousEnd ? end : previousEnd);
    right = force ? 408 : (end > previousEnd ? end : previousEnd) + 8;
    width = right - left;
    for (y = 0; y < 22; ++y) {
        for (x = left; x < right; ++x) {
            uint16_t color = BG;
            if (y >= 5 && y < 17) color = x < end ? ACCENT : PANEL;
            if (x >= end && x < end + 8) color = WHITE;
            sliderPixels[n++] = color;
        }
    }
    ST7796_OpenWindow(36 + left, 188, width, 22);
    ST7796_Write_Cmd(0x2C);
    for (i = 0; i < n; ++i) ST7796_Write_Data(sliderPixels[i]);
    previousEnd = end;
    sprintf(value, "%3u %%", (unsigned int)level);
    text(384, 154, value, ACCENT, BG);
}

static void count_label(void)
{
    char value[24];
    sprintf(value, "TAPS %6lu", (taps % 1000000U));
    text(36, 246, value, WHITE, BG);
}

static void palette(void)
{
    uint8_t i;
    for (i = 0; i < 3; ++i) {
        box(24 + i * 48, 74, 38, 28, i == pen ? WHITE : BG);
        box(27 + i * 48, 77, 32, 22, inks[i]);
    }
}

static void draw_page(void)
{
    box(0, 0, 480, 320, BG);
    text(20, 12, "MH242x / TOUCH STUDIO", WHITE, BG);
    text(344, 12, online ? "GT911 ONLINE" : "TOUCH OFFLINE", online ? ACCENT : YELLOW, BG);
    button(20, 34, 212, "01  CONTROL", page == 0);
    button(248, 34, 212, "02  DRAW", page == 1);
    if (!page) {
        text(36, 88, "OUTPUT", MUTED, BG);
        button(292, 80, 152, enabled ? "ON" : "OFF", enabled);
        text(36, 154, "DRAG TO ADJUST", MUTED, BG);
        slider(1); count_label();
        button(292, 238, 152, "TAP +1", 0);
    } else {
        palette();
        text(188, 82, "DRAW WITH ONE FINGER", MUTED, BG);
        button(368, 72, 92, "CLEAR", 0);
        box(20, 112, 440, 172, INK_BG);
    }
    text(20, 298, online ? "READY - TOUCH THE SCREEN" : "CHECK CABLE / AUTO RETRY", MUTED, BG);
}

static void coordinates(void)
{
    char value[56];
    sprintf(value, "X:%3u Y:%3u RAW:%3u,%3u N:%u %s  ",
        touch.x, touch.y, touch.raw_x, touch.raw_y, touch.count,
        touch.down ? "DOWN" : "UP  ");
    text(20, 298, value, MUTED, BG);
}

static void change_level(void)
{
    int value = ((int)touch.x - 36 + 2) / 4;
    if (value < 0) value = 0;
    if (value > 100) value = 100;
    if (level != value) { level = (uint8_t)value; slider(0); }
}

static void handle_touch(void)
{
    uint8_t fresh = touch.down && !previousDown;
    /* Multi-touch and a changed tracking ID cancel the current gesture. */
    if (touch.count > 1 || (touch.down && previousDown && previousId != touch.id)) {
        if (captured == 5) button(292, 238, 152, "TAP +1", 0);
        captured = 0;
    } else if (fresh) {
        captured = 0;
        if (inside(20, 34, 212, 32)) captured = 1;
        else if (inside(248, 34, 212, 32)) captured = 2;
        else if (!page) {
            if (inside(292, 80, 152, 32)) captured = 3;
            else if (inside(24, 177, 432, 44)) { captured = 4; change_level(); }
            else if (inside(292, 238, 152, 32)) {
                captured = 5; button(292, 238, 152, "TAP +1", 1);
            }
        } else {
            if (inside(24, 74, 144, 28)) {
                pen = (touch.x - 24) / 48; palette();
            } else if (inside(368, 72, 92, 32)) captured = 6;
            else if (inside(22, 114, 436, 168)) {
                captured = 7; LCD_SetTextColor(inks[pen]);
                ST7796_DrawCircle(touch.x, touch.y, 1, 1);
            }
        }
    } else if (touch.down) {
        if (captured == 4) change_level();
        if (captured == 7) {
            /* Never connect strokes across the toolbar or outside the canvas. */
            if (inside(22, 114, 436, 168) && oldY >= 114 && oldY < 282 && oldX >= 22 && oldX < 458) {
                LCD_SetTextColor(inks[pen]);
                ST7796_DrawLine(oldX, oldY, touch.x, touch.y);
                ST7796_DrawLine(oldX, oldY + 1, touch.x, touch.y + 1);
            }
        }
    } else if (previousDown) {
        /* Activate buttons once on release, only inside their original box. */
        if ((captured == 1 && inside(20, 34, 212, 32)) ||
            (captured == 2 && inside(248, 34, 212, 32))) {
            page = captured - 1; draw_page();
        } else if (captured == 3 && inside(292, 80, 152, 32)) {
            enabled = !enabled;
            button(292, 80, 152, enabled ? "ON" : "OFF", enabled);
        } else if (captured == 5) {
            if (inside(292, 238, 152, 32)) { ++taps; count_label(); }
            button(292, 238, 152, "TAP +1", 0);
        } else if (captured == 6 && inside(368, 72, 92, 32)) {
            box(20, 112, 440, 172, INK_BG);
        }
        captured = 0;
    }
    oldX = touch.x; oldY = touch.y;
    previousDown = touch.down; previousId = touch.id;
}

int main(void)
{
    rcc_clocks_t clocks;
    uint32_t lastPoll, lastReport, lastStatus = 0, lastRetry = 0;
    int result;
    Hardware_Configuration();
    LCD_SCAN_MODE = 1; ST7796_Init();
    LCD_X_LENGTH = 480; LCD_Y_LENGTH = 320;
    online = (uint8_t)Touch_Init();
    bsp_log_info("\nST7796 touch demo 480x320 / USART1 115200\n");
    bsp_log_info("GT911: online=%u addr=0x%02X native=%ux%u\n", online,
        Touch_Address(), Touch_RawWidth(), Touch_RawHeight());
    rcc_clocks_get(&clocks);
    SysTick_Config(clocks.hclk / 1000U);
    draw_page(); lastReport = lastPoll = GetTick();
    for (;;) {
        uint32_t now = GetTick();
        if (!online) {
            if (now - lastRetry >= 2000U) {
                lastRetry = now;
                online = (uint8_t)Touch_Init();
                if (online) {
                    bsp_log_info("GT911: reconnected addr=0x%02X native=%ux%u\n",
                        Touch_Address(), Touch_RawWidth(), Touch_RawHeight());
                    draw_page(); lastReport = GetTick();
                }
            }
            continue;
        }
        if (now - lastPoll < TOUCH_POLL_MS) continue;
        lastPoll = now;
        result = Touch_Read(&touch);
        if (result == 1) {
            lastReport = now; handle_touch();
            if (!touch.down || now - lastStatus >= 80U) {
                coordinates(); lastStatus = now;
            }
        } else if (result < 0) {
            /* A communication failure cancels, never clicks, a held button. */
            captured = previousDown = touch.down = 0;
            online = 0; lastRetry = now;
            bsp_log_info("GT911: read error; retrying in 2s\n");
            draw_page();
        } else if (touch.down && now - lastReport > 300U) {
            /* Stale held coordinates must not keep a control captured. */
            captured = previousDown = touch.down = 0;
            if (!page) button(292, 238, 152, "TAP +1", 0);
            touch.count = 0; coordinates();
        }
    }
}

void UART_Configuration(uint32_t bound)
{
	gpio_cfg_t GPIO_InitStructure;
	usart_cfg_t USART_InitStructure;

	rcc_apb2_clock_enable(RCC_APB2_USART1);
	rcc_ahb1_clock_enable(RCC_AHB1_GPIOA);

	gpio_af_set(GPIOA,GPIO_PIN_9,GPIO_AF7_USART1);
	gpio_af_set(GPIOA,GPIO_PIN_10,GPIO_AF7_USART1);
	
	GPIO_InitStructure.pins = GPIO_PIN_9|GPIO_PIN_10; 
	GPIO_InitStructure.speed = GPIO_SPEED_FAST;
	GPIO_InitStructure.mode = GPIO_MODE_AF;
	GPIO_InitStructure.otype = GPIO_OTYPE_PP;
	GPIO_InitStructure.pull = GPIO_PULL_UP;	
	gpio_init(GPIOA, &GPIO_InitStructure);
	
	USART_InitStructure.baudrate = bound;
	USART_InitStructure.word_len = USART_WORD_LEN_8B;
	USART_InitStructure.stop_bits = USART_STOP_BITS_1;
	USART_InitStructure.parity = USART_PARITY_NONE;
	USART_InitStructure.flow_ctrl = USART_FLOW_CTRL_NONE;
	USART_InitStructure.mode = USART_MODE_RX | USART_MODE_TX;

	/* TX is used for logs only; do not enable RXNE without an IRQ handler. */

	usart_init(USART1, &USART_InitStructure);
	usart_enable(USART1);
}

static void Hardware_Configuration(void)
{
    rcc_deinit();
    rcc_hse_enable();
    while (!rcc_flag_get(RCC_FLAG_HSERDY)) {}
    rcc_pll_disable();
    while (rcc_flag_get(RCC_FLAG_PLLRDY)) {}
    FLASH->acr = FLASH_ACR_LATENCY_7WS;
    rcc_pll_cfg_t pll = {RCC_PLL_SRC_HSE, 25, (240 * 2), 2, 2};
	rcc_pll_config(&pll);
    rcc_pll_enable();
    while (!rcc_flag_get(RCC_FLAG_PLLRDY)) {}
    rcc_sysclk_source_set(RCC_SYSCLK_SRC_PLL);
    rcc_hclk_prescaler_set(RCC_HCLK_DIV1);
    rcc_pclk1_prescaler_set(RCC_PCLK_DIV2);
    rcc_pclk2_prescaler_set(RCC_PCLK_DIV1);
    rcc_lsi_enable();
    while (!rcc_flag_get(RCC_FLAG_LSIRDY)) {}
    rcc_hsi_enable();
    while (!rcc_flag_get(RCC_FLAG_HSIRDY)) {}

    delay_init();
	rcc_ahb1_clock_enable(RCC_AHB1_DMA2);
	
	UART_Configuration(115200);
}

int SER_PutChar(int ch)
{
    while (!usart_flag_get(USART1, USART_FLAG_TC)) {}
    usart_data_send(USART1, (uint8_t)ch);
    return ch;
}

int fputc(int c, FILE *f)
{
    (void)f;
    if (c == '\n') SER_PutChar('\r');
    return SER_PutChar(c);
}


