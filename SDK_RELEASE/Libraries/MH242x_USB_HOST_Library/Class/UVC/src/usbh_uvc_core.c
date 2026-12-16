/* Includes ------------------------------------------------------------------*/
#include "usbh_uvc_core.h"
#include "usbh_hcs.h"

/* 字节高低位拆分(主机库不依赖设备库 usbd_def.h 里的定义) */
#ifndef LOBYTE
  #define LOBYTE(x)  ((uint8_t)((x) & 0x00FF))
  #define HIBYTE(x)  ((uint8_t)(((x) & 0xFF00) >>8))
#endif

/** @addtogroup USBH_LIB
* @{
*/

/** @addtogroup USBH_CLASS
* @{
*/

/** @addtogroup USBH_UVC_CLASS
* @{
*/

/** @defgroup USBH_UVC_CORE
  * @brief  USB Host Video Class (UVC) —— 通用主机实现。
  *
  *  通用化设计要点(让它能配大部分摄像头, 不只某一款):
  *    1) 解析描述符时把**所有** VS 格式 + 帧尺寸都记到 formats[]/frames[] 表里(受
  *       UVC_MAX_FORMATS / UVC_MAX_FRAMES 限制)。
  *    2) UVC_PICK_FORMAT: 在所有"装得进 UVC_FRAME_BUF_SIZE"的帧里挑一个最佳:
  *         - 优先 Uncompressed(0x04) 优于 MJPEG(0x06)(用户要求 RGB 优先);
  *         - 同优先级里挑**最小**的分辨率(省带宽, 画面稳);
  *         - 帧率取描述符里的 dwDefaultFrameInterval。
  *    3) 一个都没挑到 -> StatusNotify(3), 不开流(避免缓冲溢出/花屏)。
  *    4) 收流时严格按 frame_capacity 截断, 永不越界写; 帧完成回调把"实际格式枚举"
  *       给应用, 应用据此选 YUY2->RGB / MJPEG 解码 / 直接上屏。
  *
  *  帧缓冲: 双缓冲 uvc_frame_a/b, 各 UVC_FRAME_BUF_SIZE 字节。
  *           后续挂 PSRAM/SDRAM 时把 UVC_FRAME_BUF_SIZE 改大, 类库自动协商更高分辨率。
* @{
*/

/** @defgroup USBH_UVC_CORE_Private_Defines
* @{
*/
/* UVC 1.0 bmHeaderInfo 位定义(与 Linux video.h 一致): FID=bit0, EOF=bit1, EOH=bit7 */
#define UVC_FLAG_EOF             0x02      /* End Of Frame 位 */
#define UVC_FLAG_FID             0x01      /* FrameID 位 */
/**
* @}
*/


/** @defgroup USBH_UVC_CORE_Private_Variables
* @{
*/
USBH_UVC_MachineTypeDef UVC_Machine;
static USBH_UVC_User_cbTypeDef *uvc_user_cb;

/* 收包缓冲(单个 URB) */
USBH_UVC_ALIGN_BEGIN static uint8_t uvc_rx_b_buffer[UVC_RX_BUF_SIZE] USBH_UVC_ALIGN_END;
USBH_UVC_ALIGN_BEGIN static uint8_t uvc_rx_a_buffer[UVC_RX_BUF_SIZE] USBH_UVC_ALIGN_END;
static uint8_t uvc_rx_index;
static struct {
  uint8_t target_frame, old_frame, recovering;
  uint32_t target_interval, old_interval, halt_since;
} uvc_switch;
#define uvc_rx_buf (uvc_rx_index ? uvc_rx_b_buffer : uvc_rx_a_buffer)

#if UVC_FRAME_BUFFER_ENABLED
/* 帧重组缓冲(双缓冲乒乓)——大小由 UVC_FRAME_BUF_SIZE 控制 */
USBH_UVC_ALIGN_BEGIN static uint8_t uvc_frame_a[UVC_FRAME_BUF_SIZE] USBH_UVC_ALIGN_END;
USBH_UVC_ALIGN_BEGIN static uint8_t uvc_frame_b[UVC_FRAME_BUF_SIZE] USBH_UVC_ALIGN_END;
#endif

/* PROBE/COMMIT 收发缓冲(26 字节) */
USBH_UVC_ALIGN_BEGIN static uint8_t uvc_pc_buf[64] USBH_UVC_ALIGN_END;

/**
* @}
*/


/** @defgroup USBH_UVC_CORE_Private_FunctionPrototypes
* @{
*/
static USBH_Status UVC_InterfaceInit (USB_OTG_CORE_HANDLE *pdev, void *phost);
static void        UVC_InterfaceDeInit(USB_OTG_CORE_HANDLE *pdev, void *phost);
static USBH_Status UVC_ClassRequest  (USB_OTG_CORE_HANDLE *pdev, void *phost);
static USBH_Status UVC_Handle        (USB_OTG_CORE_HANDLE *pdev, void *phost);

static void  UVC_ParseDescriptors(USB_OTG_CORE_HANDLE *pdev, void *phost);
static void  UVC_PickBestFrame(void);
static void  UVC_PackPC(uint8_t *buf);
static void  UVC_UnpackPC(const uint8_t *buf);
static USBH_Status UVC_DoProbeCommit(USB_OTG_CORE_HANDLE *pdev, void *phost,
                                     uint8_t cs, uint8_t is_in);
static void  UVC_SwitchFrameBuffer(void);
static void UVC_ApplyFrame(const USBH_UVC_FrameDescTypeDef *frame, uint32_t interval);
static void UVC_RestoreStream(void);
/**
* @}
*/


/** @defgroup USBH_UVC_CORE_Exported_Variables
* @{
*/
USBH_Class_cb_TypeDef UVC_cb =
{
  UVC_InterfaceInit,
  UVC_InterfaceDeInit,
  UVC_ClassRequest,
  UVC_Handle
};
/**
* @}
*/


/** @defgroup USBH_UVC_CORE_Private_Functions
* @{
*/

/**
  * @brief  USBH_UVC_RegisterUserCallback 注册应用回调
  */
void USBH_UVC_RegisterUserCallback(USBH_UVC_User_cbTypeDef *cb)
{
  uvc_user_cb = cb;
}

/**
  * @brief  USBH_UVC_GuidToFmt 把 16 字节 GUID 识别成像素格式枚举
  *         (MJPEG 子类型直接返回 UVC_FMT_MJPEG, 不看 GUID)
  */
