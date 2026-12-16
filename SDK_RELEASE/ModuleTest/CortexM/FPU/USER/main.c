#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "bsp_delay.h"
#include "bsp_log.h"
#include "mh242x.h"



static void bsp_usart_init(uint32_t baudrate);
static void bsp_clock_init(void);


void FPU_StatusCheck(void);
void FPU_HwSwCompare(void);
void FPU_MandelbrotCompare(void);
void FPU_Summary(void);

#define ITERATIONS      100000
#define ITERATIONS_FAST  10000

int main(void)
{
    rcc_clocks_t clocks;

    bsp_clock_init();
    delay_init();
    
    bsp_usart_init(115200);

    rcc_clocks_get(&clocks);
    bsp_log_info("\n\n");
    bsp_log_info("============================================================\n");
    bsp_log_info("     MH242x FPU Test - Hardware(FPv4-SP) vs Software\n");
    bsp_log_info("     Cortex-M4F @ %3.1f MHz\n", (float)clocks.sysclk / 1000000);
    bsp_log_info("============================================================\n");

    /* Enable DWT cycle counter */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    /* Self-test */
    {
        uint32_t t0, t1;
        t0 = DWT->CYCCNT;
        for (volatile int d = 0; d < 1000; d++) { __NOP(); }
        t1 = DWT->CYCCNT;
        bsp_log_info("  DWT self-test: %u cycles for 1000 NOPs (expected ~1000)\n",
            (unsigned int)(t1 - t0));
    }

    bsp_log_info("\n[1] FPU Status Check\n");
    FPU_StatusCheck();

    bsp_log_info("\n[2] Hardware(FPv4-SP, float) vs Software(fp-lib, double)\n");
    FPU_HwSwCompare();

    bsp_log_info("\n[3] Mandelbrot Set: Hardware vs Software\n");
    FPU_MandelbrotCompare();

    bsp_log_info("\n[4] Summary\n");
    FPU_Summary();

    bsp_log_info("\n============================================================\n");
    bsp_log_info("              FPU Test Completed!\n");
    bsp_log_info("============================================================\n");

    while (1)
    {
    }
}

void FPU_StatusCheck(void)
{
#if (__FPU_PRESENT == 1) && (__FPU_USED == 1)
    bsp_log_info("  __FPU_PRESENT = 1, __FPU_USED = 1\n");
    bsp_log_info("  Hardware FPU: ENABLED (FPv4-SP single-precision)\n");
    bsp_log_info("  CPACR = 0x%08X  (CP10/CP11 Full Access)\n", SCB->CPACR);
    bsp_log_info("  Notes:\n");
    bsp_log_info("    - 'float' (32-bit) -> hardware VFP instructions\n");
    bsp_log_info("    - 'double' (64-bit) -> software library (__aeabi_dxxx)\n");
#else
    bsp_log_info("  Hardware FPU is DISABLED (software float library)\n");
#endif
}

