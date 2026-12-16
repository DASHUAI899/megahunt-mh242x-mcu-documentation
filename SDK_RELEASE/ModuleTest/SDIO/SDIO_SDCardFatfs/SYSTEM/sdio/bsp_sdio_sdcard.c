#include "bsp_sdio_sdcard.h"	

/* Private macro -------------------------------------------------------------*/
/**
  * @brief  SDIO Static flags, TimeOut, FIFO Address
  */
#define NULL 0
#define SDIO_STATIC_FLAGS               ((uint32_t)0x000005FF)
#define SDIO_CMD0TIMEOUT                ((uint32_t)0x00010000)

/**
  * @brief  Mask for errors Card Status R1 (OCR Register)
  */
#define SD_OCR_ADDR_OUT_OF_RANGE        ((uint32_t)0x80000000)
#define SD_OCR_ADDR_MISALIGNED          ((uint32_t)0x40000000)
#define SD_OCR_BLOCK_LEN_ERR            ((uint32_t)0x20000000)
#define SD_OCR_ERASE_SEQ_ERR            ((uint32_t)0x10000000)
#define SD_OCR_BAD_ERASE_PARAM          ((uint32_t)0x08000000)
#define SD_OCR_WRITE_PROT_VIOLATION     ((uint32_t)0x04000000)
#define SD_OCR_LOCK_UNLOCK_FAILED       ((uint32_t)0x01000000)
#define SD_OCR_COM_CRC_FAILED           ((uint32_t)0x00800000)
#define SD_OCR_ILLEGAL_CMD              ((uint32_t)0x00400000)
#define SD_OCR_CARD_ECC_FAILED          ((uint32_t)0x00200000)
#define SD_OCR_CC_ERROR                 ((uint32_t)0x00100000)
#define SD_OCR_GENERAL_UNKNOWN_ERROR    ((uint32_t)0x00080000)
#define SD_OCR_STREAM_READ_UNDERRUN     ((uint32_t)0x00040000)
#define SD_OCR_STREAM_WRITE_OVERRUN     ((uint32_t)0x00020000)
#define SD_OCR_CID_CSD_OVERWRIETE       ((uint32_t)0x00010000)
#define SD_OCR_WP_ERASE_SKIP            ((uint32_t)0x00008000)
#define SD_OCR_CARD_ECC_DISABLED        ((uint32_t)0x00004000)
#define SD_OCR_ERASE_RESET              ((uint32_t)0x00002000)
#define SD_OCR_AKE_SEQ_ERROR            ((uint32_t)0x00000008)
#define SD_OCR_ERRORBITS                ((uint32_t)0xFDFFE008)

/**
  * @brief  Masks for R6 Response
  */
#define SD_R6_GENERAL_UNKNOWN_ERROR     ((uint32_t)0x00002000)
#define SD_R6_ILLEGAL_CMD               ((uint32_t)0x00004000)
#define SD_R6_COM_CRC_FAILED            ((uint32_t)0x00008000)

#define SD_VOLTAGE_WINDOW_SD            ((uint32_t)0x80100000)
#define SD_HIGH_CAPACITY                ((uint32_t)0x40000000)
#define SD_STD_CAPACITY                 ((uint32_t)0x00000000)
#define SD_CHECK_PATTERN                ((uint32_t)0x000001AA)

#define SD_MAX_VOLT_TRIAL               ((uint32_t)0x0000FFFF)
#define SD_ALLZERO                      ((uint32_t)0x00000000)

#define SD_WIDE_BUS_SUPPORT             ((uint32_t)0x00040000)
#define SD_SINGLE_BUS_SUPPORT           ((uint32_t)0x00010000)
#define SD_CARD_LOCKED                  ((uint32_t)0x02000000)

#define SD_DATATIMEOUT                  ((uint32_t)0xFFFFFFFF)
#define SD_0TO7BITS                     ((uint32_t)0x000000FF)
#define SD_8TO15BITS                    ((uint32_t)0x0000FF00)
#define SD_16TO23BITS                   ((uint32_t)0x00FF0000)
#define SD_24TO31BITS                   ((uint32_t)0xFF000000)
#define SD_MAX_DATA_LENGTH              ((uint32_t)0x01FFFFFF)

#define SD_HALFFIFO                     ((uint32_t)0x00000008)
#define SD_HALFFIFOBYTES                ((uint32_t)0x00000020)

/**
  * @brief  Command Class Supported
  */
#define SD_CCCC_LOCK_UNLOCK             ((uint32_t)0x00000080)
#define SD_CCCC_WRITE_PROT              ((uint32_t)0x00000040)
#define SD_CCCC_ERASE                   ((uint32_t)0x00000020)

/**
  * @brief  Following commands are SD Card Specific commands.
  *         SDIO_APP_CMD should be sent before sending these commands.
  */
#define SDIO_SEND_IF_COND               ((uint32_t)0x00000008)

/**
  * @}
  */

/**
  * @}
  */


static uint32_t CardType =  SDIO_STD_CAPACITY_SD_CARD_V1_1;
static uint32_t CSD_Tab[4], CID_Tab[4], RCA = 0;
static uint8_t SDSTATUS_Tab[16];
__IO uint32_t StopCondition = 0;
__IO SD_Error TransferError = SD_OK;
__IO uint32_t TransferEnd = 0, DMAEndOfTransfer = 0;
SD_CardInfo SDCardInfo;

sdio_cfg_t SDIO_InitStructure;
sdio_cmd_cfg_t SDIO_CmdInitStructure;
sdio_data_cfg_t SDIO_DataInitStructure;
/**
  * @}
  */


static SD_Error CmdError(void);
static SD_Error CmdResp1Error(uint8_t cmd);
static SD_Error CmdResp7Error(void);
static SD_Error CmdResp3Error(void);
static SD_Error CmdResp2Error(void);
static SD_Error CmdResp6Error(uint8_t cmd, uint16_t *prca);
static SD_Error SDEnWideBus(bool NewState);
static SD_Error IsCardProgramming(uint8_t *pstatus);
static SD_Error FindSCR(uint16_t rca, uint32_t *pscr);
uint8_t convert_from_bytes_to_power_of_two(uint16_t NumberOfBytes);

/**
  * @}
  */


/**
  * @brief  DeInitializes the SDIO interface.
  * @param  None
  * @retval None
  */
void SD_DeInit(void)
{
  SD_LowLevel_DeInit();
}

/**
  * @brief  Initializes the SD Card and put it into StandBy State (Ready for data
  *         transfer).
  * @param  None
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_Init(void)
{
  __IO SD_Error errorstatus = SD_OK;

  /* 配置NVIC */
  SDIO_Interrupts_Config();

  /* SDIO Peripheral Low Level Init */
  SD_LowLevel_Init();

  sdio_deinit();

  errorstatus = SD_PowerON();

  if (errorstatus != SD_OK)
  {
    /*!< CMD Response TimeOut (wait for CMDSENT flag) */
    return(errorstatus);
  }

  errorstatus = SD_InitializeCards();

  if (errorstatus != SD_OK)
  {
    /*!< CMD Response TimeOut (wait for CMDSENT flag) */
    return(errorstatus);
  }

  /*!< Configure the SDIO peripheral */
  /*!< SDIO_CK = SDIOCLK / (SDIO_TRANSFER_CLK_DIV + 2) */
  SDIO_InitStructure.clock_div = SDIO_TRANSFER_CLK_DIV;
  SDIO_InitStructure.clock_edge = SDIO_CLK_EDGE_RISING;
  SDIO_InitStructure.clock_bypass = SDIO_CLK_BYPASS_DISABLE;
  SDIO_InitStructure.clock_power_save = SDIO_CLK_PWRSAV_DISABLE;
  SDIO_InitStructure.bus_wide = SDIO_BUS_WIDE_1B;
  SDIO_InitStructure.hw_flow_ctrl = SDIO_HWFC_DISABLE;
  sdio_init(&SDIO_InitStructure);

  /*----------------- Read CSD/CID MSD registers ------------------*/
  errorstatus = SD_GetCardInfo(&SDCardInfo);

  if (errorstatus == SD_OK)
  {
    /*----------------- Select Card --------------------------------*/
    errorstatus = SD_SelectDeselect((uint32_t) (SDCardInfo.RCA << 16));
  }

  if (errorstatus == SD_OK)
  {
    errorstatus = SD_EnableWideBusOperation(SDIO_BUS_WIDE_4B);
  }

  return(errorstatus);
}

/**
  * @brief  Gets the cuurent sd card data transfer status.
  * @param  None
  * @retval SDTransferState: Data Transfer state.
  *   This value can be:
  *        - SD_TRANSFER_OK: No data transfer is acting
  *        - SD_TRANSFER_BUSY: Data transfer is acting
  */
SDTransferState SD_GetStatus(void)
{
  SDCardState cardstate =  SD_CARD_TRANSFER;

  cardstate = SD_GetState();

  if (cardstate == SD_CARD_TRANSFER)
  {
    return(SD_TRANSFER_OK);
  }
  else if(cardstate == SD_CARD_ERROR)
  {
    return (SD_TRANSFER_ERROR);
  }
  else
  {
    return(SD_TRANSFER_BUSY);
  }
}

/**
  * @brief  Returns the current card's state.
  * @param  None
  * @retval SDCardState: SD Card Error or SD Card Current State.
  */
SDCardState SD_GetState(void)
{
  uint32_t resp1 = 0;

//  if(SD_Detect()== SD_PRESENT)
//  {
    if (SD_SendStatus(&resp1) != SD_OK)
    {
      return SD_CARD_ERROR;
    }
    else
    {
      return (SDCardState)((resp1 >> 9) & 0x0F);
    }
//  }
//  else
//  {
//    return SD_CARD_ERROR;
//  }
}

/**
 * @brief  Detect if SD card is correctly plugged in the memory slot.
 * @param  None
 * @retval Return if SD is detected or not
 */
uint8_t SD_Detect(void)
{
  __IO uint8_t status = SD_PRESENT;

  return status;
}

