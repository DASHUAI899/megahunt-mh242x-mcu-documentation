/* Includes ------------------------------------------------------------------*/
#include "board.h"
#include "eth_board.h"
#include "mh242x_sdio.h"
#include "mh242x_dma.h"
#include "mh242x_i2c.h"

/** @addtogroup Utilities
  * @{
  */ 


/** @defgroup Board_LOW_LEVEL_Private_Variables
  * @{
  */ 
gpio_reg_t* GPIO_PORT[LEDn] = {LED1_GPIO_PORT, LED2_GPIO_PORT, LED3_GPIO_PORT,
                                 LED4_GPIO_PORT};
const uint16_t GPIO_PIN[LEDn] = {LED1_PIN, LED2_PIN, LED3_PIN,
                                 LED4_PIN};
const uint32_t GPIO_CLK[LEDn] = {LED1_GPIO_CLK, LED2_GPIO_CLK, LED3_GPIO_CLK,
                                 LED4_GPIO_CLK};

gpio_reg_t* BUTTON_PORT[BUTTONn] = {WAKEUP_BUTTON_GPIO_PORT, TAMPER_BUTTON_GPIO_PORT,
                                      KEY_BUTTON_GPIO_PORT}; 

const uint16_t BUTTON_PIN[BUTTONn] = {WAKEUP_BUTTON_PIN, TAMPER_BUTTON_PIN,
                                      KEY_BUTTON_PIN}; 

const uint32_t BUTTON_CLK[BUTTONn] = {WAKEUP_BUTTON_GPIO_CLK, TAMPER_BUTTON_GPIO_CLK,
                                      KEY_BUTTON_GPIO_CLK};

const uint16_t BUTTON_EXTI_LINE[BUTTONn] = {WAKEUP_BUTTON_EXTI_LINE,
                                            TAMPER_BUTTON_EXTI_LINE, 
                                            KEY_BUTTON_EXTI_LINE};

const syscfg_exti_port_t BUTTON_PORT_SOURCE[BUTTONn] = {WAKEUP_BUTTON_EXTI_PORT_SOURCE,
                                              TAMPER_BUTTON_EXTI_PORT_SOURCE, 
                                              KEY_BUTTON_EXTI_PORT_SOURCE};
								 
const uint8_t BUTTON_PIN_SOURCE[BUTTONn] = {WAKEUP_BUTTON_EXTI_PIN_SOURCE,
                                             TAMPER_BUTTON_EXTI_PIN_SOURCE, 
                                             KEY_BUTTON_EXTI_PIN_SOURCE}; 
const IRQn_Type BUTTON_IRQn[BUTTONn] = {WAKEUP_BUTTON_EXTI_IRQn, TAMPER_BUTTON_EXTI_IRQn,
                                       KEY_BUTTON_EXTI_IRQn};

usart_reg_t * COM_USART[COMn] = {EVAL_COM1}; 

gpio_reg_t* COM_TX_PORT[COMn] = {EVAL_COM1_TX_GPIO_PORT};
 
gpio_reg_t* COM_RX_PORT[COMn] = {EVAL_COM1_RX_GPIO_PORT};

const uint32_t COM_USART_CLK[COMn] = {EVAL_COM1_CLK};

const uint32_t COM_TX_PORT_CLK[COMn] = {EVAL_COM1_TX_GPIO_CLK};
 
const uint32_t COM_RX_PORT_CLK[COMn] = {EVAL_COM1_RX_GPIO_CLK};

const uint16_t COM_TX_PIN[COMn] = {EVAL_COM1_TX_PIN};

const uint16_t COM_RX_PIN[COMn] = {EVAL_COM1_RX_PIN};
 
const uint16_t COM_TX_PIN_SOURCE[COMn] = {EVAL_COM1_TX_SOURCE};

const uint16_t COM_RX_PIN_SOURCE[COMn] = {EVAL_COM1_RX_SOURCE};
 
const uint16_t COM_TX_AF[COMn] = {EVAL_COM1_TX_AF};
 
const uint16_t COM_RX_AF[COMn] = {EVAL_COM1_RX_AF};

dma_cfg_t    sEEDMA_InitStructure; 

