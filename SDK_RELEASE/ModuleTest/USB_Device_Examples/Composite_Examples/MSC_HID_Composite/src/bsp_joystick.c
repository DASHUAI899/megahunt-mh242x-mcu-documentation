/* Includes ------------------------------------------------------------------*/  
#include "bsp_joystick.h"

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/ 
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

void JoyStick_Init(void)
{
    gpio_cfg_t gpio = {
        .mode = GPIO_MODE_INPUT,
        .pull = GPIO_PULL_UP,
    };

    rcc_ahb1_clock_enable(JOYSTICK_GPIO_CLOCKS);
    gpio.pins = JOYSTICK_UP_PIN;
    gpio_init(JOYSTICK_UP_PORT, &gpio);
    gpio.pins = JOYSTICK_DOWN_PIN;
    gpio_init(JOYSTICK_DOWN_PORT, &gpio);
    gpio.pins = JOYSTICK_LEFT_PIN;
    gpio_init(JOYSTICK_LEFT_PORT, &gpio);
    gpio.pins = JOYSTICK_RIGHT_PIN;
    gpio_init(JOYSTICK_RIGHT_PORT, &gpio);
}