USBH_UVC_PixelFmt USBH_UVC_GuidToFmt(const uint8_t *guid, uint8_t subtype)
{
  static const uint8_t guid_yuy2 [16] = {0x59,0x55,0x59,0x32,0x00,0x00,0x10,0x00,0x80,0x00,0x00,0xAA,0x00,0x38,0x9B,0x71};
  static const uint8_t guid_nv12 [16] = {0x4E,0x56,0x31,0x32,0x00,0x00,0x10,0x00,0x80,0x00,0x00,0xAA,0x00,0x38,0x9B,0x71};
  static const uint8_t guid_rgb565[16] = {0x31,0x52,0x47,0x42,0x00,0x00,0x10,0x00,0x80,0x00,0x00,0xAA,0x00,0x38,0x9B,0x71};
  static const uint8_t guid_rgb888[16]= {0x7E,0xEB,0x36,0xE4,0x4E,0x16,0xCE,0x11,0x9C,0xD5,0x44,0x1E,0x4A,0x1E,0x5C,0x1C};
  uint8_t i;

  if (subtype == UVC_VS_FORMAT_MJPEG) return UVC_FMT_MJPEG;
  if (subtype != UVC_VS_FORMAT_UNCOMPRESSED) return UVC_FMT_UNKNOWN;

  /* 比对常见 GUID */
  if (guid) {
    for (i=0;i<16;i++) if (guid[i]!=guid_yuy2[i]) break;
    if (i==16) return UVC_FMT_YUY2;
    for (i=0;i<16;i++) if (guid[i]!=guid_nv12[i]) break;
    if (i==16) return UVC_FMT_NV12;
    for (i=0;i<16;i++) if (guid[i]!=guid_rgb565[i]) break;
    if (i==16) return UVC_FMT_RGB565;
    for (i=0;i<16;i++) if (guid[i]!=guid_rgb888[i]) break;
    if (i==16) return UVC_FMT_RGB888;
  }
  return UVC_FMT_OTHER;
}

/**
  * @brief  UVC_PackPC / UVC_UnpackPC  PROBE/COMMIT 结构体 <-> 26 字节小端缓冲
  */
static void UVC_PackPC(uint8_t *buf)
{
  buf[0]=LOBYTE(UVC_Machine.pc.bmHint); buf[1]=HIBYTE(UVC_Machine.pc.bmHint);
  buf[2]=UVC_Machine.pc.bFormatIndex;   buf[3]=UVC_Machine.pc.bFrameIndex;
  buf[4]=LOBYTE(UVC_Machine.pc.dwFrameInterval);
  buf[5]=HIBYTE(UVC_Machine.pc.dwFrameInterval);
  buf[6]=(uint8_t)((UVC_Machine.pc.dwFrameInterval>>16)&0xFF);
  buf[7]=(uint8_t)((UVC_Machine.pc.dwFrameInterval>>24)&0xFF);
  buf[8]=LOBYTE(UVC_Machine.pc.wKeyFrameRate);  buf[9]=HIBYTE(UVC_Machine.pc.wKeyFrameRate);
  buf[10]=LOBYTE(UVC_Machine.pc.wPFrameRate);   buf[11]=HIBYTE(UVC_Machine.pc.wPFrameRate);
  buf[12]=LOBYTE(UVC_Machine.pc.wCompQuality);  buf[13]=HIBYTE(UVC_Machine.pc.wCompQuality);
  buf[14]=LOBYTE(UVC_Machine.pc.wCompWindowSize);buf[15]=HIBYTE(UVC_Machine.pc.wCompWindowSize);
  buf[16]=LOBYTE(UVC_Machine.pc.wDelay);        buf[17]=HIBYTE(UVC_Machine.pc.wDelay);
  buf[18]=LOBYTE(UVC_Machine.pc.dwMaxVideoFrameSize);
  buf[19]=HIBYTE(UVC_Machine.pc.dwMaxVideoFrameSize);
  buf[20]=(uint8_t)((UVC_Machine.pc.dwMaxVideoFrameSize>>16)&0xFF);
  buf[21]=(uint8_t)((UVC_Machine.pc.dwMaxVideoFrameSize>>24)&0xFF);
  buf[22]=LOBYTE(UVC_Machine.pc.dwMaxPayloadTransferSize);
  buf[23]=HIBYTE(UVC_Machine.pc.dwMaxPayloadTransferSize);
  buf[24]=(uint8_t)((UVC_Machine.pc.dwMaxPayloadTransferSize>>16)&0xFF);
  buf[25]=(uint8_t)((UVC_Machine.pc.dwMaxPayloadTransferSize>>24)&0xFF);
}

static void UVC_UnpackPC(const uint8_t *buf)
{
  UVC_Machine.pc.bmHint     = buf[0] | ((uint16_t)buf[1]<<8);
  UVC_Machine.pc.bFormatIndex = buf[2];
  UVC_Machine.pc.bFrameIndex  = buf[3];
  UVC_Machine.pc.dwFrameInterval = buf[4] | ((uint32_t)buf[5]<<8) |
                                   ((uint32_t)buf[6]<<16) | ((uint32_t)buf[7]<<24);
  UVC_Machine.pc.wKeyFrameRate    = buf[8]  | ((uint16_t)buf[9]<<8);
  UVC_Machine.pc.wPFrameRate      = buf[10] | ((uint16_t)buf[11]<<8);
  UVC_Machine.pc.wCompQuality     = buf[12] | ((uint16_t)buf[13]<<8);
  UVC_Machine.pc.wCompWindowSize  = buf[14] | ((uint16_t)buf[15]<<8);
  UVC_Machine.pc.wDelay           = buf[16] | ((uint16_t)buf[17]<<8);
  UVC_Machine.pc.dwMaxVideoFrameSize = buf[18] | ((uint32_t)buf[19]<<8) |
                                       ((uint32_t)buf[20]<<16) | ((uint32_t)buf[21]<<24);
  UVC_Machine.pc.dwMaxPayloadTransferSize = buf[22] | ((uint32_t)buf[23]<<8) |
                                       ((uint32_t)buf[24]<<16) | ((uint32_t)buf[25]<<24);
}


/* -------------------------------------------------------------------------
 *  UVC_ParseDescriptors  扫描原始 USBH_CfgDesc[], 把全部格式/帧记进表。
 *
 *  框架的 USBH_ParseCfgDesc 只认 Interface(0x04)/Endpoint(0x05), 跳过 0x24/0x25
 *  类描述符, 所以这里自己重扫。表大小受 UVC_MAX_FORMATS / UVC_MAX_FRAMES 限制,
 *  超出的格式/帧忽略(大多数摄像头 ≤4 格式 ≤8 分辨率, 够用)。
 * ------------------------------------------------------------------------- */
