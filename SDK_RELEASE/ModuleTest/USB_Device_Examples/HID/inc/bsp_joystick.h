/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __BSP_JOYSTICK_H
#define	__BSP_JOYSTICK_H

#ifdef __cplusplus
 extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "mh242x.h"

/* Exported types ------------------------------------------------------------*/
/* Active-low joystick inputs. IO macros expand to port, pin. */
#define JOYSTICK_GPIO_CLOCKS RCC_AHB1_GPIOA
#define JOYSTICK_UP_PORT         GPIOA
#define JOYSTICK_UP_PIN          GPIO_PIN_3
#define JOYSTICK_DOWN_PORT       GPIOA
#define JOYSTICK_DOWN_PIN        GPIO_PIN_5
#define JOYSTICK_LEFT_PORT       GPIOA
#define JOYSTICK_LEFT_PIN        GPIO_PIN_4
#define JOYSTICK_RIGHT_PORT      GPIOA
#define JOYSTICK_RIGHT_PIN       GPIO_PIN_2

/* Exported functions --------------------------------------------------------*/ 

void JoyStick_Init(void);

#ifdef __cplusplus
}
#endif


#endif /* __BSP_JOYSTICK_H */