/**
  * @brief  Enquires cards about their operating voltage and configures
  *   clock controls.
  * @param  None
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_PowerON(void)
{
  __IO SD_Error errorstatus = SD_OK;
  uint32_t response = 0, count = 0, validvoltage = 0;
  uint32_t SDType = SD_STD_CAPACITY;

  /*!< Power ON Sequence -----------------------------------------------------*/
  /*!< Configure the SDIO peripheral */
  /*!< SDIO_CK = SDIOCLK / (SDIO_INIT_CLK_DIV + 2) */
  /*!< SDIO_CK for initialization should not exceed 400 KHz */
  SDIO_InitStructure.clock_div = SDIO_INIT_CLK_DIV;
  SDIO_InitStructure.clock_edge = SDIO_CLK_EDGE_RISING;
  SDIO_InitStructure.clock_bypass = SDIO_CLK_BYPASS_DISABLE;
  SDIO_InitStructure.clock_power_save = SDIO_CLK_PWRSAV_DISABLE;
  SDIO_InitStructure.bus_wide = SDIO_BUS_WIDE_1B;
  SDIO_InitStructure.hw_flow_ctrl = SDIO_HWFC_DISABLE;
  sdio_init(&SDIO_InitStructure);

  /*!< Set Power State to ON */
  sdio_power_on();

  /*!< Enable SDIO Clock */
  sdio_clock_enable();

  /*!< CMD0: GO_IDLE_STATE ---------------------------------------------------*/
  /*!< No CMD response required */
  SDIO_CmdInitStructure.arg = 0x0;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_GO_IDLE_STATE;
  SDIO_CmdInitStructure.response = SDIO_RESP_NONE;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdError();

  if (errorstatus != SD_OK)
  {
    /*!< CMD Response TimeOut (wait for CMDSENT flag) */
    return(errorstatus);
  }

  /*!< CMD8: SEND_IF_COND ----------------------------------------------------*/
  /*!< Send CMD8 to verify SD card interface operating condition */
  /*!< Argument: - [31:12]: Reserved (shall be set to '0')
               - [11:8]: Supply Voltage (VHS) 0x1 (Range: 2.7-3.6 V)
               - [7:0]: Check Pattern (recommended 0xAA) */
  /*!< CMD Response: R7 */
  SDIO_CmdInitStructure.arg = SD_CHECK_PATTERN;
  SDIO_CmdInitStructure.cmd_index = SDIO_SEND_IF_COND;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdResp7Error();

  if (errorstatus == SD_OK)
  {
    CardType = SDIO_STD_CAPACITY_SD_CARD_V2_0; /*!< SD Card 2.0 */
    SDType = SD_HIGH_CAPACITY;
  }
  else
  {
    /*!< CMD55 */
    SDIO_CmdInitStructure.arg = 0x00;
    SDIO_CmdInitStructure.cmd_index = SD_CMD_APP_CMD;
    SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
    SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
    SDIO_CmdInitStructure.cpsm_enable = true;
    sdio_cmd_send(&SDIO_CmdInitStructure);
    errorstatus = CmdResp1Error(SD_CMD_APP_CMD);
  }
  /*!< CMD55 */
  SDIO_CmdInitStructure.arg = 0x00;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_APP_CMD;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);
  errorstatus = CmdResp1Error(SD_CMD_APP_CMD);

  /*!< If errorstatus is Command TimeOut, it is a MMC card */
  /*!< If errorstatus is SD_OK it is a SD card: SD card 2.0 (voltage range mismatch)
     or SD card 1.x */
  if (errorstatus == SD_OK)
  {
    /*!< SD CARD */
    /*!< Send ACMD41 SD_APP_OP_COND with Argument 0x80100000 */
    while ((!validvoltage) && (count < SD_MAX_VOLT_TRIAL))
    {

      /*!< SEND CMD55 APP_CMD with RCA as 0 */
      SDIO_CmdInitStructure.arg = 0x00;
      SDIO_CmdInitStructure.cmd_index = SD_CMD_APP_CMD;
      SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
      SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
      SDIO_CmdInitStructure.cpsm_enable = true;
      sdio_cmd_send(&SDIO_CmdInitStructure);

      errorstatus = CmdResp1Error(SD_CMD_APP_CMD);

      if (errorstatus != SD_OK)
      {
        return(errorstatus);
      }
      SDIO_CmdInitStructure.arg = SD_VOLTAGE_WINDOW_SD | SDType;
      SDIO_CmdInitStructure.cmd_index = SD_CMD_SD_APP_OP_COND;
      SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
      SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
      SDIO_CmdInitStructure.cpsm_enable = true;
      sdio_cmd_send(&SDIO_CmdInitStructure);

      errorstatus = CmdResp3Error();
      if (errorstatus != SD_OK)
      {
        return(errorstatus);
      }

      response = sdio_resp_get(SDIO_RESP_REG1);
      validvoltage = (((response >> 31) == 1) ? 1 : 0);
      count++;
    }
    if (count >= SD_MAX_VOLT_TRIAL)
    {
      errorstatus = SD_INVALID_VOLTRANGE;
      return(errorstatus);
    }

    if (response &= SD_HIGH_CAPACITY)
    {
      CardType = SDIO_HIGH_CAPACITY_SD_CARD;
    }

  }/*!< else MMC Card */

  return(errorstatus);
}

/**
  * @brief  Turns the SDIO output signals off.
  * @param  None
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_PowerOFF(void)
{
  SD_Error errorstatus = SD_OK;

  /*!< Set Power State to OFF */
  sdio_power_off();

  return(errorstatus);
}

/**
  * @brief  Intialises all cards or single card as the case may be Card(s) come
  *         into standby state.
  * @param  None
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_InitializeCards(void)
{
  SD_Error errorstatus = SD_OK;
  uint16_t rca = 0x01;

  if (sdio_power_get() == 0x00UL)
  {
    errorstatus = SD_REQUEST_NOT_APPLICABLE;
    return(errorstatus);
  }

  if (SDIO_SECURE_DIGITAL_IO_CARD != CardType)
  {
    /*!< Send CMD2 ALL_SEND_CID */
    SDIO_CmdInitStructure.arg = 0x0;
    SDIO_CmdInitStructure.cmd_index = SD_CMD_ALL_SEND_CID;
    SDIO_CmdInitStructure.response = SDIO_RESP_LONG;
    SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
    SDIO_CmdInitStructure.cpsm_enable = true;
    sdio_cmd_send(&SDIO_CmdInitStructure);

    errorstatus = CmdResp2Error();

    if (SD_OK != errorstatus)
    {
      return(errorstatus);
    }

    CID_Tab[0] = sdio_resp_get(SDIO_RESP_REG1);
    CID_Tab[1] = sdio_resp_get(SDIO_RESP_REG2);
    CID_Tab[2] = sdio_resp_get(SDIO_RESP_REG3);
    CID_Tab[3] = sdio_resp_get(SDIO_RESP_REG4);
  }
  if ((SDIO_STD_CAPACITY_SD_CARD_V1_1 == CardType) ||  (SDIO_STD_CAPACITY_SD_CARD_V2_0 == CardType) ||  (SDIO_SECURE_DIGITAL_IO_COMBO_CARD == CardType)
      ||  (SDIO_HIGH_CAPACITY_SD_CARD == CardType))
  {
    /*!< Send CMD3 SET_REL_ADDR with argument 0 */
    /*!< SD Card publishes its RCA. */
    SDIO_CmdInitStructure.arg = 0x00;
    SDIO_CmdInitStructure.cmd_index = SD_CMD_SET_REL_ADDR;
    SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
    SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
    SDIO_CmdInitStructure.cpsm_enable = true;
    sdio_cmd_send(&SDIO_CmdInitStructure);

    errorstatus = CmdResp6Error(SD_CMD_SET_REL_ADDR, &rca);

    if (SD_OK != errorstatus)
    {
      return(errorstatus);
    }
  }

  if (SDIO_SECURE_DIGITAL_IO_CARD != CardType)
  {
    RCA = rca;

    /*!< Send CMD9 SEND_CSD with argument as card's RCA */
    SDIO_CmdInitStructure.arg = (uint32_t)(rca << 16);
    SDIO_CmdInitStructure.cmd_index = SD_CMD_SEND_CSD;
    SDIO_CmdInitStructure.response = SDIO_RESP_LONG;
    SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
    SDIO_CmdInitStructure.cpsm_enable = true;
    sdio_cmd_send(&SDIO_CmdInitStructure);

    errorstatus = CmdResp2Error();

    if (SD_OK != errorstatus)
    {
      return(errorstatus);
    }

    CSD_Tab[0] = sdio_resp_get(SDIO_RESP_REG1);
    CSD_Tab[1] = sdio_resp_get(SDIO_RESP_REG2);
    CSD_Tab[2] = sdio_resp_get(SDIO_RESP_REG3);
    CSD_Tab[3] = sdio_resp_get(SDIO_RESP_REG4);
  }

  errorstatus = SD_OK; /*!< All cards get intialized */

  return(errorstatus);
}

