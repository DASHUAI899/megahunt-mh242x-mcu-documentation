#include "can_obd.h"
#include "bsp_delay.h"
#include "bsp_log.h"
#include "mh242x_can.h"

uint8_t obd_rx_buf[OBD_BUF_LEN];
uint8_t obd_rx_len  = 0;
uint8_t obd_rx_flag = 0;

static uint8_t iso_total_len = 0;
static uint8_t iso_recv_cnt  = 0;

char dtcBuf[64];
char vinBuf[20];


/*
 * @brief   CANFD初始化配置
 * @param   CANx: CAN外设
 * @param   fd_frame: 是否启用CAN FD帧
 * @param   expc_event_detect: 异常事件检测
 * @param   delay_compensation: 延迟补偿
 * @param   iso_bosch: ISO Bosch标准
 * @param   esi_mode: ESI模式
 * @param   data_resync_jump_width: 数据段重新同步跳转宽度
 * @param   data_time_segment_1: 数据段时间1
 * @param   data_time_segment_2: 数据段时间2
 * @param   data_prescaler: 数据段分频系数
 * @param   tdc_mode: TDC模式
 * @param   tdc_filter: TDC滤波器
 * @param   tdc_offset: TDC偏移
 * @retval  void
 */
static void bsp_canfd_cfg(can_reg_t *can)
{
    can_fd_cfg_t fd_cfg;

    can_fd_cfg_default(&fd_cfg);
    fd_cfg.fd_enable      = true;
    fd_cfg.data_sjw       = CAN_SJW_1TQ;
    fd_cfg.data_bs1       = CAN_BS1_11TQ;
    fd_cfg.data_bs2       = CAN_BS2_3TQ;
    fd_cfg.data_prescaler = 4;
    can_fd_init(can, &fd_cfg);
}

void CAN1_OBD_Init(void)
{
    gpio_cfg_t       gpio_cfg;
    can_cfg_t        can_cfg;
    can_filter_cfg_t flt_cfg;

    rcc_ahb1_clock_enable(RCC_AHB1_GPIOB);
    rcc_apb1_clock_enable(RCC_APB1_CAN1);

    gpio_af_set(GPIOB, GPIO_PIN_8 | GPIO_PIN_9, GPIO_AF9_CAN1);
    gpio_cfg_default(&gpio_cfg);
    gpio_cfg.pins  = GPIO_PIN_8 | GPIO_PIN_9;
    gpio_cfg.mode  = GPIO_MODE_AF;
    gpio_cfg.otype = GPIO_OTYPE_PP;
    gpio_cfg.speed = GPIO_SPEED_FAST;
    gpio_cfg.pull  = GPIO_PULL_UP;
    gpio_init(GPIOB, &gpio_cfg);

    can_deinit(CAN1);
    can_cfg_default(&can_cfg);
    can_cfg.mode      = CAN_MODE_NORMAL;
    can_cfg.sjw       = CAN_SJW_1TQ;
    can_cfg.bs1       = CAN_BS1_15TQ;
    can_cfg.bs2       = CAN_BS2_4TQ;
    can_cfg.prescaler = 12;
    can_cfg.abom      = true;
    can_cfg.awum      = true;
    can_cfg.txfp      = true;
    can_init(CAN1, &can_cfg);

    can_filter_cfg_default(&flt_cfg);
    flt_cfg.bank      = 0;
    flt_cfg.mode      = CAN_FILTER_MODE_MASK;
    flt_cfg.scale     = CAN_FILTER_SCALE_32B;
    flt_cfg.id_high   = (uint16_t)(OBD_ECU_ID << 5);
    flt_cfg.mask_high = 0xFFFF;
    flt_cfg.fifo      = CAN_FIFO_0;
    flt_cfg.enable    = true;
    can_filter_init(&flt_cfg);

    can_it_enable(CAN1, CAN_IT_FMP0);
    nvic_irq_enable(CAN1_RX0_IRQn, 1, 0);
    bsp_canfd_cfg(CAN1);
}