/**
  * @brief  Configures LED GPIO.
  * @param  Led: Specifies the Led to be configured. 
  *   This parameter can be one of following parameters:
  *     @arg LED1
  *     @arg LED2
  *     @arg LED3
  *     @arg LED4
  * @retval None
  */
void Board_LEDInit(Led_TypeDef Led)
{
  gpio_cfg_t  GPIO_InitStructure;
  
  /* Enable the GPIO_LED Clock */
  rcc_ahb1_clock_enable(GPIO_CLK[Led]);


  /* Configure the GPIO_LED pin */
  GPIO_InitStructure.pins = GPIO_PIN[Led];
  GPIO_InitStructure.mode = GPIO_MODE_OUTPUT;
  GPIO_InitStructure.otype = GPIO_OTYPE_PP;
  GPIO_InitStructure.pull = GPIO_PULL_UP;
  GPIO_InitStructure.speed = GPIO_SPEED_FAST;
  gpio_init(GPIO_PORT[Led], &GPIO_InitStructure);
}

/**
  * @brief  Turns selected LED On.
  * @param  Led: Specifies the Led to be set on. 
  *   This parameter can be one of following parameters:
  *     @arg LED1
  *     @arg LED2
  *     @arg LED3
  *     @arg LED4  
  * @retval None
  */
void Board_LEDOn(Led_TypeDef Led)
{
  GPIO_PORT[Led]->bsrr = (uint32_t)(GPIO_PIN[Led]);
}

/**
  * @brief  Turns selected LED Off.
  * @param  Led: Specifies the Led to be set off. 
  *   This parameter can be one of following parameters:
  *     @arg LED1
  *     @arg LED2
  *     @arg LED3
  *     @arg LED4 
  * @retval None
  */
void Board_LEDOff(Led_TypeDef Led)
{
  GPIO_PORT[Led]->bsrr = ((uint32_t)(GPIO_PIN[Led]) << 16U);  
}

/**
  * @brief  Toggles the selected LED.
  * @param  Led: Specifies the Led to be toggled. 
  *   This parameter can be one of following parameters:
  *     @arg LED1
  *     @arg LED2
  *     @arg LED3
  *     @arg LED4  
  * @retval None
  */
void Board_LEDToggle(Led_TypeDef Led)
{
  GPIO_PORT[Led]->odr ^= GPIO_PIN[Led];
}

/**
  * @brief  Configures Button GPIO and EXTI Line.
  * @param  Button: Specifies the Button to be configured.
  *   This parameter can be one of following parameters:   
  *     @arg BUTTON_WAKEUP: Wakeup Push Button
  *     @arg BUTTON_TAMPER: Tamper Push Button  
  *     @arg BUTTON_KEY: Key Push Button 
  *     @arg BUTTON_RIGHT: Joystick Right Push Button 
  *     @arg BUTTON_LEFT: Joystick Left Push Button 
  *     @arg BUTTON_UP: Joystick Up Push Button 
  *     @arg BUTTON_DOWN: Joystick Down Push Button
  *     @arg BUTTON_SEL: Joystick Sel Push Button
  * @param  Button_Mode: Specifies Button mode.
  *   This parameter can be one of following parameters:   
  *     @arg BUTTON_MODE_GPIO: Button will be used as simple IO 
  *     @arg BUTTON_MODE_EXTI: Button will be connected to EXTI line with interrupt
  *                     generation capability  
  * @retval None
  */