void FPU_HwSwCompare(void)
{
    volatile float  vfa, vfb;
    volatile double vda, vdb;
    float  fc;
    double dc;
    uint32_t hw_start, hw_end, hw_cycles;
    uint32_t sw_start, sw_end, sw_cycles;

    /* ---- Addition ---- */
    bsp_log_info("  ---- Addition (%d iterations) ----\n", ITERATIONS);

    vfa = 1.0f; vfb = 2.0f; fc = 0.0f;
    hw_start = DWT->CYCCNT;
    for (int i = 0; i < ITERATIONS; i++) { fc += vfa + vfb; }
    hw_end = DWT->CYCCNT;
    hw_cycles = hw_end - hw_start;

    vda = 1.0; vdb = 2.0; dc = 0.0;
    sw_start = DWT->CYCCNT;
    for (int i = 0; i < ITERATIONS; i++) { dc += vda + vdb; }
    sw_end = DWT->CYCCNT;
    sw_cycles = sw_end - sw_start;

    bsp_log_info("    HW(float):  %8u cycles  ->  %u cycles/op\n",
        (unsigned int)hw_cycles, (unsigned int)(hw_cycles / ITERATIONS));
    bsp_log_info("    SW(double): %8u cycles  ->  %u cycles/op\n",
        (unsigned int)sw_cycles, (unsigned int)(sw_cycles / ITERATIONS));
    bsp_log_info("    Speedup:    %.1fx  (HW=%.1f SW=%.1f)\n",
        (double)sw_cycles / (double)hw_cycles, (double)fc, dc);

    /* ---- Multiplication ---- */
    bsp_log_info("  ---- Multiplication (%d iterations) ----\n", ITERATIONS);

    vfa = 1.0001f; vfb = 1.0002f; fc = 0.0f;
    hw_start = DWT->CYCCNT;
    for (int i = 0; i < ITERATIONS; i++) { fc += vfa * vfb; }
    hw_end = DWT->CYCCNT;
    hw_cycles = hw_end - hw_start;

    vda = 1.0001; vdb = 1.0002; dc = 0.0;
    sw_start = DWT->CYCCNT;
    for (int i = 0; i < ITERATIONS; i++) { dc += vda * vdb; }
    sw_end = DWT->CYCCNT;
    sw_cycles = sw_end - sw_start;

    bsp_log_info("    HW(float):  %8u cycles  ->  %u cycles/op\n",
        (unsigned int)hw_cycles, (unsigned int)(hw_cycles / ITERATIONS));
    bsp_log_info("    SW(double): %8u cycles  ->  %u cycles/op\n",
        (unsigned int)sw_cycles, (unsigned int)(sw_cycles / ITERATIONS));
    bsp_log_info("    Speedup:    %.1fx  (HW=%.1f SW=%.1f)\n",
        (double)sw_cycles / (double)hw_cycles, (double)fc, dc);

    /* ---- Division ---- */
    bsp_log_info("  ---- Division (%d iterations) ----\n", ITERATIONS);

    vfa = 1.0001f; vfb = 1.0002f; fc = 0.0f;
    hw_start = DWT->CYCCNT;
    for (int i = 0; i < ITERATIONS; i++) { fc += vfa / vfb; }
    hw_end = DWT->CYCCNT;
    hw_cycles = hw_end - hw_start;

    vda = 1.0001; vdb = 1.0002; dc = 0.0;
    sw_start = DWT->CYCCNT;
    for (int i = 0; i < ITERATIONS; i++) { dc += vda / vdb; }
    sw_end = DWT->CYCCNT;
    sw_cycles = sw_end - sw_start;

    bsp_log_info("    HW(float):  %8u cycles  ->  %u cycles/op\n",
        (unsigned int)hw_cycles, (unsigned int)(hw_cycles / ITERATIONS));
    bsp_log_info("    SW(double): %8u cycles  ->  %u cycles/op\n",
        (unsigned int)sw_cycles, (unsigned int)(sw_cycles / ITERATIONS));
    bsp_log_info("    Speedup:    %.1fx  (HW=%.4f SW=%.4f)\n",
        (double)sw_cycles / (double)hw_cycles, (double)fc, dc);

    /* ---- Square Root ---- */
    bsp_log_info("  ---- Square Root (%d iterations) ----\n", ITERATIONS);

    fc = 0.0f;
    hw_start = DWT->CYCCNT;
    for (int i = 0; i < ITERATIONS; i++)
    {
        vfa = (float)(i % 1000) + 1.0f;
        fc += sqrtf(vfa);
    }
    hw_end = DWT->CYCCNT;
    hw_cycles = hw_end - hw_start;

    dc = 0.0;
    sw_start = DWT->CYCCNT;
    for (int i = 0; i < ITERATIONS; i++)
    {
        vda = (double)(i % 1000) + 1.0;
        dc += sqrt(vda);
    }
    sw_end = DWT->CYCCNT;
    sw_cycles = sw_end - sw_start;

    bsp_log_info("    HW(float):  %8u cycles  ->  %u cycles/op\n",
        (unsigned int)hw_cycles, (unsigned int)(hw_cycles / ITERATIONS));
    bsp_log_info("    SW(double): %8u cycles  ->  %u cycles/op\n",
        (unsigned int)sw_cycles, (unsigned int)(sw_cycles / ITERATIONS));
    bsp_log_info("    Speedup:    %.1fx  (HW=%.1f SW=%.1f)\n",
        (double)sw_cycles / (double)hw_cycles, (double)fc, dc);

    /* ---- Multiply-Accumulate (MAC) ---- */
    bsp_log_info("  ---- Multiply-Accumulate (%d iterations) ----\n", ITERATIONS);

    vfa = 0.1f; vfb = 0.2f; fc = 0.0f;
    hw_start = DWT->CYCCNT;
    for (int i = 0; i < ITERATIONS; i++)
    {
        fc += vfa * vfb;
        vfa += 0.0001f;
        vfb += 0.0001f;
    }
    hw_end = DWT->CYCCNT;
    hw_cycles = hw_end - hw_start;

    vda = 0.1; vdb = 0.2; dc = 0.0;
    sw_start = DWT->CYCCNT;
    for (int i = 0; i < ITERATIONS; i++)
    {
        dc += vda * vdb;
        vda += 0.0001;
        vdb += 0.0001;
    }
    sw_end = DWT->CYCCNT;
    sw_cycles = sw_end - sw_start;

    bsp_log_info("    HW(float):  %8u cycles  ->  %u cycles/op\n",
        (unsigned int)hw_cycles, (unsigned int)(hw_cycles / ITERATIONS));
    bsp_log_info("    SW(double): %8u cycles  ->  %u cycles/op\n",
        (unsigned int)sw_cycles, (unsigned int)(sw_cycles / ITERATIONS));
    bsp_log_info("    Speedup:    %.1fx  (HW=%.1f SW=%.1f)\n",
        (double)sw_cycles / (double)hw_cycles, (double)fc, dc);

    /* ---- sin^2 + cos^2 ---- */
    bsp_log_info("  ---- sin^2+cos^2 (%d iterations) ----\n", ITERATIONS_FAST);

    fc = 0.0f;
    hw_start = DWT->CYCCNT;
    for (int i = 0; i < ITERATIONS_FAST; i++)
    {
        vfa = (float)i * 0.001f;
        fc += sinf(vfa) * sinf(vfa) + cosf(vfa) * cosf(vfa);
    }
    hw_end = DWT->CYCCNT;
    hw_cycles = hw_end - hw_start;

    dc = 0.0;
    sw_start = DWT->CYCCNT;
    for (int i = 0; i < ITERATIONS_FAST; i++)
    {
        vda = (double)i * 0.001;
        dc += sin(vda) * sin(vda) + cos(vda) * cos(vda);
    }
    sw_end = DWT->CYCCNT;
    sw_cycles = sw_end - sw_start;

    bsp_log_info("    HW(float):  %8u cycles  ->  %u cycles/op\n",
        (unsigned int)hw_cycles, (unsigned int)(hw_cycles / ITERATIONS_FAST));
    bsp_log_info("    SW(double): %8u cycles  ->  %u cycles/op\n",
        (unsigned int)sw_cycles, (unsigned int)(sw_cycles / ITERATIONS_FAST));
    bsp_log_info("    Speedup:    %.1fx  (HW=%.4f SW=%.4f)\n",
        (double)sw_cycles / (double)hw_cycles, (double)fc, dc);
}