void CAN2_OBD_Init(void)
{
    gpio_cfg_t       gpio_cfg;
    can_cfg_t        can_cfg;
    can_filter_cfg_t flt_cfg;

    rcc_ahb1_clock_enable(RCC_AHB1_GPIOB);
    rcc_apb1_clock_enable(RCC_APB1_CAN1 | RCC_APB1_CAN2);

    gpio_af_set(GPIOB, GPIO_PIN_12 | GPIO_PIN_13, GPIO_AF9_CAN2);
    gpio_cfg_default(&gpio_cfg);
    gpio_cfg.pins  = GPIO_PIN_12 | GPIO_PIN_13;
    gpio_cfg.mode  = GPIO_MODE_AF;
    gpio_cfg.otype = GPIO_OTYPE_PP;
    gpio_cfg.speed = GPIO_SPEED_FAST;
    gpio_cfg.pull  = GPIO_PULL_UP;
    gpio_init(GPIOB, &gpio_cfg);

    can_deinit(CAN2);
    can_cfg_default(&can_cfg);
    can_cfg.mode      = CAN_MODE_NORMAL;
    can_cfg.sjw       = CAN_SJW_1TQ;
    can_cfg.bs1       = CAN_BS1_15TQ;
    can_cfg.bs2       = CAN_BS2_4TQ;
    can_cfg.prescaler = 12;
    can_cfg.abom      = true;
    can_cfg.awum      = true;
    can_cfg.txfp      = true;
    can_init(CAN2, &can_cfg);

    can_filter_cfg_default(&flt_cfg);
    flt_cfg.bank      = 14;
    flt_cfg.mode      = CAN_FILTER_MODE_MASK;
    flt_cfg.scale     = CAN_FILTER_SCALE_32B;
    flt_cfg.id_high   = (uint16_t)(OBD_ECU_ID << 5);
    flt_cfg.mask_high = 0xFFFF;
    flt_cfg.fifo      = CAN_FIFO_0;
    flt_cfg.enable    = true;
    can_filter_init(&flt_cfg);

    can_it_enable(CAN2, CAN_IT_FMP0);
    nvic_irq_enable(CAN2_RX0_IRQn, 1, 0);
    bsp_canfd_cfg(CAN2);
}

uint8_t CAN_Send_Std_Msg(uint32_t id, uint8_t *dat, uint8_t len)
{
    can_tx_msg_t txmsg;
    uint8_t      mbox;
    uint32_t     t = 0;

    memset(&txmsg, 0, sizeof(txmsg));
    txmsg.std_id  = id;
    txmsg.ide     = CAN_ID_STD;
    txmsg.rtr     = CAN_RTR_DATA;
    txmsg.dlc     = len;
    txmsg.fd_brs  = 1;
    txmsg.fd_esi  = 0;
    txmsg.fd_flag = FDFLAG;
    memcpy(txmsg.data, dat, len);

    mbox = can_transmit(CANx, &txmsg);
    if (mbox == CAN_TX_NO_MAILBOX) {
        return 1;
    }
    while ((can_transmit_status(CANx, mbox) != CAN_TX_OK) && (t < 10000)) {
        t++;
    }
    return (t < 10000) ? 0 : 1;
}


//=====================================================================
// OBD 基础服务封装 全部10个Mode
//=====================================================================

//请求当前动力系统数据。读取发动机转速、车速、冷却液温度、氧传感器电压、故障灯状态等实时数据流
void OBD_GetPID(uint8_t pid)
{
    uint8_t buf[8] = {0x02, OBD_MODE_01, pid, 0,0,0,0,0};
    CAN_Send_Std_Msg(OBD_TOOL_ID, buf, 8);
}

//请求冻结帧数据。读取故障发生瞬间的一组定格数据，用于故障复现分析
void OBD_ReadFreezeFrame(void)
{
    uint8_t buf[8] = {0x02, OBD_MODE_02, 0x00,0,0,0,0,0};
    CAN_Send_Std_Msg(OBD_TOOL_ID, buf, 8);
}

//请求存储的故障码。读取ECU中已确认并点亮故障灯的排放相关故障码
void OBD_ReadDTC(void)
{
    uint8_t buf[8] = {0x01, OBD_MODE_03, 0,0,0,0,0,0};
    CAN_Send_Std_Msg(OBD_TOOL_ID, buf, 8);
}

//清除/重置诊断信息。清除所有排放相关的故障码、冻结帧数据和测试结果，熄灭故障灯
void OBD_ClearDTC(void)
{
    uint8_t buf[8] = {0x01, OBD_MODE_04, 0,0,0,0,0,0};
    CAN_Send_Std_Msg(OBD_TOOL_ID, buf, 8);
}

//请求氧传感器监测结果。仅限非CAN总线车辆，读取氧传感器的测试数据
void OBD_ReadOxygenTest(void)
{
    uint8_t buf[8] = {0x02, OBD_MODE_05, 0x00,0,0,0,0,0};
    CAN_Send_Std_Msg(OBD_TOOL_ID, buf, 8);
}