/**
  * @brief  Returns information about specific card.
  * @param  cardinfo: pointer to a SD_CardInfo structure that contains all SD card
  *         information.
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_GetCardInfo(SD_CardInfo *cardinfo)
{
  SD_Error errorstatus = SD_OK;
  uint8_t tmp = 0;

  cardinfo->CardType = (uint8_t)CardType;
  cardinfo->RCA = (uint16_t)RCA;

  /*!< Byte 0 */
  tmp = (uint8_t)((CSD_Tab[0] & 0xFF000000) >> 24);
  cardinfo->SD_csd.CSDStruct = (tmp & 0xC0) >> 6;
  cardinfo->SD_csd.SysSpecVersion = (tmp & 0x3C) >> 2;
  cardinfo->SD_csd.Reserved1 = tmp & 0x03;

  /*!< Byte 1 */
  tmp = (uint8_t)((CSD_Tab[0] & 0x00FF0000) >> 16);
  cardinfo->SD_csd.TAAC = tmp;

  /*!< Byte 2 */
  tmp = (uint8_t)((CSD_Tab[0] & 0x0000FF00) >> 8);
  cardinfo->SD_csd.NSAC = tmp;

  /*!< Byte 3 */
  tmp = (uint8_t)(CSD_Tab[0] & 0x000000FF);
  cardinfo->SD_csd.MaxBusClkFrec = tmp;

  /*!< Byte 4 */
  tmp = (uint8_t)((CSD_Tab[1] & 0xFF000000) >> 24);
  cardinfo->SD_csd.CardComdClasses = tmp << 4;

  /*!< Byte 5 */
  tmp = (uint8_t)((CSD_Tab[1] & 0x00FF0000) >> 16);
  cardinfo->SD_csd.CardComdClasses |= (tmp & 0xF0) >> 4;
  cardinfo->SD_csd.RdBlockLen = tmp & 0x0F;

  /*!< Byte 6 */
  tmp = (uint8_t)((CSD_Tab[1] & 0x0000FF00) >> 8);
  cardinfo->SD_csd.PartBlockRead = (tmp & 0x80) >> 7;
  cardinfo->SD_csd.WrBlockMisalign = (tmp & 0x40) >> 6;
  cardinfo->SD_csd.RdBlockMisalign = (tmp & 0x20) >> 5;
  cardinfo->SD_csd.DSRImpl = (tmp & 0x10) >> 4;
  cardinfo->SD_csd.Reserved2 = 0; /*!< Reserved */

  if ((CardType == SDIO_STD_CAPACITY_SD_CARD_V1_1) || (CardType == SDIO_STD_CAPACITY_SD_CARD_V2_0))
  {
    cardinfo->SD_csd.DeviceSize = (tmp & 0x03) << 10;

    /*!< Byte 7 */
    tmp = (uint8_t)(CSD_Tab[1] & 0x000000FF);
    cardinfo->SD_csd.DeviceSize |= (tmp) << 2;

    /*!< Byte 8 */
    tmp = (uint8_t)((CSD_Tab[2] & 0xFF000000) >> 24);
    cardinfo->SD_csd.DeviceSize |= (tmp & 0xC0) >> 6;

    cardinfo->SD_csd.MaxRdCurrentVDDMin = (tmp & 0x38) >> 3;
    cardinfo->SD_csd.MaxRdCurrentVDDMax = (tmp & 0x07);

    /*!< Byte 9 */
    tmp = (uint8_t)((CSD_Tab[2] & 0x00FF0000) >> 16);
    cardinfo->SD_csd.MaxWrCurrentVDDMin = (tmp & 0xE0) >> 5;
    cardinfo->SD_csd.MaxWrCurrentVDDMax = (tmp & 0x1C) >> 2;
    cardinfo->SD_csd.DeviceSizeMul = (tmp & 0x03) << 1;
    /*!< Byte 10 */
    tmp = (uint8_t)((CSD_Tab[2] & 0x0000FF00) >> 8);
    cardinfo->SD_csd.DeviceSizeMul |= (tmp & 0x80) >> 7;

    cardinfo->CardCapacity = (cardinfo->SD_csd.DeviceSize + 1) ;
    cardinfo->CardCapacity *= (1 << (cardinfo->SD_csd.DeviceSizeMul + 2));
    cardinfo->CardBlockSize = 1 << (cardinfo->SD_csd.RdBlockLen);
    cardinfo->CardCapacity *= cardinfo->CardBlockSize;
  }
  else if (CardType == SDIO_HIGH_CAPACITY_SD_CARD)
  {
    /*!< Byte 7 */
    tmp = (uint8_t)(CSD_Tab[1] & 0x000000FF);
    cardinfo->SD_csd.DeviceSize = (tmp & 0x3F) << 16;

    /*!< Byte 8 */
    tmp = (uint8_t)((CSD_Tab[2] & 0xFF000000) >> 24);

    cardinfo->SD_csd.DeviceSize |= (tmp << 8);

    /*!< Byte 9 */
    tmp = (uint8_t)((CSD_Tab[2] & 0x00FF0000) >> 16);

    cardinfo->SD_csd.DeviceSize |= (tmp);

    /*!< Byte 10 */
    tmp = (uint8_t)((CSD_Tab[2] & 0x0000FF00) >> 8);

    cardinfo->CardCapacity = (int64_t)(cardinfo->SD_csd.DeviceSize + 1) * 512 * 1024;
    cardinfo->CardBlockSize = 512;
  }


  cardinfo->SD_csd.EraseGrSize = (tmp & 0x40) >> 6;
  cardinfo->SD_csd.EraseGrMul = (tmp & 0x3F) << 1;

  /*!< Byte 11 */
  tmp = (uint8_t)(CSD_Tab[2] & 0x000000FF);
  cardinfo->SD_csd.EraseGrMul |= (tmp & 0x80) >> 7;
  cardinfo->SD_csd.WrProtectGrSize = (tmp & 0x7F);

  /*!< Byte 12 */
  tmp = (uint8_t)((CSD_Tab[3] & 0xFF000000) >> 24);
  cardinfo->SD_csd.WrProtectGrEnable = (tmp & 0x80) >> 7;
  cardinfo->SD_csd.ManDeflECC = (tmp & 0x60) >> 5;
  cardinfo->SD_csd.WrSpeedFact = (tmp & 0x1C) >> 2;
  cardinfo->SD_csd.MaxWrBlockLen = (tmp & 0x03) << 2;

  /*!< Byte 13 */
  tmp = (uint8_t)((CSD_Tab[3] & 0x00FF0000) >> 16);
  cardinfo->SD_csd.MaxWrBlockLen |= (tmp & 0xC0) >> 6;
  cardinfo->SD_csd.WriteBlockPaPartial = (tmp & 0x20) >> 5;
  cardinfo->SD_csd.Reserved3 = 0;
  cardinfo->SD_csd.ContentProtectAppli = (tmp & 0x01);

  /*!< Byte 14 */
  tmp = (uint8_t)((CSD_Tab[3] & 0x0000FF00) >> 8);
  cardinfo->SD_csd.FileFormatGrouop = (tmp & 0x80) >> 7;
  cardinfo->SD_csd.CopyFlag = (tmp & 0x40) >> 6;
  cardinfo->SD_csd.PermWrProtect = (tmp & 0x20) >> 5;
  cardinfo->SD_csd.TempWrProtect = (tmp & 0x10) >> 4;
  cardinfo->SD_csd.FileFormat = (tmp & 0x0C) >> 2;
  cardinfo->SD_csd.ECC = (tmp & 0x03);

  /*!< Byte 15 */
  tmp = (uint8_t)(CSD_Tab[3] & 0x000000FF);
  cardinfo->SD_csd.CSD_CRC = (tmp & 0xFE) >> 1;
  cardinfo->SD_csd.Reserved4 = 1;


  /*!< Byte 0 */
  tmp = (uint8_t)((CID_Tab[0] & 0xFF000000) >> 24);
  cardinfo->SD_cid.ManufacturerID = tmp;

  /*!< Byte 1 */
  tmp = (uint8_t)((CID_Tab[0] & 0x00FF0000) >> 16);
  cardinfo->SD_cid.OEM_AppliID = tmp << 8;

  /*!< Byte 2 */
  tmp = (uint8_t)((CID_Tab[0] & 0x000000FF00) >> 8);
  cardinfo->SD_cid.OEM_AppliID |= tmp;

  /*!< Byte 3 */
  tmp = (uint8_t)(CID_Tab[0] & 0x000000FF);
  cardinfo->SD_cid.ProdName1 = tmp << 24;

  /*!< Byte 4 */
  tmp = (uint8_t)((CID_Tab[1] & 0xFF000000) >> 24);
  cardinfo->SD_cid.ProdName1 |= tmp << 16;

  /*!< Byte 5 */
  tmp = (uint8_t)((CID_Tab[1] & 0x00FF0000) >> 16);
  cardinfo->SD_cid.ProdName1 |= tmp << 8;

  /*!< Byte 6 */
  tmp = (uint8_t)((CID_Tab[1] & 0x0000FF00) >> 8);
  cardinfo->SD_cid.ProdName1 |= tmp;

  /*!< Byte 7 */
  tmp = (uint8_t)(CID_Tab[1] & 0x000000FF);
  cardinfo->SD_cid.ProdName2 = tmp;

  /*!< Byte 8 */
  tmp = (uint8_t)((CID_Tab[2] & 0xFF000000) >> 24);
  cardinfo->SD_cid.ProdRev = tmp;

  /*!< Byte 9 */
  tmp = (uint8_t)((CID_Tab[2] & 0x00FF0000) >> 16);
  cardinfo->SD_cid.ProdSN = tmp << 24;

  /*!< Byte 10 */
  tmp = (uint8_t)((CID_Tab[2] & 0x0000FF00) >> 8);
  cardinfo->SD_cid.ProdSN |= tmp << 16;

  /*!< Byte 11 */
  tmp = (uint8_t)(CID_Tab[2] & 0x000000FF);
  cardinfo->SD_cid.ProdSN |= tmp << 8;

  /*!< Byte 12 */
  tmp = (uint8_t)((CID_Tab[3] & 0xFF000000) >> 24);
  cardinfo->SD_cid.ProdSN |= tmp;

  /*!< Byte 13 */
  tmp = (uint8_t)((CID_Tab[3] & 0x00FF0000) >> 16);
  cardinfo->SD_cid.Reserved1 |= (tmp & 0xF0) >> 4;
  cardinfo->SD_cid.ManufactDate = (tmp & 0x0F) << 8;

  /*!< Byte 14 */
  tmp = (uint8_t)((CID_Tab[3] & 0x0000FF00) >> 8);
  cardinfo->SD_cid.ManufactDate |= tmp;

  /*!< Byte 15 */
  tmp = (uint8_t)(CID_Tab[3] & 0x000000FF);
  cardinfo->SD_cid.CID_CRC = (tmp & 0xFE) >> 1;
  cardinfo->SD_cid.Reserved2 = 1;

  return(errorstatus);
}

/**
  * @brief  Enables wide bus opeartion for the requeseted card if supported by
  *         card.
  * @param  WideMode: Specifies the SD card wide bus mode.
  *   This parameter can be one of the following values:
  *     @arg SDIO_BUS_WIDE_8B: 8-bit data transfer (Only for MMC)
  *     @arg SDIO_BUS_WIDE_4B: 4-bit data transfer
  *     @arg SDIO_BUS_WIDE_1B: 1-bit data transfer
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_GetCardStatus(SD_CardStatus *cardstatus)
{
  SD_Error errorstatus = SD_OK;
  uint8_t tmp = 0;

  errorstatus = SD_SendSDStatus((uint32_t *)SDSTATUS_Tab);

  if (errorstatus  != SD_OK)
  {
    return(errorstatus);
  }

  /*!< Byte 0 */
  tmp = (uint8_t)((SDSTATUS_Tab[0] & 0xC0) >> 6);
  cardstatus->DAT_BUS_WIDTH = tmp;

  /*!< Byte 0 */
  tmp = (uint8_t)((SDSTATUS_Tab[0] & 0x20) >> 5);
  cardstatus->SECURED_MODE = tmp;

  /*!< Byte 2 */
  tmp = (uint8_t)((SDSTATUS_Tab[2] & 0xFF));
  cardstatus->SD_CARD_TYPE = tmp << 8;

  /*!< Byte 3 */
  tmp = (uint8_t)((SDSTATUS_Tab[3] & 0xFF));
  cardstatus->SD_CARD_TYPE |= tmp;

  /*!< Byte 4 */
  tmp = (uint8_t)(SDSTATUS_Tab[4] & 0xFF);
  cardstatus->SIZE_OF_PROTECTED_AREA = tmp << 24;

  /*!< Byte 5 */
  tmp = (uint8_t)(SDSTATUS_Tab[5] & 0xFF);
  cardstatus->SIZE_OF_PROTECTED_AREA |= tmp << 16;

  /*!< Byte 6 */
  tmp = (uint8_t)(SDSTATUS_Tab[6] & 0xFF);
  cardstatus->SIZE_OF_PROTECTED_AREA |= tmp << 8;

  /*!< Byte 7 */
  tmp = (uint8_t)(SDSTATUS_Tab[7] & 0xFF);
  cardstatus->SIZE_OF_PROTECTED_AREA |= tmp;

  /*!< Byte 8 */
  tmp = (uint8_t)((SDSTATUS_Tab[8] & 0xFF));
  cardstatus->SPEED_CLASS = tmp;

  /*!< Byte 9 */
  tmp = (uint8_t)((SDSTATUS_Tab[9] & 0xFF));
  cardstatus->PERFORMANCE_MOVE = tmp;

  /*!< Byte 10 */
  tmp = (uint8_t)((SDSTATUS_Tab[10] & 0xF0) >> 4);
  cardstatus->AU_SIZE = tmp;

  /*!< Byte 11 */
  tmp = (uint8_t)(SDSTATUS_Tab[11] & 0xFF);
  cardstatus->ERASE_SIZE = tmp << 8;

  /*!< Byte 12 */
  tmp = (uint8_t)(SDSTATUS_Tab[12] & 0xFF);
  cardstatus->ERASE_SIZE |= tmp;

  /*!< Byte 13 */
  tmp = (uint8_t)((SDSTATUS_Tab[13] & 0xFC) >> 2);
  cardstatus->ERASE_TIMEOUT = tmp;

  /*!< Byte 13 */
  tmp = (uint8_t)((SDSTATUS_Tab[13] & 0x3));
  cardstatus->ERASE_OFFSET = tmp;

  return(errorstatus);
}

/**
  * @brief  Enables wide bus opeartion for the requeseted card if supported by
  *         card.
  * @param  WideMode: Specifies the SD card wide bus mode.
  *   This parameter can be one of the following values:
  *     @arg SDIO_BUS_WIDE_8B: 8-bit data transfer (Only for MMC)
  *     @arg SDIO_BUS_WIDE_4B: 4-bit data transfer
  *     @arg SDIO_BUS_WIDE_1B: 1-bit data transfer
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_EnableWideBusOperation(uint32_t WideMode)
{
  SD_Error errorstatus = SD_OK;

  /*!< MMC Card doesn't support this feature */
  if (SDIO_MULTIMEDIA_CARD == CardType)
  {
    errorstatus = SD_UNSUPPORTED_FEATURE;
    return(errorstatus);
  }
  else if ((SDIO_STD_CAPACITY_SD_CARD_V1_1 == CardType) || (SDIO_STD_CAPACITY_SD_CARD_V2_0 == CardType) || (SDIO_HIGH_CAPACITY_SD_CARD == CardType))
  {
    if (SDIO_BUS_WIDE_8B == WideMode)
    {
      errorstatus = SD_UNSUPPORTED_FEATURE;
      return(errorstatus);
    }
    else if (SDIO_BUS_WIDE_4B == WideMode)
    {
      errorstatus = SDEnWideBus(true);

      if (SD_OK == errorstatus)
      {
        /*!< Configure the SDIO peripheral */
        SDIO_InitStructure.clock_div = SDIO_TRANSFER_CLK_DIV;
        SDIO_InitStructure.clock_edge = SDIO_CLK_EDGE_RISING;
        SDIO_InitStructure.clock_bypass = SDIO_CLK_BYPASS_DISABLE;
        SDIO_InitStructure.clock_power_save = SDIO_CLK_PWRSAV_DISABLE;
        SDIO_InitStructure.bus_wide = SDIO_BUS_WIDE_4B;
        SDIO_InitStructure.hw_flow_ctrl = SDIO_HWFC_DISABLE;
        sdio_init(&SDIO_InitStructure);
      }
    }
    else
    {
      errorstatus = SDEnWideBus(false);

      if (SD_OK == errorstatus)
      {
        /*!< Configure the SDIO peripheral */
        SDIO_InitStructure.clock_div = SDIO_TRANSFER_CLK_DIV;
        SDIO_InitStructure.clock_edge = SDIO_CLK_EDGE_RISING;
        SDIO_InitStructure.clock_bypass = SDIO_CLK_BYPASS_DISABLE;
        SDIO_InitStructure.clock_power_save = SDIO_CLK_PWRSAV_DISABLE;
        SDIO_InitStructure.bus_wide = SDIO_BUS_WIDE_1B;
        SDIO_InitStructure.hw_flow_ctrl = SDIO_HWFC_DISABLE;
        sdio_init(&SDIO_InitStructure);
      }
    }
  }

  return(errorstatus);
}

