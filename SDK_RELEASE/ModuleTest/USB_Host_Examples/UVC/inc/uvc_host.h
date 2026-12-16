#ifndef UVC_HOST_H
#define UVC_HOST_H

/* Set to 0 for USB capture and UART statistics without the LCD and PSRAM. */
#define UVC_DISPLAY 1

void uvc_task(void);
void uvc_switch_resolution(void);

#endif