//请求车载监测系统结果。请求特定系统（如催化器、失火等）连续的或非连续的监测结果
void OBD_ReadMonitorTest(void)
{
    uint8_t buf[8] = {0x02, OBD_MODE_06, 0x00,0,0,0,0,0};
    CAN_Send_Std_Msg(OBD_TOOL_ID, buf, 8);
}

//请求待定故障码。读取当前或上一个驾驶循环检测到但尚未点亮故障灯的待定码
void OBD_ReadPendingDTC(void)
{
    uint8_t buf[8] = {0x01, OBD_MODE_07, 0,0,0,0,0,0};
    CAN_Send_Std_Msg(OBD_TOOL_ID, buf, 8);
}

//控制系统/组件操作。对车载系统进行双向控制（如控制EVAP碳罐电磁阀通断测试）
void OBD_SystemControlTest(void)
{
    uint8_t buf[8] = {0x02, OBD_MODE_08, 0x00,0,0,0,0,0};
    CAN_Send_Std_Msg(OBD_TOOL_ID, buf, 8);
}

//请求车辆信息。读取车辆识别码（VIN）、校准ID等信息
void OBD_ReadVehicleInfo(void)
{
    uint8_t buf[8] = {0x02, OBD_MODE_09, 0x02,0,0,0,0,0};
    CAN_Send_Std_Msg(OBD_TOOL_ID, buf, 8);
}

//请求永久故障码。读取永久性故障码，该类码无法通过清码工具删除，修理完成且自检通过后才会自动清除
void OBD_ReadPermDTC(void)
{
    uint8_t buf[8] = {0x01, OBD_MODE_0A, 0,0,0,0,0,0};
    CAN_Send_Std_Msg(OBD_TOOL_ID, buf, 8);
}