/**
  * @brief  Selects od Deselects the corresponding card.
  * @param  addr: Address of the Card to be selected.
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_SelectDeselect(uint32_t addr)
{
  SD_Error errorstatus = SD_OK;

  /*!< Send CMD7 SDIO_SEL_DESEL_CARD */
  SDIO_CmdInitStructure.arg =  addr;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_SEL_DESEL_CARD;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdResp1Error(SD_CMD_SEL_DESEL_CARD);

  return(errorstatus);
}

/**
  * @brief  Allows to read one block from a specified address in a card. The Data
  *         transfer can be managed by DMA mode or Polling mode.
  * @note   This operation should be followed by two functions to check if the
  *         DMA Controller and SD Card status.
  *          - SD_ReadWaitOperation(): this function insure that the DMA
  *            controller has finished all data transfer.
  *          - SD_GetStatus(): to check that the SD Card has finished the
  *            data transfer and it is ready for data.
  * @param  readbuff: pointer to the buffer that will contain the received data
  * @param  ReadAddr: Address from where data are to be read.
  * @param  BlockSize: the SD card Data block size. The Block size should be 512.
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_ReadBlock(uint8_t *readbuff, uint32_t ReadAddr, uint16_t BlockSize)
{
  SD_Error errorstatus = SD_OK;
#if defined (SD_POLLING_MODE)
  uint32_t count = 0, *tempbuff = (uint32_t *)readbuff;
#endif

  TransferError = SD_OK;
  TransferEnd = 0;
  StopCondition = 0;

  SDIO->dctrl = 0x0;


  if (CardType == SDIO_HIGH_CAPACITY_SD_CARD)
  {
    BlockSize = 512;
    ReadAddr /= 512;
  }

  /* Set Block Size for Card */
  SDIO_CmdInitStructure.arg = (uint32_t) BlockSize;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_SET_BLOCKLEN;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdResp1Error(SD_CMD_SET_BLOCKLEN);

  if (SD_OK != errorstatus)
  {
    return(errorstatus);
  }

  SDIO_DataInitStructure.timeout = SD_DATATIMEOUT;
  SDIO_DataInitStructure.length = BlockSize;
  SDIO_DataInitStructure.block_size = (uint32_t) 9 << 4;
  SDIO_DataInitStructure.direction = SDIO_DIR_TO_SDIO;
  SDIO_DataInitStructure.mode = SDIO_MODE_BLOCK;
  SDIO_DataInitStructure.dpsm_enable = true;
  sdio_data_config(&SDIO_DataInitStructure);

  /*!< Send CMD17 READ_SINGLE_BLOCK */
  SDIO_CmdInitStructure.arg = (uint32_t)ReadAddr;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_READ_SINGLE_BLOCK;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdResp1Error(SD_CMD_READ_SINGLE_BLOCK);

  if (errorstatus != SD_OK)
  {
    return(errorstatus);
  }

#if defined (SD_POLLING_MODE)
  /*!< In case of single block transfer, no need of stop transfer at all.*/
  /*!< Polling mode */
  while (!(SDIO->sta &(SDIO_FLAG_RXOVERR | SDIO_FLAG_DCRCFAIL | SDIO_FLAG_DTIMEOUT | SDIO_FLAG_DBCKEND | SDIO_FLAG_STBITERR)))
  {
    if (sdio_flag_get(SDIO_FLAG_RXFIFOHF) != false)
    {
      for (count = 0; count < 8; count++)
      {
        *(tempbuff + count) = sdio_data_read();
      }
      tempbuff += 8;
    }
  }

  if (sdio_flag_get(SDIO_FLAG_DTIMEOUT) != false)
  {
    sdio_flag_clear(SDIO_FLAG_DTIMEOUT);
    errorstatus = SD_DATA_TIMEOUT;
    return(errorstatus);
  }
  else if (sdio_flag_get(SDIO_FLAG_DCRCFAIL) != false)
  {
    sdio_flag_clear(SDIO_FLAG_DCRCFAIL);
    errorstatus = SD_DATA_CRC_FAIL;
    return(errorstatus);
  }
  else if (sdio_flag_get(SDIO_FLAG_RXOVERR) != false)
  {
    sdio_flag_clear(SDIO_FLAG_RXOVERR);
    errorstatus = SD_RX_OVERRUN;
    return(errorstatus);
  }
  else if (sdio_flag_get(SDIO_FLAG_STBITERR) != false)
  {
    sdio_flag_clear(SDIO_FLAG_STBITERR);
    errorstatus = SD_START_BIT_ERR;
    return(errorstatus);
  }
  count = SD_DATATIMEOUT;
  while ((sdio_flag_get(SDIO_FLAG_RXDAVL) != false) && (count > 0))
  {
    *tempbuff = sdio_data_read();
    tempbuff++;
    count--;
  }

  /*!< Clear all the static flags */
  sdio_flag_clear(SDIO_STATIC_FLAGS);

#elif defined (SD_DMA_MODE)
    sdio_it_enable(SDIO_FLAG_DCRCFAIL | SDIO_FLAG_DTIMEOUT | SDIO_FLAG_DATAEND | SDIO_FLAG_RXOVERR | SDIO_FLAG_STBITERR);
    sdio_dma_enable();
    SD_LowLevel_DMA_RxConfig((uint32_t *)readbuff, BlockSize);
#endif

  return(errorstatus);
}

/**
  * @brief  Allows to read blocks from a specified address  in a card.  The Data
  *         transfer can be managed by DMA mode or Polling mode.
  * @note   This operation should be followed by two functions to check if the
  *         DMA Controller and SD Card status.
  *          - SD_ReadWaitOperation(): this function insure that the DMA
  *            controller has finished all data transfer.
  *          - SD_GetStatus(): to check that the SD Card has finished the
  *            data transfer and it is ready for data.
  * @param  readbuff: pointer to the buffer that will contain the received data.
  * @param  ReadAddr: Address from where data are to be read.
  * @param  BlockSize: the SD card Data block size. The Block size should be 512.
  * @param  NumberOfBlocks: number of blocks to be read.
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_ReadMultiBlocks(uint8_t *readbuff, uint32_t ReadAddr, uint16_t BlockSize, uint32_t NumberOfBlocks)
{
  SD_Error errorstatus = SD_OK;
  TransferError = SD_OK;
  TransferEnd = 0;
  StopCondition = 1;

  SDIO->dctrl = 0x0;

  if (CardType == SDIO_HIGH_CAPACITY_SD_CARD)
  {
    BlockSize = 512;
    ReadAddr /= 512;
  }

  /*!< Set Block Size for Card */
  SDIO_CmdInitStructure.arg = (uint32_t) BlockSize;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_SET_BLOCKLEN;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdResp1Error(SD_CMD_SET_BLOCKLEN);

  if (SD_OK != errorstatus)
  {
    return(errorstatus);
  }

  SDIO_DataInitStructure.timeout = SD_DATATIMEOUT;
  SDIO_DataInitStructure.length = NumberOfBlocks * BlockSize;
  SDIO_DataInitStructure.block_size = (uint32_t) 9 << 4;
  SDIO_DataInitStructure.direction = SDIO_DIR_TO_SDIO;
  SDIO_DataInitStructure.mode = SDIO_MODE_BLOCK;
  SDIO_DataInitStructure.dpsm_enable = true;
  sdio_data_config(&SDIO_DataInitStructure);

  /*!< Send CMD18 READ_MULT_BLOCK with argument data address */
  SDIO_CmdInitStructure.arg = (uint32_t)ReadAddr;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_READ_MULT_BLOCK;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdResp1Error(SD_CMD_READ_MULT_BLOCK);

  if (errorstatus != SD_OK)
  {
    return(errorstatus);
  }

  sdio_it_enable(SDIO_FLAG_DCRCFAIL | SDIO_FLAG_DTIMEOUT | SDIO_FLAG_DATAEND | SDIO_FLAG_RXOVERR | SDIO_FLAG_STBITERR);
  sdio_dma_enable();
  SD_LowLevel_DMA_RxConfig((uint32_t *)readbuff, (NumberOfBlocks * BlockSize));

  return(errorstatus);
}

/**
  * @brief  This function waits until the SDIO DMA data transfer is finished.
  *         This function should be called after SDIO_ReadMultiBlocks() function
  *         to insure that all data sent by the card are already transferred by
  *         the DMA controller.
  * @param  None.
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_WaitReadOperation(void)
{
  SD_Error errorstatus = SD_OK;
  uint32_t timeout;

  timeout = SD_DATATIMEOUT;

  while ((DMAEndOfTransfer == 0x00) && (TransferEnd == 0) && (TransferError == SD_OK) && (timeout > 0))
  {
    timeout--;
  }

  DMAEndOfTransfer = 0x00;

  timeout = SD_DATATIMEOUT;

  while(((SDIO->sta & SDIO_FLAG_RXACT)) && (timeout > 0))
  {
    timeout--;
  }

  if (StopCondition == 1)
  {
    errorstatus = SD_StopTransfer();
    StopCondition = 0;
  }

  if ((timeout == 0) && (errorstatus == SD_OK))
  {
    errorstatus = SD_DATA_TIMEOUT;
  }

  /*!< Clear all the static flags */
  sdio_flag_clear(SDIO_STATIC_FLAGS);

  if (TransferError != SD_OK)
  {
    return(TransferError);
  }
  else
  {
    return(errorstatus);
  }
}

/**
  * @brief  Allows to write one block starting from a specified address in a card.
  *         The Data transfer can be managed by DMA mode or Polling mode.
  * @note   This operation should be followed by two functions to check if the
  *         DMA Controller and SD Card status.
  *          - SD_ReadWaitOperation(): this function insure that the DMA
  *            controller has finished all data transfer.
  *          - SD_GetStatus(): to check that the SD Card has finished the
  *            data transfer and it is ready for data.
  * @param  writebuff: pointer to the buffer that contain the data to be transferred.
  * @param  WriteAddr: Address from where data are to be read.
  * @param  BlockSize: the SD card Data block size. The Block size should be 512.
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_WriteBlock(uint8_t *writebuff, uint32_t WriteAddr, uint16_t BlockSize)
{
  SD_Error errorstatus = SD_OK;

#if defined (SD_POLLING_MODE)
  uint32_t bytestransferred = 0, count = 0, restwords = 0;
  uint32_t *tempbuff = (uint32_t *)writebuff;
#endif

  TransferError = SD_OK;
  TransferEnd = 0;
  StopCondition = 0;

  SDIO->dctrl = 0x0;


  if (CardType == SDIO_HIGH_CAPACITY_SD_CARD)
  {
    BlockSize = 512;
    WriteAddr /= 512;
  }

  /* Set Block Size for Card */
  SDIO_CmdInitStructure.arg = (uint32_t) BlockSize;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_SET_BLOCKLEN;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdResp1Error(SD_CMD_SET_BLOCKLEN);

  if (SD_OK != errorstatus)
  {
    return(errorstatus);
  }

  /*!< Send CMD24 WRITE_SINGLE_BLOCK */
  SDIO_CmdInitStructure.arg = WriteAddr;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_WRITE_SINGLE_BLOCK;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdResp1Error(SD_CMD_WRITE_SINGLE_BLOCK);

  if (errorstatus != SD_OK)
  {
    return(errorstatus);
  }

  SDIO_DataInitStructure.timeout = SD_DATATIMEOUT;
  SDIO_DataInitStructure.length = BlockSize;
  SDIO_DataInitStructure.block_size = (uint32_t) 9 << 4;
  SDIO_DataInitStructure.direction = SDIO_DIR_TO_CARD;
  SDIO_DataInitStructure.mode = SDIO_MODE_BLOCK;
  SDIO_DataInitStructure.dpsm_enable = true;
  sdio_data_config(&SDIO_DataInitStructure);

  /*!< In case of single data block transfer no need of stop command at all */