static void UVC_ParseDescriptors(USB_OTG_CORE_HANDLE *pdev, void *phost)
{
  USBH_HOST *pphost = (USBH_HOST *)phost;
  uint16_t total = pphost->device_prop.Cfg_Desc.wTotalLength;
  uint16_t off = 0;
  uint8_t  *p = USBH_CfgDesc;
  uint8_t  cur_intf = 0xFF, cur_subcls = 0, cur_alt = 0;
  uint8_t  cur_fmt_idx = 0;     /* 当前正在解析的格式 index(用于把 FRAME 归到 FORMAT) */

  if (total == 0 || total > CFG_DESC_MAX_SIZE) total = CFG_DESC_MAX_SIZE;

  while (off + 2 <= total)
  {
    uint8_t blen = p[off];
    uint8_t btyp = p[off+1];
    if (blen == 0) break;
    if (off + blen > total) break;

    switch (btyp)
    {
    case 0x04:                        /* Interface Descriptor */
      if (blen < 9) break;
      cur_intf   = p[off+2];
      cur_alt    = p[off+3];
      /* USB interface descriptor: off+4=bNumEndpoints, off+5=bInterfaceClass,
         off+6=bInterfaceSubClass. 必须先确认 bInterfaceClass==Video(0x0E),
         再看 bInterfaceSubClass: 0x01=VC, 0x02=VS。 */
      if (p[off+5] == UVC_CLASS_CODE)
        cur_subcls = p[off+6];
      else
        cur_subcls = 0;
      if (cur_subcls == UVC_SUBCLASS_VC) UVC_Machine.info.vc_intf = cur_intf;
      if (cur_subcls == UVC_SUBCLASS_VS) UVC_Machine.info.vs_intf = cur_intf;
      break;

    case 0x05:                        /* Endpoint Descriptor */
      {
        if (blen < 7) break;
        uint8_t  ep   = p[off+2];
        uint8_t  attr = p[off+3];
        uint16_t mps  = p[off+4] | ((uint16_t)p[off+5] << 8);
        /* VC 接口下的中断 EP */
        if (cur_subcls == UVC_SUBCLASS_VC && (attr & 0x03) == 0x03)
        {
          UVC_Machine.info.vc_intr_ep  = ep;
          UVC_Machine.info.vc_intr_mps = mps;
        }
        /* VS 接口 alt!=0 下的等时 EP(视频流 EP)。alt0 是零带宽无 EP。 */
        if (cur_subcls == UVC_SUBCLASS_VS && cur_alt != 0 && (attr & 0x03) == 0x01)
        {
          UVC_Machine.info.vs_iso_ep  = ep;
          UVC_Machine.info.vs_iso_mps = mps & 0x07FFU;
          UVC_Machine.info.vs_iso_transactions = (uint8_t)(1U + ((mps >> 11) & 3U));
        }
      }
      break;

    case 0x24:                        /* Class-Specific Interface */
      {
        uint8_t sub;
        if (blen < 3) break;
        sub = p[off+2];

        if (cur_subcls != UVC_SUBCLASS_VS) break;
        if (sub == UVC_VS_INPUT_HEADER && blen >= 7)
        {
          /* bNumFormats 在偏移 3(UVC 规范); 偏移 4 是 wTotalLength 低字节, 取它会
             导致 num_formats 远超 UVC_MAX_FORMATS, 所有 FORMAT 被跳过, 收流失败 */
          if (UVC_Machine.info.vs_iso_ep == 0) UVC_Machine.info.vs_iso_ep = p[off+6];
        }
        else if (sub == UVC_VS_FORMAT_UNCOMPRESSED || sub == UVC_VS_FORMAT_MJPEG)
        {
          /* 加进格式表(满了就忽略) */
          if (UVC_Machine.info.num_formats < UVC_MAX_FORMATS &&
              ((sub == UVC_VS_FORMAT_UNCOMPRESSED && blen >= 27) ||
               (sub == UVC_VS_FORMAT_MJPEG && blen >= 11)))
          {
            USBH_UVC_FormatDescTypeDef *f = &UVC_Machine.info.formats[UVC_Machine.info.num_formats];
            uint8_t i;
            f->valid  = 1;
            f->index  = p[off+3];
            f->subtype= sub;
            f->num_frames = p[off+4];
            if (sub == UVC_VS_FORMAT_UNCOMPRESSED)
            {
              for (i=0;i<16;i++) f->guid[i] = p[off+5+i];
              f->bpp = p[off+21];
            }
            else { for (i=0;i<16;i++) f->guid[i]=0; f->bpp = 0; }
            cur_fmt_idx = f->index;
            UVC_Machine.info.num_formats++;
          }
        }
        else if (sub == UVC_VS_FRAME_UNCOMPRESSED || sub == UVC_VS_FRAME_MJPEG)
        {
          /* 加进帧表(满了就忽略)。dwMaxVideoFrameBufferSize 在偏移 17..20(小端, UVC 规范) */
          if (UVC_Machine.info.num_frames < UVC_MAX_FRAMES && blen >= 26)
          {
            USBH_UVC_FrameDescTypeDef *fr = &UVC_Machine.info.frames[UVC_Machine.info.num_frames];
            fr->valid         = cur_fmt_idx != 0;
            fr->format_index  = cur_fmt_idx;
            fr->index         = p[off+3];
            fr->width         = p[off+5] | ((uint16_t)p[off+6] << 8);
            fr->height        = p[off+7] | ((uint16_t)p[off+8] << 8);
            fr->max_frame_size= p[off+17] | ((uint32_t)p[off+18]<<8) |
                                ((uint32_t)p[off+19]<<16) | ((uint32_t)p[off+20]<<24);
            /* dwDefaultFrameInterval 在偏移 21..24; bFrameIntervalType 在 25;
               若 type>=2, 后面跟 min/max interval。这里尽量取, 取不到用默认。 */
            if (blen >= 30) {
              fr->default_interval = p[off+21] | ((uint32_t)p[off+22]<<8) |
                                     ((uint32_t)p[off+23]<<16) | ((uint32_t)p[off+24]<<24);
              uint8_t itype = p[off+25];
              if (itype == 0 && blen >= 34) {
                /* 连续范围: 后面是 min/max/step, 各 4 字节 */
                fr->min_interval = p[off+26] | ((uint32_t)p[off+27]<<8) |
                                   ((uint32_t)p[off+28]<<16) | ((uint32_t)p[off+29]<<24);
                fr->max_interval = p[off+30] | ((uint32_t)p[off+31]<<8) |
                                   ((uint32_t)p[off+32]<<16) | ((uint32_t)p[off+33]<<24);
              } else if (itype >= 1 && blen >= 31) {
                /* 离散值: 第一个是 min(也是第一个可选帧率), 取它做 min/max */
                fr->min_interval = p[off+26] | ((uint32_t)p[off+27]<<8) |
                                   ((uint32_t)p[off+28]<<16) | ((uint32_t)p[off+29]<<24);
                fr->max_interval = fr->min_interval;
                {
                  uint8_t j, default_found = 0;
                  for (j = 0; j < itype && 26U + 4U * (j + 1U) <= blen; j++)
                  {
                    uint16_t pos = off + 26U + 4U * j;
                    uint32_t value = p[pos] | ((uint32_t)p[pos+1] << 8) |
                                     ((uint32_t)p[pos+2] << 16) | ((uint32_t)p[pos+3] << 24);
                    if (value == fr->default_interval) default_found = 1;
                    if (value > fr->max_interval) fr->max_interval = value;
                  }

                  if (!default_found) fr->default_interval = fr->min_interval;
                }
              } else {
                fr->min_interval = 333333;  /* 兜底 30fps */
                fr->max_interval = 2000000; /* 5fps */
              }
            } else {
              fr->default_interval = 666667;
              fr->min_interval = 333333;
              fr->max_interval = 2000000;
            }
            /* 帧率兜底 */
            if (fr->default_interval == 0) fr->default_interval = 666667;
            if (fr->min_interval == 0)     fr->min_interval = fr->default_interval;
            if (fr->max_interval == 0)     fr->max_interval = fr->default_interval;
            UVC_Machine.info.num_frames++;
          }
        }
      }
      break;

    default:
      break;
    }
    off += blen;
  }
}