//=====================================================================
// SAE J1979 Mode 01 全部标准PID 完整解析
//=====================================================================
void OBD_ParseAllPID(uint8_t *dat)
{
    uint8_t mode = dat[0] - 0x40;
    uint8_t pid  = dat[1];
    if(mode != OBD_MODE_01) return;
    if(obd_rx_len < 3) return;

    uint8_t A = dat[2];
    uint8_t B = dat[3];
    uint8_t C = dat[4];
    uint8_t D = dat[5];

    float val = 0;

    switch(pid)
    {
        // ============ 基础状态 ============
        case 0x00: // PID支持状态 (PID 00-20)
					printf("PID支持: 0x%02X 0x%02X 0x%02X 0x%02X\r\n", A,B,C,D);
            break;
        case 0x01: // 监控状态
            printf("故障状态: 0x%02X\r\n", A);
            break;
        case 0x02: // 冻结帧DTC
            printf("冻结DTC: 0x%02X 0x%02X\r\n", A,B);
            break;
        case 0x03: // 燃油系统状态
            printf("燃油系统状态: 0x%02X\r\n", A);
            break;
        case 0x04: // 发动机负荷
            val = A * 100.0f / 255.0f;
            printf("发动机负荷: %.1f %%\r\n", val);
            break;

        // ============ 温度 ============
        case 0x05: // 冷却液温度
            printf("冷却液温度: %d ℃\r\n", A - 40);
            break;
        case 0x0F: // 进气温度
            printf("进气温度: %d ℃\r\n", A - 40);
            break;
        case 0x5C: // 发动机机油温度
            printf("机油温度: %d ℃\r\n", A - 40);
            break;
        case 0x45: // 排气温度
            printf("排气温度: %d ℃\r\n", A - 40);
            break;

        // ============ 燃油修正 ============
        case 0x06: // 短期燃油修正1
            val = (A - 128) * 100.0f / 128.0f;
            printf("短期燃油修正1: %.1f %%\r\n", val);
            break;
        case 0x07: // 长期燃油修正1
            val = (A - 128) * 100.0f / 128.0f;
            printf("长期燃油修正1: %.1f %%\r\n", val);
            break;
        case 0x08: // 短期燃油修正2
            val = (A - 128) * 100.0f / 128.0f;
            printf("短期燃油修正2: %.1f %%\r\n", val);
            break;
        case 0x09: // 长期燃油修正2
            val = (A - 128) * 100.0f / 128.0f;
            printf("长期燃油修正2: %.1f %%\r\n", val);
            break;

        // ============ 压力 ============
        case 0x0A: // 燃油压力
            val = A * 3.0f;
            printf("燃油压力: %.1f kPa\r\n", val);
            break;
        case 0x19: // 进气歧管绝对压力
            printf("进气歧管压力: %d kPa\r\n", A);
            break;
        case 0x33: // 绝对燃油压力
            val = ((A << 8) | B) / 1000.0f;
            printf("绝对燃油压力: %.2f kPa\r\n", val);
            break;
        case 0x62: // 增压压力
            val = ((A << 8) | B) / 10.0f - 101.3f;
            printf("增压压力: %.1f kPa\r\n", val);
            break;

        // ============ 发动机核心数据 ============
        case 0x0C: // 发动机转速
            val = ((A << 8) | B) / 4.0f;
            printf("发动机转速: %.0f rpm\r\n", val);
            break;
        case 0x0D: // 车速
            printf("车速: %d km/h\r\n", A);
            break;
        case 0x0E: // 点火提前角
            val = (A / 2.0f) - 64.0f;
            printf("点火提前角: %.1f °\r\n", val);
            break;
        case 0x10: // MAF 进气流量
            val = ((A << 8) | B) / 100.0f;
            printf("MAF流量: %.2f g/s\r\n", val);
            break;
        case 0x11: // 节气门位置
            val = A * 100.0f / 255.0f;
            printf("节气门位置: %.1f %%\r\n", val);
            break;
        case 0x12: // 点火开关角度
            printf("点火开关角度: %d °\r\n", A);
            break;
        case 0x13: // 氧传感器位置
            printf("氧传感器位置: 0x%02X\r\n", A);
            break;

        // ============ 氧传感器 ============
        case 0x14: // 氧传感器1 电压
            val = (A / 255.0f) * 5.0f;
            printf("氧传感器1电压: %.2f V\r\n", val);
            break;
        case 0x15: // 氧传感器2 电压
            val = (A / 255.0f) * 5.0f;
            printf("氧传感器2电压: %.2f V\r\n", val);
            break;
        case 0x16: // 氧传感器3 电压
            val = (A / 255.0f) * 5.0f;
            printf("氧传感器3电压: %.2f V\r\n", val);
            break;
        case 0x17: // 氧传感器4 电压
            val = (A / 255.0f) * 5.0f;
            printf("氧传感器4电压: %.2f V\r\n", val);
            break;

        // ============ 运行时间 / 里程 ============
        case 0x1F: // 发动机运行时间
            printf("发动机运行时间: %d 秒\r\n", (A << 8) | B);
            break;
        case 0x21: // 故障后行驶距离
            printf("故障后里程: %d km\r\n", (A << 8) | B);
            break;
        case 0x2F: // 燃油液位
            val = A * 100.0f / 255.0f;
            printf("燃油液位: %.1f %%\r\n", val);
            break;
        case 0x30: // 暖机后行驶距离
            printf("暖机后里程: %d km\r\n", (A << 8) | B);
            break;
        case 0x31: // 清码后行驶距离
            printf("清码后里程: %d km\r\n", (A << 8) | B);
            break;

        // ============ 电压 / 电池 ============
        case 0x42: // 控制模块电压
            val = ((A << 8) | B) / 1000.0f;
            printf("系统电压: %.2f V\r\n", val);
            break;

        // ============ 燃油 / 排放 ============
        case 0x22: // 燃油蒸发压力
            val = ((A << 8) | B) / 1000.0f;
            printf("蒸发压力: %.3f kPa\r\n", val);
            break;
        case 0x23: // 催化器温度1
            val = ((A << 8) | B) / 10.0f - 40.0f;
            printf("催化器温度1: %.1f ℃\r\n", val);
            break;
        case 0x24: // 催化器温度2
            val = ((A << 8) | B) / 10.0f - 40.0f;
            printf("催化器温度2: %.1f ℃\r\n", val);
            break;
        case 0x51: // 燃油类型
            printf("燃油类型: 0x%02X\r\n", A);
            break;

        // ============ 扭矩 / 负载 ============
        case 0x52: // 实际发动机扭矩
            val = A - 125.0f;
            printf("实际扭矩: %.0f N·m\r\n", val);
            break;
        case 0x53: // 发动机参考扭矩
            printf("参考扭矩: %d N·m\r\n", (A << 8) | B);
            break;
        case 0x54: // 发动机怠速控制
            printf("怠速状态: 0x%02X\r\n", A);
            break;

        // ============ 扩展PID 20-40 ============
        case 0x20: printf("支持PID 21-40\r\n"); break;
        case 0x40: printf("支持PID 41-60\r\n"); break;
        case 0x60: printf("支持PID 61-80\r\n"); break;
        case 0x80: printf("支持PID 81-A0\r\n"); break;
        case 0xA0: printf("支持PID A1-C0\r\n"); break;
        case 0xC0: printf("支持PID C1-E0\r\n"); break;

        // ============ 未定义PID ============
        default:
            printf("未解析PID: 0x%02X 数据: A=0x%02X B=0x%02X C=0x%02X D=0x%02X\r\n", pid,A,B,C,D);
            break;
    }
}