#if defined (SD_POLLING_MODE)
  while (!(SDIO->sta & (SDIO_FLAG_DBCKEND | SDIO_FLAG_TXUNDERR | SDIO_FLAG_DCRCFAIL | SDIO_FLAG_DTIMEOUT | SDIO_FLAG_STBITERR)))
  {
    if (sdio_flag_get(SDIO_FLAG_TXFIFOHE) != false)
    {
      if ((512 - bytestransferred) < 32)
      {
        restwords = ((512 - bytestransferred) % 4 == 0) ? ((512 - bytestransferred) / 4) : (( 512 -  bytestransferred) / 4 + 1);
        for (count = 0; count < restwords; count++, tempbuff++, bytestransferred += 4)
        {
          sdio_data_write()*tempbuff);
        }
      }
      else
      {
        for (count = 0; count < 8; count++)
        {
          sdio_data_write()*(tempbuff + count));
        }
        tempbuff += 8;
        bytestransferred += 32;
      }
    }
  }
  if (sdio_flag_get(SDIO_FLAG_DTIMEOUT) != false)
  {
    sdio_flag_clear(SDIO_FLAG_DTIMEOUT);
    errorstatus = SD_DATA_TIMEOUT;
    return(errorstatus);
  }
  else if (sdio_flag_get(SDIO_FLAG_DCRCFAIL) != false)
  {
    sdio_flag_clear(SDIO_FLAG_DCRCFAIL);
    errorstatus = SD_DATA_CRC_FAIL;
    return(errorstatus);
  }
  else if (sdio_flag_get(SDIO_FLAG_TXUNDERR) != false)
  {
    sdio_flag_clear(SDIO_FLAG_TXUNDERR);
    errorstatus = SD_TX_UNDERRUN;
    return(errorstatus);
  }
  else if (sdio_flag_get(SDIO_FLAG_STBITERR) != false)
  {
    sdio_flag_clear(SDIO_FLAG_STBITERR);
    errorstatus = SD_START_BIT_ERR;
    return(errorstatus);
  }
#elif defined (SD_DMA_MODE)
  sdio_it_enable(SDIO_FLAG_DCRCFAIL | SDIO_FLAG_DTIMEOUT | SDIO_FLAG_DATAEND | SDIO_FLAG_RXOVERR | SDIO_FLAG_STBITERR);
  SD_LowLevel_DMA_TxConfig((uint32_t *)writebuff, BlockSize);
  sdio_dma_enable();
#endif

  return(errorstatus);
}

/**
  * @brief  Allows to write blocks starting from a specified address in a card.
  *         The Data transfer can be managed by DMA mode only.
  * @note   This operation should be followed by two functions to check if the
  *         DMA Controller and SD Card status.
  *          - SD_ReadWaitOperation(): this function insure that the DMA
  *            controller has finished all data transfer.
  *          - SD_GetStatus(): to check that the SD Card has finished the
  *            data transfer and it is ready for data.
  * @param  WriteAddr: Address from where data are to be read.
  * @param  writebuff: pointer to the buffer that contain the data to be transferred.
  * @param  BlockSize: the SD card Data block size. The Block size should be 512.
  * @param  NumberOfBlocks: number of blocks to be written.
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_WriteMultiBlocks(uint8_t *writebuff, uint32_t WriteAddr, uint16_t BlockSize, uint32_t NumberOfBlocks)
{
  SD_Error errorstatus = SD_OK;

  TransferError = SD_OK;
  TransferEnd = 0;
  StopCondition = 1;

  SDIO->dctrl = 0x0;

  if (CardType == SDIO_HIGH_CAPACITY_SD_CARD)
  {
    BlockSize = 512;
    WriteAddr /= 512;
  }

  /* Set Block Size for Card */
  SDIO_CmdInitStructure.arg = (uint32_t) BlockSize;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_SET_BLOCKLEN;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdResp1Error(SD_CMD_SET_BLOCKLEN);

  if (SD_OK != errorstatus)
  {
    return(errorstatus);
  }

  /*!< To improve performance */
  SDIO_CmdInitStructure.arg = (uint32_t) (RCA << 16);
  SDIO_CmdInitStructure.cmd_index = SD_CMD_APP_CMD;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);


  errorstatus = CmdResp1Error(SD_CMD_APP_CMD);

  if (errorstatus != SD_OK)
  {
    return(errorstatus);
  }
  /*!< To improve performance */
  SDIO_CmdInitStructure.arg = (uint32_t)NumberOfBlocks;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_SET_BLOCK_COUNT;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdResp1Error(SD_CMD_SET_BLOCK_COUNT);

  if (errorstatus != SD_OK)
  {
    return(errorstatus);
  }


  /*!< Send CMD25 WRITE_MULT_BLOCK with argument data address */
  SDIO_CmdInitStructure.arg = (uint32_t)WriteAddr;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_WRITE_MULT_BLOCK;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdResp1Error(SD_CMD_WRITE_MULT_BLOCK);

  if (SD_OK != errorstatus)
  {
    return(errorstatus);
  }

  SDIO_DataInitStructure.timeout = SD_DATATIMEOUT;
  SDIO_DataInitStructure.length = NumberOfBlocks * BlockSize;
  SDIO_DataInitStructure.block_size = (uint32_t) 9 << 4;
  SDIO_DataInitStructure.direction = SDIO_DIR_TO_CARD;
  SDIO_DataInitStructure.mode = SDIO_MODE_BLOCK;
  SDIO_DataInitStructure.dpsm_enable = true;
  sdio_data_config(&SDIO_DataInitStructure);

  sdio_it_enable(SDIO_FLAG_DCRCFAIL | SDIO_FLAG_DTIMEOUT | SDIO_FLAG_DATAEND | SDIO_FLAG_RXOVERR | SDIO_FLAG_STBITERR);
  sdio_dma_enable();
  SD_LowLevel_DMA_TxConfig((uint32_t *)writebuff, (NumberOfBlocks * BlockSize));

  return(errorstatus);
}

/**
  * @brief  This function waits until the SDIO DMA data transfer is finished.
  *         This function should be called after SDIO_WriteBlock() and
  *         SDIO_WriteMultiBlocks() function to insure that all data sent by the
  *         card are already transferred by the DMA controller.
  * @param  None.
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_WaitWriteOperation(void)
{
  SD_Error errorstatus = SD_OK;
  uint32_t timeout;

  timeout = SD_DATATIMEOUT;

  while ((DMAEndOfTransfer == 0x00) && (TransferEnd == 0) && (TransferError == SD_OK) && (timeout > 0))
  {
    timeout--;
  }

  DMAEndOfTransfer = 0x00;

  timeout = SD_DATATIMEOUT;

  while(((SDIO->sta & SDIO_FLAG_TXACT)) && (timeout > 0))
  {
    timeout--;
  }

  if (StopCondition == 1)
  {
    errorstatus = SD_StopTransfer();
    StopCondition = 0;
  }

  if ((timeout == 0) && (errorstatus == SD_OK))
  {
    errorstatus = SD_DATA_TIMEOUT;
  }

  /*!< Clear all the static flags */
  sdio_flag_clear(SDIO_STATIC_FLAGS);

  if (TransferError != SD_OK)
  {
    return(TransferError);
  }
  else
  {
    return(errorstatus);
  }
}

/**
  * @brief  Gets the cuurent data transfer state.
  * @param  None
  * @retval SDTransferState: Data Transfer state.
  *   This value can be:
  *        - SD_TRANSFER_OK: No data transfer is acting
  *        - SD_TRANSFER_BUSY: Data transfer is acting
  */
SDTransferState SD_GetTransferState(void)
{
  if (SDIO->sta & (SDIO_FLAG_TXACT | SDIO_FLAG_RXACT))
  {
    return(SD_TRANSFER_BUSY);
  }
  else
  {
    return(SD_TRANSFER_OK);
  }
}

/**
  * @brief  Aborts an ongoing data transfer.
  * @param  None
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_StopTransfer(void)
{
  SD_Error errorstatus = SD_OK;

  /*!< Send CMD12 STOP_TRANSMISSION  */
  SDIO_CmdInitStructure.arg = 0x0;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_STOP_TRANSMISSION;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdResp1Error(SD_CMD_STOP_TRANSMISSION);

  return(errorstatus);
}

/**
  * @brief  Allows to erase memory area specified for the given card.
  * @param  startaddr: the start address.
  * @param  endaddr: the end address.
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_Erase(uint32_t startaddr, uint32_t endaddr)
{
  SD_Error errorstatus = SD_OK;
  uint32_t delay = 0;
  __IO uint32_t maxdelay = 0;
  uint8_t cardstate = 0;

  /*!< Check if the card coomnd class supports erase command */
  if (((CSD_Tab[1] >> 20) & SD_CCCC_ERASE) == 0)
  {
    errorstatus = SD_REQUEST_NOT_APPLICABLE;
    return(errorstatus);
  }

  maxdelay = 120000 / ((SDIO->clkcr & 0xFF) + 2);

  if (sdio_resp_get(SDIO_RESP_REG1) & SD_CARD_LOCKED)
  {
    errorstatus = SD_LOCK_UNLOCK_FAILED;
    return(errorstatus);
  }

  if (CardType == SDIO_HIGH_CAPACITY_SD_CARD)
  {
    startaddr /= 512;
    endaddr /= 512;
  }

  /*!< According to sd-card spec 1.0 ERASE_GROUP_START (CMD32) and erase_group_end(CMD33) */
  if ((SDIO_STD_CAPACITY_SD_CARD_V1_1 == CardType) || (SDIO_STD_CAPACITY_SD_CARD_V2_0 == CardType) || (SDIO_HIGH_CAPACITY_SD_CARD == CardType))
  {
    /*!< Send CMD32 SD_ERASE_GRP_START with argument as addr  */
    SDIO_CmdInitStructure.arg = startaddr;
    SDIO_CmdInitStructure.cmd_index = SD_CMD_SD_ERASE_GRP_START;
    SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
    SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
    SDIO_CmdInitStructure.cpsm_enable = true;
    sdio_cmd_send(&SDIO_CmdInitStructure);

    errorstatus = CmdResp1Error(SD_CMD_SD_ERASE_GRP_START);
    if (errorstatus != SD_OK)
    {
      return(errorstatus);
    }

    /*!< Send CMD33 SD_ERASE_GRP_END with argument as addr  */
    SDIO_CmdInitStructure.arg = endaddr;
    SDIO_CmdInitStructure.cmd_index = SD_CMD_SD_ERASE_GRP_END;
    SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
    SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
    SDIO_CmdInitStructure.cpsm_enable = true;
    sdio_cmd_send(&SDIO_CmdInitStructure);

    errorstatus = CmdResp1Error(SD_CMD_SD_ERASE_GRP_END);
    if (errorstatus != SD_OK)
    {
      return(errorstatus);
    }
  }

  /*!< Send CMD38 ERASE */
  SDIO_CmdInitStructure.arg = 0;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_ERASE;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdResp1Error(SD_CMD_ERASE);

  if (errorstatus != SD_OK)
  {
    return(errorstatus);
  }

  for (delay = 0; delay < maxdelay; delay++)
  {}

  /*!< Wait till the card is in programming state */
  errorstatus = IsCardProgramming(&cardstate);
  delay = SD_DATATIMEOUT;
  while ((delay > 0) && (errorstatus == SD_OK) && ((SD_CARD_PROGRAMMING == cardstate) || (SD_CARD_RECEIVING == cardstate)))
  {
    errorstatus = IsCardProgramming(&cardstate);
    delay--;
  }

  return(errorstatus);
}