/* -------------------------------------------------------------------------
 *  UVC_PickBestFrame  在所有 frames[] 里挑一个"装得进 UVC_FRAME_BUF_SIZE"的最佳帧。
 *  策略:
 *    1. 过滤掉 max_frame_size > UVC_FRAME_BUF_SIZE 的(装不下)。
 *    2. 优先选 Uncompressed 格式(0x04)的帧(RGB 优先, 用户要求); 同等条件 MJPEG 次之。
 *    3. 同优先级里挑 max_frame_size 最小的(最小分辨率最稳)。
 *    4. 帧率用该帧描述符的 default_interval。
 *  结果写到 info.cur_* 字段, info.picked=1; 一个都没有则 picked=0。
 * ------------------------------------------------------------------------- */
static void UVC_PickBestFrame(void)
{
  uint8_t  fi, best_i = 0xFF;
  uint32_t best_size = 0xFFFFFFFF;
  uint8_t  best_is_uncomp = 0;

  for (fi = 0; fi < UVC_Machine.info.num_frames; fi++)
  {
    USBH_UVC_FrameDescTypeDef *fr = &UVC_Machine.info.frames[fi];
    USBH_UVC_FormatDescTypeDef *fmt = 0;
    uint8_t f;
    uint8_t is_uncomp;

    if (!fr->valid) continue;
    if (fr->max_frame_size > UVC_FRAME_BUF_SIZE) continue;   /* 装不下, 跳过 */

    /* 找这个帧所属格式 */
    for (f=0; f<UVC_Machine.info.num_formats; f++) {
      if (UVC_Machine.info.formats[f].valid &&
          UVC_Machine.info.formats[f].index == fr->format_index) { fmt = &UVC_Machine.info.formats[f]; break; }
    }
    if (!fmt) continue;
    is_uncomp = (fmt->subtype == UVC_VS_FORMAT_UNCOMPRESSED) ? 1 : 0;

    /* 选择逻辑: 优先 Uncompressed; 同优先级里挑最小的 */
    if (!best_is_uncomp && is_uncomp) {
      /* 找到第一个 Uncompressed, 直接取代之前的 MJPEG */
      best_i = fi; best_size = fr->max_frame_size; best_is_uncomp = 1;
    } else if (best_is_uncomp == is_uncomp) {
      /* 同类, 挑最小 */
      if (fr->max_frame_size < best_size) {
        best_i = fi; best_size = fr->max_frame_size;
      }
    }
    /* 不同类且当前已是 uncomp、候选是 mjpeg -> 不取代 */
  }

  if (best_i == 0xFF)
  {
    /* 一个都装不下 */
    UVC_Machine.info.picked = 0;
    return;
  }
  {
    USBH_UVC_FrameDescTypeDef  *fr  = &UVC_Machine.info.frames[best_i];
    USBH_UVC_FormatDescTypeDef *fmt = 0;
    uint8_t f;
    for (f=0; f<UVC_Machine.info.num_formats; f++)
      if (UVC_Machine.info.formats[f].valid &&
          UVC_Machine.info.formats[f].index == fr->format_index) { fmt=&UVC_Machine.info.formats[f]; break; }

    UVC_Machine.info.cur_format_index   = fr->format_index;
    UVC_Machine.info.cur_frame_index    = fr->index;
    UVC_Machine.info.cur_format_subtype = fmt ? fmt->subtype : UVC_VS_FORMAT_UNCOMPRESSED;
    UVC_Machine.info.cur_width          = fr->width;
    UVC_Machine.info.cur_height         = fr->height;
    UVC_Machine.info.cur_frame_size     = fr->max_frame_size;
    UVC_Machine.info.cur_interval       = fr->default_interval;
    UVC_Machine.info.picked             = 1;
  }
}


/**
  * @brief  UVC_SwitchFrameBuffer  切换双缓冲(当前写完的交应用, 启用另一块)
  */
static void UVC_SwitchFrameBuffer(void)
{
#if UVC_FRAME_BUFFER_ENABLED
  if (UVC_Machine.pframe == uvc_frame_a)
  { UVC_Machine.pframe = uvc_frame_b; }
  else
  { UVC_Machine.pframe = uvc_frame_a; }
#endif
  UVC_Machine.frame_len = 0;
}