// 故障码结构体（方便无限扩展）
typedef struct {
    uint16_t dtc_code;       // 故障码数字（如 0x0123）
    char dtc_type;      // P/C/B/U
    char desc[48];      // 中文描述
} DTC_Item;

//=====================================================================
// DTC 故障码批量解码 支持多故障码
//=====================================================================
// 车载OBD标准故障码库（SAE J1979 / ISO15031）
static const DTC_Item DTC_Library[] = {
    //=============== P 码（动力系统）===============
    {0x0001,'P',"ECU电源电压异常"},
    {0x0002,'P',"ECU内部故障"},
    {0x0100,'P',"燃油空气混合控制异常"},
    {0x0101,'P',"MAF空气质量流量电路范围/性能"},
    {0x0102,'P',"MAF空气质量流量电路电压低"},
    {0x0103,'P',"MAF空气质量流量电路电压高"},
    {0x0104,'P',"进气温度传感器电路范围/性能"},
    {0x0105,'P',"进气温度传感器电压低"},
    {0x0106,'P',"进气温度传感器电压高"},
    {0x0107,'P',"节气门位置传感器范围/性能"},
    {0x0108,'P',"节气门位置传感器电压低"},
    {0x0109,'P',"节气门位置传感器电压高"},
    {0x0110,'P',"冷却液温度传感器范围/性能"},
    {0x0111,'P',"冷却液温度传感器电压低"},
    {0x0112,'P',"冷却液温度传感器电压高"},
    {0x0115,'P',"曲轴位置传感器电路故障"},
    {0x0116,'P',"冷却液温度信号不合理"},
    {0x0117,'P',"冷却液温度传感器电路开路"},
    {0x0118,'P',"冷却液温度传感器电路短路"},
    {0x0120,'P',"氧传感器(缸组1传感器1)电路"},
    {0x0121,'P',"氧传感器(缸组1传感器1)响应慢"},
    {0x0122,'P',"氧传感器(缸组1传感器1)电压低"},
    {0x0123,'P',"氧传感器(缸组1传感器1)电压高"},
    {0x0130,'P',"氧传感器加热器(缸组1传感器1)"},
    {0x0131,'P',"氧传感器加热器电路开路"},
    {0x0132,'P',"氧传感器加热器电路短路"},
    {0x0133,'P',"氧传感器切换时间过长"},
    {0x0134,'P',"氧传感器(缸组1传感器2)电路"},
    {0x0135,'P',"氧传感器加热器故障"},
    {0x0136,'P',"氧传感器(缸组1传感器2)响应慢"},
    {0x0137,'P',"氧传感器(缸组1传感器2)电压低"},
    {0x0138,'P',"氧传感器(缸组1传感器2)电压高"},
    {0x0140,'P',"氧传感器(缸组2传感器1)电路"},
    {0x0141,'P',"氧传感器加热器(缸组2传感器1)"},
    {0x0150,'P',"节温器控制故障"},
    {0x0151,'P',"燃油调节系统过稀"},
    {0x0152,'P',"燃油调节系统过浓"},
    {0x0153,'P',"短期燃油修正过稀"},
    {0x0154,'P',"短期燃油修正过浓"},
    {0x0155,'P',"长期燃油修正过稀"},
    {0x0156,'P',"长期燃油修正过浓"},
    {0x0170,'P',"燃油修剪异常(缸组1)"},
    {0x0171,'P',"燃油系统过稀(缸组1)"},
    {0x0172,'P',"燃油系统过浓(缸组1)"},
    {0x0174,'P',"燃油系统过稀(缸组2)"},
    {0x0175,'P',"燃油系统过浓(缸组2)"},
    {0x0200,'P',"燃油供给系统故障"},
    {0x0201,'P',"燃油压力过低"},
    {0x0202,'P',"燃油压力过高"},
    {0x0203,'P',"燃油泵控制电路故障"},
    {0x0204,'P',"燃油液位传感器电路故障"},
    {0x0300,'P',"随机/多缸失火"},
    {0x0301,'P',"1缸失火"},
    {0x0302,'P',"2缸失火"},
    {0x0303,'P',"3缸失火"},
    {0x0304,'P',"4缸失火"},
    {0x0305,'P',"5缸失火"},
    {0x0306,'P',"6缸失火"},
    {0x0307,'P',"7缸失火"},
    {0x0308,'P',"8缸失火"},
    {0x0401,'P',"EGR流量故障"},
    {0x0402,'P',"EGR温度传感器故障"},
    {0x0403,'P',"EGR位置传感器故障"},
    {0x0404,'P',"EGR阀控制电路故障"},
    {0x0420,'P',"三元催化器效率低于阈值"},
    {0x0421,'P',"三元催化器老化(缸组1)"},
    {0x0430,'P',"三元催化器(缸组2)效率低"},
    {0x0441,'P',"EVAP吹扫电磁阀电路故障"},
    {0x0442,'P',"EVAP系统轻微泄漏"},
    {0x0443,'P',"EVAP吹扫控制电路故障"},
    {0x0444,'P',"EVAP碳罐电磁阀开路"},
    {0x0445,'P',"EVAP碳罐电磁阀短路"},
    {0x0450,'P',"EVAP系统泄漏检测故障"},
    {0x0500,'P',"车速传感器电路故障"},
    {0x0501,'P',"车速传感器信号丢失"},
    {0x0502,'P',"车速传感器信号不合理"},
    {0x0560,'P',"电源电压异常"},
    {0x0561,'P',"蓄电池电压过低"},
    {0x0562,'P',"蓄电池电压过高"},
    {0x0563,'P',"充电系统电压低"},
    {0x0564,'P',"充电系统电压高"},
    {0x0600,'P',"ECU内部控制故障"},
    {0x0601,'P',"ECU校验错误"},
    {0x0602,'P',"ECU程序故障"},
    {0x0650,'P',"执行器电源故障"},
    {0x0700,'P',"变速箱控制系统故障"},
    {0x0705,'P',"变速箱压力传感器故障"},
    {0x0710,'P',"变速箱油温传感器故障"},
    {0x0715,'P',"变速箱转速传感器故障"},
    {0x0720,'P',"变速箱换挡控制故障"},

    //=============== C 码（底盘/ABS/ESP）===============
    {0x0001,'C',"ABS系统故障"},
    {0x0051,'C',"左前轮速传感器电路故障"},
    {0x0052,'C',"右前轮速传感器电路故障"},
    {0x0053,'C',"左后轮速传感器电路故障"},
    {0x0054,'C',"右后轮速传感器电路故障"},
    {0x0055,'C',"轮速传感器信号异常"},
    {0x0061,'C',"ABS泵电机故障"},
    {0x0062,'C',"ABS阀继电器故障"},
    {0x0070,'C',"制动踏板传感器故障"},
    {0x0110,'C',"转向角传感器故障"},
    {0x0120,'C',"横摆角速度传感器故障"},
    {0x0130,'C',"加速度传感器故障"},
    {0x0200,'C',"胎压监测系统故障"},
    {0x0201,'C',"左前胎压传感器故障"},
    {0x0202,'C',"右前胎压传感器故障"},
    {0x0203,'C',"左后胎压传感器故障"},
    {0x0204,'C',"右后胎压传感器故障"},

    //=============== B 码（车身/气囊/灯光）===============
    {0x0001,'B',"安全气囊系统故障"},
    {0x0010,'B',"驾驶位气囊回路开路"},
    {0x0011,'B',"驾驶位气囊回路短路"},
    {0x0020,'B',"副驾驶气囊回路开路"},
    {0x0021,'B',"副驾驶气囊回路短路"},
    {0x0030,'B',"侧气囊故障"},
    {0x0040,'B',"气囊碰撞传感器故障"},
    {0x0100,'B',"大灯控制故障"},
    {0x0101,'B',"左大灯故障"},
    {0x0102,'B',"右大灯故障"},
    {0x0200,'B',"雨刮电机故障"},
    {0x0300,'B',"车门锁控制故障"},
    {0x0400,'B',"玻璃升降器故障"},
    {0x0500,'B',"空调系统故障"},
    {0x0501,'B',"空调压缩机故障"},
    {0x0502,'B',"空调压力传感器故障"},
    {0x0503,'B',"空调温度传感器故障"},

    //=============== U 码（网络/CAN/LIN）===============
    {0x0001,'U',"CAN总线关闭"},
    {0x0002,'U',"CAN总线信号丢失"},
    {0x0003,'U',"CAN_H开路"},
    {0x0004,'U',"CAN_L开路"},
    {0x0005,'U',"CAN_H与CAN_L短路"},
    {0x0010,'U',"ECU通讯丢失"},
    {0x0011,'U',"发动机ECU无通讯"},
    {0x0012,'U',"变速箱ECU无通讯"},
    {0x0013,'U',"ABS ECU无通讯"},
    {0x0014,'U',"气囊ECU无通讯"},
    {0x0020,'U',"LIN总线故障"},
    {0x0030,'U',"网关故障"},
    {0x0100,'U',"软件版本不匹配"},
    {0x0101,'U',"配置错误"},
};

