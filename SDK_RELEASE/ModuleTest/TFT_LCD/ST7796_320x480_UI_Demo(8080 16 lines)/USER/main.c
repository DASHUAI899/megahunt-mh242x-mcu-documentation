#include <stdio.h>
#include <string.h>
#include <math.h>
#include "bsp_delay.h"
#include "bsp_log.h"
#include "mh242x.h"
#include "bsp_ST7796_lcd.h"
#include "fonts.h"

#define UI_WIDTH       480
#define UI_HEIGHT      320
#define UI_HEADER_H    34
#define UI_BODY_Y      UI_HEADER_H
#define UI_COLOR_BG    0x1082
#define UI_COLOR_PANEL 0x2124
#define UI_COLOR_GRID  0x39C7
#define UI_COLOR_TEXT  WHITE
#define UI_COLOR_CYAN  CYAN
#define UI_COLOR_GREEN GREEN
#define UI_COLOR_WARN  YELLOW
#define UI_COLOR_BLUE  BLUE2
#define UI_COLOR_MUTED 0x8410

#define PAGE_COUNT     4
#define PAGE_TIME_MS   6000
#define FRAME_TIME_MS  80
#define WAVE_FRAME_TIME_MS 20
#define UI_WAVE_X      20
#define UI_WAVE_Y      70
#define UI_WAVE_WIDTH  440
#define UI_WAVE_HEIGHT 178
#define UI_WAVE_CENTER 75
#define UI_WAVE_AMPLITUDE 48
#define UI_WAVE_RENDER_Y (UI_WAVE_CENTER - UI_WAVE_AMPLITUDE - 2)
#define UI_WAVE_RENDER_H (UI_WAVE_AMPLITUDE * 2 + 5)
#define UI_WAVE_JOIN_GAP 8
#define UI_LOAD_X 28
#define UI_LOAD_Y 224
#define UI_LOAD_W 424
#define UI_LOAD_H 12
/* Slow the sweep as well as shortening the frame interval: at peak speed the
   104-pixel tip moves about 1.37 pixels/frame instead of 3.42 pixels/frame.
   This reduces motion stepping; it is not panel TE / vertical synchronization. */
#define GAUGE_FRAME_TIME_MS 16
#define GAUGE_CYCLE_TIME_MS 12000U
#define GAUGE_PAGE_TIME_MS GAUGE_CYCLE_TIME_MS
#define GAUGE_DIRECTION_SCALE 16384
#define GAUGE_CX 240
#define GAUGE_CY 210
#define GAUGE_RADIUS 126
#define GAUGE_NEEDLE 104
#define GAUGE_X 130
#define GAUGE_Y 100
#define GAUGE_W 220
#define GAUGE_H 120
#define UI_PI 3.14159265358979323846f

typedef enum
{
    PAGE_SPLASH = 0,
    PAGE_DASHBOARD,
    PAGE_WAVEFORM,
    PAGE_GAUGE
} DemoPage_t;

static DemoPage_t g_page = PAGE_SPLASH;
static uint32_t g_pageStart;
static uint32_t g_lastFrame;
static uint32_t g_frame;
static uint16_t g_load;
static uint16_t g_voltage;
static uint16_t g_temperature;
static uint16_t g_previousLoad;
static uint16_t g_previousVoltage;
static uint16_t g_previousTemperature;
static uint16_t g_previousSplashProgress;
static uint8_t g_dashboardProgressValid;
static uint8_t g_splashProgressValid;
/* Retain the final RGB565 pixels only across the possible trace range.
   440 x 101 x 2 = 88,880 bytes, leaving space for stack in 192 KB SRAM. */
/* Pages are mutually exclusive. Wave history shares storage with both gauge
   buffers (105,600 bytes). Compose a complete update before writing LCD GRAM. */
static union
{
    uint16_t wave[UI_WAVE_RENDER_H][UI_WAVE_WIDTH];
    struct
    {
        uint16_t previous[GAUGE_H][GAUGE_W];
        uint16_t next[GAUGE_H][GAUGE_W];
    } gauge;
} g_uiHistory;
#define g_wavePrevious g_uiHistory.wave
static uint16_t g_waveRow[UI_WAVE_WIDTH];
static int32_t g_wavePosition[2][UI_WAVE_WIDTH];
static uint32_t g_waveStart;
static uint32_t g_waveFrames, g_waveRenderTotal, g_waveRenderMax, g_waveLate;
static char g_loadText[5];
static char g_gaugeText[5];
static uint32_t g_gaugeStart;
static int16_t g_gaugeOldX, g_gaugeOldY;
static uint16_t g_gaugeFirst[GAUGE_H], g_gaugeEnd[GAUGE_H];
static uint32_t g_gaugeFrames, g_gaugeTotal, g_gaugeMax;
static uint32_t g_gaugeFlushTotal, g_gaugeFlushMax, g_gaugeLate;