static void UVC_FinishFrame(USBH_UVC_PixelFmt format)
{
  uint32_t expected = 0;
  uint8_t valid = 0;
  UVC_Machine.last_frame_len = UVC_Machine.frame_len;
  if (format == UVC_FMT_YUY2 || format == UVC_FMT_RGB565)
    expected = (uint32_t)UVC_Machine.info.cur_width * UVC_Machine.info.cur_height * 2U;
  if (!UVC_Machine.frame_bad && UVC_Machine.frame_len &&
      (!expected || UVC_Machine.frame_len == expected))
  {
    UVC_Machine.frames_ok++;
    valid = 1;
    if (uvc_user_cb && uvc_user_cb->FrameValidated) uvc_user_cb->FrameValidated();
#if UVC_FRAME_BUFFER_ENABLED
    if (uvc_user_cb && uvc_user_cb->FrameReady)
      uvc_user_cb->FrameReady(UVC_Machine.pframe, UVC_Machine.frame_len, format,
                             UVC_Machine.info.cur_width, UVC_Machine.info.cur_height);
#endif
  }
  else {
    UVC_Machine.frames_dropped++;
    UVC_Machine.last_bad_frame_len = UVC_Machine.frame_len;
  }
  if (uvc_user_cb && uvc_user_cb->FrameEnded) uvc_user_cb->FrameEnded(valid);
  UVC_SwitchFrameBuffer();
}

static void UVC_ConsumePayload(const uint8_t *data, uint32_t length,
                               USBH_UVC_PixelFmt format)
{
  uint8_t fid, header;
  uint32_t payload;
#if UVC_FRAME_BUFFER_ENABLED
  uint32_t k;
#endif
  if (!length) return;
  if (length < 2 || data[0] < 2 || data[0] > length)
  { UVC_Machine.frame_bad = 1; UVC_Machine.bad_headers++; return; }
  header = data[0];
  fid = data[1] & UVC_FLAG_FID;
  if (UVC_Machine.frame_id == 0xFF)
  {
    UVC_Machine.frame_id = fid;
    UVC_Machine.frame_bad = 1;
    UVC_Machine.frame_closed = 0;
  }
  else if (fid != UVC_Machine.frame_id)
  {
    UVC_Machine.fid_changes++;
    if (!UVC_Machine.frame_closed) UVC_FinishFrame(format);
    UVC_Machine.frame_id = fid;
    UVC_Machine.frame_bad = 0;
    UVC_Machine.frame_closed = 0;
  }
  if (UVC_Machine.frame_closed) return;
  if (data[1] & 0x40) {
    UVC_Machine.frame_bad = 1;
    UVC_Machine.device_error_payloads++;
  }
  payload = length - header;
  if (UVC_Machine.frame_len > UVC_Machine.frame_capacity ||
      payload > UVC_Machine.frame_capacity - UVC_Machine.frame_len)
    UVC_Machine.frame_bad = 1;
  if (!UVC_Machine.frame_bad || !UVC_FRAME_BUFFER_ENABLED)
  {
#if UVC_FRAME_BUFFER_ENABLED
    for (k = 0; k < payload; k++)
      UVC_Machine.pframe[UVC_Machine.frame_len + k] = data[header + k];
#endif
    if (!UVC_Machine.frame_bad && uvc_user_cb && uvc_user_cb->PayloadReady &&
        !uvc_user_cb->PayloadReady(data + header, payload, UVC_Machine.frame_len,
                                  format, UVC_Machine.info.cur_width, UVC_Machine.info.cur_height))
      UVC_Machine.frame_bad = 1;
    UVC_Machine.frame_len += payload;
  }
  if (data[1] & UVC_FLAG_EOF)
  {
    UVC_Machine.eof_count++;
    UVC_FinishFrame(format);
    UVC_Machine.frame_closed = 1;
  }
}

/**
  * @brief  UVC_InterfaceInit  框架完成标准枚举后调用本函数初始化类
  */