// 获取故障码中文描述
void DTC_GetDesc(char type, uint16_t code, char *out) {
    for (int i = 0; i < sizeof(DTC_Library)/sizeof(DTC_Item); i++) {
        if (DTC_Library[i].dtc_type == type && DTC_Library[i].dtc_code == code) {
            strcpy(out, DTC_Library[i].desc);
            return;
        }
    }
    strcpy(out, "未知故障码");
}

// 故障解析
void OBD_DTC_DecodeAll(uint8_t *rxbuf, char *dtcOut)
{
    char type;
    uint16_t code;
    uint8_t high, low;
    int pos = 0;
    char desc[48];
    memset(dtcOut, 0, 64);   // 放大缓冲区，支持中文

    // 每2字节一个故障码
    for (int i = 2; i < obd_rx_len - 1; i += 2)
    {
        high = rxbuf[i];
        low  = rxbuf[i+1];

        // 类型 P/C/B/U
        switch (high >> 6)
        {
            case 0: type = 'P'; break;
            case 1: type = 'C'; break;
            case 2: type = 'B'; break;
            case 3: type = 'U'; break;
            default:type = 'P'; break;
        }

        code = ((high & 0x3F) << 8) | low;
        DTC_GetDesc(type, code, desc);

        // 输出格式：P0123(氧传感器故障)
        pos += sprintf(dtcOut + pos, "%c%04X %s | ", type, code, desc);
    }

    if (pos == 0)
        strcpy(dtcOut, "无故障码");
}