static void Hardware_Configuration(void);
static void UI_Setup(void);
static void UI_DrawHeader(char *title, uint16_t color);
static void UI_DrawCenteredText(uint16_t y, char *text, sFONT *font, uint16_t color);
static void UI_DrawSplashStatic(void);
static void UI_UpdateSplash(void);
static void UI_DrawDashboardStatic(void);
static void UI_UpdateDashboard(void);
static void UI_DrawWaveformStatic(void);
static void UI_UpdateWaveform(void);
static void UI_DrawWaveGrid(void);
static void UI_WavePositions(int32_t *positions, uint32_t phase,
                             uint16_t step, int16_t amplitude);
static uint16_t UI_WaveBlend(uint16_t background, uint16_t foreground, int32_t distance);
static uint16_t UI_WavePixel(uint8_t code, uint16_t x, uint16_t y);
static void UI_UpdateLoadText(void);
static void UI_DrawGaugeStatic(void);
static void UI_UpdateGauge(void);
static uint16_t UI_GaugePixel(int16_t x, int16_t y, int32_t cosine, int32_t sine);
static uint16_t UI_GaugeZone(uint16_t value);
/* The LCD driver exports these FSMC write functions without header declarations. */
extern void ST7796_Write_Cmd(uint16_t command);
extern void ST7796_Write_Data(uint16_t data);
static void UI_DrawProgressFrame(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
static void UI_UpdateProgress(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                              uint16_t percent, uint16_t previous, uint8_t valid,
                              uint16_t color, uint16_t background);
static void UI_UpdateData(void);
static int16_t UI_Wave(uint16_t phase, int16_t center, int16_t amplitude);
extern uint32_t GetTick(void);

int main(void)
{
    rcc_clocks_t clocks;

    Hardware_Configuration();
    rcc_clocks_get(&clocks);
    bsp_log_info("\nST7796 horizontal UI demo, 480x320\n");

    /* Select landscape scan mode; the driver exposes a 480x320 coordinate system. */
    LCD_SCAN_MODE = 1;
    ST7796_Init();
    /* ST7796_GramScan changes the controller orientation; keep the public dimensions in sync. */
    LCD_X_LENGTH = UI_WIDTH;
    LCD_Y_LENGTH = UI_HEIGHT;

    /* Start the UI directly after panel initialization. */
    SysTick_Config(clocks.sysclk / 1000);

    UI_Setup();
    g_pageStart = GetTick();
    g_lastFrame = 0;

    while (1)
    {
        uint32_t now = GetTick();
        uint32_t period;
        uint32_t pageTime = (g_page == PAGE_GAUGE) ? GAUGE_PAGE_TIME_MS : PAGE_TIME_MS;

        if (now - g_pageStart >= pageTime)
        {
            /* Log after animation ends: blocking UART output must not disturb
               frame cadence. These are measured render times, not target fps. */
            if (g_page == PAGE_WAVEFORM && g_waveFrames != 0)
                bsp_log_info("WAVE: frames=%u elapsed=%ums render_avg=%ums max=%ums missed=%u\n",
                    g_waveFrames, (now - g_waveStart),
                    (g_waveRenderTotal / g_waveFrames),
                    g_waveRenderMax, g_waveLate);
            if (g_page == PAGE_GAUGE && g_gaugeFrames != 0)
                bsp_log_info("GAUGE: frames=%u elapsed=%ums total_avg=%ums max=%ums flush_avg=%ums flush_max=%ums missed=%u target=%ums cycle=%ums\n",
                    g_gaugeFrames, (now - g_gaugeStart),
                    (g_gaugeTotal / g_gaugeFrames), g_gaugeMax,
                    (g_gaugeFlushTotal / g_gaugeFrames),
                    g_gaugeFlushMax, g_gaugeLate,
                    GAUGE_FRAME_TIME_MS, GAUGE_CYCLE_TIME_MS);
            g_page = (DemoPage_t)((g_page + 1) % PAGE_COUNT);
            UI_Setup();
            now = GetTick();
            g_pageStart = now;
        }

        period = (g_page == PAGE_WAVEFORM) ? WAVE_FRAME_TIME_MS : FRAME_TIME_MS;
        if (g_page == PAGE_GAUGE) period = GAUGE_FRAME_TIME_MS;
        if (now - g_lastFrame >= period)
        {
            uint32_t slots = (now - g_lastFrame) / period;
            /* Keep a stable deadline; skip missed slots instead of burst refresh. */
            g_lastFrame += slots * period;
            if (g_page == PAGE_WAVEFORM) g_waveLate += slots - 1;
            if (g_page == PAGE_GAUGE) g_gaugeLate += slots - 1;
            UI_UpdateData();
            if (g_page == PAGE_SPLASH) UI_UpdateSplash();
            else if (g_page == PAGE_DASHBOARD) UI_UpdateDashboard();
            else if (g_page == PAGE_WAVEFORM) UI_UpdateWaveform();
            else UI_UpdateGauge();
        }
    }
}

static void UI_Setup(void)
{
    LCD_SetFont(&Font8x16);
    /* Keep the backlight state established by ST7796_GPIO_Config(). */
    LCD_SetTextColor(UI_COLOR_TEXT);
    LCD_SetBackColor(UI_COLOR_BG);
    ST7796_Clear(0, 0, UI_WIDTH, UI_HEIGHT);
    memset(g_loadText, 0, sizeof(g_loadText));
    g_waveFrames = g_waveRenderTotal = g_waveRenderMax = g_waveLate = 0;
    g_dashboardProgressValid = 0;
    g_splashProgressValid = 0;

    if (g_page == PAGE_SPLASH) UI_DrawSplashStatic();
    else if (g_page == PAGE_DASHBOARD) UI_DrawDashboardStatic();
    else if (g_page == PAGE_WAVEFORM) UI_DrawWaveformStatic();
    else if (g_page == PAGE_GAUGE) UI_DrawGaugeStatic();
    g_waveStart = GetTick();
    g_lastFrame = g_waveStart;
}

static void UI_DrawHeader(char *title, uint16_t color)
{
    char page[] = "01/04";
    page[1] = (char)('1' + g_page);
    LCD_SetBackColor(UI_COLOR_PANEL);
    ST7796_Clear(0, 0, UI_WIDTH, UI_HEADER_H);
    LCD_SetTextColor(color);
    ST7796_DispString_EN(12, 6, title);
    LCD_SetTextColor(UI_COLOR_MUTED);
    ST7796_DispString_EN(420, 6, page);
    /* One uniform separator; no second short line or highlight overlay. */
    LCD_SetTextColor(color);
    ST7796_DrawLine(0, UI_HEADER_H - 1, UI_WIDTH - 1, UI_HEADER_H - 1);
    /* Body text must use the body background, not the header background. */
    LCD_SetBackColor(UI_COLOR_BG);
}

/* Measure using the selected font so every line shares the same center axis. */
static void UI_DrawCenteredText(uint16_t y, char *text, sFONT *font, uint16_t color)
{
    uint32_t width = strlen(text) * font->Width;
    if (width > UI_WIDTH) return;
    LCD_SetFont(font);
    LCD_SetTextColor(color);
    ST7796_DispString_EN((uint16_t)((UI_WIDTH - width) / 2), y, text);
    LCD_SetFont(&Font8x16);
}

static void UI_DrawSplashStatic(void)
{
    /* 32/24/16 pixel text heights create a clear hierarchy; all x positions
       come from font metrics. Leave a gap between text and the circular mark. */
    LCD_SetBackColor(UI_COLOR_BG);
    UI_DrawCenteredText(48, "MH242x", &Font24x32, UI_COLOR_CYAN);
    UI_DrawCenteredText(92, "SMART DISPLAY", &Font16x24, UI_COLOR_TEXT);
    UI_DrawCenteredText(130, "LIGHTWEIGHT UI DEMO", &Font8x16, UI_COLOR_MUTED);
    LCD_SetTextColor(UI_COLOR_CYAN);
    ST7796_DrawCircle(240, 196, 30, 0);
    LCD_SetTextColor(UI_COLOR_GRID);
    ST7796_DrawCircle(240, 196, 25, 0);
    LCD_SetTextColor(UI_COLOR_CYAN);
    ST7796_DrawLine(229, 196, 237, 204);
    ST7796_DrawLine(237, 204, 252, 186);
    UI_DrawCenteredText(240, "AUTO START", &Font8x16, UI_COLOR_MUTED);
    UI_DrawProgressFrame(100, 270, 280, 10, UI_COLOR_CYAN);
}

static void UI_UpdateSplash(void)
{
    uint16_t progress = (uint16_t)(g_frame % 101);
    UI_UpdateProgress(100, 270, 280, 10, progress,
                      g_previousSplashProgress, g_splashProgressValid,
                      UI_COLOR_CYAN, UI_COLOR_BG);
    g_previousSplashProgress = progress;
    g_splashProgressValid = 1;
    g_frame++;
}

static void UI_DrawDashboardStatic(void)
{
    char title[] = "SYSTEM DASHBOARD";
    char voltage[] = "VOLTAGE";
    char temperature[] = "TEMP";
    char load[] = "LOAD";
    char status[] = "RUNNING";

    LCD_SetBackColor(UI_COLOR_BG);
    UI_DrawHeader(title, UI_COLOR_CYAN);
    LCD_SetTextColor(UI_COLOR_PANEL);
    ST7796_DrawRectangle(12, 48, 220, 112, 1);
    ST7796_DrawRectangle(248, 48, 220, 112, 1);
    LCD_SetTextColor(UI_COLOR_GRID);
    ST7796_DrawRectangle(12, 48, 220, 112, 0);
    ST7796_DrawRectangle(248, 48, 220, 112, 0);
    LCD_SetTextColor(UI_COLOR_CYAN);
    ST7796_DrawLine(12, 48, 231, 48);
    ST7796_DrawLine(248, 48, 467, 48);
    LCD_SetBackColor(UI_COLOR_PANEL);
    LCD_SetFont(&Font16x24);
    LCD_SetTextColor(UI_COLOR_TEXT);
    ST7796_DispString_EN(28, 58, voltage);
    ST7796_DispString_EN(264, 58, temperature);
    LCD_SetFont(&Font8x16);
    LCD_SetTextColor(UI_COLOR_MUTED);
    ST7796_DispString_EN(28, 82, "INPUT A / 0-100%");
    ST7796_DispString_EN(264, 82, "SENSOR / 0-100%");
    LCD_SetTextColor(UI_COLOR_PANEL);
    ST7796_DrawRectangle(12, 178, 456, 100, 1);
    LCD_SetTextColor(UI_COLOR_GRID);
    ST7796_DrawRectangle(12, 178, 456, 100, 0);
    LCD_SetTextColor(UI_COLOR_CYAN);
    ST7796_DrawLine(12, 178, 467, 178);
    LCD_SetTextColor(UI_COLOR_TEXT);
    LCD_SetFont(&Font16x24);
    ST7796_DispString_EN(28, 190, load);
    LCD_SetFont(&Font8x16);
    LCD_SetTextColor(UI_COLOR_MUTED);
    ST7796_DispString_EN(112, 194, "SYSTEM UTILIZATION");
    LCD_SetTextColor(UI_COLOR_GREEN);
    ST7796_DrawCircle(32, 254, 3, 1);
    ST7796_DispString_EN(44, 246, status);
    LCD_SetTextColor(UI_COLOR_MUTED);
    ST7796_DispString_EN(348, 246, "SIMULATED" );
    UI_DrawProgressFrame(30, 112, 180, 14, UI_COLOR_GREEN);
    UI_DrawProgressFrame(266, 112, 180, 14, UI_COLOR_WARN);
    /* A quiet track with no bright outline, spaced below the title row. */
    LCD_SetTextColor(UI_COLOR_BG);
    ST7796_DrawRectangle(UI_LOAD_X, UI_LOAD_Y, UI_LOAD_W, UI_LOAD_H, 1);
}

static void UI_UpdateDashboard(void)
{
    UI_UpdateProgress(30, 112, 180, 14, g_voltage,
                      g_previousVoltage, g_dashboardProgressValid,
                      UI_COLOR_GREEN, UI_COLOR_PANEL);
    UI_UpdateProgress(266, 112, 180, 14, g_temperature,
                      g_previousTemperature, g_dashboardProgressValid,
                      UI_COLOR_WARN, UI_COLOR_PANEL);
    UI_UpdateProgress(UI_LOAD_X, UI_LOAD_Y, UI_LOAD_W, UI_LOAD_H, g_load,
                      g_previousLoad, g_dashboardProgressValid,
                      UI_COLOR_CYAN, UI_COLOR_BG);
    UI_UpdateLoadText();
    g_previousVoltage = g_voltage;
    g_previousTemperature = g_temperature;
    g_previousLoad = g_load;
    g_dashboardProgressValid = 1;
    g_frame++;
}

/* Redraw only changed character cells, including their final background. */
static void UI_UpdateLoadText(void)
{
    char text[5];
    uint16_t i;
    sprintf(text, "%3u%%", (unsigned int)g_load);
    LCD_SetFont(&Font16x24);
    LCD_SetBackColor(UI_COLOR_PANEL);
    LCD_SetTextColor(UI_COLOR_CYAN);
    for (i = 0; i < 4; i++)
    {
        if (text[i] != g_loadText[i])
            ST7796_DispChar_EN(388 + i * 16, 190, text[i]);
        g_loadText[i] = text[i];
    }
    LCD_SetFont(&Font8x16);
}

static void UI_DrawWaveformStatic(void)
{
    char title[] = "SIMULATED WAVEFORM";
    char ch_a[] = "CH-A";
    char ch_b[] = "CH-B";
    LCD_SetBackColor(UI_COLOR_BG);
    UI_DrawHeader(title, UI_COLOR_CYAN);
    /* Legend swatches occupy x=20..36 and 404..420. Text starts after an
       8-pixel gap; neither swatch intersects its 8x16 character cells. */
    LCD_SetBackColor(UI_COLOR_BG);
    LCD_SetFont(&Font8x16);
    LCD_SetTextColor(UI_COLOR_CYAN);
    ST7796_DispString_EN(44, 44, ch_a);
    LCD_SetTextColor(UI_COLOR_GREEN);
    ST7796_DispString_EN(428, 44, ch_b);
    LCD_SetTextColor(UI_COLOR_GREEN);
    ST7796_DrawRectangle(404, 50, 16, 3, 1);
    LCD_SetTextColor(UI_COLOR_CYAN);
    ST7796_DrawRectangle(20, 50, 16, 3, 1);
    UI_DrawWaveGrid();
    LCD_SetTextColor(UI_COLOR_MUTED);
    ST7796_DispString_EN(20, 260, "AUTO RUN");
    ST7796_DispString_EN(340, 260, "20ms / TARGET");
}

static void UI_UpdateWaveform(void)
{
    uint16_t x, y, row, start, end, color;
    uint32_t begin = GetTick();
    uint32_t elapsed = (begin - g_waveStart) % 28800U;
    uint32_t phase = elapsed * 256U / 80U;
    uint32_t duration;

    /* Keep fractional Y through color composition, rather than rounding it
       into a binary trace. Animation speed remains the same at 50 target fps. */
    UI_WavePositions(g_wavePosition[0], phase, 448, UI_WAVE_AMPLITUDE);
    UI_WavePositions(g_wavePosition[1], phase * 2, 704, 28);

    for (row = 0; row < UI_WAVE_RENDER_H; row++)
    {
        y = UI_WAVE_RENDER_Y + row;
        for (x = 1; x < UI_WAVE_WIDTH - 1; x++)
        {
            color = UI_WavePixel(0, x, y);
            color = UI_WaveBlend(color, UI_COLOR_CYAN,
                                 (int32_t)y * 256 - g_wavePosition[0][x]);
            g_waveRow[x] = UI_WaveBlend(color, UI_COLOR_GREEN,
                                 (int32_t)y * 256 - g_wavePosition[1][x]);
        }
        x = 1;
        while (x < UI_WAVE_WIDTH - 1)
        {
            if (g_wavePrevious[row][x] == g_waveRow[x])
            {
                x++;
                continue;
            }
            start = x++;
            end = x;
            /* Nearby dirty spans share one address window. Writing a few
               unchanged pixels costs less than repeated controller commands. */
            while (x < UI_WAVE_WIDTH - 1 && x - end < UI_WAVE_JOIN_GAP)
            {
                if (g_wavePrevious[row][x] != g_waveRow[x]) end = x + 1;
                x++;
            }
            ST7796_OpenWindow(UI_WAVE_X + start, UI_WAVE_Y + y, end - start, 1);
            ST7796_Write_Cmd(CMD_SetPixel);
            for (x = start; x < end; x++)
            {
                ST7796_Write_Data(g_waveRow[x]);
                g_wavePrevious[row][x] = g_waveRow[x];
            }
        }
    }
    duration = GetTick() - begin;
    g_waveRenderTotal += duration;
    if (duration > g_waveRenderMax) g_waveRenderMax = duration;
    g_waveFrames++;
    g_frame++;
}

/* A one-pixel stroke shares intensity between its two nearest rows. Blend
   against the actual grid/other trace so no dark halo appears at crossings. */
static uint16_t UI_WaveBlend(uint16_t background, uint16_t foreground, int32_t distance)
{
    uint32_t alpha, inverse, red, green, blue;
    if (distance < 0) distance = -distance;
    if (distance >= 256) return background;
    alpha = 256U - (uint32_t)distance;
    inverse = 256U - alpha;
    red = (((foreground >> 11) * alpha + (background >> 11) * inverse + 128) >> 8);
    green = (((foreground >> 5) & 63) * alpha + ((background >> 5) & 63) * inverse + 128) >> 8;
    blue = (((foreground & 31) * alpha + (background & 31) * inverse + 128) >> 8);
    return (uint16_t)((red << 11) | (green << 5) | blue);
}

static uint16_t UI_WavePixel(uint8_t code, uint16_t x, uint16_t y)
{
    if (code & 2) return UI_COLOR_GREEN;
    if (code & 1) return UI_COLOR_CYAN;
    if (x == 0 || x == UI_WAVE_WIDTH - 1 || y == 0 || y == UI_WAVE_HEIGHT - 1)
        return UI_COLOR_GRID;
    if ((x % 44) == 0 || (y >= 8 && ((y - 8) % 32) == 0))
        return UI_COLOR_GRID;
    return UI_COLOR_BG;
}

static void UI_DrawWaveGrid(void)
{
    uint16_t x, y;
    /* Initial grid and later pixel restoration share exactly the same colors. */
    ST7796_OpenWindow(UI_WAVE_X, UI_WAVE_Y, UI_WAVE_WIDTH, UI_WAVE_HEIGHT);
    ST7796_Write_Cmd(CMD_SetPixel);
    for (y = 0; y < UI_WAVE_HEIGHT; y++)
        for (x = 0; x < UI_WAVE_WIDTH; x++)
        {
            uint16_t color = UI_WavePixel(0, x, y);
            ST7796_Write_Data(color);
            if (y >= UI_WAVE_RENDER_Y && y < UI_WAVE_RENDER_Y + UI_WAVE_RENDER_H)
                g_wavePrevious[y - UI_WAVE_RENDER_Y][x] = color;
        }
}

static void UI_WavePositions(int32_t *positions, uint32_t phase,
                             uint16_t step, int16_t amplitude)
{
    uint16_t x;
    int32_t p, v;
    /* Q8 position: never discard the fractional pixel before blending. */
    for (x = 1; x < UI_WAVE_WIDTH - 1; x++)
    {
        p = (int32_t)((phase + (x - 1) * (uint32_t)step) % (360U * 256U));
        if (p < 90 * 256) v = p;
        else if (p < 270 * 256) v = 180 * 256 - p;
        else v = p - 360 * 256;
        positions[x] = UI_WAVE_CENTER * 256 + v * amplitude / 90;
    }
}

static uint16_t UI_GaugeZone(uint16_t value)
{
    if (value >= 90) return RED;
    if (value >= 70) return UI_COLOR_WARN;
    return UI_COLOR_GREEN;
}

static void UI_DrawGaugeStatic(void)
{
    uint16_t i, r, x, y, value;
    int16_t x1, y1, x2, y2;
    float angle, next, c, s;
    char label[4];

    UI_DrawHeader("LOAD GAUGE", UI_COLOR_CYAN);
    LCD_SetBackColor(UI_COLOR_BG);
    LCD_SetFont(&Font8x16);
    /* Scale markings stay outside radius 113. The moving needle is 104 pixels
       long, so its dirty region never needs to erase a scale mark or label. */
    for (i = 0; i < 180; i++)
    {
        angle = UI_PI + (float)i * UI_PI / 180.0f;
        next = UI_PI + (float)(i + 1) * UI_PI / 180.0f;
        LCD_SetTextColor(UI_GaugeZone((uint16_t)(i * 100 / 180)));
        for (r = GAUGE_RADIUS - 1; r <= GAUGE_RADIUS; r++)
        {
            x1 = (int16_t)(GAUGE_CX + r * cosf(angle) + 0.5f);
            y1 = (int16_t)(GAUGE_CY + r * sinf(angle) + 0.5f);
            x2 = (int16_t)(GAUGE_CX + r * cosf(next) + 0.5f);
            y2 = (int16_t)(GAUGE_CY + r * sinf(next) + 0.5f);
            ST7796_DrawLine(x1, y1, x2, y2);
        }
    }
    for (i = 0; i <= 20; i++)
    {
        value = i * 5;
        angle = UI_PI + (float)value * UI_PI / 100.0f;
        c = cosf(angle);
        s = sinf(angle);
        r = ((i % 5) == 0) ? 113 : 119;
        LCD_SetTextColor(((i % 5) == 0) ? UI_COLOR_TEXT : UI_COLOR_MUTED);
        ST7796_DrawLine((uint16_t)(GAUGE_CX + r * c + 0.5f),
                        (uint16_t)(GAUGE_CY + r * s + 0.5f),
                        (uint16_t)(GAUGE_CX + 124 * c + 0.5f),
                        (uint16_t)(GAUGE_CY + 124 * s + 0.5f));
        if ((i % 5) == 0)
        {
            sprintf(label, "%u", (unsigned int)value);
            x = (uint16_t)(GAUGE_CX + 148 * c - strlen(label) * 4 + 0.5f);
            y = (uint16_t)(GAUGE_CY + 148 * s - 8 + 0.5f);
            ST7796_DispString_EN(x, y, label);
        }
    }
    UI_DrawCenteredText(286, "SIMULATED LOAD / AUTO RUN", &Font8x16, UI_COLOR_MUTED);
    /* The retained pixels are initialized for the blank needle area. Static
       scale pixels in the bounding box are never touched by the needle mask. */
    for (y = 0; y < GAUGE_H; y++)
        for (x = 0; x < GAUGE_W; x++)
            g_uiHistory.gauge.previous[y][x] = UI_COLOR_BG;
    g_gaugeFrames = g_gaugeTotal = g_gaugeMax = 0;
    g_gaugeFlushTotal = g_gaugeFlushMax = g_gaugeLate = 0;
    memset(g_gaugeText, 0, sizeof(g_gaugeText));
    g_gaugeOldX = GAUGE_CX;
    g_gaugeOldY = GAUGE_CY;
    g_gaugeStart = GetTick();
    UI_UpdateGauge();
}

/* Q14 direction avoids the roughly 0.1-pixel endpoint quantization of Q10.
   Reduce projections to Q10 only after the multiply, preserving edge coverage.
   The static hub covers the needle base. */
static uint16_t UI_GaugePixel(int16_t x, int16_t y, int32_t cosine, int32_t sine)
{
    int32_t dx = x - GAUGE_CX, dy = y - GAUGE_CY;
    int32_t along = (dx * cosine + dy * sine) / 16;
    int32_t across = (dx * sine - dy * cosine) / 16;
    int32_t coverage, tipCoverage, halfWidth, radius2 = dx * dx + dy * dy;
    if (radius2 <= 9) return UI_COLOR_TEXT;
    if (radius2 <= 49) return UI_COLOR_CYAN;
    if (along < 0 || along >= GAUGE_NEEDLE * 1024 + 512) return UI_COLOR_BG;
    if (across < 0) across = -across;
    /* Half-width tapers from 2.5 to 1 pixel. The old subpixel-width tip
       changed apparent brightness more strongly when crossing pixel centers. */
    halfWidth = 2560 - along * 3 / 208;
    coverage = (halfWidth + 512 - across) / 4;
    /* Fade the last pixel along the needle too, avoiding a hard tip cutoff. */
    tipCoverage = (GAUGE_NEEDLE * 1024 + 512 - along) / 4;
    if (coverage > tipCoverage) coverage = tipCoverage;
    if (coverage <= 0) return UI_COLOR_BG;
    if (coverage > 256) coverage = 256;
    return UI_WaveBlend(UI_COLOR_BG, UI_COLOR_CYAN, 256 - coverage);
}

static void UI_UpdateGauge(void)
{
    uint32_t begin = GetTick();
    uint32_t elapsed = (begin - g_gaugeStart) % GAUGE_CYCLE_TIME_MS;
    uint32_t flushBegin, duration;
    float value = 50.0f * (1.0f - cosf(2.0f * UI_PI * (float)elapsed / GAUGE_CYCLE_TIME_MS));
    float angle = UI_PI + value * UI_PI / 100.0f;
    int32_t cosine = (int32_t)(cosf(angle) * GAUGE_DIRECTION_SCALE);
    int32_t sine = (int32_t)(sinf(angle) * GAUGE_DIRECTION_SCALE);
    int16_t tipX = GAUGE_CX + (int16_t)(GAUGE_NEEDLE * cosine / GAUGE_DIRECTION_SCALE);
    int16_t tipY = GAUGE_CY + (int16_t)(GAUGE_NEEDLE * sine / GAUGE_DIRECTION_SCALE);
    int16_t left, right, top, bottom, x, y;
    uint16_t row, col, i;
    volatile uint16_t *lcdData = (volatile uint16_t *)FSMC_Addr_ST7796_DATA;
    char text[5];

    /* Smooth cosine easing gives zero velocity at 0 and 100%. The percentage
       and pointer use the same time sample; no dependency on rendered fps. */
    left = (tipX < g_gaugeOldX ? tipX : g_gaugeOldX) - 5;
    right = (tipX > g_gaugeOldX ? tipX : g_gaugeOldX) + 5;
    top = (tipY < g_gaugeOldY ? tipY : g_gaugeOldY) - 5;
    bottom = GAUGE_CY + 8;
    if (left > GAUGE_CX - 8) left = GAUGE_CX - 8;
    if (right < GAUGE_CX + 8) right = GAUGE_CX + 8;
    if (top > GAUGE_CY - 8) top = GAUGE_CY - 8;
    if (left < GAUGE_X) left = GAUGE_X;
    if (right >= GAUGE_X + GAUGE_W) right = GAUGE_X + GAUGE_W - 1;
    if (top < GAUGE_Y) top = GAUGE_Y;
    if (bottom >= GAUGE_Y + GAUGE_H) bottom = GAUGE_Y + GAUGE_H - 1;

    /* Phase 1: finish all geometry, antialiasing and dirty-span detection in
       RAM. Never interleave these calculations with visible LCD writes. */
    for (y = top; y <= bottom; y++)
    {
        row = (uint16_t)(y - GAUGE_Y);
        g_gaugeFirst[row] = GAUGE_W;
        g_gaugeEnd[row] = 0;
        for (x = left; x <= right; x++)
        {
            col = (uint16_t)(x - GAUGE_X);
            g_uiHistory.gauge.next[row][col] = UI_GaugePixel(x, y, cosine, sine);
            if (g_uiHistory.gauge.previous[row][col] != g_uiHistory.gauge.next[row][col])
            {
                if (g_gaugeFirst[row] == GAUGE_W) g_gaugeFirst[row] = col;
                g_gaugeEnd[row] = col + 1;
            }
        }
    }
    /* Phase 2: one continuous span per changed row. The span between the old
       and new needle stays inside their convex footprint, away from the scale.
       Direct volatile FSMC writes use the same 16-bit bus as the LCD driver. */
    flushBegin = GetTick();
    for (y = top; y <= bottom; y++)
    {
        row = (uint16_t)(y - GAUGE_Y);
        if (g_gaugeFirst[row] == GAUGE_W) continue;
        ST7796_OpenWindow(GAUGE_X + g_gaugeFirst[row], y,
                          g_gaugeEnd[row] - g_gaugeFirst[row], 1);
        ST7796_Write_Cmd(CMD_SetPixel);
        for (col = g_gaugeFirst[row]; col < g_gaugeEnd[row]; col++)
        {
            *lcdData = g_uiHistory.gauge.next[row][col];
            g_uiHistory.gauge.previous[row][col] = g_uiHistory.gauge.next[row][col];
        }
    }
    duration = GetTick() - flushBegin;
    g_gaugeFlushTotal += duration;
    if (duration > g_gaugeFlushMax) g_gaugeFlushMax = duration;
    g_gaugeOldX = tipX;
    g_gaugeOldY = tipY;
    sprintf(text, "%3u%%", (unsigned int)(value + 0.5f));
    LCD_SetFont(&Font24x32);
    LCD_SetBackColor(UI_COLOR_BG);
    LCD_SetTextColor(UI_COLOR_TEXT);
    for (i = 0; i < 4; i++)
    {
        if (text[i] != g_gaugeText[i]) ST7796_DispChar_EN(192 + i * 24, 240, text[i]);
        g_gaugeText[i] = text[i];
    }
    LCD_SetFont(&Font8x16);
    duration = GetTick() - begin;
    g_gaugeTotal += duration;
    if (duration > g_gaugeMax) g_gaugeMax = duration;
    g_gaugeFrames++;
}

static void UI_DrawProgressFrame(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    LCD_SetTextColor(color);
    ST7796_DrawRectangle(x, y, w, h, 0);
}

/* Update only the changed part of the bar.  Its frame is drawn once when the
   page is entered, so a refresh never clears the complete bar. */
static void UI_UpdateProgress(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                              uint16_t percent, uint16_t previous, uint8_t valid,
                              uint16_t color, uint16_t background)
{
    uint16_t oldFill;
    uint16_t newFill;

    if (percent > 100) percent = 100;
    if (previous > 100) previous = 100;
    oldFill = (uint16_t)((uint32_t)(w - 4) * previous / 100);
    newFill = (uint16_t)((uint32_t)(w - 4) * percent / 100);

    if (!valid)
    {
        if (newFill > 0)
        {
            LCD_SetTextColor(color);
            ST7796_DrawRectangle(x + 2, y + 2, newFill, h - 4, 1);
        }
        return;
    }

    if (newFill > oldFill)
    {
        LCD_SetTextColor(color);
        ST7796_DrawRectangle(x + 2 + oldFill, y + 2,
                             newFill - oldFill, h - 4, 1);
    }
    else if (newFill < oldFill)
    {
        LCD_SetTextColor(background);
        ST7796_DrawRectangle(x + 2 + newFill, y + 2,
                             oldFill - newFill, h - 4, 1);
    }
}

static void UI_UpdateData(void)
{
    int16_t load;
    int16_t voltage;
    int16_t temperature;

    load = (int16_t)(50 + UI_Wave((uint16_t)(g_frame * 3), 0, 45));
    voltage = (int16_t)(35 + UI_Wave((uint16_t)(g_frame * 2), 0, 40));
    temperature = (int16_t)(45 + UI_Wave((uint16_t)(g_frame * 4), 0, 35));
    if (load < 0) load = 0;
    if (load > 100) load = 100;
    if (voltage < 0) voltage = 0;
    if (voltage > 100) voltage = 100;
    if (temperature < 0) temperature = 0;
    if (temperature > 100) temperature = 100;
    g_load = (uint16_t)load;
    g_voltage = (uint16_t)voltage;
    g_temperature = (uint16_t)temperature;
}

/* Generate a triangle wave for animated demo values without floating point. */
static int16_t UI_Wave(uint16_t phase, int16_t center, int16_t amplitude)
{
    uint16_t p = phase % 360;
    int16_t v;
    if (p < 90) v = (int16_t)p;
    else if (p < 270) v = (int16_t)(180 - p);
    else v = (int16_t)(p - 360);
    return (int16_t)(center + v * amplitude / 90);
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