static USBH_Status UVC_InterfaceInit(USB_OTG_CORE_HANDLE *pdev, void *phost)
{
  USBH_HOST *pphost = (USBH_HOST *)phost;
  uint8_t *pinfo = (uint8_t*)&UVC_Machine.info;
  uint16_t si;
  /* 清零 info 状态(重新插一次时把上次的格式/帧表残留清掉) */
  for (si=0; si<sizeof(UVC_Machine.info); si++) pinfo[si] = 0;
  UVC_Machine.pc_step = 0;   /* PROBE/COMMIT 步骤从 0 重新开始(重连防残留) */
  uvc_switch.recovering = 0;

  /* 只认 Video 类接口 */
  if (pphost->device_prop.Itf_Desc[0].bInterfaceClass != UVC_CLASS_CODE)
  {
    pphost->usr_cb->DeviceNotSupported();
    return USBH_NOT_SUPPORTED;
  }

  /* 1) 自己重扫原始配置描述符, 把所有格式/帧记进表 */
  UVC_ParseDescriptors(pdev, phost);

  /* 2) 按缓冲大小挑一个可容纳的最佳格式/分辨率 */
  UVC_PickBestFrame();

  if (!UVC_Machine.info.picked || !UVC_Machine.info.vs_iso_ep ||
      !UVC_Machine.info.vs_iso_mps || !UVC_Machine.info.vs_iso_transactions ||
      UVC_Machine.info.vs_iso_transactions > 3 ||
      (uint32_t)UVC_Machine.info.vs_iso_mps * UVC_Machine.info.vs_iso_transactions > UVC_RX_BUF_SIZE)
  {
    UVC_Machine.state = UVC_IDLE;
    if (uvc_user_cb && uvc_user_cb->StatusNotify) uvc_user_cb->StatusNotify(3);
    return USBH_NOT_SUPPORTED;
  }

  /* 3) 分配 + 打开 VC 中断通道(如果有) */
  if (UVC_Machine.info.vc_intr_ep)
  {
    UVC_Machine.hc_intr = USBH_Alloc_Channel(pdev, UVC_Machine.info.vc_intr_ep);
    USBH_Open_Channel(pdev, UVC_Machine.hc_intr,
                      pphost->device_prop.address, pphost->device_prop.speed,
                      EP_TYPE_INTR, UVC_Machine.info.vc_intr_mps);
  }

  /* 4) 分配 + 打开 VS 等时通道(视频流) */
  if (UVC_Machine.info.vs_iso_ep)
  {
    UVC_Machine.hc_iso = USBH_Alloc_Channel(pdev, UVC_Machine.info.vs_iso_ep);
    USBH_Open_Channel(pdev, UVC_Machine.hc_iso,
                      pphost->device_prop.address, pphost->device_prop.speed,
                      EP_TYPE_ISOC, UVC_Machine.info.vs_iso_mps);
  }

  /* 5) 初始化协商默认值 */
  UVC_Machine.pc.bmHint              = 0x0001;   /* hint: dwMaxVideoFrameSize 有效 */
  UVC_Machine.pc.bFormatIndex        = UVC_Machine.info.cur_format_index;
  UVC_Machine.pc.bFrameIndex         = UVC_Machine.info.cur_frame_index;
  UVC_Machine.pc.dwFrameInterval     = UVC_Machine.info.cur_interval ? UVC_Machine.info.cur_interval : 666667;
  UVC_Machine.pc.wKeyFrameRate       = 0;
  UVC_Machine.pc.wPFrameRate         = 0;
  UVC_Machine.pc.wCompQuality        = 0;
  UVC_Machine.pc.wCompWindowSize     = 0;
  UVC_Machine.pc.wDelay              = 0;
  UVC_Machine.pc.dwMaxVideoFrameSize = UVC_Machine.info.cur_frame_size;
  UVC_Machine.pc.dwMaxPayloadTransferSize = (uint32_t)UVC_Machine.info.vs_iso_mps * UVC_Machine.info.vs_iso_transactions;

#if UVC_FRAME_BUFFER_ENABLED
  UVC_Machine.pframe         = uvc_frame_a;
#else
  UVC_Machine.pframe         = 0;
#endif
  UVC_Machine.frame_len      = 0;
  UVC_Machine.frame_capacity = UVC_FRAME_BUF_SIZE;
  UVC_Machine.frame_id       = 0xFF;

  /* 若没挑到可容纳分辨率, 直接报状态不开流(状态机停在 IDLE) */
  UVC_Machine.frame_bad = UVC_Machine.frame_closed = 0;
  UVC_Machine.frames_ok = UVC_Machine.frames_dropped = 0; /* 3=无可容纳分辨率 */
  UVC_Machine.rx_bytes = UVC_Machine.rx_urbs = UVC_Machine.rx_errors = 0;
  UVC_Machine.bad_headers = UVC_Machine.fid_changes = UVC_Machine.eof_count = 0;
  UVC_Machine.last_frame_len = 0;
  UVC_Machine.last_bad_frame_len = UVC_Machine.device_error_payloads = 0;

  /* 接下来框架调 ClassRequest(PROBE/COMMIT) -> Machine(SET_ALT/STREAMING) */
  UVC_Machine.state = UVC_SET_ALT;

  if (uvc_user_cb && uvc_user_cb->StatusNotify) uvc_user_cb->StatusNotify(1);
  return USBH_OK;
}

/**
  * @brief  UVC_InterfaceDeInit  释放通道
  */
static void UVC_InterfaceDeInit(USB_OTG_CORE_HANDLE *pdev, void *phost)
{
  if (UVC_Machine.hc_iso)
  {
    USB_OTG_HC_Halt(pdev, UVC_Machine.hc_iso);
    USBH_Free_Channel(pdev, UVC_Machine.hc_iso);
    UVC_Machine.hc_iso = 0;
  }
  if (UVC_Machine.hc_intr)
  {
    USB_OTG_HC_Halt(pdev, UVC_Machine.hc_intr);
    USBH_Free_Channel(pdev, UVC_Machine.hc_intr);
    UVC_Machine.hc_intr = 0;
  }
  UVC_Machine.state = UVC_IDLE;
  if (uvc_user_cb && uvc_user_cb->StatusNotify) uvc_user_cb->StatusNotify(0);
  uvc_switch.recovering = 0;
}


static USBH_Status UVC_DoProbeCommit(USB_OTG_CORE_HANDLE *pdev, void *phost,
                                     uint8_t cs, uint8_t is_in)
{
  USBH_HOST *pphost = (USBH_HOST *)phost;
  pphost->Control.setup.b.bmRequestType = is_in ? 0xA1 : 0x21;
  pphost->Control.setup.b.bRequest      = (is_in ? UVC_GET_CUR : UVC_SET_CUR);
  pphost->Control.setup.b.wValue.w      = (uint16_t)(cs << 8);
  pphost->Control.setup.b.wIndex.w      = UVC_Machine.info.vs_intf;
  pphost->Control.setup.b.wLength.w     = UVC_PROBE_COMMIT_BUF_SIZ;

  if (is_in)
  {
    return USBH_CtlReq(pdev, phost, uvc_pc_buf, UVC_PROBE_COMMIT_BUF_SIZ);
  }
  else
  {
    UVC_PackPC(uvc_pc_buf);
    return USBH_CtlReq(pdev, phost, uvc_pc_buf, UVC_PROBE_COMMIT_BUF_SIZ);
  }
}


/**
  * @brief  UVC_ClassRequest  执行 PROBE/COMMIT 序列(框架反复调到返回 USBH_OK)
  */