//=====================================================================
// VIN 车架号解析 17位完整ASCII
//=====================================================================
void OBD_VIN_Parse(uint8_t *rxbuf, char *vinBuf)
{
    int p=0;
    memset(vinBuf,0,20);
    for(int i=3; i<obd_rx_len && p<17; i++)
    {
        vinBuf[p++] = rxbuf[i];
    }
}




//响应
void Respond(void)
{
    uint8_t i;
		
		//接收处理
		if(obd_rx_flag)
		{
				obd_rx_flag = 0;

				// 取出回复的 模式Mode
				uint8_t resp_mode = obd_rx_buf[0];
				uint8_t real_mode = resp_mode - 0x40;

				printf("\r\n==================== OBD 接收 ====================\r\n");
				printf("响应模式: 0x%02X → 实际模式: Mode %02d\r\n", resp_mode, real_mode);

				// ==============================================
				// 自动识别所有OBD模式，并执行对应解析
				// ==============================================
				switch(real_mode)
				{
						case OBD_MODE_01:
								// 实时传感器数据（PID）
								OBD_ParseAllPID(obd_rx_buf);
								break;

						case OBD_MODE_02:
								// 冻结帧数据（和PID解析公式一样）
								printf("【Mode 02】冻结帧数据\r\n");
								OBD_ParseAllPID(obd_rx_buf);
								break;

						case OBD_MODE_03:
								// 读取【已存储故障码】
								OBD_DTC_DecodeAll(obd_rx_buf, dtcBuf);
								printf("【Mode 03】存储故障码: %s\r\n", dtcBuf);
								break;

						case OBD_MODE_04:
								// 清除故障码 应答
								printf("【Mode 04】清除故障码成功\r\n");
								break;

						case OBD_MODE_05:
								// 氧传感器测试结果
								printf("【Mode 05】氧传感器测试结果\r\n");
								printf("原始数据: ");
								for(int i=0; i<obd_rx_len; i++)
										printf("%02X ", obd_rx_buf[i]);
								printf("\r\n");
								break;

						case OBD_MODE_06:
								// 系统监控测试结果
								printf("【Mode 06】系统监控测试结果\r\n");
								printf("原始数据: ");
								for(int i=0; i<obd_rx_len; i++)
										printf("%02X ", obd_rx_buf[i]);
								printf("\r\n");
								break;

						case OBD_MODE_07:
								// 读取【待定/历史故障码】
								OBD_DTC_DecodeAll(obd_rx_buf, dtcBuf);
								printf("【Mode 07】待定故障码: %s\r\n", dtcBuf);
								break;

						case OBD_MODE_08:
								// 系统控制
								printf("【Mode 08】系统控制应答\r\n");
								break;

						case OBD_MODE_09:
								// 车辆信息 VIN / 校准ID
								OBD_VIN_Parse(obd_rx_buf, vinBuf);
								printf("【Mode 09】VIN 车架号: %s\r\n", vinBuf);
								break;

						case OBD_MODE_0A:
								// 读取【永久故障码】
								OBD_DTC_DecodeAll(obd_rx_buf, dtcBuf);
								printf("【Mode 0A】永久故障码: %s\r\n", dtcBuf);
								break;

						default:
								// 未知模式
								printf("未知模式，原始数据: ");
								for(int i=0; i<obd_rx_len; i++)
										printf("%02X ", obd_rx_buf[i]);
								printf("\r\n");
								break;
				}
				printf("==================================================\r\n");
		}
}
//=====================================================================
// CAN2 RX0 中断  ISO-TP 单帧/首帧/连续帧 自动重组
//=====================================================================
void CAN1_RX0_IRQHandler(void)
{
    can_rx_msg_t rxmsg;
    uint8_t i;
	
    if(can_it_flag_get(CAN1, CAN_IT_FMP0))
    {
       // CAN_ClearITPendingBit(CAN1, CAN_IT_FMP0);
        can_receive(CAN1, CAN_FIFO_0, &rxmsg);

        if(rxmsg.std_id != OBD_ECU_ID) return;

        uint8_t type = rxmsg.data[0] >> 4;
			
        switch(type)
        {
            case 0x00: // 单帧
                obd_rx_len = rxmsg.data[0] & 0x0F;
                for(i=0; i<obd_rx_len; i++)
                    obd_rx_buf[i] = rxmsg.data[i+1];
                obd_rx_flag = 1;
                break;

            case 0x01: // 首帧
                iso_total_len = (rxmsg.data[0]&0x0F)<<8 | rxmsg.data[1];
                iso_recv_cnt = 0;
                for(i=2; i<8; i++)
                    obd_rx_buf[iso_recv_cnt++] = rxmsg.data[i];
						
                // 发送流控帧
                uint8_t flow[8] = {0x30,0x00,0x00,0,0,0,0,0};
                CAN_Send_Std_Msg(OBD_TOOL_ID, flow, 8);
                break;

            case 0x02: // 连续帧
                for(i=1; i<8; i++)
                {
                    if(iso_recv_cnt >= iso_total_len) break;
                    obd_rx_buf[iso_recv_cnt++] = rxmsg.data[i];
                }
                if(iso_recv_cnt >= iso_total_len)
                {
                    obd_rx_len = iso_total_len;
                    obd_rx_flag = 1;
                }
                break;
            default: break;
        }
				
				//接收处理
				Respond();
    }
}