void Board_PBInit(Button_TypeDef Button, ButtonMode_TypeDef Button_Mode)
{
  gpio_cfg_t GPIO_InitStructure;
  exti_cfg_t EXTI_InitStructure;

  /* Enable the BUTTON Clock */
  rcc_ahb1_clock_enable(BUTTON_CLK[Button]);
  rcc_apb2_clock_enable(RCC_APB2_SYSCFG);

  /* Configure Button pin as input */
  GPIO_InitStructure.mode = GPIO_MODE_INPUT;
  GPIO_InitStructure.pull = GPIO_PULL_NONE;
  GPIO_InitStructure.pins = BUTTON_PIN[Button];
  gpio_init(BUTTON_PORT[Button], &GPIO_InitStructure);


  if (Button_Mode == BUTTON_MODE_EXTI)
  {
    /* Connect Button EXTI Line to Button GPIO Pin */
    syscfg_exti_line_config(BUTTON_PORT_SOURCE[Button], BUTTON_PIN_SOURCE[Button]);

    /* Configure Button EXTI line */
    EXTI_InitStructure.line = BUTTON_EXTI_LINE[Button];
    EXTI_InitStructure.mode = EXTI_MODE_INTERRUPT;

    if(Button != BUTTON_WAKEUP)
    {
      EXTI_InitStructure.trigger = EXTI_TRIG_FALLING;  
    }
    else
    {
      EXTI_InitStructure.trigger = EXTI_TRIG_RISING;  
    }
    EXTI_InitStructure.enable = true;
    exti_init(&EXTI_InitStructure);

    /* Enable and set Button EXTI Interrupt to the lowest priority */
    nvic_irq_enable(BUTTON_IRQn[Button], 15U, 15U); 
  }
}

/**
  * @brief  Returns the selected Button state.
  * @param  Button: Specifies the Button to be checked.
  *   This parameter can be one of following parameters:    
  *     @arg BUTTON_WAKEUP: Wakeup Push Button
  *     @arg BUTTON_TAMPER: Tamper Push Button  
  *     @arg BUTTON_KEY: Key Push Button 
  *     @arg BUTTON_RIGHT: Joystick Right Push Button 
  *     @arg BUTTON_LEFT: Joystick Left Push Button 
  *     @arg BUTTON_UP: Joystick Up Push Button 
  *     @arg BUTTON_DOWN: Joystick Down Push Button
  *     @arg BUTTON_SEL: Joystick Sel Push Button    
  * @retval The Button GPIO pin value.
  */
uint32_t Board_PBGetState(Button_TypeDef Button)
{
  return gpio_pin_read(BUTTON_PORT[Button], BUTTON_PIN[Button]);
}


/**
  * @brief  Configures COM port.
  * @param  COM: Specifies the COM port to be configured.
  *   This parameter can be one of following parameters:    
  *     @arg COM1
  *     @arg COM2  
  * @param  USART_InitStruct: pointer to a usart_cfg_t structure that
  *   contains the configuration information for the specified USART peripheral.
  * @retval None
  */
void Board_COMInit(COM_TypeDef COM, usart_cfg_t* USART_InitStruct)
{
  gpio_cfg_t GPIO_InitStructure;

  /* Enable GPIO clock */
  rcc_ahb1_clock_enable(COM_TX_PORT_CLK[COM] | COM_RX_PORT_CLK[COM]);

  if (COM == COM1)
  {
    /* Enable UART clock */
    rcc_apb1_clock_enable(COM_USART_CLK[COM]);
  }

  /* Connect PXx to USARTx_Tx*/
  gpio_af_set(COM_TX_PORT[COM], COM_TX_PIN_SOURCE[COM], COM_TX_AF[COM]);

  /* Connect PXx to USARTx_Rx*/
  gpio_af_set(COM_RX_PORT[COM], COM_RX_PIN_SOURCE[COM], COM_RX_AF[COM]);

  /* Configure USART Tx as alternate function  */
  GPIO_InitStructure.otype = GPIO_OTYPE_PP;
  GPIO_InitStructure.pull = GPIO_PULL_UP;
  GPIO_InitStructure.mode = GPIO_MODE_AF;

  GPIO_InitStructure.pins = COM_TX_PIN[COM];
  GPIO_InitStructure.speed = GPIO_SPEED_FAST;
  gpio_init(COM_TX_PORT[COM], &GPIO_InitStructure);

  /* Configure USART Rx as alternate function  */
  GPIO_InitStructure.mode = GPIO_MODE_AF;
  GPIO_InitStructure.pins = COM_RX_PIN[COM];
  gpio_init(COM_RX_PORT[COM], &GPIO_InitStructure);

  /* USART configuration */
  usart_init(COM_USART[COM], USART_InitStruct);
    
  /* Enable USART */
  usart_enable(COM_USART[COM]);
}

typedef struct {
  gpio_reg_t *port;
  uint16_t pins;
  uint8_t alternateFunction;
} SdioPinGroup;