static USBH_Status UVC_ClassRequest(USB_OTG_CORE_HANDLE *pdev, void *phost)
{
  USBH_HOST *host = (USBH_HOST *)phost;
  USBH_Status status = USBH_BUSY;
  uint8_t step = UVC_Machine.pc_step;

  if (step == 0xFF) return USBH_OK;
  if (step == 0xFE)
  {
    host->Control.setup.b.bmRequestType = 0xA1;
    host->Control.setup.b.bRequest = UVC_GET_CUR;
    host->Control.setup.b.wValue.w = 0x0200;
    host->Control.setup.b.wIndex.w = UVC_Machine.info.vc_intf;
    host->Control.setup.b.wLength.w = 1;
    status = USBH_CtlReq(pdev, host, uvc_pc_buf, 1);
    if (status == USBH_BUSY) return USBH_BUSY;
    UVC_Machine.info.request_error = status == USBH_OK ? uvc_pc_buf[0] : 0xFF;
    UVC_Machine.info.error_query_status = (uint8_t)status;
    UVC_Machine.pc_step = 0xFF;
    UVC_Machine.state = UVC_IDLE;
    if (uvc_user_cb && uvc_user_cb->StatusNotify) uvc_user_cb->StatusNotify(3);
    return USBH_OK;
  }

  if (step == 0)
    status = USBH_SetInterface(pdev, host, UVC_Machine.info.vs_intf, 0);
  else
  {
    uint8_t cs = step == 8 ? UVC_VS_COMMIT_CONTROL : UVC_VS_PROBE_CONTROL;
    uint8_t is_in = !(step == 2 || step == 6 || step == 8);
    if (step == 2 || step == 6)
    {
    UVC_Machine.pc.bFormatIndex    = UVC_Machine.info.cur_format_index;
    UVC_Machine.pc.bFrameIndex     = UVC_Machine.info.cur_frame_index;
      UVC_Machine.pc.dwFrameInterval = UVC_Machine.info.cur_interval;
      UVC_Machine.pc.dwMaxPayloadTransferSize = 0;
    }
    if (step == 4 || step == 5)
    {
      host->Control.setup.b.bmRequestType = 0xA1;
      host->Control.setup.b.bRequest = step == 4 ? UVC_GET_MAX : UVC_GET_MIN;
      host->Control.setup.b.wValue.w = (uint16_t)(UVC_VS_PROBE_CONTROL << 8);
      host->Control.setup.b.wIndex.w = UVC_Machine.info.vs_intf;
      host->Control.setup.b.wLength.w = UVC_PROBE_COMMIT_BUF_SIZ;
      status = USBH_CtlReq(pdev, host, uvc_pc_buf, UVC_PROBE_COMMIT_BUF_SIZ);
    }
    else
      status = UVC_DoProbeCommit(pdev, host, cs, is_in);
  }

  if (status == USBH_BUSY) return USBH_BUSY;

  if (status == USBH_NOT_SUPPORTED && (step == 4 || step == 5))
  {
    UVC_Machine.pc_step++;
    return USBH_BUSY;
  }
  if (status != USBH_OK) goto failed;
  if (step == 1 || step == 3 || step == 7)
  {
      UVC_UnpackPC(uvc_pc_buf);
    if (step != 1)
    {
      if (UVC_Machine.pc.bFormatIndex != UVC_Machine.info.cur_format_index ||
          UVC_Machine.pc.bFrameIndex != UVC_Machine.info.cur_frame_index ||
          !UVC_Machine.pc.dwMaxVideoFrameSize ||
          UVC_Machine.pc.dwMaxVideoFrameSize > UVC_FRAME_BUF_SIZE ||
          !UVC_Machine.pc.dwFrameInterval) goto failed;
      /* 用设备最终确认的值更新当前信息(分辨率/帧率可能被设备调整) */
      UVC_Machine.info.cur_frame_size = UVC_Machine.pc.dwMaxVideoFrameSize;
      UVC_Machine.info.cur_interval = UVC_Machine.pc.dwFrameInterval;
    }
  }
  if (step == 8) return USBH_OK;
  UVC_Machine.pc_step++;
  return USBH_BUSY;

failed:
  UVC_Machine.info.failed_step = step;
  UVC_Machine.info.failed_out_urb = (uint8_t)HCD_GetURB_State(pdev, host->Control.hc_num_out);
  UVC_Machine.info.failed_in_urb = (uint8_t)HCD_GetURB_State(pdev, host->Control.hc_num_in);
  UVC_Machine.info.request_error = 0xFF;
  UVC_Machine.pc_step = 0xFE;
  return USBH_BUSY;
  }

/**
  * @brief  UVC_Handle  类状态机主体(SET_INTERFACE + 收流)
  *
  *  收流要点(通用化):
  *    - 每个 URB 收到的字节里可能含**一个或多个** UVC 净荷(每个前面有 bHeaderLength
  *      字节的头)。这里按 bHeaderLength 连续推进, 逐个剥离。
  *    - 用 FrameID(FID) 翻转检测新帧; 用 EOF 位检测帧尾; 两者任一触发都算一帧完成。
  *    - 严格按 frame_capacity 截断拷贝, 永不越界; 超出部分丢弃(并置 trunc 标记,
  *      帧完成的回调里把实际收到的 length 给应用, 应用据此决定是否丢这帧)。
  *    - 帧完成回调里把"像素格式枚举"(由当前格式 GUID+subtype 识别)给应用。
  */