/**
  * @brief  Returns the current card's status.
  * @param  pcardstatus: pointer to the buffer that will contain the SD card
  *         status (Card Status register).
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_SendStatus(uint32_t *pcardstatus)
{
  SD_Error errorstatus = SD_OK;

  if (pcardstatus == NULL)
  {
    errorstatus = SD_INVALID_PARAMETER;
    return(errorstatus);
  }

  SDIO_CmdInitStructure.arg = (uint32_t) RCA << 16;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_SEND_STATUS;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdResp1Error(SD_CMD_SEND_STATUS);

  if (errorstatus != SD_OK)
  {
    return(errorstatus);
  }

  *pcardstatus = sdio_resp_get(SDIO_RESP_REG1);

  return(errorstatus);
}

/**
  * @brief  Returns the current SD card's status.
  * @param  psdstatus: pointer to the buffer that will contain the SD card status
  *         (SD Status register).
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_SendSDStatus(uint32_t *psdstatus)
{
  SD_Error errorstatus = SD_OK;
  uint32_t count = 0;

  if (sdio_resp_get(SDIO_RESP_REG1) & SD_CARD_LOCKED)
  {
    errorstatus = SD_LOCK_UNLOCK_FAILED;
    return(errorstatus);
  }

  /*!< Set block size for card if it is not equal to current block size for card. */
  SDIO_CmdInitStructure.arg = 64;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_SET_BLOCKLEN;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdResp1Error(SD_CMD_SET_BLOCKLEN);

  if (errorstatus != SD_OK)
  {
    return(errorstatus);
  }

  /*!< CMD55 */
  SDIO_CmdInitStructure.arg = (uint32_t) RCA << 16;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_APP_CMD;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);
  errorstatus = CmdResp1Error(SD_CMD_APP_CMD);

  if (errorstatus != SD_OK)
  {
    return(errorstatus);
  }

  SDIO_DataInitStructure.timeout = SD_DATATIMEOUT;
  SDIO_DataInitStructure.length = 64;
  SDIO_DataInitStructure.block_size = SDIO_DATABLOCK_SIZE_64B;
  SDIO_DataInitStructure.direction = SDIO_DIR_TO_SDIO;
  SDIO_DataInitStructure.mode = SDIO_MODE_BLOCK;
  SDIO_DataInitStructure.dpsm_enable = true;
  sdio_data_config(&SDIO_DataInitStructure);

  /*!< Send ACMD13 SD_APP_STAUS  with argument as card's RCA.*/
  SDIO_CmdInitStructure.arg = 0;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_SD_APP_STAUS;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);
  errorstatus = CmdResp1Error(SD_CMD_SD_APP_STAUS);

  if (errorstatus != SD_OK)
  {
    return(errorstatus);
  }

  while (!(SDIO->sta &(SDIO_FLAG_RXOVERR | SDIO_FLAG_DCRCFAIL | SDIO_FLAG_DTIMEOUT | SDIO_FLAG_DBCKEND | SDIO_FLAG_STBITERR)))
  {
    if (sdio_flag_get(SDIO_FLAG_RXFIFOHF) != false)
    {
      for (count = 0; count < 8; count++)
      {
        *(psdstatus + count) = sdio_data_read();
      }
      psdstatus += 8;
    }
  }

  if (sdio_flag_get(SDIO_FLAG_DTIMEOUT) != false)
  {
    sdio_flag_clear(SDIO_FLAG_DTIMEOUT);
    errorstatus = SD_DATA_TIMEOUT;
    return(errorstatus);
  }
  else if (sdio_flag_get(SDIO_FLAG_DCRCFAIL) != false)
  {
    sdio_flag_clear(SDIO_FLAG_DCRCFAIL);
    errorstatus = SD_DATA_CRC_FAIL;
    return(errorstatus);
  }
  else if (sdio_flag_get(SDIO_FLAG_RXOVERR) != false)
  {
    sdio_flag_clear(SDIO_FLAG_RXOVERR);
    errorstatus = SD_RX_OVERRUN;
    return(errorstatus);
  }
  else if (sdio_flag_get(SDIO_FLAG_STBITERR) != false)
  {
    sdio_flag_clear(SDIO_FLAG_STBITERR);
    errorstatus = SD_START_BIT_ERR;
    return(errorstatus);
  }

  count = SD_DATATIMEOUT;
  while ((sdio_flag_get(SDIO_FLAG_RXDAVL) != false) && (count > 0))
  {
    *psdstatus = sdio_data_read();
    psdstatus++;
    count--;
  }
  /*!< Clear all the static status flags*/
  sdio_flag_clear(SDIO_STATIC_FLAGS);

  return(errorstatus);
}

/**
  * @brief  Allows to process all the interrupts that are high.
  * @param  None
  * @retval SD_Error: SD Card Error code.
  */
SD_Error SD_ProcessIRQSrc(void)
{
  if (sdio_flag_get(SDIO_FLAG_DATAEND) != false)
  {
    TransferError = SD_OK;
    sdio_flag_clear(SDIO_FLAG_DATAEND);
    TransferEnd = 1;
  }
  else if (sdio_flag_get(SDIO_FLAG_DCRCFAIL) != false)
  {
    sdio_flag_clear(SDIO_FLAG_DCRCFAIL);
    TransferError = SD_DATA_CRC_FAIL;
  }
  else if (sdio_flag_get(SDIO_FLAG_DTIMEOUT) != false)
  {
    sdio_flag_clear(SDIO_FLAG_DTIMEOUT);
    TransferError = SD_DATA_TIMEOUT;
  }
  else if (sdio_flag_get(SDIO_FLAG_RXOVERR) != false)
  {
    sdio_flag_clear(SDIO_FLAG_RXOVERR);
    TransferError = SD_RX_OVERRUN;
  }
  else if (sdio_flag_get(SDIO_FLAG_TXUNDERR) != false)
  {
    sdio_flag_clear(SDIO_FLAG_TXUNDERR);
    TransferError = SD_TX_UNDERRUN;
  }
  else if (sdio_flag_get(SDIO_FLAG_STBITERR) != false)
  {
    sdio_flag_clear(SDIO_FLAG_STBITERR);
    TransferError = SD_START_BIT_ERR;
  }

  sdio_it_disable(SDIO_FLAG_DCRCFAIL | SDIO_FLAG_DTIMEOUT | SDIO_FLAG_DATAEND |
                SDIO_FLAG_TXFIFOHE | SDIO_FLAG_RXFIFOHF | SDIO_FLAG_TXUNDERR |
                SDIO_FLAG_RXOVERR | SDIO_FLAG_STBITERR);
  return(TransferError);
}

/**
  * @brief  This function waits until the SDIO DMA data transfer is finished.
  * @param  None.
  * @retval None.
  */
void SD_ProcessDMAIRQ(void)
{
  if (dma_flag_get(SD_SDIO_DMA_STREAM, SD_SDIO_DMA_FLAG_TCIF))
  {
    DMAEndOfTransfer = 0x01;
    dma_flag_clear(SD_SDIO_DMA_STREAM, SD_SDIO_DMA_FLAG_TCIF|SD_SDIO_DMA_FLAG_FEIF);
  }
}

/**
  * @brief  Checks for error conditions for CMD0.
  * @param  None
  * @retval SD_Error: SD Card Error code.
  */
static SD_Error CmdError(void)
{
  SD_Error errorstatus = SD_OK;
  uint32_t timeout;

  timeout = SDIO_CMD0TIMEOUT; /*!< 10000 */

  while ((timeout > 0) && (sdio_flag_get(SDIO_FLAG_CMDSENT) == false))
  {
    timeout--;
  }

  if (timeout == 0)
  {
    errorstatus = SD_CMD_RSP_TIMEOUT;
    return(errorstatus);
  }

  /*!< Clear all the static flags */
  sdio_flag_clear(SDIO_STATIC_FLAGS);

  return(errorstatus);
}

/**
  * @brief  Checks for error conditions for R7 response.
  * @param  None
  * @retval SD_Error: SD Card Error code.
  */
static SD_Error CmdResp7Error(void)
{
  SD_Error errorstatus = SD_OK;
  uint32_t status;
  uint32_t timeout = SDIO_CMD0TIMEOUT;

  status = SDIO->sta;

  while (!(status & (SDIO_FLAG_CCRCFAIL | SDIO_FLAG_CMDREND | SDIO_FLAG_CTIMEOUT)) && (timeout > 0))
  {
    timeout--;
    status = SDIO->sta;
  }

  if ((timeout == 0) || (status & SDIO_FLAG_CTIMEOUT))
  {
    /*!< Card is not V2.0 complient or card does not support the set voltage range */
    errorstatus = SD_CMD_RSP_TIMEOUT;
    sdio_flag_clear(SDIO_FLAG_CTIMEOUT);
    return(errorstatus);
  }

  if (status & SDIO_FLAG_CMDREND)
  {
    /*!< Card is SD V2.0 compliant */
    errorstatus = SD_OK;
    sdio_flag_clear(SDIO_FLAG_CMDREND);
    return(errorstatus);
  }
  return(errorstatus);
}

/**
  * @brief  Checks for error conditions for R1 response.
  * @param  cmd: The sent command index.
  * @retval SD_Error: SD Card Error code.
  */
static SD_Error CmdResp1Error(uint8_t cmd)
{
  SD_Error errorstatus = SD_OK;
  uint32_t status;
  uint32_t response_r1;

  status = SDIO->sta;

  while (!(status & (SDIO_FLAG_CCRCFAIL | SDIO_FLAG_CMDREND | SDIO_FLAG_CTIMEOUT)))
  {
    status = SDIO->sta;
  }

  if (status & SDIO_FLAG_CTIMEOUT)
  {
    errorstatus = SD_CMD_RSP_TIMEOUT;
    sdio_flag_clear(SDIO_FLAG_CTIMEOUT);
    return(errorstatus);
  }
  else if (status & SDIO_FLAG_CCRCFAIL)
  {
    errorstatus = SD_CMD_CRC_FAIL;
    sdio_flag_clear(SDIO_FLAG_CCRCFAIL);
    return(errorstatus);
  }

  /*!< Check response received is of desired command */
  if (sdio_cmd_resp_get() != cmd)
  {
    errorstatus = SD_ILLEGAL_CMD;
    return(errorstatus);
  }

  /*!< Clear all the static flags */
  sdio_flag_clear(SDIO_STATIC_FLAGS);

  /*!< We have received response, retrieve it for analysis  */
  response_r1 = sdio_resp_get(SDIO_RESP_REG1);

  if ((response_r1 & SD_OCR_ERRORBITS) == SD_ALLZERO)
  {
    return(errorstatus);
  }

  if (response_r1 & SD_OCR_ADDR_OUT_OF_RANGE)
  {
    return(SD_ADDR_OUT_OF_RANGE);
  }

  if (response_r1 & SD_OCR_ADDR_MISALIGNED)
  {
    return(SD_ADDR_MISALIGNED);
  }

  if (response_r1 & SD_OCR_BLOCK_LEN_ERR)
  {
    return(SD_BLOCK_LEN_ERR);
  }

  if (response_r1 & SD_OCR_ERASE_SEQ_ERR)
  {
    return(SD_ERASE_SEQ_ERR);
  }

  if (response_r1 & SD_OCR_BAD_ERASE_PARAM)
  {
    return(SD_BAD_ERASE_PARAM);
  }

  if (response_r1 & SD_OCR_WRITE_PROT_VIOLATION)
  {
    return(SD_WRITE_PROT_VIOLATION);
  }

  if (response_r1 & SD_OCR_LOCK_UNLOCK_FAILED)
  {
    return(SD_LOCK_UNLOCK_FAILED);
  }

  if (response_r1 & SD_OCR_COM_CRC_FAILED)
  {
    return(SD_COM_CRC_FAILED);
  }

  if (response_r1 & SD_OCR_ILLEGAL_CMD)
  {
    return(SD_ILLEGAL_CMD);
  }

  if (response_r1 & SD_OCR_CARD_ECC_FAILED)
  {
    return(SD_CARD_ECC_FAILED);
  }

  if (response_r1 & SD_OCR_CC_ERROR)
  {
    return(SD_CC_ERROR);
  }

  if (response_r1 & SD_OCR_GENERAL_UNKNOWN_ERROR)
  {
    return(SD_GENERAL_UNKNOWN_ERROR);
  }

  if (response_r1 & SD_OCR_STREAM_READ_UNDERRUN)
  {
    return(SD_STREAM_READ_UNDERRUN);
  }

  if (response_r1 & SD_OCR_STREAM_WRITE_OVERRUN)
  {
    return(SD_STREAM_WRITE_OVERRUN);
  }

  if (response_r1 & SD_OCR_CID_CSD_OVERWRIETE)
  {
    return(SD_CID_CSD_OVERWRITE);
  }

  if (response_r1 & SD_OCR_WP_ERASE_SKIP)
  {
    return(SD_WP_ERASE_SKIP);
  }

  if (response_r1 & SD_OCR_CARD_ECC_DISABLED)
  {
    return(SD_CARD_ECC_DISABLED);
  }

  if (response_r1 & SD_OCR_ERASE_RESET)
  {
    return(SD_ERASE_RESET);
  }

  if (response_r1 & SD_OCR_AKE_SEQ_ERROR)
  {
    return(SD_AKE_SEQ_ERROR);
  }
  return(errorstatus);
}