void FPU_MandelbrotCompare(void)
{
    const uint16_t W = 80;
    const uint16_t H = 40;
    const uint16_t MAX_ITER = 128;
    uint32_t start, end, hw_cycles, sw_cycles;
    uint32_t hw_total_iter = 0, sw_total_iter = 0;

    /* ---- Hardware FPU: float Mandelbrot ---- */
    bsp_log_info("  --- HW(float) Mandelbrot %dx%d, max_iter=%d ---\n", W, H, MAX_ITER);
    hw_total_iter = 0;
    start = DWT->CYCCNT;
    for (uint16_t y = 0; y < H; y++)
    {
        for (uint16_t x = 0; x < W; x++)
        {
            float cr = (float)x / (float)W * 3.5f - 2.5f;
            float ci = (float)y / (float)H * 2.0f - 1.0f;
            float zr = 0.0f, zi = 0.0f, zr2 = 0.0f, zi2 = 0.0f;
            uint16_t iter = 0;
            while (iter < MAX_ITER && (zr2 + zi2) < 4.0f)
            {
                zi = 2.0f * zr * zi + ci;
                zr = zr2 - zi2 + cr;
                zr2 = zr * zr;
                zi2 = zi * zi;
                iter++;
            }
            hw_total_iter += iter;
        }
    }
    end = DWT->CYCCNT;
    hw_cycles = end - start;
    bsp_log_info("    Cycles: %u, Total iter: %u, Cycles/pixel: %u\n",
        (unsigned int)hw_cycles, (unsigned int)hw_total_iter,
        (unsigned int)(hw_cycles / (W * H)));

    /* ---- Software: double Mandelbrot ---- */
    bsp_log_info("  --- SW(double) Mandelbrot %dx%d, max_iter=%d ---\n", W, H, MAX_ITER);
    sw_total_iter = 0;
    start = DWT->CYCCNT;
    for (uint16_t y = 0; y < H; y++)
    {
        for (uint16_t x = 0; x < W; x++)
        {
            double cr = (double)x / (double)W * 3.5 - 2.5;
            double ci = (double)y / (double)H * 2.0 - 1.0;
            double zr = 0.0, zi = 0.0, zr2 = 0.0, zi2 = 0.0;
            uint16_t iter = 0;
            while (iter < MAX_ITER && (zr2 + zi2) < 4.0)
            {
                zi = 2.0 * zr * zi + ci;
                zr = zr2 - zi2 + cr;
                zr2 = zr * zr;
                zi2 = zi * zi;
                iter++;
            }
            sw_total_iter += iter;
        }
    }
    end = DWT->CYCCNT;
    sw_cycles = end - start;
    bsp_log_info("    Cycles: %u, Total iter: %u, Cycles/pixel: %u\n",
        (unsigned int)sw_cycles, (unsigned int)sw_total_iter,
        (unsigned int)(sw_cycles / (W * H)));

    bsp_log_info("    Speedup: %.1fx\n", (double)sw_cycles / (double)hw_cycles);
}

