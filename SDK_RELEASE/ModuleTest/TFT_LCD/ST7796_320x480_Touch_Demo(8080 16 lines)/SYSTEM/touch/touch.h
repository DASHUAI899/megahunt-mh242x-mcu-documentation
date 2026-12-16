#ifndef TOUCH_H
#define TOUCH_H
#include "mh242x.h"

/* Landscape mapping used by Game2048, corrected to zero-based coordinates.
 * Change these switches if a different panel assembly has reversed axes. */
#define TOUCH_SWAP_XY  1
#define TOUCH_FLIP_X   1
#define TOUCH_FLIP_Y   0
#define TOUCH_POLL_MS  10U

typedef struct {
    uint16_t x, y, raw_x, raw_y;
    uint8_t down, count, id;
} TouchPoint;

/* Return 1 on initialization success. Read: 1=new report, 0=not ready,
 * -1=bus/invalid data error. No new report is NOT a release event. */
int Touch_Init(void);
int Touch_Read(TouchPoint *point);
uint8_t Touch_Address(void);
uint16_t Touch_RawWidth(void);
uint16_t Touch_RawHeight(void);
#endif
