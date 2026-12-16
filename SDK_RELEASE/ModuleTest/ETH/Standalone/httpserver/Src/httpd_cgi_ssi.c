#include "lwip/debug.h"
#include "httpd.h"
#include "lwip/tcp.h"
#include "fs.h"
#include "main.h"
#include "eth_board.h"

#include <string.h>
#include <stdlib.h>

tSSIHandler ADC_Page_SSI_Handler;
uint32_t ADC_not_configured=1;

/* we will use character "t" as tag for CGI */
char const* TAGCHAR="t";
char const** TAGS=&TAGCHAR;

#if ETH_BOARD_HAS_USER_LEDS
/* CGI handler for LED control */ 
const char * LEDS_CGI_Handler(int iIndex, int iNumParams, char *pcParam[], char *pcValue[]);

/* Html request for "/leds.cgi" will start LEDS_CGI_Handler */
const tCGI LEDS_CGI={"/leds.cgi", LEDS_CGI_Handler};

/* Cgi call table, only one CGI used */
tCGI CGI_TAB[1];
#endif


/**
  * @brief  Configures the ADC.
  * @param  None
  * @retval None
  */
static void ADC_Configuration(void)
{
    adc_cfg_t        adc;
    adc_common_cfg_t common;
    gpio_cfg_t       gpio;

#if ETH_BOARD == ETH_BOARD_LQFP100
    /* PC0 is PHY reset. PA5 is available on the AD_DA connector. */
    gpio_reg_t *adcPort = GPIOA;
    const uint32_t adcGpioClock = RCC_AHB1_GPIOA;
    const uint32_t adcPin = GPIO_PIN_5;
    const uint8_t adcChannel = ADC_CH_5;
#else
    gpio_reg_t *adcPort = GPIOC;
    const uint32_t adcGpioClock = RCC_AHB1_GPIOC;
    const uint32_t adcPin = GPIO_PIN_0;
    const uint8_t adcChannel = ADC_CH_10;
#endif

    rcc_apb2_clock_enable(RCC_APB2_ADC1);
    rcc_ahb1_clock_enable(adcGpioClock);

    gpio_cfg_default(&gpio);
    gpio.pins = adcPin;
    gpio.mode = GPIO_MODE_ANALOG;
    gpio.pull = GPIO_PULL_NONE;
    gpio_init(adcPort, &gpio);

    adc_common_cfg_default(&common);
    common.mode               = ADC_COMMON_MODE_INDEPENDENT;
    common.prescaler          = ADC_PRESCALER_DIV6;
    common.dma_access         = ADC_DMA_ACCESS_DISABLED;
    common.two_sampling_delay = ADC_TWO_SAMPLING_DELAY_5CYCLES;
    adc_common_init(&common);

    adc_cfg_default(&adc);
    adc.resolution      = ADC_RES_12B;
    adc.scan_mode       = false;
    adc.continuous_mode = true;
    adc.ext_trig_edge   = ADC_EXT_TRIG_EDGE_NONE;
    adc.data_align      = ADC_ALIGN_RIGHT;
    adc.nbr_of_conv     = 1;
    adc_init(ADC1, &adc);

    adc_regular_channel_config(ADC1, adcChannel, 1, ADC_SAMPLETIME_56CYCLES);
    adc_enable(ADC1);
    adc_sw_start(ADC1);
}

/**
  * @brief  ADC_Handler : SSI handler for ADC page 
  */
u16_t ADC_Handler(int iIndex, char *pcInsert, int iInsertLen)
{
  /* We have only one SSI handler iIndex = 0 */
  if (iIndex ==0)
  {  
    char Digit1=0, Digit2=0, Digit3=0, Digit4=0; 
    uint32_t ADCVal = 0;        

     /* configure ADC if not yet configured */
     if (ADC_not_configured ==1)       
     {
        ADC_Configuration();
        ADC_not_configured=0;
     }
     
     /* get ADC conversion value */
     ADCVal = adc_data_get(ADC1);
     
     /* convert to Voltage,  step = 0.8 mV */
     ADCVal = (uint32_t)(ADCVal * 0.8);  
     
     /* get digits to display */
     
     Digit1= ADCVal/1000;
     Digit2= (ADCVal-(Digit1*1000))/100 ;
     Digit3= (ADCVal-((Digit1*1000)+(Digit2*100)))/10;
     Digit4= ADCVal -((Digit1*1000)+(Digit2*100)+ (Digit3*10));
        
     /* prepare data to be inserted in html */
     *pcInsert       = (char)(Digit1+0x30);
     *(pcInsert + 1) = (char)(Digit2+0x30);
     *(pcInsert + 2) = (char)(Digit3+0x30);
     *(pcInsert + 3) = (char)(Digit4+0x30);
    
    /* 4 characters need to be inserted in html*/
    return 4;
  }
  return 0;
}

#if ETH_BOARD_HAS_USER_LEDS
/**
  * @brief  CGI handler for LEDs control 
  */
const char * LEDS_CGI_Handler(int iIndex, int iNumParams, char *pcParam[], char *pcValue[])
{
  uint32_t i=0;
  
  /* We have only one SSI handler iIndex = 0 */
  if (iIndex==0)
  {
    /* All leds off */
	gpio_pin_write(ETH_BOARD_LED_PORT, ETH_BOARD_LED1_PIN, true);
	gpio_pin_write(ETH_BOARD_LED_PORT, ETH_BOARD_LED2_PIN, true);	
    
    /* Check cgi parameter : example GET /leds.cgi?led=2&led=4 */
    for (i=0; i<iNumParams; i++)
    {
      /* check parameter "led" */
      if (strcmp(pcParam[i] , "led")==0)   
      {
        /* switch led1 ON if 1 */
        if(strcmp(pcValue[i], "1") ==0) 
          gpio_pin_write(ETH_BOARD_LED_PORT, ETH_BOARD_LED1_PIN, false);
  
        /* switch led2 ON if 2 */
        else if(strcmp(pcValue[i], "2") ==0) 
          gpio_pin_write(ETH_BOARD_LED_PORT, ETH_BOARD_LED2_PIN, false);
      
		
      }
    }
  }
  /* uri to send after cgi call*/
  return "/MH242xLED.html";  
}
#endif

/**
 * Initialize SSI handlers
 */
void httpd_ssi_init(void)
{  
  /* configure SSI handlers (ADC page SSI) */
  http_set_ssi_handler(ADC_Handler, (char const **)TAGS, 1);
}

/**
 * Initialize CGI handlers
 */
void httpd_cgi_init(void)
{ 
#if ETH_BOARD_HAS_USER_LEDS
  /* Configure CGI handlers for the board LEDs. */
  CGI_TAB[0] = LEDS_CGI;
  http_set_cgi_handlers(CGI_TAB, 1);
#endif
}