/* HDK page 5: SDIO signals are routed to different GPIO alternate functions. */
#if ETH_BOARD == ETH_BOARD_LQFP64
#define SDIO_GPIO_CLOCKS (RCC_AHB1_GPIOB | RCC_AHB1_GPIOC)
static const SdioPinGroup sdioPinGroups[] = {
  {GPIOB, GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15, 0x18U},  /* CLK, CMD, D0 */
  {GPIOC, GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8, 0x18U},     /* D1..D3 */
};
#elif ETH_BOARD == ETH_BOARD_LQFP100
#define SDIO_GPIO_CLOCKS (RCC_AHB1_GPIOA | RCC_AHB1_GPIOB | RCC_AHB1_GPIOC)
static const SdioPinGroup sdioPinGroups[] = {
  {GPIOA, GPIO_PIN_7, 0x17U},                              /* CLK */
  {GPIOC, GPIO_PIN_4 | GPIO_PIN_5, 0x17U},                 /* CMD, D0 */
  {GPIOB, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2, 0x17U},     /* D1..D3 */
};
#elif ETH_BOARD == ETH_BOARD_LQFP144
#define SDIO_GPIO_CLOCKS (RCC_AHB1_GPIOA | RCC_AHB1_GPIOF)
static const SdioPinGroup sdioPinGroups[] = {
  {GPIOA, GPIO_PIN_7, 0x17U},                              /* CLK */
  {GPIOF, GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13 |
          GPIO_PIN_14 | GPIO_PIN_15, 0x11U},               /* CMD, D0..D3 */
};
#endif

static void sdioPinsConfigure(bool enabled)
{
  gpio_cfg_t gpio;
  size_t index;

  gpio.otype = GPIO_OTYPE_PP;
  gpio.speed = GPIO_SPEED_FAST;
  gpio.mode = enabled ? GPIO_MODE_AF : GPIO_MODE_INPUT;
  gpio.pull = enabled ? GPIO_PULL_UP : GPIO_PULL_NONE;

  for (index = 0U; index < sizeof(sdioPinGroups) / sizeof(sdioPinGroups[0]); ++index)
  {
    const SdioPinGroup *group = &sdioPinGroups[index];

    gpio_af_set(group->port, group->pins, enabled ? group->alternateFunction : GPIO_AF0_MCO);
    gpio.pins = group->pins;
    gpio_init(group->port, &gpio);
  }
}

/**
  * @brief  DeInitializes the SDIO interface.
  * @param  None
  * @retval None
  */
void SD_LowLevel_DeInit(void)
{
  sdio_clock_disable();
  sdio_power_off();
  sdio_deinit();
  rcc_apb2_clock_disable(RCC_APB2_SDIO);

  sdioPinsConfigure(false);
}

/**
  * @brief  Initializes the SDIO pins and peripheral clocks.
  * @param  None
  * @retval None
  */
void SD_LowLevel_Init(void)
{
  rcc_ahb1_clock_enable(SDIO_GPIO_CLOCKS);
  sdioPinsConfigure(true);
  rcc_apb2_clock_enable(RCC_APB2_SDIO);
  rcc_ahb1_clock_enable(SD_SDIO_DMA_CLK);
}

/**
  * @brief  Configures the DMA2 Channel4 for SDIO Tx request.
  * @param  BufferSRC: pointer to the source buffer
  * @param  BufferSize: buffer size
  * @retval None
  */
