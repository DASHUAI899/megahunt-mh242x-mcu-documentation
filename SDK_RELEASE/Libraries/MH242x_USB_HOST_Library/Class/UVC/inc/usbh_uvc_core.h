/* Define to prevent recursive inclusion -------------------------------------*/

#ifndef __USBH_UVC_CORE_H
#define __USBH_UVC_CORE_H

/* Includes ------------------------------------------------------------------*/
#include "usbh_core.h"
#include "usbh_ioreq.h"
#include "usbh_stdreq.h"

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
  * @brief  USB Host Video Class (UVC) —— 通用主机类库。
  *
  *         设计目标: 能枚举/读取**大部分**免驱 UVC 摄像头, 不仅限于某一款。
  *         - 解析描述符里**所有** VS 格式 + 帧尺寸, 自动挑一个"装得进缓冲"的最小可用分辨率。
  *         - 同时支持 Uncompressed(YUY2/RGB...) 和 MJPEG(只透传字节流, 不解码)。
  *         - 帧缓冲大小可配置(后续挂 PSRAM/SDRAM 时改大即可), 双缓冲乒乓。
  *         - 每收齐一帧画面调一次应用回调 FrameReady()。
  * @{
*/


/** @defgroup USBH_UVC_CORE_Exported_Defines
* @{
*/
#define UVC_CLASS_CODE                          0x0E    /* bInterfaceClass = Video */
#define UVC_SUBCLASS_VC                         0x01    /* Video Control */
#define UVC_SUBCLASS_VS                         0x02    /* Video Streaming */

/* UVC 类描述符子类型 */
#define UVC_DESC_TYPE_CS_INTERFACE              0x24
#define UVC_DESC_TYPE_CS_ENDPOINT               0x25
#define UVC_VC_HEADER                           0x01
#define UVC_VC_INPUT_TERMINAL                   0x02
#define UVC_VC_OUTPUT_TERMINAL                  0x03
#define UVC_VS_INPUT_HEADER                     0x01
#define UVC_VS_FORMAT_UNCOMPRESSED              0x04
#define UVC_VS_FRAME_UNCOMPRESSED               0x05
#define UVC_VS_FORMAT_MJPEG                     0x06
#define UVC_VS_FRAME_MJPEG                      0x07
#define UVC_VS_COLORFORMAT                      0x0D

/* PROBE / COMMIT 数据缓冲长度(与设备侧一致, 26 字节 UVC 1.0 版本) */
#define UVC_PROBE_COMMIT_BUF_SIZ                26
#define UVC_VS_PROBE_CONTROL                    0x01
#define UVC_VS_COMMIT_CONTROL                   0x02

/* UVC 控制请求 bRequest 码 */
#define UVC_SET_CUR                             0x01
#define UVC_GET_CUR                             0x81
#define UVC_GET_MIN                             0x82
#define UVC_GET_MAX                             0x83
#define UVC_GET_RES                             0x84
#define UVC_GET_INFO                            0x86
#define UVC_GET_DEF                             0x87

/* 单次 URB 收包缓冲。★必须 >= 对端 ISO EP 的 wMaxPacketSize。
   一般 USB 摄像头 HS 下 ISO 包可达 3072~5120; FS 下 ≤1023。
   这里取 8192 兼容大多数; 接 HS 大包摄像头时若丢包可调大到 16384。 */
#define UVC_RX_BUF_SIZE                         8192

/* ====== 帧缓冲配置(★用户按 SRAM/外挂内存大小改这里) ======
   - 双缓冲(乒乓): 实际占 2 * UVC_FRAME_BUF_SIZE 字节。
   - 默认 48KB/帧 -> 双缓冲 96KB; 应用层接收 buffer(usbh_usr.c)另占 48KB,
     MH242x 内部 SRAM(192KB)总量: 96+8(rx)+48(app) = 152KB, 留 ~40KB 给其余代码。
   - 要开更大分辨率(如 176x144 YUY2 = 49.5KB/帧)时, 需同步减应用 buffer 或挂
     PSRAM/SDRAM; 类库会**只挑 dwMaxVideoFrameSize <= UVC_FRAME_BUF_SIZE 的分辨率**,
     所以这里越大, 能用的分辨率越高。 */
#ifndef UVC_FRAME_BUF_SIZE
  #define UVC_FRAME_BUF_SIZE                    (48*1024)   /* 48KB / 帧 */
#endif

/* 单摄像头最多解析多少种格式 / 每种格式多少种分辨率(防描述符过大爆栈) */
#define UVC_MAX_FORMATS                         4
#define UVC_MAX_FRAMES                          8



#define USBH_UVC_ALIGN_BEGIN            __ALIGN_BEGIN
#define USBH_UVC_ALIGN_END              __ALIGN_END
/**
* @}
*/


/** @defgroup USBH_UVC_CORE_Exported_Types
* @{
*/

/* 一个 VS 格式描述符解析后的信息 */
typedef struct _USBH_UVC_FormatDesc
{
  uint8_t  index;                 /* bFormatIndex */
  uint8_t  subtype;               /* UVC_VS_FORMAT_UNCOMPRESSED / UVC_VS_FORMAT_MJPEG */
  uint8_t  bpp;                   /* bBitsPerPixel(MJPEG 时无意义=0) */
  uint8_t  num_frames;            /* 本格式下的帧尺寸数 */
  uint8_t  guid[16];              /* Uncompressed 才有(YUY2/RGB...); MJPEG 全 0 */
  uint8_t  valid;                 /* 本槽是否有效 */
}
USBH_UVC_FormatDescTypeDef;

/* 一个 VS 帧尺寸描述符解析后的信息 */
typedef struct _USBH_UVC_FrameDesc
{
  uint8_t  format_index;          /* 属于哪个格式 */
  uint8_t  index;                 /* bFrameIndex(在所属格式内) */
  uint16_t width;
  uint16_t height;
  uint32_t max_frame_size;        /* dwMaxVideoFrameBufferSize(字节数) */
  uint32_t min_interval;          /* dwMinFrameInterval(100ns) */
  uint32_t max_interval;          /* dwMaxFrameInterval(100ns) */
  uint32_t default_interval;      /* dwDefaultFrameInterval */
  uint8_t  valid;
}
USBH_UVC_FrameDescTypeDef;

/* 主机侧 UVC 协商数据(对应设备侧 UVC_PROBE_COMMITTypeDef, 26 字节) */
typedef struct _UVC_PROBE_COMMIT_HOST
{
  uint16_t bmHint;
  uint8_t  bFormatIndex;
  uint8_t  bFrameIndex;
  uint32_t dwFrameInterval;
  uint16_t wKeyFrameRate;
  uint16_t wPFrameRate;
  uint16_t wCompQuality;
  uint16_t wCompWindowSize;
  uint16_t wDelay;
  uint32_t dwMaxVideoFrameSize;
  uint32_t dwMaxPayloadTransferSize;
}
USBH_UVC_ProbeCommitTypeDef;

/* 摄像头能力 + 当前协商状态(给应用查询用) */
typedef struct _USBH_UVC_Info
{
  /* 接口 / 端点 */
  uint8_t   vc_intf;
  uint8_t   vs_intf;
  uint8_t   vc_intr_ep;
  uint16_t  vc_intr_mps;
  uint8_t   vs_iso_ep;            /* alt1 下的等时 EP */
  uint16_t  vs_iso_mps;
  uint8_t   vs_iso_transactions;

  /* 解析出的格式 / 帧表 */
  USBH_UVC_FormatDescTypeDef formats[UVC_MAX_FORMATS];
  USBH_UVC_FrameDescTypeDef  frames [UVC_MAX_FRAMES];
  uint8_t   num_formats;
  uint8_t   num_frames;
  /* 当前选用的格式/帧(由 USBH_UVC_PickBestFrame 自动挑) */
  uint8_t   cur_format_index;
  uint8_t   cur_frame_index;
  uint8_t   cur_format_subtype;   /* 0x04=Uncompressed, 0x06=MJPEG */
  uint16_t  cur_width;
  uint16_t  cur_height;
  uint32_t  cur_frame_size;       /* 协商出的单帧字节数 */
  uint32_t  cur_interval;         /* 协商出的帧间隔(100ns) */
  /* 是否挑到可用配置(没挑到说明所有分辨率都装不进缓冲) */
  uint8_t   picked;
  uint8_t   failed_step;
  uint8_t   request_error;
  uint8_t   failed_out_urb;
  uint8_t   failed_in_urb;
  uint8_t   error_query_status;
}
USBH_UVC_InfoTypeDef;

/* 主机侧 UVC 状态机 */
typedef enum
{
  UVC_IDLE = 0,
  UVC_PARSE_DESC,        /* 解析原始配置描述符, 找接口/EP/格式/帧 */
  UVC_PICK_FORMAT,       /* 按缓冲大小挑一个可用格式/分辨率 */
  UVC_PROBE,             /* PROBE 协商 */
  UVC_COMMIT,            /* COMMIT 提交 */
  UVC_SET_ALT,           /* SET_INTERFACE alt=1 启动流 */
  UVC_STREAMING,         /* 持续收等时包并重组帧 */
  UVC_UNINIT,
  UVC_STOPPING
}
USBH_UVC_State;

/* 当前收的格式(传给应用回调, 让应用知道怎么处理字节流) */
typedef enum
{
  UVC_FMT_UNKNOWN = 0,
  UVC_FMT_YUY2,          /* 标准 YUY2, GUID 59555932 */
  UVC_FMT_NV12,          /* Y 平面+交错的 UV */
  UVC_FMT_RGB565,        /* 自定义/厂商 RGB565 */
  UVC_FMT_RGB888,        /* 自定义/厂商 RGB888(极少见) */
  UVC_FMT_MJPEG,         /* MJPEG 压缩字节流 */
  UVC_FMT_OTHER          /* 其它未压缩 GUID */
} USBH_UVC_PixelFmt;

/* 应用回调。
   ★这是给用户留的"数据接收接口"。
     format: 见 USBH_UVC_PixelFmt, 应用据此决定 YUY2->RGB 转换 / MJPEG 解码 / 直接上屏。
     frame 指向类库内部双缓冲之一, 回调返回前有效; 要异步处理请先拷走。 */
typedef struct _USBH_UVC_User_cb
{
  void  (*FrameReady)(uint8_t *frame, uint32_t length,
                      USBH_UVC_PixelFmt format, uint16_t width, uint16_t height);
  void  (*StatusNotify)(uint8_t status);   /* 0=断开 1=就绪 2=正在流 3=协商错误 4=重启失败 (可空) */

  uint8_t (*PayloadReady)(const uint8_t *data, uint32_t length, uint32_t offset,
                          USBH_UVC_PixelFmt format, uint16_t width, uint16_t height);
  void (*FrameValidated)(void);
  void (*FrameEnded)(uint8_t valid);
  uint8_t (*StreamStopped)(void);
}
USBH_UVC_User_cbTypeDef;

/* 主机侧 UVC 状态结构 */
typedef struct _USBH_UVC_Machine
{
  USBH_UVC_State           state;
  USBH_UVC_InfoTypeDef     info;
  USBH_UVC_ProbeCommitTypeDef pc;
  uint8_t                  hc_intr;
  uint8_t                  hc_iso;
  uint8_t                 *pframe;         /* 当前写入帧缓冲 */
  uint32_t                 frame_len;      /* 当前帧已收字节数 */
  uint32_t                 frame_capacity; /* 当前帧缓冲容量(=UVC_FRAME_BUF_SIZE,防溢出) */
  uint8_t                  frame_bad, frame_closed;
  uint32_t                 frames_ok, frames_dropped;
  uint32_t                 last_bad_frame_len, device_error_payloads;
  uint32_t                 rx_bytes, rx_urbs, rx_errors, bad_headers;
  uint32_t                 fid_changes, eof_count, last_frame_len;
  uint8_t                  frame_id;       /* 当前帧 FrameID */
  uint8_t                  pc_step;        /* PROBE/COMMIT 状态机步骤(重连时清零) */
}
USBH_UVC_MachineTypeDef;

/**
* @}
*/


/** @defgroup USBH_UVC_CORE_Exported_Variables
* @{
*/
extern USBH_Class_cb_TypeDef   UVC_cb;
extern USBH_UVC_MachineTypeDef UVC_Machine;
/**
* @}
*/


/** @defgroup USBH_UVC_CORE_Exported_FunctionsPrototype
* @{
*/
void USBH_UVC_RegisterUserCallback(USBH_UVC_User_cbTypeDef *cb);

/* 运行中改分辨率(给 frame_index, 类库挑出来的可容纳帧之一; interval 0=用默认)。
   USBH_OK 表示请求已接受；自动停流、重新协商后以 StatusNotify(2) 确认启动。 */
USBH_Status USBH_UVC_SelectFrame(USB_OTG_CORE_HANDLE *pdev, void *phost,
                                 uint8_t frame_index, uint32_t interval);

/* 把 UVC GUID(16字节) 识别成 USBH_UVC_PixelFmt 枚举 */
USBH_UVC_PixelFmt USBH_UVC_GuidToFmt(const uint8_t *guid, uint8_t subtype);
/**
* @}
*/


#endif /* __USBH_UVC_CORE_H */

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
