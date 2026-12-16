#ifndef USBH_USR_H
#define USBH_USR_H

#include <stdint.h>
#include <stdbool.h>

#define UVC_FRAME_TILE_ROWS 16U

extern uint8_t *const uvc_host_frame_buf;
extern volatile uint32_t uvc_host_frame_len;
extern volatile uint16_t uvc_host_frame_w, uvc_host_frame_h;
extern volatile uint8_t uvc_host_frame_ready, uvc_host_frame_locked;

uint8_t UVC_FrameBuffer_Init(void);
void UVC_FrameBuffer_Process(void);
uint8_t UVC_SRAM_Payload(const uint8_t *data, uint32_t length, uint32_t offset,
                         uint16_t width, uint16_t height);
void UVC_FrameEnded(bool valid);
void UVC_DisplayStop(void);

#endif