//=====================================================================
// CAN2 RX0 中断  ISO-TP 单帧/首帧/连续帧 自动重组
//=====================================================================
void CAN2_RX0_IRQHandler(void)
{
    can_rx_msg_t rxmsg;
    uint8_t i;
	
    if(can_it_flag_get(CAN2, CAN_IT_FMP0))
    {
       // CAN_ClearITPendingBit(CAN2, CAN_IT_FMP0);
        can_receive(CAN2, CAN_FIFO_0, &rxmsg);

        if(rxmsg.std_id != OBD_ECU_ID) return;

        uint8_t type = rxmsg.data[0] >> 4;
			
        switch(type)
        {
            case 0x00: // 单帧
                obd_rx_len = rxmsg.data[0] & 0x0F;
                for(i=0; i<obd_rx_len; i++)
                    obd_rx_buf[i] = rxmsg.data[i+1];
                obd_rx_flag = 1;
                break;

            case 0x01: // 首帧
                iso_total_len = (rxmsg.data[0]&0x0F)<<8 | rxmsg.data[1];
                iso_recv_cnt = 0;
                for(i=2; i<8; i++)
                    obd_rx_buf[iso_recv_cnt++] = rxmsg.data[i];
                // 发送流控帧
                uint8_t flow[8] = {0x30,0x00,0x00,0,0,0,0,0};
                CAN_Send_Std_Msg(OBD_TOOL_ID, flow, 8);
                break;

            case 0x02: // 连续帧
                for(i=1; i<8; i++)
                {
                    if(iso_recv_cnt >= iso_total_len) break;
                    obd_rx_buf[iso_recv_cnt++] = rxmsg.data[i];
                }
                if(iso_recv_cnt >= iso_total_len)
                {
                    obd_rx_len = iso_total_len;
                    obd_rx_flag = 1;
                }
                break;
            default: break;
        }
				
				//接收处理
				Respond();
    }
}