void FPU_Summary(void)
{
    bsp_log_info("  ========================================\n");
    bsp_log_info("  Key Insight:\n");
    bsp_log_info("  - Cortex-M4F has single-precision FPU (FPv4-SP)\n");
    bsp_log_info("  - 'float' ops -> hardware VFP (1-14 cycles)\n");
    bsp_log_info("  - 'double' ops -> software emulation (~50-500 cycles)\n");
    bsp_log_info("  - Hardware FPU is typically 10x-50x faster\n");
    bsp_log_info("  - Use 'float' (not 'double') for best performance\n");
    bsp_log_info("  - Or use '-fshort-double' to treat double as float\n");
    bsp_log_info("  ========================================\n");
}

static void bsp_clock_init(void)
{
    rcc_pll_cfg_t pll_cfg;

    rcc_deinit();

    rcc_hse_enable();
    rcc_flag_wait(RCC_FLAG_HSERDY, true);

    rcc_pll_disable();
    rcc_flag_wait(RCC_FLAG_PLLRDY, false);

    FLASH->acr = FLASH_ACR_LATENCY_7WS;

    rcc_pll_cfg_default(&pll_cfg);
    pll_cfg.source = RCC_PLL_SRC_HSE;
    pll_cfg.m      = 25;
    pll_cfg.n      = 480;
    pll_cfg.p      = 2;
    pll_cfg.q      = 2;
    rcc_pll_config(&pll_cfg);

    rcc_pll_enable();
    rcc_flag_wait(RCC_FLAG_PLLRDY, true);

    rcc_hclk_prescaler_set(RCC_HCLK_DIV1);
    rcc_pclk1_prescaler_set(RCC_PCLK_DIV2);
    rcc_pclk2_prescaler_set(RCC_PCLK_DIV1);
    rcc_sysclk_source_set(RCC_SYSCLK_SRC_PLL);

    rcc_lsi_enable();
    rcc_flag_wait(RCC_FLAG_LSIRDY, true);
    rcc_hsi_enable();
    rcc_flag_wait(RCC_FLAG_HSIRDY, true);
}

static void bsp_usart_init(uint32_t baudrate)
{
    gpio_cfg_t  gpio_cfg;
    usart_cfg_t usart_cfg;

    rcc_apb2_clock_enable(RCC_APB2_USART1);
    rcc_ahb1_clock_enable(RCC_AHB1_GPIOA);

    gpio_af_set(GPIOA, GPIO_PIN_9 | GPIO_PIN_10, GPIO_AF7_USART1);

    gpio_cfg_default(&gpio_cfg);
    gpio_cfg.pins  = GPIO_PIN_9 | GPIO_PIN_10;
    gpio_cfg.mode  = GPIO_MODE_AF;
    gpio_cfg.otype = GPIO_OTYPE_PP;
    gpio_cfg.speed = GPIO_SPEED_FAST;
    gpio_cfg.pull  = GPIO_PULL_UP;
    gpio_init(GPIOA, &gpio_cfg);

    usart_cfg_default(&usart_cfg);
    usart_cfg.baudrate = baudrate;
    usart_init(USART1, &usart_cfg);
    usart_enable(USART1);
}

int fputc(int c, FILE *f)
{
    (void)f;
    if (c == '\n') {
        while (!usart_flag_get(USART1, USART_FLAG_TC)) {
        }
        usart_data_send(USART1, '\r');
    }
    while (!usart_flag_get(USART1, USART_FLAG_TC)) {
    }
    usart_data_send(USART1, (uint8_t)c);
    return c;
}