static USBH_Status UVC_Handle(USB_OTG_CORE_HANDLE *pdev, void *phost)
{
  URB_STATE urb;
  USBH_Status status;
  uint32_t  rcv;
  USBH_UVC_PixelFmt pfmt;

  /* 把当前格式识别成像素枚举(每次收包算一次, 开销小) */
  {
    uint8_t f; USBH_UVC_FormatDescTypeDef *fmt = 0;
    for (f=0; f<UVC_Machine.info.num_formats; f++)
      if (UVC_Machine.info.formats[f].valid &&
          UVC_Machine.info.formats[f].index == UVC_Machine.info.cur_format_index)
        { fmt=&UVC_Machine.info.formats[f]; break; }
    pfmt = fmt ? USBH_UVC_GuidToFmt(fmt->guid, fmt->subtype) : UVC_FMT_UNKNOWN;
  }

  switch (UVC_Machine.state)
  {
  case UVC_STOPPING:
    {
      uint8_t i;
      USB_OTG_HCCHAR_TypeDef channel;
      channel.d32 = USB_OTG_READ_REG32(&pdev->regs.HC_REGS[UVC_Machine.hc_iso]->HCCHAR);
      if (channel.b.chen) {
        if (((HCD_GetCurrentFrame(pdev) - uvc_switch.halt_since) & 0x3FFFU) >= 1000U) {
          UVC_Machine.state = UVC_IDLE;
          if (uvc_user_cb && uvc_user_cb->StatusNotify) uvc_user_cb->StatusNotify(4);
        }
        return USBH_BUSY;
      }
      if (uvc_user_cb && uvc_user_cb->StreamStopped && !uvc_user_cb->StreamStopped())
        return USBH_BUSY;
      for (i = 0; i < UVC_Machine.info.num_frames; i++) {
        USBH_UVC_FrameDescTypeDef *frame = &UVC_Machine.info.frames[i];
        if (frame->valid && frame->format_index == UVC_Machine.info.cur_format_index &&
            frame->index == uvc_switch.target_frame) {
          UVC_ApplyFrame(frame, uvc_switch.target_interval);
          break;
        }
      }
      UVC_Machine.pc_step = 0;
      UVC_Machine.state = UVC_PROBE;
    }
    return USBH_BUSY;

  case UVC_PROBE:
    status = UVC_ClassRequest(pdev, phost);
    if (status == USBH_OK) {
      if (UVC_Machine.state == UVC_IDLE) UVC_RestoreStream();
      else UVC_Machine.state = UVC_SET_ALT;
    }
    return USBH_BUSY;

  case UVC_SET_ALT:
    status = USBH_SetInterface(pdev, phost, UVC_Machine.info.vs_intf, 1);
    if (status == USBH_OK)
    {
      UVC_Machine.state = UVC_STREAMING;
      UVC_Machine.frame_len = 0;
      UVC_Machine.frame_id  = 0xFF;
      UVC_Machine.frame_bad = UVC_Machine.frame_closed = 0;
      uvc_rx_index = 0;
      uvc_switch.recovering = 0;
      /* 启动第一个等时 IN 接收 */
      USBH_IsocReceiveData(pdev, uvc_rx_buf, (uint32_t)UVC_Machine.info.vs_iso_mps * UVC_Machine.info.vs_iso_transactions, UVC_Machine.hc_iso);
      if (uvc_user_cb && uvc_user_cb->StatusNotify) uvc_user_cb->StatusNotify(2);
    }
    else if (status != USBH_BUSY) UVC_RestoreStream();
    return USBH_OK;

  case UVC_STREAMING:
    urb = HCD_GetURB_State(pdev, UVC_Machine.hc_iso);
    if (urb == URB_DONE)
    {
      rcv = HCD_GetXferCnt(pdev, UVC_Machine.hc_iso);
      /* 一个 URB 里可能含多个 UVC 净荷, 按 bHeaderLength 逐个剥离 */
      UVC_Machine.rx_urbs++;
      UVC_Machine.rx_bytes += rcv;

      {
        const uint8_t *completed = uvc_rx_buf;
        uvc_rx_index ^= 1U;

        /* FrameID 翻转 = 新帧开始; 旧帧即使没 EOF 也算完成(容错) */
        /* 拷贝本净荷的视频数据(头之后)到帧缓冲, 严格不越界 */
          /* 超出容量的部分(plen-avail)直接丢弃 */
        /* EOF: 本帧结束, 回调 + 切缓冲 */
      /* 再次提交接收(等时周期性, 必须不断 re-arm) */
        USBH_IsocReceiveData(pdev, uvc_rx_buf, (uint32_t)UVC_Machine.info.vs_iso_mps * UVC_Machine.info.vs_iso_transactions, UVC_Machine.hc_iso);
        UVC_ConsumePayload(completed, rcv, pfmt);
      }
    }
    else if (urb == URB_ERROR || urb == URB_STALL)
    {
      UVC_Machine.frame_bad = 1;
      UVC_Machine.rx_errors++;
      USBH_IsocReceiveData(pdev, uvc_rx_buf, (uint32_t)UVC_Machine.info.vs_iso_mps * UVC_Machine.info.vs_iso_transactions, UVC_Machine.hc_iso);
    }
    return USBH_OK;

  default:
    break;
  }
  return USBH_OK;
}


/**
  * @brief  USBH_UVC_SelectFrame  运行中切换分辨率/帧率
  * @note   frame_index: 想用的帧索引(从 UVC_Machine.info.frames[] 里查)。
  *         interval: 帧间隔(100ns), 0 表示用该帧的 default_interval。
  *         改完自动停流+重新 PROBE/COMMIT+SET_ALT。
  */
USBH_Status USBH_UVC_SelectFrame(USB_OTG_CORE_HANDLE *pdev, void *phost,
                                 uint8_t frame_index, uint32_t interval)
{
  uint8_t fi;
  USBH_UVC_FrameDescTypeDef *fr = 0;
  (void)phost;
  if (UVC_Machine.state != UVC_STREAMING &&
      !(UVC_Machine.state == UVC_SET_ALT && UVC_Machine.pc_step == 0)) return USBH_BUSY;

  /* 在帧表里找这个 index */
  for (fi=0; fi<UVC_Machine.info.num_frames; fi++)
  {
    if (UVC_Machine.info.frames[fi].valid &&
        UVC_Machine.info.frames[fi].format_index == UVC_Machine.info.cur_format_index &&
        UVC_Machine.info.frames[fi].index == frame_index)
    { fr = &UVC_Machine.info.frames[fi]; break; }
  }
  if (!fr || fr->max_frame_size > UVC_FRAME_BUF_SIZE) return USBH_FAIL;
  if (UVC_Machine.state == UVC_STREAMING) {
    uvc_switch.old_frame = UVC_Machine.info.cur_frame_index;
    uvc_switch.old_interval = UVC_Machine.info.cur_interval;
    uvc_switch.target_frame = frame_index;
    uvc_switch.target_interval = interval;
    uvc_switch.recovering = 1;
    uvc_switch.halt_since = HCD_GetCurrentFrame(pdev);
    UVC_Machine.state = UVC_STOPPING;
    USB_OTG_HC_Halt(pdev, UVC_Machine.hc_iso);
  } else UVC_ApplyFrame(fr, interval);
  return USBH_OK;
}

static void UVC_ApplyFrame(const USBH_UVC_FrameDescTypeDef *fr, uint32_t interval)
{
  UVC_Machine.info.cur_frame_index = fr->index;
  UVC_Machine.info.cur_width       = fr->width;
  UVC_Machine.info.cur_height      = fr->height;
  UVC_Machine.info.cur_frame_size  = fr->max_frame_size;
  UVC_Machine.info.cur_interval    = interval ? interval : fr->default_interval;

  UVC_Machine.frame_len = 0;
  UVC_Machine.frame_id  = 0xFF;
  UVC_Machine.frame_bad = UVC_Machine.frame_closed = 0;
}

static void UVC_RestoreStream(void)
{
  uint8_t i;
  UVC_Machine.state = UVC_IDLE;
  if (uvc_switch.recovering != 1) {
    if (uvc_user_cb && uvc_user_cb->StatusNotify) uvc_user_cb->StatusNotify(4);
    return;
  }
  uvc_switch.recovering = 2;
  for (i = 0; i < UVC_Machine.info.num_frames; i++) {
    const USBH_UVC_FrameDescTypeDef *frame = &UVC_Machine.info.frames[i];
    if (frame->valid && frame->format_index == UVC_Machine.info.cur_format_index &&
        frame->index == uvc_switch.old_frame) {
      UVC_ApplyFrame(frame, uvc_switch.old_interval);
      UVC_Machine.pc_step = 0;
      UVC_Machine.state = UVC_PROBE;
      break;
    }
  }
}

/**
* @}
*/

/**
* @}
*/

/**
* @}
*/

/**
* @}
*/