/**
  * @brief  Checks for error conditions for R3 (OCR) response.
  * @param  None
  * @retval SD_Error: SD Card Error code.
  */
static SD_Error CmdResp3Error(void)
{
  SD_Error errorstatus = SD_OK;
  uint32_t status;

  status = SDIO->sta;

  while (!(status & (SDIO_FLAG_CCRCFAIL | SDIO_FLAG_CMDREND | SDIO_FLAG_CTIMEOUT)))
  {
    status = SDIO->sta;
  }

  if (status & SDIO_FLAG_CTIMEOUT)
  {
    errorstatus = SD_CMD_RSP_TIMEOUT;
    sdio_flag_clear(SDIO_FLAG_CTIMEOUT);
    return(errorstatus);
  }
  /*!< Clear all the static flags */
  sdio_flag_clear(SDIO_STATIC_FLAGS);
  return(errorstatus);
}

/**
  * @brief  Checks for error conditions for R2 (CID or CSD) response.
  * @param  None
  * @retval SD_Error: SD Card Error code.
  */
static SD_Error CmdResp2Error(void)
{
  SD_Error errorstatus = SD_OK;
  uint32_t status;

  status = SDIO->sta;

  while (!(status & (SDIO_FLAG_CCRCFAIL | SDIO_FLAG_CTIMEOUT | SDIO_FLAG_CMDREND)))
  {
    status = SDIO->sta;
  }

  if (status & SDIO_FLAG_CTIMEOUT)
  {
    errorstatus = SD_CMD_RSP_TIMEOUT;
    sdio_flag_clear(SDIO_FLAG_CTIMEOUT);
    return(errorstatus);
  }
  else if (status & SDIO_FLAG_CCRCFAIL)
  {
    errorstatus = SD_CMD_CRC_FAIL;
    sdio_flag_clear(SDIO_FLAG_CCRCFAIL);
    return(errorstatus);
  }

  /*!< Clear all the static flags */
  sdio_flag_clear(SDIO_STATIC_FLAGS);

  return(errorstatus);
}

/**
  * @brief  Checks for error conditions for R6 (RCA) response.
  * @param  cmd: The sent command index.
  * @param  prca: pointer to the variable that will contain the SD card relative
  *         address RCA.
  * @retval SD_Error: SD Card Error code.
  */
static SD_Error CmdResp6Error(uint8_t cmd, uint16_t *prca)
{
  SD_Error errorstatus = SD_OK;
  uint32_t status;
  uint32_t response_r1;

  status = SDIO->sta;

  while (!(status & (SDIO_FLAG_CCRCFAIL | SDIO_FLAG_CTIMEOUT | SDIO_FLAG_CMDREND)))
  {
    status = SDIO->sta;
  }

  if (status & SDIO_FLAG_CTIMEOUT)
  {
    errorstatus = SD_CMD_RSP_TIMEOUT;
    sdio_flag_clear(SDIO_FLAG_CTIMEOUT);
    return(errorstatus);
  }
  else if (status & SDIO_FLAG_CCRCFAIL)
  {
    errorstatus = SD_CMD_CRC_FAIL;
    sdio_flag_clear(SDIO_FLAG_CCRCFAIL);
    return(errorstatus);
  }

  /*!< Check response received is of desired command */
  if (sdio_cmd_resp_get() != cmd)
  {
    errorstatus = SD_ILLEGAL_CMD;
    return(errorstatus);
  }

  /*!< Clear all the static flags */
  sdio_flag_clear(SDIO_STATIC_FLAGS);

  /*!< We have received response, retrieve it.  */
  response_r1 = sdio_resp_get(SDIO_RESP_REG1);

  if (SD_ALLZERO == (response_r1 & (SD_R6_GENERAL_UNKNOWN_ERROR | SD_R6_ILLEGAL_CMD | SD_R6_COM_CRC_FAILED)))
  {
    *prca = (uint16_t) (response_r1 >> 16);
    return(errorstatus);
  }

  if (response_r1 & SD_R6_GENERAL_UNKNOWN_ERROR)
  {
    return(SD_GENERAL_UNKNOWN_ERROR);
  }

  if (response_r1 & SD_R6_ILLEGAL_CMD)
  {
    return(SD_ILLEGAL_CMD);
  }

  if (response_r1 & SD_R6_COM_CRC_FAILED)
  {
    return(SD_COM_CRC_FAILED);
  }

  return(errorstatus);
}

/**
  * @brief  Enables or disables the SDIO wide bus mode.
  * @param  NewState: new state of the SDIO wide bus mode.
  *   This parameter can be: true or false.
  * @retval SD_Error: SD Card Error code.
  */
static SD_Error SDEnWideBus(bool NewState)
{
  SD_Error errorstatus = SD_OK;

  uint32_t scr[2] = {0, 0};

  if (sdio_resp_get(SDIO_RESP_REG1) & SD_CARD_LOCKED)
  {
    errorstatus = SD_LOCK_UNLOCK_FAILED;
    return(errorstatus);
  }

  /*!< Get SCR Register */
  errorstatus = FindSCR(RCA, scr);

  if (errorstatus != SD_OK)
  {
    return(errorstatus);
  }

  /*!< If wide bus operation to be enabled */
  if (NewState == true)
  {
    /*!< If requested card supports wide bus operation */
    if ((scr[1] & SD_WIDE_BUS_SUPPORT) != SD_ALLZERO)
    {
      /*!< Send CMD55 APP_CMD with argument as card's RCA.*/
      SDIO_CmdInitStructure.arg = (uint32_t) RCA << 16;
      SDIO_CmdInitStructure.cmd_index = SD_CMD_APP_CMD;
      SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
      SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
      SDIO_CmdInitStructure.cpsm_enable = true;
      sdio_cmd_send(&SDIO_CmdInitStructure);

      errorstatus = CmdResp1Error(SD_CMD_APP_CMD);

      if (errorstatus != SD_OK)
      {
        return(errorstatus);
      }

      /*!< Send ACMD6 APP_CMD with argument as 2 for wide bus mode */
      SDIO_CmdInitStructure.arg = 0x2;
      SDIO_CmdInitStructure.cmd_index = SD_CMD_APP_SD_SET_BUSWIDTH;
      SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
      SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
      SDIO_CmdInitStructure.cpsm_enable = true;
      sdio_cmd_send(&SDIO_CmdInitStructure);

      errorstatus = CmdResp1Error(SD_CMD_APP_SD_SET_BUSWIDTH);

      if (errorstatus != SD_OK)
      {
        return(errorstatus);
      }
      return(errorstatus);
    }
    else
    {
      errorstatus = SD_REQUEST_NOT_APPLICABLE;
      return(errorstatus);
    }
  }   /*!< If wide bus operation to be disabled */
  else
  {
    /*!< If requested card supports 1 bit mode operation */
    if ((scr[1] & SD_SINGLE_BUS_SUPPORT) != SD_ALLZERO)
    {
      /*!< Send CMD55 APP_CMD with argument as card's RCA.*/
      SDIO_CmdInitStructure.arg = (uint32_t) RCA << 16;
      SDIO_CmdInitStructure.cmd_index = SD_CMD_APP_CMD;
      SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
      SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
      SDIO_CmdInitStructure.cpsm_enable = true;
      sdio_cmd_send(&SDIO_CmdInitStructure);


      errorstatus = CmdResp1Error(SD_CMD_APP_CMD);

      if (errorstatus != SD_OK)
      {
        return(errorstatus);
      }

      /*!< Send ACMD6 APP_CMD with argument as 2 for wide bus mode */
      SDIO_CmdInitStructure.arg = 0x00;
      SDIO_CmdInitStructure.cmd_index = SD_CMD_APP_SD_SET_BUSWIDTH;
      SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
      SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
      SDIO_CmdInitStructure.cpsm_enable = true;
      sdio_cmd_send(&SDIO_CmdInitStructure);

      errorstatus = CmdResp1Error(SD_CMD_APP_SD_SET_BUSWIDTH);

      if (errorstatus != SD_OK)
      {
        return(errorstatus);
      }

      return(errorstatus);
    }
    else
    {
      errorstatus = SD_REQUEST_NOT_APPLICABLE;
      return(errorstatus);
    }
  }
}

/**
  * @brief  Checks if the SD card is in programming state.
  * @param  pstatus: pointer to the variable that will contain the SD card state.
  * @retval SD_Error: SD Card Error code.
  */
static SD_Error IsCardProgramming(uint8_t *pstatus)
{
  SD_Error errorstatus = SD_OK;
  __IO uint32_t respR1 = 0, status = 0;

  SDIO_CmdInitStructure.arg = (uint32_t) RCA << 16;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_SEND_STATUS;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  status = SDIO->sta;
  while (!(status & (SDIO_FLAG_CCRCFAIL | SDIO_FLAG_CMDREND | SDIO_FLAG_CTIMEOUT)))
  {
    status = SDIO->sta;
  }

  if (status & SDIO_FLAG_CTIMEOUT)
  {
    errorstatus = SD_CMD_RSP_TIMEOUT;
    sdio_flag_clear(SDIO_FLAG_CTIMEOUT);
    return(errorstatus);
  }
  else if (status & SDIO_FLAG_CCRCFAIL)
  {
    errorstatus = SD_CMD_CRC_FAIL;
    sdio_flag_clear(SDIO_FLAG_CCRCFAIL);
    return(errorstatus);
  }

  status = (uint32_t)sdio_cmd_resp_get();

  /*!< Check response received is of desired command */
  if (status != SD_CMD_SEND_STATUS)
  {
    errorstatus = SD_ILLEGAL_CMD;
    return(errorstatus);
  }

  /*!< Clear all the static flags */
  sdio_flag_clear(SDIO_STATIC_FLAGS);


  /*!< We have received response, retrieve it for analysis  */
  respR1 = sdio_resp_get(SDIO_RESP_REG1);

  /*!< Find out card status */
  *pstatus = (uint8_t) ((respR1 >> 9) & 0x0000000F);

  if ((respR1 & SD_OCR_ERRORBITS) == SD_ALLZERO)
  {
    return(errorstatus);
  }

  if (respR1 & SD_OCR_ADDR_OUT_OF_RANGE)
  {
    return(SD_ADDR_OUT_OF_RANGE);
  }

  if (respR1 & SD_OCR_ADDR_MISALIGNED)
  {
    return(SD_ADDR_MISALIGNED);
  }

  if (respR1 & SD_OCR_BLOCK_LEN_ERR)
  {
    return(SD_BLOCK_LEN_ERR);
  }

  if (respR1 & SD_OCR_ERASE_SEQ_ERR)
  {
    return(SD_ERASE_SEQ_ERR);
  }

  if (respR1 & SD_OCR_BAD_ERASE_PARAM)
  {
    return(SD_BAD_ERASE_PARAM);
  }

  if (respR1 & SD_OCR_WRITE_PROT_VIOLATION)
  {
    return(SD_WRITE_PROT_VIOLATION);
  }

  if (respR1 & SD_OCR_LOCK_UNLOCK_FAILED)
  {
    return(SD_LOCK_UNLOCK_FAILED);
  }

  if (respR1 & SD_OCR_COM_CRC_FAILED)
  {
    return(SD_COM_CRC_FAILED);
  }

  if (respR1 & SD_OCR_ILLEGAL_CMD)
  {
    return(SD_ILLEGAL_CMD);
  }

  if (respR1 & SD_OCR_CARD_ECC_FAILED)
  {
    return(SD_CARD_ECC_FAILED);
  }

  if (respR1 & SD_OCR_CC_ERROR)
  {
    return(SD_CC_ERROR);
  }

  if (respR1 & SD_OCR_GENERAL_UNKNOWN_ERROR)
  {
    return(SD_GENERAL_UNKNOWN_ERROR);
  }

  if (respR1 & SD_OCR_STREAM_READ_UNDERRUN)
  {
    return(SD_STREAM_READ_UNDERRUN);
  }

  if (respR1 & SD_OCR_STREAM_WRITE_OVERRUN)
  {
    return(SD_STREAM_WRITE_OVERRUN);
  }

  if (respR1 & SD_OCR_CID_CSD_OVERWRIETE)
  {
    return(SD_CID_CSD_OVERWRITE);
  }

  if (respR1 & SD_OCR_WP_ERASE_SKIP)
  {
    return(SD_WP_ERASE_SKIP);
  }

  if (respR1 & SD_OCR_CARD_ECC_DISABLED)
  {
    return(SD_CARD_ECC_DISABLED);
  }

  if (respR1 & SD_OCR_ERASE_RESET)
  {
    return(SD_ERASE_RESET);
  }

  if (respR1 & SD_OCR_AKE_SEQ_ERROR)
  {
    return(SD_AKE_SEQ_ERROR);
  }

  return(errorstatus);
}

