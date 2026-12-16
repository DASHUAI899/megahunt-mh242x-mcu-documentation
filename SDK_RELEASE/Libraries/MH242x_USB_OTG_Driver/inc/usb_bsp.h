/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __USB_BSP__H__
#define __USB_BSP__H__

/* Includes ------------------------------------------------------------------*/
#include "usb_core.h"

/** @addtogroup USB_OTG_DRIVER
  * @{
  */
  
/** @defgroup USB_BSP
  * @brief This file is the 
  * @{
  */ 


/** @defgroup USB_BSP_Exported_Defines
  * @{
  */ 
/**
  * @}
  */ 


/** @defgroup USB_BSP_Exported_Types
  * @{
  */ 
/**
  * @}
  */ 


/** @defgroup USB_BSP_Exported_Macros
  * @{
  */ 
/**
  * @}
  */ 

/** @defgroup USB_BSP_Exported_Variables
  * @{
  */ 
  
#ifdef USE_USB_OTG_FS
    #define HOST_POWERSW_PORT_RCC            RCC_AHB1Periph_GPIOF
    #define HOST_POWERSW_PORT                GPIOF
    #define HOST_POWERSW_VBUS                GPIO_Pin_4
    
    #define HOST_OVRCURR_PORT_RCC            RCC_AHB1Periph_GPIOF    
    #define HOST_OVRCURR_PORT                GPIOF
    #define HOST_OVRCURR_PIN                 GPIO_Pin_10
    #define HOST_OVRCURR_PORT_SOURCE         EXTI_PortSourceGPIOF  
    #define HOST_OVRCURR_PIN_SOURCE          GPIO_PinSource10
    #define HOST_OVRCURR_EXTI_LINE           EXTI_Line10
    #define HOST_OVRCURR_IRQn                EXTI15_10_IRQn    
    #define HOST_OVRCURR_EXTI_IRQHandler     EXTI15_10_IRQHandler    
#endif                          /* USE_USB_OTG_FS */  
/**
  * @}
  */ 

/** @defgroup USB_BSP_Exported_FunctionsPrototype
  * @{
  */ 
void BSP_Init(void);

void USB_OTG_BSP_Init (USB_OTG_CORE_HANDLE *pdev);
void USB_OTG_BSP_uDelay (const uint32_t usec);
void USB_OTG_BSP_mDelay (const uint32_t msec);
void USB_OTG_BSP_EnableInterrupt (USB_OTG_CORE_HANDLE *pdev);
void USB_OTG_BSP_TimerIRQ (void);
#ifdef USE_HOST_MODE
void USB_OTG_BSP_ConfigVBUS(USB_OTG_CORE_HANDLE *pdev);
void USB_OTG_BSP_DriveVBUS(USB_OTG_CORE_HANDLE *pdev,uint8_t state);
void USB_OTG_BSP_Resume(USB_OTG_CORE_HANDLE *pdev) ;                                                                
void USB_OTG_BSP_Suspend(USB_OTG_CORE_HANDLE *pdev);

#endif /* USE_HOST_MODE */
/**
  * @}
  */ 

#endif /* __USB_BSP__H__ */

/**
  * @}
  */ 

/**
  * @}
  */
