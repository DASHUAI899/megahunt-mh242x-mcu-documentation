#include "sdio_sd.h"
#include "usb_bsp.h"
#include "tusb.h"

int main(void)
{
    const tusb_rhport_init_t usb = {
        .role = TUSB_ROLE_DEVICE,
        .speed = USB_HIGH_SPEED ? TUSB_SPEED_HIGH : TUSB_SPEED_FULL,
    };

    if (!usb_board_init() || !tusb_init(USB_RHPORT, &usb)) {
        while (1) {}
    }

    NVIC_SetPriority(SDIO_IRQn, 6);
    NVIC_EnableIRQ(SDIO_IRQn);
#if defined(SD_DMA_MODE)
    NVIC_SetPriority(SD_SDIO_DMA_IRQn, 7);
    NVIC_EnableIRQ(SD_SDIO_DMA_IRQn);
#endif

    while (1) {
        tud_task();

    }
}
