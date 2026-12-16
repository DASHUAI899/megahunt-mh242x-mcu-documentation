#ifndef __CAMERA_LCD_H
#define __CAMERA_LCD_H

#include <stdint.h>
typedef struct {
    uint32_t dma_errors, rows_sent, frames_sent;
} Camera_LCD_Stats;
const Camera_LCD_Stats *Camera_LCD_GetStats(void);
void Camera_LCD_Init(void);
void Camera_LCD_Process(void);
void Camera_LCD_DiscardPending(void);
void Camera_LCD_Clear(void);

#endif
