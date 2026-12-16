#include "MH242x_it.h"
#include "usb_bsp.h"
#include "tusb.h"
#include "sdio_sd.h"

void SysTick_Handler(void)
{
    usb_board_tick();
}

#if USB_RHPORT == 1
void OTG_HS_IRQHandler(void)
#else
void OTG_FS_IRQHandler(void)
#endif
{
    tusb_int_handler(USB_RHPORT, true);
}

void SDIO_IRQHandler(void)
{
    /* Process All SDIO Interrupt Sources */
    SD_ProcessIRQSrc();
}

#if defined(SD_DMA_MODE)
void SD_SDIO_DMA_IRQHANDLER(void)
{
    SD_ProcessDMAIRQ();
}
#endif