void SD_LowLevel_DMA_TxConfig(uint32_t *BufferSRC, uint32_t BufferSize)
{
  dma_cfg_t SDDMA_InitStructure;

  dma_flag_clear(SD_SDIO_DMA_STREAM, SD_SDIO_DMA_FLAG_FEIF | SD_SDIO_DMA_FLAG_DMEIF | SD_SDIO_DMA_FLAG_TEIF | SD_SDIO_DMA_FLAG_HTIF | SD_SDIO_DMA_FLAG_TCIF);

  /* DMA2 Stream3  or Stream6 disable */
  dma_disable(SD_SDIO_DMA_STREAM);

  /* DMA2 Stream3  or Stream6 Config */
  dma_deinit(SD_SDIO_DMA_STREAM);

  SDDMA_InitStructure.channel = SD_SDIO_DMA_CHANNEL;
  SDDMA_InitStructure.periph_addr = (uint32_t)SDIO_FIFO_ADDRESS;
  SDDMA_InitStructure.mem0_addr = (uint32_t)BufferSRC;
  SDDMA_InitStructure.dir = DMA_DIR_MEM_TO_PERIPH;
  SDDMA_InitStructure.buffer_size = BufferSize;
  SDDMA_InitStructure.periph_inc = false;
  SDDMA_InitStructure.mem_inc = true;
  SDDMA_InitStructure.periph_size = DMA_DATA_SIZE_WORD;
  SDDMA_InitStructure.mem_size = DMA_DATA_SIZE_WORD;
  SDDMA_InitStructure.mode = DMA_MODE_NORMAL;
  SDDMA_InitStructure.priority = DMA_PRIO_VERY_HIGH;
  SDDMA_InitStructure.fifo_enable = true;
  SDDMA_InitStructure.fifo_thresh = DMA_FIFO_THRESH_FULL;
  SDDMA_InitStructure.mem_burst = DMA_BURST_INCR4;
  SDDMA_InitStructure.periph_burst = DMA_BURST_INCR4;
  dma_init(SD_SDIO_DMA_STREAM, &SDDMA_InitStructure);
  dma_it_enable(SD_SDIO_DMA_STREAM, DMA_IT_TC);
  dma_flow_ctrl_periph_enable(SD_SDIO_DMA_STREAM);

  /* DMA2 Stream3  or Stream6 enable */
  dma_enable(SD_SDIO_DMA_STREAM);
    
}

/**
  * @brief  Configures the DMA2 Channel4 for SDIO Rx request.
  * @param  BufferDST: pointer to the destination buffer
  * @param  BufferSize: buffer size
  * @retval None
  */
void SD_LowLevel_DMA_RxConfig(uint32_t *BufferDST, uint32_t BufferSize)
{
  dma_cfg_t SDDMA_InitStructure;

  dma_flag_clear(SD_SDIO_DMA_STREAM, SD_SDIO_DMA_FLAG_FEIF | SD_SDIO_DMA_FLAG_DMEIF | SD_SDIO_DMA_FLAG_TEIF | SD_SDIO_DMA_FLAG_HTIF | SD_SDIO_DMA_FLAG_TCIF);

  /* DMA2 Stream3  or Stream6 disable */
  dma_disable(SD_SDIO_DMA_STREAM);

  /* DMA2 Stream3 or Stream6 Config */
  dma_deinit(SD_SDIO_DMA_STREAM);

  SDDMA_InitStructure.channel = SD_SDIO_DMA_CHANNEL;
  SDDMA_InitStructure.periph_addr = (uint32_t)SDIO_FIFO_ADDRESS;
  SDDMA_InitStructure.mem0_addr = (uint32_t)BufferDST;
  SDDMA_InitStructure.dir = DMA_DIR_PERIPH_TO_MEM;
  SDDMA_InitStructure.buffer_size = BufferSize;
  SDDMA_InitStructure.periph_inc = false;
  SDDMA_InitStructure.mem_inc = true;
  SDDMA_InitStructure.periph_size = DMA_DATA_SIZE_WORD;
  SDDMA_InitStructure.mem_size = DMA_DATA_SIZE_WORD;
  SDDMA_InitStructure.mode = DMA_MODE_NORMAL;
  SDDMA_InitStructure.priority = DMA_PRIO_VERY_HIGH;
  SDDMA_InitStructure.fifo_enable = true;
  SDDMA_InitStructure.fifo_thresh = DMA_FIFO_THRESH_FULL;
  SDDMA_InitStructure.mem_burst = DMA_BURST_INCR4;
  SDDMA_InitStructure.periph_burst = DMA_BURST_INCR4;
  dma_init(SD_SDIO_DMA_STREAM, &SDDMA_InitStructure);
  dma_it_enable(SD_SDIO_DMA_STREAM, DMA_IT_TC);
  dma_flow_ctrl_periph_enable(SD_SDIO_DMA_STREAM);

  /* DMA2 Stream3 or Stream6 enable */
  dma_enable(SD_SDIO_DMA_STREAM);
}



    