/**
  * @brief  Find the SD card SCR register value.
  * @param  rca: selected card address.
  * @param  pscr: pointer to the buffer that will contain the SCR value.
  * @retval SD_Error: SD Card Error code.
  */
static SD_Error FindSCR(uint16_t rca, uint32_t *pscr)
{
  uint32_t index = 0;
  SD_Error errorstatus = SD_OK;
  uint32_t tempscr[2] = {0, 0};

  /*!< Set Block Size To 8 Bytes */
  /*!< Send CMD55 APP_CMD with argument as card's RCA */
  SDIO_CmdInitStructure.arg = (uint32_t)8;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_SET_BLOCKLEN;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdResp1Error(SD_CMD_SET_BLOCKLEN);

  if (errorstatus != SD_OK)
  {
    return(errorstatus);
  }

  /*!< Send CMD55 APP_CMD with argument as card's RCA */
  SDIO_CmdInitStructure.arg = (uint32_t) RCA << 16;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_APP_CMD;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdResp1Error(SD_CMD_APP_CMD);

  if (errorstatus != SD_OK)
  {
    return(errorstatus);
  }
  SDIO_DataInitStructure.timeout = SD_DATATIMEOUT;
  SDIO_DataInitStructure.length = 8;
  SDIO_DataInitStructure.block_size = SDIO_DATABLOCK_SIZE_8B;
  SDIO_DataInitStructure.direction = SDIO_DIR_TO_SDIO;
  SDIO_DataInitStructure.mode = SDIO_MODE_BLOCK;
  SDIO_DataInitStructure.dpsm_enable = true;
  sdio_data_config(&SDIO_DataInitStructure);


  /*!< Send ACMD51 SD_APP_SEND_SCR with argument as 0 */
  SDIO_CmdInitStructure.arg = 0x0;
  SDIO_CmdInitStructure.cmd_index = SD_CMD_SD_APP_SEND_SCR;
  SDIO_CmdInitStructure.response = SDIO_RESP_SHORT;
  SDIO_CmdInitStructure.wait = SDIO_WAIT_NO;
  SDIO_CmdInitStructure.cpsm_enable = true;
  sdio_cmd_send(&SDIO_CmdInitStructure);

  errorstatus = CmdResp1Error(SD_CMD_SD_APP_SEND_SCR);

  if (errorstatus != SD_OK)
  {
    return(errorstatus);
  }

  while (!(SDIO->sta & (SDIO_FLAG_RXOVERR | SDIO_FLAG_DCRCFAIL | SDIO_FLAG_DTIMEOUT | SDIO_FLAG_DBCKEND | SDIO_FLAG_STBITERR)))
  {
    if (sdio_flag_get(SDIO_FLAG_RXDAVL) != false)
    {
      *(tempscr + index) = sdio_data_read();
      index++;
    }
  }

  if (sdio_flag_get(SDIO_FLAG_DTIMEOUT) != false)
  {
    sdio_flag_clear(SDIO_FLAG_DTIMEOUT);
    errorstatus = SD_DATA_TIMEOUT;
    return(errorstatus);
  }
  else if (sdio_flag_get(SDIO_FLAG_DCRCFAIL) != false)
  {
    sdio_flag_clear(SDIO_FLAG_DCRCFAIL);
    errorstatus = SD_DATA_CRC_FAIL;
    return(errorstatus);
  }
  else if (sdio_flag_get(SDIO_FLAG_RXOVERR) != false)
  {
    sdio_flag_clear(SDIO_FLAG_RXOVERR);
    errorstatus = SD_RX_OVERRUN;
    return(errorstatus);
  }
  else if (sdio_flag_get(SDIO_FLAG_STBITERR) != false)
  {
    sdio_flag_clear(SDIO_FLAG_STBITERR);
    errorstatus = SD_START_BIT_ERR;
    return(errorstatus);
  }

  /*!< Clear all the static flags */
  sdio_flag_clear(SDIO_STATIC_FLAGS);

  *(pscr + 1) = ((tempscr[0] & SD_0TO7BITS) << 24) | ((tempscr[0] & SD_8TO15BITS) << 8) | ((tempscr[0] & SD_16TO23BITS) >> 8) | ((tempscr[0] & SD_24TO31BITS) >> 24);

  *(pscr) = ((tempscr[1] & SD_0TO7BITS) << 24) | ((tempscr[1] & SD_8TO15BITS) << 8) | ((tempscr[1] & SD_16TO23BITS) >> 8) | ((tempscr[1] & SD_24TO31BITS) >> 24);

  return(errorstatus);
}

/**
  * @brief  Converts the number of bytes in power of two and returns the power.
  * @param  NumberOfBytes: number of bytes.
  * @retval None
  */
uint8_t convert_from_bytes_to_power_of_two(uint16_t NumberOfBytes)
{
  uint8_t count = 0;

  while (NumberOfBytes != 1)
  {
    NumberOfBytes >>= 1;
    count++;
  }
  return(count);
}

/*************************************************************************************/

/**
  * @brief  DeInitializes the SDIO interface.
  * @param  None
  * @retval None
  */
void SD_LowLevel_DeInit(void)
{

}

/**
  * @brief  Initializes the SD Card and put it into StandBy State (Ready for
  *         data transfer).
  * @param  None
  * @retval None
  */
void SD_LowLevel_Init(void)
{
	gpio_cfg_t  GPIO_InitStructure;
	
#if BOARD_LQFP64
	rcc_ahb1_clock_enable(RCC_AHB1_GPIOB | RCC_AHB1_GPIOC);

	gpio_af_set(GPIOB, GPIO_PIN_13, GPIO_AF24_SDIO);//CLK
	gpio_af_set(GPIOB, GPIO_PIN_14, GPIO_AF24_SDIO);//CMD
	gpio_af_set(GPIOB, GPIO_PIN_15, GPIO_AF24_SDIO);//D0
	gpio_af_set(GPIOC, GPIO_PIN_6, GPIO_AF24_SDIO);//D1
	gpio_af_set(GPIOC, GPIO_PIN_7, GPIO_AF24_SDIO);//D2
	gpio_af_set(GPIOC, GPIO_PIN_8, GPIO_AF24_SDIO);//D3

	GPIO_InitStructure.pins = GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15;
	GPIO_InitStructure.speed = GPIO_SPEED_FAST;
	GPIO_InitStructure.mode = GPIO_MODE_AF;
	GPIO_InitStructure.otype = GPIO_OTYPE_PP;
	GPIO_InitStructure.pull = GPIO_PULL_NONE;		
	gpio_init(GPIOB, &GPIO_InitStructure);

	GPIO_InitStructure.pins = GPIO_PIN_6|GPIO_PIN_7|GPIO_PIN_8;
	gpio_init(GPIOC, &GPIO_InitStructure);
#endif

#if BOARD_LQFP100
	rcc_ahb1_clock_enable(RCC_AHB1_GPIOA | RCC_AHB1_GPIOB | RCC_AHB1_GPIOC);

	gpio_af_set(GPIOA, GPIO_PIN_7, GPIO_AF23_SDIO);//CLK
	gpio_af_set(GPIOC, GPIO_PIN_4, GPIO_AF23_SDIO);//CMD
	gpio_af_set(GPIOC, GPIO_PIN_5, GPIO_AF23_SDIO);//D0
	gpio_af_set(GPIOB, GPIO_PIN_0, GPIO_AF23_SDIO);//D1
	gpio_af_set(GPIOB, GPIO_PIN_1, GPIO_AF23_SDIO);//D2
	gpio_af_set(GPIOB, GPIO_PIN_2, GPIO_AF23_SDIO);//D3

	GPIO_InitStructure.pins = GPIO_PIN_7;
	GPIO_InitStructure.speed = GPIO_SPEED_FAST;
	GPIO_InitStructure.mode = GPIO_MODE_AF;
	GPIO_InitStructure.otype = GPIO_OTYPE_PP;
	GPIO_InitStructure.pull = GPIO_PULL_NONE;		
	gpio_init(GPIOA, &GPIO_InitStructure);

	GPIO_InitStructure.pins = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2;
	gpio_init(GPIOB, &GPIO_InitStructure);
	
	GPIO_InitStructure.pins = GPIO_PIN_4|GPIO_PIN_5;
	gpio_init(GPIOC, &GPIO_InitStructure);	
#endif
	/* Enable the SDIO APB2 Clock */
	rcc_apb2_clock_enable(RCC_APB2_SDIO);

	/* Enable the DMA2 Clock */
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
  SDDMA_InitStructure.buffer_size = 0;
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
  SDDMA_InitStructure.buffer_size = 0;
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

/*
*********************************************************************************************************
*	函 数 名: SDIO_Interrupts_Config
*	功能说明: 配置SDIO中断
*	形    参:  无
*	返 回 值: 无
*********************************************************************************************************
*/
void SDIO_Interrupts_Config(void)
{
  

  /* Configure the NVIC Preemption Priority Bits */
  nvic_priority_group_set(NVIC_PRIO_GROUP_1);

  nvic_irq_enable(SDIO_IRQn, 0, 0);

#if 1
  nvic_irq_enable(SD_SDIO_DMA_IRQn, 1, 0);
#endif
}


/*
*********************************************************************************************************
*	函 数 名: SDIO_IRQHandler
*	功能说明: SDIO中断
*	形    参:  无
*	返 回 值: 无
*********************************************************************************************************
*/
void SDIO_IRQHandler(void)
{
	/* 处理所有的SDIO中断源 */
	SD_ProcessIRQSrc();
}

/**
  * @brief  This function handles DMA2 Stream3 or DMA2 Stream6 global interrupts
  *         requests.
  * @param  None
  * @retval None
  */
void DMA2_Stream3_IRQHandler(void)
{
  /* Process DMA2 Stream3 or DMA2 Stream6 Interrupt Sources */
  SD_ProcessDMAIRQ();
}


/**
  * @}
  */


