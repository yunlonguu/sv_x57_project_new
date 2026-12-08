/**
 * @file app_can.c
 * @brief CAN通信应用层实现
 * @date 2026-07-01
 *
 * @note 调用链: App → Server → BSP → HAL
 *       App 层仅通过 Server 层接口操作 CAN，包含：
 *       - 服务初始化 (sv_server_can_init, 内部自治轮询线程)
 *       - 通道初始化 (sv_server_can_channel_init)
 *       - 通道启停  (sv_server_can_start / sv_server_can_stop)
 *       - 帧收发    (sv_server_can_read_msg / sv_server_can_write_msg)
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "app_can.h"
#include "common_log.h"
#include "sv_os.h"
#include "sv_period_sched_lib.h"
#include "sv_countdown_tick_lib.h"
#include "bf0_hal.h"
#include "bf0_hal_can.h"
#include "bf0_pin_const.h"
#include <string.h>

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief App层定义CAN通道数量 */
#define APP_CAN_CHANNEL_COUNT  1

/** @brief CAN 波特率 (bit/s) */
#define APP_CAN_BAUDRATE            500000U

/** @brief CAN2 周期发送间隔 (ms) */
#define APP_CAN2_TX_INTERVAL_MS     2000U

/** @brief CAN2 发送线程栈大小 */
#define APP_CAN2_TX_STACK_SIZE      1024U

/** @brief CAN2 发送线程优先级 */
#define APP_CAN2_TX_PRIORITY        15

/** @brief CAN2 周期发送标准帧 ID */
#define APP_CAN2_TX_ID              0x100

/** @brief CAN2 周期发送扩展帧 ID (29 位, 0x00000000 ~ 0x1FFFFFFF) */
#define APP_CAN2_TX_EXT_ID          0x11

/** @brief CAN2 接收滤波器模式选择
 *  @par  1 = 接收所有帧 ID (掩码全 0, 不过滤)
 *  @par  0 = 只接收固定标准帧 ID 列表 (精确匹配, 见 APP_CAN2_RX_STD_IDS) */
#define APP_CAN2_RX_FILTER_ALL      0U

/** @brief CAN2 固定接收的标准帧 ID 列表 (仅 APP_CAN2_RX_FILTER_ALL=0 时生效) */
#define APP_CAN2_RX_STD_IDS         { 0x100U, 0x200U, 0x300U }
#define APP_CAN2_RX_STD_ID_COUNT    3U

/** @brief CH1 周期收发线程配置 */
#define APP_CAN1_TASK_STACK_SIZE    2096U      /**< 线程栈大小 (含 SV_LOG_INFO 格式化缓冲) */
#define APP_CAN1_TASK_PRIORITY      15         /**< 线程优先级 */
#define APP_CAN1_TX_INTERVAL_MS     2000U      /**< 发送周期(ms) */
#define APP_CAN1_TX_ID              0x100      /**< 周期发送的标准帧 ID */

/* ======================================================================
 * 周期发送调度配置 (基于 sv_period_sched_lib)
 * ====================================================================== */

/** @brief 调度节拍 (ms); RT_TICK_PER_SECOND=1000, 故最小分辨率为 1ms */
#define APP_CAN_PERIOD_TX_TICK_MS       1U

/** @brief 每 tick 最多触发几次发送回调
 *  @note 500kbps 下标准 8 字节帧约 222us, 1ms 理论可容纳约 4 帧。
 *        相位错开后任一 tick 最多 1 帧到期, 留足余量避免触发顺延干扰测量 */
#define APP_CAN_PERIOD_TX_BUDGET        4U

/** @brief 库内部调度线程栈大小 (字节) */
#define APP_CAN_PERIOD_TX_STACK_SIZE    1048U

/** @brief 库内部调度线程优先级
 *  @note RT-Thread 有效范围 0~31, 数值越小优先级越高。
 *        8 明显高于 app 任务(15) 与 can_poll(29), 使相位/周期判定抖动最小 */
#define APP_CAN_PERIOD_TX_PRIORITY      10U

/** @brief 周期发送数据长度 (标准数据帧 8 字节) */
#define APP_CAN_PERIOD_TX_DLC           8U

/** @brief 周期发送使用的 CAN 通道 */
#define APP_CAN_PERIOD_TX_CH            APP_CAN_CH1

/* ---- 周期发送分组配置 ---- */

/** @brief 10ms 组帧数量 */
#define APP_CAN_PERIOD_TX_CNT_10MS      5U

/** @brief 50ms 组帧数量 */
#define APP_CAN_PERIOD_TX_CNT_50MS      10U

/** @brief 100ms 组帧数量 */
#define APP_CAN_PERIOD_TX_CNT_100MS     5U

/** @brief 分组数量 */
#define APP_CAN_PERIOD_TX_GROUP_COUNT   3U

/** @brief 周期发送条目总数 (10ms*5 + 50ms*10 + 100ms*5 = 20) */
#define APP_CAN_PERIOD_TX_ITEM_COUNT \
    (APP_CAN_PERIOD_TX_CNT_10MS + APP_CAN_PERIOD_TX_CNT_50MS + APP_CAN_PERIOD_TX_CNT_100MS)

/** @brief 10ms 组起始 CAN ID (占用 0x501 ~ 0x505) */
#define APP_CAN_PERIOD_TX_ID_10MS_BASE  0x501U

/** @brief 50ms 组起始 CAN ID (占用 0x510 ~ 0x519) */
#define APP_CAN_PERIOD_TX_ID_50MS_BASE  0x510U

/** @brief 100ms 组起始 CAN ID (占用 0x520 ~ 0x524) */
#define APP_CAN_PERIOD_TX_ID_100MS_BASE 0x520U

/* ---- 事件发送配置 (值变化才发, 由 sv_period_sched_trigger 激活) ---- */

/** @brief 事件发送条目总数 (演示 SINGLE / BURST / HOLD 三种模式各 1 条) */
#define APP_CAN_EVENT_TX_CNT           3U

/** @brief 事件帧 CAN ID (注册到调度器, 等待 trigger 激活后才发送) */
#define APP_CAN_EVENT_TX_ID_SINGLE     0x601U  /**< 触发后发 1 帧即停              */
#define APP_CAN_EVENT_TX_ID_BURST      0x602U  /**< 触发后连发 N 帧, 帧间带间隔    */
#define APP_CAN_EVENT_TX_ID_HOLD       0x603U  /**< 触发后按周期持续发送, 直到 stop */

/* ---- 新 TX 调度器 (sv_can_tx_sched_*) 事件帧 ----
 * 三种事件语义:
 *   A 触发后周期     : 收到触发帧后按周期持续发送, 收到停止帧后停止
 *   B 触发后发送N帧  : 收到触发帧后连续发送 N 帧即自动停止
 *   C 触发后周期发送 : 收到触发帧后按周期持续发送, 收到停止帧后停止 (与 A 区分用不同周期)
 */
#define APP_CAN_TX_SCHED_EVENT_ID_A    0x610U  /**< 事件A: 触发后周期(HOLD)       */
#define APP_CAN_TX_SCHED_EVENT_ID_B    0x611U  /**< 事件B: 触发后发送N帧          */
#define APP_CAN_TX_SCHED_EVENT_ID_C    0x612U  /**< 事件C: 触发后周期发送(HOLD)   */
#define APP_CAN_TX_SCHED_EVENT_N_COUNT 20U     /**< 事件B: 触发后连发帧数         */

/** @brief BURST 模式: 突发帧数与帧间隔 */
#define APP_CAN_EVENT_BURST_COUNT      3U
#define APP_CAN_EVENT_BURST_PERIOD_MS  20U

/** @brief HOLD 模式: 持续发送周期 */
#define APP_CAN_EVENT_HOLD_PERIOD_MS   50U

/** @brief 外部命令帧 ID (演示用: RX 收到即作为"值变化"触发源) */
#define APP_CAN_EVENT_TRIG_ID_SINGLE   0x701U  /**< 触发 SINGLE 事件 */
#define APP_CAN_EVENT_TRIG_ID_BURST    0x702U  /**< 触发 BURST 事件  */
#define APP_CAN_EVENT_TRIG_ID_HOLD     0x703U  /**< 触发 HOLD 事件   */
#define APP_CAN_EVENT_STOP_ID_HOLD     0x704U  /**< 停止 HOLD 事件   */

/** @brief 新 TX 调度器事件命令帧 ID (RX 收到即触发/停止对应事件帧) */
#define APP_CAN_TX_SCHED_TRIG_ID       0x710U  /**< 触发 A/B/C 三个事件帧开始发送 */
#define APP_CAN_TX_SCHED_STOP_ID       0x711U  /**< 停止 A/C 两个持续周期事件帧   */

/** @brief 事件条目优先级 (高于周期帧的 0~19, 数字越大优先级越低, 不抢占周期帧) */
#define APP_CAN_EVENT_PRIO_SINGLE      25U
#define APP_CAN_EVENT_PRIO_BURST       26U
#define APP_CAN_EVENT_PRIO_HOLD        27U

/** @brief 接收打印线程栈大小 (字节)
 *  @note 需大于发送线程栈: SV_LOG_INFO 格式化一帧日志约需 200+ 字节栈 */
#define APP_CAN_PERIOD_RX_STACK_SIZE    2096U

/** @brief 接收打印线程优先级
 *  @note 20 低于调度线程(8) 与 app 任务(15), 保证打印不影响发送时序精度 */
#define APP_CAN_PERIOD_RX_PRIORITY      20U

/** @brief 接收打印线程轮询周期 (ms)
 *  @note 10ms 轮询一次; Server RX 队列深 128, 足够缓冲突发帧 */
#define APP_CAN_PERIOD_RX_INTERVAL_MS   10U

/** @brief 接收打印使用的 CAN 通道 */
#define APP_CAN_PERIOD_RX_CH            APP_CAN_CH1

/* ======================================================================
 * 倒计时演示配置 (基于 sv_countdown_tick_lib)
 * ====================================================================== */

/** @brief 倒计时演示线程栈大小 (含 SV_LOG_INFO 格式化缓冲) */
#define APP_CAN_CD_STACK_SIZE       1048U

/** @brief 倒计时演示线程优先级
 *  @note 数值越大优先级越低。
 *        周期发送线程=8, can_poll=29: 取 12 使本线程**不被 can_poll 抢占**,
 *        同时不高于硬实时的周期发送线程, 兼顾判定抖动与周期发送实时性 */
#define APP_CAN_CD_PRIORITY         12

/** @brief 倒计时心跳周期 (ms)
 *  @note 该周期即计时分辨率: 单次到期判定延迟为 0 ~ 1 个 tick。
 *        取 1ms (RT_TICK_PER_SECOND=1000) 可将判定抖动压到 ±1ms 量级;
 *        取 10ms 时理论抖动即 0~10ms, 实测间隔会在 100±10ms 间摆动 */
#define APP_CAN_CD_TICK_MS          1U

/** @brief 倒计时事件 100ms */
#define APP_CAN_CD_PERIOD_100MS     100U

/** @brief 倒计时事件 500ms */
#define APP_CAN_CD_PERIOD_500MS     500U

/** @brief 倒计时事件 1s */
#define APP_CAN_CD_PERIOD_1S        1000U

/** @brief 倒计时事件数量 */
#define APP_CAN_CD_EVT_COUNT        3U

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief 周期发送分组描述 (静态配置表项)
 * @note 同一分组内各帧周期相同, 仅 CAN ID 与优先级按序递增
 */
typedef struct {
    sv_can_message_t *frames;      /**< 本组帧数组首地址 */
    sv_uint32_t       id_base;     /**< 本组起始 CAN ID  */
    sv_uint16_t       period_ms;   /**< 本组周期 (ms)    */
    sv_uint8_t        count;       /**< 本组帧数量       */
    sv_uint8_t        prio_base;   /**< 本组起始优先级   */
} app_can_period_group_t;

/**
 * @brief 周期发送初始化上下文 (局部变量超过3个, 统一结构体管理)
 */
typedef struct {
    sv_period_sched_cfg_t            cfg;      /**< 调度器配置          */
    const sv_server_can_default_cfg_t *def_cfg; /**< 板载默认配置        */
    sv_server_can_default_cfg_t      ch_cfg;   /**< Server 通道配置(含ID表) */
    const app_can_period_group_t    *grp;      /**< 当前分组            */
    sv_can_message_t                *f;        /**< 当前帧              */
    sv_psched_item_cfg_t             item;     /**< 注册用条目配置      */
    sv_err_t                         rtn;      /**< 返回码              */
    sv_can_err_t                     can_rtn;  /**< CAN Server 返回码   */
    sv_uint8_t                       i;        /**< 分组索引            */
    sv_uint8_t                       j;        /**< 组内索引            */
    sv_uint8_t                       d;        /**< 数据域索引          */
    sv_uint8_t                       k;        /**< 全局条目索引        */
    sv_int32_t                       slot;     /**< register 返回槽位号 */
} app_can_period_ctx_t;

/**
 * @brief 接收打印线程上下文 (局部变量超过3个, 统一结构体管理)
 */
typedef struct {
    sv_int32_t        rx_count;   /**< 本次读到的帧数   */
    sv_can_message_t  frame;      /**< 接收帧缓冲区     */
    sv_uint16_t       loop;       /**< 统计打印分频计数 */
} app_can_period_rx_ctx_t;

/**
 * @brief 倒计时事件描述 (静态配置表项)
 */
typedef struct {
    const char  *name;       /**< 事件名 (日志)   */
    sv_uint32_t  period_ms;  /**< 周期 (ms)       */
    sv_cd_eid_t *eid;        /**< eid 存放位置    */
} app_can_cd_item_t;

/**
 * @brief 倒计时注册上下文 (局部变量超过3个, 统一结构体管理)
 */
typedef struct {
    sv_cd_cfg_t              cfg;   /**< 事件配置       */
    const app_can_cd_item_t *it;    /**< 当前配置表项   */
    sv_cd_eid_t              eid;   /**< register 返回值 */
    sv_uint8_t               i;     /**< 配置表索引     */
} app_can_cd_ctx_t;

/**
 * @brief 倒计时心跳上下文 (局部变量超过3个, 统一结构体管理)
 */
typedef struct {
    sv_uint32_t now;    /**< 本次循环时刻 (ms)         */
    sv_uint32_t delta;  /**< 与上次到期的间隔 (ms)     */
    sv_uint8_t  i;      /**< 事件索引                  */
} app_can_cd_tick_ctx_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief 应用层CAN ID配置表 (示例)
 * @note 定义App层需要监听/交互的CAN ID及其丢失检测参数
 *       实际项目中根据整车网络协议定义
 */
static const sv_can_rx_config_item_t s_can_rx_config_items[] = {
    /* 标准帧数据帧 */
    {
        .can_id           = 0x100U,
        .frame_format     = SV_CAN_FRAME_FORMAT_STD,
        .frame_type       = SV_CAN_FRAME_TYPE_DATA,
        .cycle_ms         = 100,
        .loss_type        = SV_CAN_LOSS_TYPE_TIME,
        .loss_time_ms     = 300,
        .loss_cycle_count = 0,
    },
    {
        .can_id           = 0x200U,
        .frame_format     = SV_CAN_FRAME_FORMAT_STD,
        .frame_type       = SV_CAN_FRAME_TYPE_DATA,
        .cycle_ms         = 100,
        .loss_type        = SV_CAN_LOSS_TYPE_TIME,
        .loss_time_ms     = 300,
        .loss_cycle_count = 0,
    },
    {
        .can_id           = 0x300U,
        .frame_format     = SV_CAN_FRAME_FORMAT_STD,
        .frame_type       = SV_CAN_FRAME_TYPE_DATA,
        .cycle_ms         = 50,
        .loss_type        = SV_CAN_LOSS_TYPE_TIME,
        .loss_time_ms     = 150,
        .loss_cycle_count = 0,
    },
    {
        .can_id           = 0x400U,
        .frame_format     = SV_CAN_FRAME_FORMAT_STD,
        .frame_type       = SV_CAN_FRAME_TYPE_DATA,
        .cycle_ms         = 20,
        .loss_type        = SV_CAN_LOSS_TYPE_TIME,
        .loss_time_ms     = 60,
        .loss_cycle_count = 0,
    },
    {
        .can_id           = 0x710U,
        .frame_format     = SV_CAN_FRAME_FORMAT_STD,
        .frame_type       = SV_CAN_FRAME_TYPE_DATA,
        .cycle_ms         = 50,
        .loss_type        = SV_CAN_LOSS_TYPE_TIME,
        .loss_time_ms     = 150,
        .loss_cycle_count = 0,
    },
    /* 扩展帧数据帧 (ID > 0x7FF, 29位) */
    {
        .can_id           = 0x18FF50E5U,
        .frame_format     = SV_CAN_FRAME_FORMAT_EXT,
        .frame_type       = SV_CAN_FRAME_TYPE_DATA,
        .cycle_ms         = 50,
        .loss_type        = SV_CAN_LOSS_TYPE_TIME,
        .loss_time_ms     = 150,
        .loss_cycle_count = 0,
    },

    /* 事件触发/停止命令帧 (外部上位机/ECU 发送, 被 RX 接收后激活/停止事件, 非周期, 仅作接收放通) */
    {
        .can_id           = APP_CAN_EVENT_TRIG_ID_SINGLE,
        .frame_format     = SV_CAN_FRAME_FORMAT_STD,
        .frame_type       = SV_CAN_FRAME_TYPE_DATA,
        .cycle_ms         = 0U,
        .loss_type        = SV_CAN_LOSS_TYPE_TIME,
        .loss_time_ms     = 0U,
        .loss_cycle_count = 0U,
    },
    {
        .can_id           = APP_CAN_EVENT_TRIG_ID_BURST,
        .frame_format     = SV_CAN_FRAME_FORMAT_STD,
        .frame_type       = SV_CAN_FRAME_TYPE_DATA,
        .cycle_ms         = 0U,
        .loss_type        = SV_CAN_LOSS_TYPE_TIME,
        .loss_time_ms     = 0U,
        .loss_cycle_count = 0U,
    },
    {
        .can_id           = APP_CAN_EVENT_TRIG_ID_HOLD,
        .frame_format     = SV_CAN_FRAME_FORMAT_STD,
        .frame_type       = SV_CAN_FRAME_TYPE_DATA,
        .cycle_ms         = 0U,
        .loss_type        = SV_CAN_LOSS_TYPE_TIME,
        .loss_time_ms     = 0U,
        .loss_cycle_count = 0U,
    },
    {
        .can_id           = APP_CAN_EVENT_STOP_ID_HOLD,
        .frame_format     = SV_CAN_FRAME_FORMAT_STD,
        .frame_type       = SV_CAN_FRAME_TYPE_DATA,
        .cycle_ms         = 0U,
        .loss_type        = SV_CAN_LOSS_TYPE_TIME,
        .loss_time_ms     = 0U,
        .loss_cycle_count = 0U,
    },
};

/** @brief CAN ID 配置数量 */
#define APP_CAN_ID_COUNT  (sizeof(s_can_rx_config_items) / sizeof(s_can_rx_config_items[0]))

/**
 * @brief 应用层 CAN TX 发送配置表 (由 Server 层内部 TX 调度器 sv_can_tx_sched_* 驱动)
 * @note 与 sv_period_sched 演示用的 ID(0x501~0x524 / 0x601~0x603) 错开, 避免重复发送。
 *       周期条目: 注册即可按素数错峰首发、按周期续发(armed=1);
 *       事件条目: 需外部调用 sv_server_can_tx_sched_trigger 激活, 收到停止帧后调用 sv_server_can_tx_sched_stop。
 *       本表共 25 条: 10ms*5 + 20ms*5 + 50ms*5 + 100ms*7 + 事件*3。
 */
static const sv_can_tx_config_item_t s_can_tx_config_items[] = {
    /* ---------- 周期组 10ms (5 条, 优先级 0~4) ---------- */
    {
        .can_id          = 0x540U,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,          /* HOLD: 持续发送 */
        .send_period_ms  = 10U,
        .priority        = 0U,
        .dlc             = 8U,
        .data            = {0x10U, 0x01U, 0x02U, 0x03U, 0x04U, 0x05U, 0x06U, 0x07U},
    },
    {
        .can_id          = 0x541U,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 10U,
        .priority        = 1U,
        .dlc             = 8U,
        .data            = {0x10U, 0x11U, 0x12U, 0x13U, 0x14U, 0x15U, 0x16U, 0x17U},
    },
    {
        .can_id          = 0x542U,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 10U,
        .priority        = 2U,
        .dlc             = 8U,
        .data            = {0x10U, 0x21U, 0x22U, 0x23U, 0x24U, 0x25U, 0x26U, 0x27U},
    },
    {
        .can_id          = 0x543U,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 10U,
        .priority        = 3U,
        .dlc             = 8U,
        .data            = {0x10U, 0x31U, 0x32U, 0x33U, 0x34U, 0x35U, 0x36U, 0x37U},
    },
    {
        .can_id          = 0x544U,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 10U,
        .priority        = 4U,
        .dlc             = 8U,
        .data            = {0x10U, 0x41U, 0x42U, 0x43U, 0x44U, 0x45U, 0x46U, 0x47U},
    },
    /* ---------- 周期组 20ms (5 条, 优先级 5~9) ---------- */
    {
        .can_id          = 0x545U,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 20U,
        .priority        = 5U,
        .dlc             = 8U,
        .data            = {0x20U, 0x01U, 0x02U, 0x03U, 0x04U, 0x05U, 0x06U, 0x07U},
    },
    {
        .can_id          = 0x546U,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 20U,
        .priority        = 6U,
        .dlc             = 8U,
        .data            = {0x20U, 0x11U, 0x12U, 0x13U, 0x14U, 0x15U, 0x16U, 0x17U},
    },
    {
        .can_id          = 0x547U,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 20U,
        .priority        = 7U,
        .dlc             = 8U,
        .data            = {0x20U, 0x21U, 0x22U, 0x23U, 0x24U, 0x25U, 0x26U, 0x27U},
    },
    {
        .can_id          = 0x548U,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 20U,
        .priority        = 8U,
        .dlc             = 8U,
        .data            = {0x20U, 0x31U, 0x32U, 0x33U, 0x34U, 0x35U, 0x36U, 0x37U},
    },
    {
        .can_id          = 0x549U,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 20U,
        .priority        = 9U,
        .dlc             = 8U,
        .data            = {0x20U, 0x41U, 0x42U, 0x43U, 0x44U, 0x45U, 0x46U, 0x47U},
    },
    /* ---------- 周期组 50ms (5 条, 优先级 10~14) ---------- */
    {
        .can_id          = 0x54AU,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 50U,
        .priority        = 10U,
        .dlc             = 8U,
        .data            = {0x50U, 0x01U, 0x02U, 0x03U, 0x04U, 0x05U, 0x06U, 0x07U},
    },
    {
        .can_id          = 0x54BU,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 50U,
        .priority        = 11U,
        .dlc             = 8U,
        .data            = {0x50U, 0x11U, 0x12U, 0x13U, 0x14U, 0x15U, 0x16U, 0x17U},
    },
    {
        .can_id          = 0x54CU,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 50U,
        .priority        = 12U,
        .dlc             = 8U,
        .data            = {0x50U, 0x21U, 0x22U, 0x23U, 0x24U, 0x25U, 0x26U, 0x27U},
    },
    {
        .can_id          = 0x54DU,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 50U,
        .priority        = 13U,
        .dlc             = 8U,
        .data            = {0x50U, 0x31U, 0x32U, 0x33U, 0x34U, 0x35U, 0x36U, 0x37U},
    },
    {
        .can_id          = 0x54EU,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 50U,
        .priority        = 14U,
        .dlc             = 8U,
        .data            = {0x50U, 0x41U, 0x42U, 0x43U, 0x44U, 0x45U, 0x46U, 0x47U},
    },
    /* ---------- 周期组 100ms (7 条, 优先级 15~21) ---------- */
    {
        .can_id          = 0x54FU,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 100U,
        .priority        = 15U,
        .dlc             = 8U,
        .data            = {0x60U, 0x01U, 0x02U, 0x03U, 0x04U, 0x05U, 0x06U, 0x07U},
    },
    {
        .can_id          = 0x550U,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 100U,
        .priority        = 16U,
        .dlc             = 8U,
        .data            = {0x60U, 0x11U, 0x12U, 0x13U, 0x14U, 0x15U, 0x16U, 0x17U},
    },
    {
        .can_id          = 0x551U,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 100U,
        .priority        = 17U,
        .dlc             = 8U,
        .data            = {0x60U, 0x21U, 0x22U, 0x23U, 0x24U, 0x25U, 0x26U, 0x27U},
    },
    {
        .can_id          = 0x552U,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 100U,
        .priority        = 18U,
        .dlc             = 8U,
        .data            = {0x60U, 0x31U, 0x32U, 0x33U, 0x34U, 0x35U, 0x36U, 0x37U},
    },
    {
        .can_id          = 0x553U,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 100U,
        .priority        = 19U,
        .dlc             = 8U,
        .data            = {0x60U, 0x41U, 0x42U, 0x43U, 0x44U, 0x45U, 0x46U, 0x47U},
    },
    {
        .can_id          = 0x554U,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 100U,
        .priority        = 20U,
        .dlc             = 8U,
        .data            = {0x60U, 0x51U, 0x52U, 0x53U, 0x54U, 0x55U, 0x56U, 0x57U},
    },
    {
        .can_id          = 0x555U,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_PERIODIC,
        .send_count      = 0xFFFFU,
        .send_period_ms  = 100U,
        .priority        = 21U,
        .dlc             = 8U,
        .data            = {0x60U, 0x61U, 0x62U, 0x63U, 0x64U, 0x65U, 0x66U, 0x67U},
    },
    /* ---------- 事件组 (3 条) ----------
     * 事件A 0x610: 触发后周期(HOLD, 20ms)            —— 触发帧 0x710, 停止帧 0x711
     * 事件B 0x611: 触发后发送 N 帧(20 帧, 50ms)      —— 触发帧 0x710, 发完自动停止
     * 事件C 0x612: 触发后周期发送(HOLD, 100ms)       —— 触发帧 0x710, 停止帧 0x711
     */
    {
        .can_id          = APP_CAN_TX_SCHED_EVENT_ID_A,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_EVENT,
        .send_count      = 0xFFFFU,          /* HOLD: 持续发送直到 stop */
        .send_period_ms  = 20U,
        .priority        = 25U,
        .dlc             = 8U,
        .data            = {0xA1U, 0xA2U, 0xA3U, 0xA4U, 0xA5U, 0xA6U, 0xA7U, 0xA8U},
    },
    {
        .can_id          = APP_CAN_TX_SCHED_EVENT_ID_B,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_EVENT,
        .send_count      = APP_CAN_TX_SCHED_EVENT_N_COUNT,  /* 触发后连发 N 帧即停 */
        .send_period_ms  = 50U,
        .priority        = 26U,
        .dlc             = 8U,
        .data            = {0xB1U, 0xB2U, 0xB3U, 0xB4U, 0xB5U, 0xB6U, 0xB7U, 0xB8U},
    },
    {
        .can_id          = APP_CAN_TX_SCHED_EVENT_ID_C,
        .frame_format    = SV_CAN_FRAME_FORMAT_STD,
        .frame_type      = SV_CAN_FRAME_TYPE_DATA,
        .tx_type         = SV_CAN_TX_TYPE_EVENT,
        .send_count      = 0xFFFFU,          /* HOLD: 持续发送直到 stop */
        .send_period_ms  = 100U,
        .priority        = 27U,
        .dlc             = 8U,
        .data            = {0xC1U, 0xC2U, 0xC3U, 0xC4U, 0xC5U, 0xC6U, 0xC7U, 0xC8U},
    },
};

/** @brief CAN TX 配置数量 */
#define APP_CAN_TX_CONFIG_COUNT  (sizeof(s_can_tx_config_items) / sizeof(s_can_tx_config_items[0]))

/** @brief CAN1 原厂 HAL 句柄 (app_can1_pa00_tx_pa03_rx_init 使用) */
static CAN_HandleTypeDef s_hcan1;

/** @brief CAN2 原厂 HAL 句柄 (app_can2_pa02_rx_pa11_tx_init 使用) */
static CAN_HandleTypeDef s_hcan2;

/* ----------------------------------------------------------------------
 * 周期发送调度 (基于 sv_period_sched_lib)
 * ---------------------------------------------------------------------- */

/** @brief 周期发送调度器句柄 (由库内部静态池分配, 不透明指针) */
static sv_period_sched_t *s_can_period_sched;

/** @brief emit 写入 Server TX 队列失败累计 (丢帧定位: >0 即队列满) */
static volatile sv_uint32_t s_can_tx_write_fail_cnt;

/** @brief 10ms 组帧缓冲区 (5 帧) */
static sv_can_message_t s_can_frame_10ms[APP_CAN_PERIOD_TX_CNT_10MS];

/** @brief 50ms 组帧缓冲区 (10 帧) */
static sv_can_message_t s_can_frame_50ms[APP_CAN_PERIOD_TX_CNT_50MS];

/** @brief 100ms 组帧缓冲区 (5 帧) */
static sv_can_message_t s_can_frame_100ms[APP_CAN_PERIOD_TX_CNT_100MS];

/** @brief 事件发送帧缓冲区 (3 帧: SINGLE / BURST / HOLD 各 1) */
static sv_can_message_t s_can_frame_event[APP_CAN_EVENT_TX_CNT];

/** @brief 事件条目注册后返回的槽位号 (trigger / stop 调用时使用) */
static sv_int32_t s_can_evt_slot[APP_CAN_EVENT_TX_CNT];

/**
 * @brief 周期发送事件名表 (与注册顺序一一对应, 供日志打印)
 * @note 顺序必须与 s_can_period_groups 展开后的顺序一致
 */
static const char *const s_can_period_names[APP_CAN_PERIOD_TX_ITEM_COUNT] = {
    /* 10ms 组 (5 帧) */
    "c10_0", "c10_1", "c10_2", "c10_3", "c10_4",
    /* 50ms 组 (10 帧) */
    "c50_0", "c50_1", "c50_2", "c50_3", "c50_4",
    "c50_5", "c50_6", "c50_7", "c50_8", "c50_9",
    /* 100ms 组 (5 帧) */
    "c100_0", "c100_1", "c100_2", "c100_3", "c100_4"
};

/**
 * @brief 周期发送分组静态配置表
 * @note 必须按周期从短到长排列: 库采用"先注册者优先挑相位"策略,
 *       乱序会导致短周期(高优先级)帧拿到劣化相位
 * @note 预期自动分配相位 (库按 gcd 判据计算):
 *       10ms 组 → 0,1,2,3,4
 *       50ms 组 → 5,6,7,8,9,15,16,17,18,19
 *       100ms组 → 25,26,27,28,29
 *       全部 20 条两两判据均为零碰撞
 */
static const app_can_period_group_t s_can_period_groups[APP_CAN_PERIOD_TX_GROUP_COUNT] = {
    {
        .frames    = s_can_frame_10ms,
        .id_base   = APP_CAN_PERIOD_TX_ID_10MS_BASE,
        .period_ms = 10U,
        .count     = APP_CAN_PERIOD_TX_CNT_10MS,
        .prio_base = 0U
    },
    {
        .frames    = s_can_frame_50ms,
        .id_base   = APP_CAN_PERIOD_TX_ID_50MS_BASE,
        .period_ms = 50U,
        .count     = APP_CAN_PERIOD_TX_CNT_50MS,
        .prio_base = APP_CAN_PERIOD_TX_CNT_10MS
    },
    {
        .frames    = s_can_frame_100ms,
        .id_base   = APP_CAN_PERIOD_TX_ID_100MS_BASE,
        .period_ms = 100U,
        .count     = APP_CAN_PERIOD_TX_CNT_100MS,
        .prio_base = (APP_CAN_PERIOD_TX_CNT_10MS + APP_CAN_PERIOD_TX_CNT_50MS)
    }
};

/* ----------------------------------------------------------------------
 * 倒计时演示 (基于 sv_countdown_tick_lib)
 * ---------------------------------------------------------------------- */

/** @brief 倒计时实例句柄 (由 sv_countdown_create 从库静态池分配) */
static sv_cd_t *s_can_cd = SV_NULL;

/** @brief 100ms 事件 ID */
static sv_cd_eid_t s_can_cd_eid_100ms = SV_CD_EID_INVALID;

/** @brief 500ms 事件 ID */
static sv_cd_eid_t s_can_cd_eid_500ms = SV_CD_EID_INVALID;

/** @brief 1s 事件 ID */
static sv_cd_eid_t s_can_cd_eid_1s = SV_CD_EID_INVALID;

/** @brief 各事件上次到期时刻 (ms), 用于打印实际间隔 (诊断用) */
static sv_uint32_t s_can_cd_last_ms[APP_CAN_CD_EVT_COUNT];

/**
 * @brief 倒计时事件静态配置表 (轮询方式: cb = SV_NULL, 由本文件线程查询并打印)
 */
static const app_can_cd_item_t s_can_cd_items[APP_CAN_CD_EVT_COUNT] = {
    {
        .name      = "cd_100ms",
        .period_ms = APP_CAN_CD_PERIOD_100MS,
        .eid       = &s_can_cd_eid_100ms
    },
    {
        .name      = "cd_500ms",
        .period_ms = APP_CAN_CD_PERIOD_500MS,
        .eid       = &s_can_cd_eid_500ms
    },
    {
        .name      = "cd_1s",
        .period_ms = APP_CAN_CD_PERIOD_1S,
        .eid       = &s_can_cd_eid_1s
    }
};

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/** @brief CAN2 周期发送线程入口 */
static void app_can2_tx_entry(void *argument);

/** @brief 周期到触发的发送回调 (库内部线程上下文, 禁止阻塞/耗时/打日志) */
static void app_can_period_emit(void *arg);

/** @brief 周期发送的接收打印线程入口 (读空接收队列并打印) */
static void app_can_period_rx_entry(void *argument);

/** @brief 倒计时演示线程入口 (心跳 + 查询到期并打印) */
static void app_can_cd_entry(void *argument);

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 周期到触发的发送回调
 * @param arg 注册时传入的帧缓冲区指针
 *
 * @note 执行上下文: 库内部调度线程 (优先级 8)
 * @warning 本函数禁止打日志 / 禁止阻塞 / 禁止耗时操作。
 *          打日志会引入毫秒级抖动, 直接污染周期精度测量结果。
 *
 * @note 实际发送链路为两段, 分析仪测得的时间包含第二段延迟:
 *       本回调写 Server TX 队列(立即返回) → can_poll 线程排空 → 总线。
 *
 * @note 丢帧定位插桩: 写入失败仅计数不打日志(本上下文禁止打日志),
 *       由接收打印线程周期汇总输出, 与 Server 侧 q_full/bsp_busy 计数对账
 */
static void app_can_period_emit(void *arg)
{
    sv_can_message_t *frame = (sv_can_message_t *)arg;

    if (frame == SV_NULL) {
        return;
    }

    /* 滚动计数: 便于分析仪识别丢帧/乱序 (帧内容, 非测量插桩) */
    frame->data[0]++;

    if (sv_server_can_write_msg(APP_CAN_PERIOD_TX_CH, frame) != SV_CAN_OK) {
        s_can_tx_write_fail_cnt++;   /* 仅计数, 由接收线程周期打印 */
    }
}

/**
 * @brief CH1 周期收发线程入口 (每 2s 发送一帧 + 持续读取接收帧)
 * @note 发送: sv_server_can_write_msg (异步入队)
 *       接收: sv_server_can_read_msg (非阻塞, 返回本次读到的帧数)
 */
static void app_can1_tx_rx_entry(void *argument)
{
    (void)argument;

    sv_can_message_t tx_frame;
    sv_can_message_t rx_frame;
    sv_uint32_t rx_count = 0U;
    sv_uint8_t  i;
    SV_LOG_INFO("[INFO] [CAN] CH1 tx/rx task enter");

    while (1)
    {
        /* 2. 读取本周期内接收到的所有帧并打印 */
        while ((rx_count = sv_server_can_read_msg(APP_CAN_CH1, &rx_frame)) > 0U)
        {
            SV_LOG_INFO("[INFO] [CAN] CH1 rx ID=0x%03X %s len=%u data=%02X %02X %02X %02X %02X %02X %02X %02X",
                        (unsigned int)rx_frame.id,
                        (rx_frame.is_extended != 0U) ? "EXT" : "STD",
                        (unsigned int)rx_frame.dlc,
                        (unsigned int)rx_frame.data[0], (unsigned int)rx_frame.data[1],
                        (unsigned int)rx_frame.data[2], (unsigned int)rx_frame.data[3],
                        (unsigned int)rx_frame.data[4], (unsigned int)rx_frame.data[5],
                        (unsigned int)rx_frame.data[6], (unsigned int)rx_frame.data[7]);

            /* 新 TX 调度器事件帧处理: 收到命令帧触发/停止对应的事件条目 */
            if (rx_frame.id == APP_CAN_TX_SCHED_TRIG_ID) {
                /* 收到触发帧: 激活 A/B/C 三个事件帧开始发送 */
                if (sv_server_can_tx_sched_trigger(APP_CAN_CH1, APP_CAN_TX_SCHED_EVENT_ID_A) == SV_CAN_OK) {
                    SV_LOG_INFO("[INFO] [CAN] tx_sched trigger: EVENT_A (0x%03X)", (unsigned int)APP_CAN_TX_SCHED_EVENT_ID_A);
                }
                if (sv_server_can_tx_sched_trigger(APP_CAN_CH1, APP_CAN_TX_SCHED_EVENT_ID_B) == SV_CAN_OK) {
                    SV_LOG_INFO("[INFO] [CAN] tx_sched trigger: EVENT_B (0x%03X)", (unsigned int)APP_CAN_TX_SCHED_EVENT_ID_B);
                }
                if (sv_server_can_tx_sched_trigger(APP_CAN_CH1, APP_CAN_TX_SCHED_EVENT_ID_C) == SV_CAN_OK) {
                    SV_LOG_INFO("[INFO] [CAN] tx_sched trigger: EVENT_C (0x%03X)", (unsigned int)APP_CAN_TX_SCHED_EVENT_ID_C);
                }
            } else if (rx_frame.id == APP_CAN_TX_SCHED_STOP_ID) {
                /* 收到停止帧: 停止 A/C 两个持续周期事件 (B 发完 N 帧后自动停止, 无需停止) */
                if (sv_server_can_tx_sched_stop(APP_CAN_CH1, APP_CAN_TX_SCHED_EVENT_ID_A) == SV_CAN_OK) {
                    SV_LOG_INFO("[INFO] [CAN] tx_sched stop: EVENT_A (0x%03X)", (unsigned int)APP_CAN_TX_SCHED_EVENT_ID_A);
                }
                if (sv_server_can_tx_sched_stop(APP_CAN_CH1, APP_CAN_TX_SCHED_EVENT_ID_C) == SV_CAN_OK) {
                    SV_LOG_INFO("[INFO] [CAN] tx_sched stop: EVENT_C (0x%03X)", (unsigned int)APP_CAN_TX_SCHED_EVENT_ID_C);
                }
            } else {
                /* 其它 ID 仅打印, 不触发事件 */
            }
        }

        /* 3. 挂起一个发送周期 */
        sv_os_delay_ms(APP_CAN1_TX_INTERVAL_MS);
    }
}

/**
 * @brief 初始化CAN通信模块
 * @details 启动Server自治轮询线程 → 获取板载默认配置 → 构建通道配置 → 初始化 → 启动
 * @note Server层内部已维护轮询线程, App层创建的线程仅用于周期收发演示
 */
void app_can_init(void)
{
    const sv_server_can_default_cfg_t *def_cfg;
    sv_int8_t rtn;

    /* 1. 启动 CAN Service 自治轮询线程(创建内部线程, 持续转发BSP↔Server队列) */
    rtn = sv_server_can_init();
    if (rtn != SV_CAN_OK) {
        SV_LOG_INFO("[ERROR] [CAN] Service init failed: %d", rtn);
        return;
    }

    /* 2. 获取通道1的板载默认配置 */
    def_cfg = sv_server_can_get_default_cfg(APP_CAN_CH1);
    if (def_cfg == SV_NULL) {
        SV_LOG_INFO("[WARN] [CAN] Channel 1: no default config, skipping");
        return;
    }

    /* 3. 构建 Server 层通道配置: 板载默认配置(通道参数) + 本层ID配置表 */
    sv_server_can_default_cfg_t cfg = *def_cfg;

    cfg.rx_config_items = s_can_rx_config_items;
    cfg.rx_config_count = APP_CAN_ID_COUNT;
    cfg.tx_config_items = s_can_tx_config_items;
    cfg.tx_config_count = APP_CAN_TX_CONFIG_COUNT;

    /* 4. 调用 Server 层初始化 (BSP初始化 + 队列创建 + ID缓存) */
    rtn = sv_server_can_channel_init(&cfg);
    if (rtn != SV_CAN_OK) {
        SV_LOG_INFO("[ERROR] [CAN] Channel 1 init failed: %d", rtn);
        return;
    }

    /* 5. 启动通道 (清空队列 + 使能中断) */
    rtn = sv_server_can_start();
    if (rtn != SV_CAN_OK) {
        SV_LOG_INFO("[ERROR] [CAN] Channel 1 start failed: %d", rtn);
        return;
    }

    SV_LOG_INFO("[INFO] [CAN] Channel 1 initialized, baudrate=%u",
                (unsigned int)def_cfg->parm.baudrate);

    /* 6. 创建 CH1 周期收发线程 (每 2s 发送一帧 + 持续读取接收帧) */
    {
        sv_thread_cfg_t task_cfg = {
            .name       = "can1_tx_rx",
            .entry      = app_can1_tx_rx_entry,
            .arg        = SV_NULL,
            .stack_size = APP_CAN1_TASK_STACK_SIZE,
            .priority   = APP_CAN1_TASK_PRIORITY,
        };
        sv_thread_t thread = sv_thread_create(&task_cfg);
        if (thread.handle == SV_NULL) {
            SV_LOG_INFO("[ERROR] [CAN] CH1 tx/rx task create failed");
            return;
        }
        sv_thread_startup(thread);
        SV_LOG_INFO("[INFO] [CAN] CH1 tx/rx task started (2s interval)");
    }
}

/**
 * @brief 周期发送的接收打印线程入口
 * @param argument 线程参数 (未使用)
 *
 * @note 执行上下文: 本线程 (优先级 20), 非库调度线程, 可安全打日志
 * @note 每 APP_CAN_PERIOD_RX_INTERVAL_MS 轮询一次, 读空 Server 接收队列后打印。
 *       sv_server_can_read_msg() 为非阻塞调用, 返回本次读到的帧数
 * @warning 本线程优先级(20) 刻意低于库调度线程(8), 避免日志输出占用 CPU
 *          影响周期发送的时序精度
 */
static void app_can_period_rx_entry(void *argument)
{
    app_can_period_rx_ctx_t ctx = {
        .rx_count = 0,
        .frame    = {0},
        .loop     = 0U
    };

    (void)argument;

    while (1) {
        /* 读取本周期内接收到的所有帧并打印 (读到 0 帧即退出本轮) */
        while ((ctx.rx_count = sv_server_can_read_msg(APP_CAN_PERIOD_RX_CH, &ctx.frame)) > 0) {
            SV_LOG_INFO("[INFO] [CAN] CH1 rx ID=0x%03X %s len=%u data=%02X %02X %02X %02X %02X %02X %02X %02X",
                        (unsigned int)ctx.frame.id,
                        (ctx.frame.is_extended != 0U) ? "EXT" : "STD",
                        (unsigned int)ctx.frame.dlc,
                        (unsigned int)ctx.frame.data[0], (unsigned int)ctx.frame.data[1],
                        (unsigned int)ctx.frame.data[2], (unsigned int)ctx.frame.data[3],
                        (unsigned int)ctx.frame.data[4], (unsigned int)ctx.frame.data[5],
                        (unsigned int)ctx.frame.data[6], (unsigned int)ctx.frame.data[7]);

            /* 事件发送演示: 收到外部命令帧即作为"值变化"触发源, 激活对应事件条目 */
            if (ctx.frame.id == APP_CAN_EVENT_TRIG_ID_SINGLE) {
                (void)sv_period_sched_trigger(s_can_period_sched, s_can_evt_slot[0]);
                SV_LOG_INFO("[INFO] [CAN] event trigger: SINGLE (slot=%d)", (int)s_can_evt_slot[0]);
            } else if (ctx.frame.id == APP_CAN_EVENT_TRIG_ID_BURST) {
                (void)sv_period_sched_trigger(s_can_period_sched, s_can_evt_slot[1]);
                SV_LOG_INFO("[INFO] [CAN] event trigger: BURST (slot=%d)", (int)s_can_evt_slot[1]);
            } else if (ctx.frame.id == APP_CAN_EVENT_TRIG_ID_HOLD) {
                (void)sv_period_sched_trigger(s_can_period_sched, s_can_evt_slot[2]);
                SV_LOG_INFO("[INFO] [CAN] event trigger: HOLD (slot=%d)", (int)s_can_evt_slot[2]);
            } else if (ctx.frame.id == APP_CAN_EVENT_STOP_ID_HOLD) {
                (void)sv_period_sched_stop(s_can_period_sched, s_can_evt_slot[2]);
                SV_LOG_INFO("[INFO] [CAN] event stop: HOLD (slot=%d)", (int)s_can_evt_slot[2]);
            } else {
                /* 其它 ID 仅打印, 不触发事件 */
            }
        }

        /* 丢帧定位统计: 每 5s 汇总一次三条链路的丢弃计数 */
        ctx.loop++;
        if (ctx.loop >= (5000U / APP_CAN_PERIOD_RX_INTERVAL_MS)) {
            sv_uint32_t q_full   = 0U;
            sv_uint32_t bsp_busy = 0U;

            ctx.loop = 0U;
            if (sv_server_can_get_tx_drop_count(APP_CAN_PERIOD_RX_CH, &q_full, &bsp_busy) == SV_CAN_OK) {
                SV_LOG_INFO("[INFO] [CAN] tx drop stats: emit_fail=%u q_full=%u bsp_busy=%u",
                            (unsigned int)s_can_tx_write_fail_cnt,
                            (unsigned int)q_full, (unsigned int)bsp_busy);
            }
        }

        /* 挂起一个轮询周期 */
        sv_os_delay_ms(APP_CAN_PERIOD_RX_INTERVAL_MS);
    }
}

/**
 * @brief 初始化 CAN 周期发送 (独立函数, 自包含 Server 通道初始化)
 *
 * @details 与 app_can_init() 完全解耦的独立初始化函数, 内部依次完成:
 *          1. Server 层服务初始化 + CH1 通道初始化 + 启动通道
 *          2. 创建调度器 (库内部自建线程, 优先级 8, 1ms 节拍)
 *          3. 构造 20 路周期帧内容 (10ms*5 + 50ms*10 + 100ms*5)
 *          4. 按周期从短到长注册周期事件 (相位由库自动分配)
 *          5. 创建接收打印线程 (优先级 20, 10ms 轮询)
 *
 * @note 本函数自包含 Server 层全部初始化, 不依赖 app_can_init() 是否已调用。
 *       sv_server_can_init() / channel_init() / start() 均已具备幂等性,
 *       与 app_can_init() 同时调用也不会重复创建线程
 *
 * @note 相位分配: 业务填 offset_max_ms=0, 由库按 gcd 判据自选。
 *       本配置预期得到:
 *         10ms 组 → 0,1,2,3,4
 *         50ms 组 → 5,6,7,8,9,15,16,17,18,19
 *        100ms 组 → 25,26,27,28,29
 *       全部 20 条两两判据均为零碰撞
 *
 * @note CAN ID 分配: 10ms→0x501~0x505, 50ms→0x510~0x519, 100ms→0x520~0x524
 *      总帧率 = 500 + 200 + 50 = 750 帧/s, 500kbps 下约 19.5% 总线负载
 *
 * @note 实测抖动说明: 分析仪测得的发送时刻 = 库调度时刻 + can_poll 排空延迟。
 *       can_poll 线程优先级为 29 (见 sv_server_can.c), 会引入 0~1ms+ 抖动。
 *       若抖动超标, 调小 SV_SERVER_CAN_TASK_PRIORITY 即可改善
 */
void app_can_period_tx_init_demo(void)
{
    app_can_period_ctx_t ctx = {
        .cfg  = {
            .name       = "can_tx",
            .tick_ms    = APP_CAN_PERIOD_TX_TICK_MS,
            .budget     = APP_CAN_PERIOD_TX_BUDGET,
            .stack_size = APP_CAN_PERIOD_TX_STACK_SIZE,
            .priority   = APP_CAN_PERIOD_TX_PRIORITY
        },
        .grp  = SV_NULL,
        .f    = SV_NULL,
        .item = {
            .name          = SV_NULL,
            .period_ms     = 0U,
            .offset_max_ms = 0U,
            .prio          = 0U,
            .emit          = app_can_period_emit,
            .arg           = SV_NULL
        },
        .rtn  = SV_OK,
        .i    = 0U,
        .j    = 0U,
        .slot = 0
    };

    /* 1. 初始化 CAN Server 层服务 (内部创建轮询线程, 已初始化则跳过) */
    ctx.can_rtn = sv_server_can_init();
    if (ctx.can_rtn != SV_CAN_OK) {
        SV_LOG_INFO("[ERROR] [CAN] period: sv_server_can_init failed: %d", (int)ctx.can_rtn);
        return;
    }

    /* 2. 获取板载默认配置 (波特率 / CANFD / 工作模式) */
    ctx.def_cfg = sv_server_can_get_default_cfg(APP_CAN_PERIOD_TX_CH);
    if (ctx.def_cfg == SV_NULL) {
        SV_LOG_INFO("[ERROR] [CAN] period: no default config for CH1");
        return;
    }

    /* 3. 构建并初始化 CH1 通道: 板载默认配置(通道参数) + 本层ID配置表 */
    ctx.ch_cfg = *ctx.def_cfg;

    ctx.ch_cfg.rx_config_items = s_can_rx_config_items;
    ctx.ch_cfg.rx_config_count = APP_CAN_ID_COUNT;
    ctx.ch_cfg.tx_config_items = s_can_tx_config_items;
    ctx.ch_cfg.tx_config_count = APP_CAN_TX_CONFIG_COUNT;

    ctx.can_rtn = sv_server_can_channel_init(&ctx.ch_cfg);
    if (ctx.can_rtn != SV_CAN_OK) {
        SV_LOG_INFO("[ERROR] [CAN] period: CH1 channel_init failed: %d", (int)ctx.can_rtn);
        return;
    }

    /* 4. 启动通道 (清空队列 + 使能中断; 已运行则跳过) */
    ctx.can_rtn = sv_server_can_start();
    if (ctx.can_rtn != SV_CAN_OK) {
        SV_LOG_INFO("[ERROR] [CAN] period: CH1 start failed: %d", (int)ctx.can_rtn);
        return;
    }
    SV_LOG_INFO("[INFO] [CAN] period: CH1 ready, baudrate=%u",
                (unsigned int)ctx.def_cfg->parm.baudrate);

    /* 5. 创建调度器句柄: 库内部自建高优先级线程 (空间由库管理) */
    s_can_period_sched = sv_period_sched_create(&ctx.cfg);
    if (s_can_period_sched == SV_NULL) {
        SV_LOG_INFO("[ERROR] [CAN] period sched create failed");
        return;
    }
    SV_LOG_INFO("[INFO] [CAN] period sched created: tick=%ums budget=%u prio=%u",
                (unsigned int)APP_CAN_PERIOD_TX_TICK_MS,
                (unsigned int)APP_CAN_PERIOD_TX_BUDGET,
                (unsigned int)APP_CAN_PERIOD_TX_PRIORITY);

    /* 6. 构造全部周期帧内容 (标准数据帧, dlc=8) */
    for (ctx.i = 0U; ctx.i < APP_CAN_PERIOD_TX_GROUP_COUNT; ctx.i++) {
        ctx.grp = &s_can_period_groups[ctx.i];

        for (ctx.j = 0U; ctx.j < ctx.grp->count; ctx.j++) {
            ctx.f = &ctx.grp->frames[ctx.j];

            (void)memset(ctx.f, 0, sizeof(sv_can_message_t));
            ctx.f->id          = ctx.grp->id_base + (sv_uint32_t)ctx.j;
            ctx.f->dlc         = APP_CAN_PERIOD_TX_DLC;
            ctx.f->is_extended = 0U;
            ctx.f->is_remote   = 0U;
            ctx.f->data[0]     = 0U;                       /* 滚动计数, 发送前自增 */
            ctx.f->data[1]     = (sv_uint8_t)ctx.f->id;    /* 帧标识: ID 低字节     */
            for (ctx.d = 2U; ctx.d < APP_CAN_PERIOD_TX_DLC; ctx.d++) {
                ctx.f->data[ctx.d] = (sv_uint8_t)(ctx.f->data[1] + ctx.d);
            }
        }
    }

    /* 6.1 构造事件帧内容 (标准数据帧, dlc=8, 等待 trigger 激活后才发送) */
    for (ctx.i = 0U; ctx.i < APP_CAN_EVENT_TX_CNT; ctx.i++) {
        ctx.f = &s_can_frame_event[ctx.i];
        (void)memset(ctx.f, 0, sizeof(sv_can_message_t));
        ctx.f->dlc         = APP_CAN_PERIOD_TX_DLC;
        ctx.f->is_extended = 0U;
        ctx.f->is_remote   = 0U;
        ctx.f->data[0]     = 0U;    /* 滚动计数, 发送前自增 */
        if (ctx.i == 0U) {
            ctx.f->id = APP_CAN_EVENT_TX_ID_SINGLE;
        } else if (ctx.i == 1U) {
            ctx.f->id = APP_CAN_EVENT_TX_ID_BURST;
        } else {
            ctx.f->id = APP_CAN_EVENT_TX_ID_HOLD;
        }
        ctx.f->data[1] = (sv_uint8_t)ctx.f->id;
        for (ctx.d = 2U; ctx.d < APP_CAN_PERIOD_TX_DLC; ctx.d++) {
            ctx.f->data[ctx.d] = (sv_uint8_t)(ctx.f->data[1] + ctx.d);
        }
    }

    /* 7. 按分组顺序注册 (相位由库自动分配, offset_max_ms=0 表示库全范围自选) */
    ctx.k = 0U;
    for (ctx.i = 0U; ctx.i < APP_CAN_PERIOD_TX_GROUP_COUNT; ctx.i++) {
        ctx.grp = &s_can_period_groups[ctx.i];

        for (ctx.j = 0U; ctx.j < ctx.grp->count; ctx.j++, ctx.k++) {
            ctx.item.name      = s_can_period_names[ctx.k];
            ctx.item.period_ms = ctx.grp->period_ms;
            ctx.item.prio      = (sv_uint8_t)(ctx.grp->prio_base + ctx.j);
            ctx.item.arg       = &ctx.grp->frames[ctx.j];

            ctx.slot = sv_period_sched_register(s_can_period_sched, &ctx.item);
            if (ctx.slot < 0) {
                SV_LOG_INFO("[ERROR] [CAN] period register %s failed: %d",
                            s_can_period_names[ctx.k], (int)ctx.slot);
                ctx.rtn = SV_ERROR;
            }
        }
    }

    if (ctx.rtn != SV_OK) {
        SV_LOG_INFO("[WARN] [CAN] period register incomplete");
        return;
    }

    /* 7.5 注册事件条目 (is_event=1, 由外部 trigger 激活; 复用同一调度器) */
    /* 事件 0: SINGLE - 触发后发 1 帧即回待触发态 */
    ctx.item.name            = "evt_single";
    ctx.item.period_ms       = 0U;
    ctx.item.offset_max_ms   = 0U;
    ctx.item.prio            = APP_CAN_EVENT_PRIO_SINGLE;
    ctx.item.emit            = app_can_period_emit;
    ctx.item.arg             = &s_can_frame_event[0];
    ctx.item.is_event        = SV_TRUE;
    ctx.item.event_mode      = SV_PSCHED_EVENT_SINGLE;
    ctx.item.event_count     = 0U;
    ctx.item.event_period_ms = 0U;
    ctx.slot = sv_period_sched_register(s_can_period_sched, &ctx.item);
    if (ctx.slot < 0) {
        SV_LOG_INFO("[ERROR] [CAN] event register evt_single failed: %d", (int)ctx.slot);
        ctx.rtn = SV_ERROR;
    } else {
        s_can_evt_slot[0] = ctx.slot;
    }

    /* 事件 1: BURST - 触发后连发 event_count 帧, 帧间间隔 event_period_ms */
    ctx.item.name            = "evt_burst";
    ctx.item.period_ms       = 0U;
    ctx.item.offset_max_ms   = 0U;
    ctx.item.prio            = APP_CAN_EVENT_PRIO_BURST;
    ctx.item.emit            = app_can_period_emit;
    ctx.item.arg             = &s_can_frame_event[1];
    ctx.item.is_event        = SV_TRUE;
    ctx.item.event_mode      = SV_PSCHED_EVENT_BURST;
    ctx.item.event_count     = APP_CAN_EVENT_BURST_COUNT;
    ctx.item.event_period_ms = APP_CAN_EVENT_BURST_PERIOD_MS;
    ctx.slot = sv_period_sched_register(s_can_period_sched, &ctx.item);
    if (ctx.slot < 0) {
        SV_LOG_INFO("[ERROR] [CAN] event register evt_burst failed: %d", (int)ctx.slot);
        ctx.rtn = SV_ERROR;
    } else {
        s_can_evt_slot[1] = ctx.slot;
    }

    /* 事件 2: HOLD - 触发后按 event_period_ms 持续周期发送, 直到 sv_period_sched_stop */
    ctx.item.name            = "evt_hold";
    ctx.item.period_ms       = 0U;
    ctx.item.offset_max_ms   = 0U;
    ctx.item.prio            = APP_CAN_EVENT_PRIO_HOLD;
    ctx.item.emit            = app_can_period_emit;
    ctx.item.arg             = &s_can_frame_event[2];
    ctx.item.is_event        = SV_TRUE;
    ctx.item.event_mode      = SV_PSCHED_EVENT_HOLD;
    ctx.item.event_count     = 0U;
    ctx.item.event_period_ms = APP_CAN_EVENT_HOLD_PERIOD_MS;
    ctx.slot = sv_period_sched_register(s_can_period_sched, &ctx.item);
    if (ctx.slot < 0) {
        SV_LOG_INFO("[ERROR] [CAN] event register evt_hold failed: %d", (int)ctx.slot);
        ctx.rtn = SV_ERROR;
    } else {
        s_can_evt_slot[2] = ctx.slot;
    }

    SV_LOG_INFO("[INFO] [CAN] period tx started: %u period items (10ms*%u + 50ms*%u + 100ms*%u) + %u event items",
                (unsigned int)APP_CAN_PERIOD_TX_ITEM_COUNT,
                (unsigned int)APP_CAN_PERIOD_TX_CNT_10MS,
                (unsigned int)APP_CAN_PERIOD_TX_CNT_50MS,
                (unsigned int)APP_CAN_PERIOD_TX_CNT_100MS,
                (unsigned int)APP_CAN_EVENT_TX_CNT);

    /* 8. 创建接收打印线程 (优先级 20, 低于调度线程, 避免日志影响发送时序) */
    {
        sv_thread_cfg_t rx_task_cfg = {
            .name       = "can_rx",
            .entry      = app_can_period_rx_entry,
            .arg        = SV_NULL,
            .stack_size = APP_CAN_PERIOD_RX_STACK_SIZE,
            .priority   = APP_CAN_PERIOD_RX_PRIORITY,
        };
        sv_thread_t rx_thread = sv_thread_create(&rx_task_cfg);

        if (rx_thread.handle == SV_NULL) {
            SV_LOG_INFO("[ERROR] [CAN] period rx task create failed");
            return;
        }
        sv_thread_startup(rx_thread);
        SV_LOG_INFO("[INFO] [CAN] period rx task started (%ums interval, prio=%u)",
                    (unsigned int)APP_CAN_PERIOD_RX_INTERVAL_MS,
                    (unsigned int)APP_CAN_PERIOD_RX_PRIORITY);
    }
}

/**
 * @brief 倒计时演示线程入口 (周期心跳 + 查询到期事件并打印)
 * @param argument 线程参数 (未使用)
 *
 * @note 三个事件均采用**轮询方式** (cfg.cb = SV_NULL):
 *       到期由库置标志, 本线程调用 sv_countdown_is_expired() 取走后再打印,
 *       因此打印动作发生在本线程上下文, 不受"回调内禁止打日志"约束
 * @note is_expired 为**读即清**: 一次到期只会被打印一次, 漏查则合并为一次
 */
static void app_can_cd_entry(void *argument)
{
    app_can_cd_tick_ctx_t ctx = {
        .now   = 0U,
        .delta = 0U,
        .i     = 0U
    };

    (void)argument;

    SV_LOG_INFO("[INFO] [CAN] cd task enter: tick=%ums prio=%u",
                (unsigned int)APP_CAN_CD_TICK_MS, (unsigned int)APP_CAN_CD_PRIORITY);

    while (1)
    {
        /* 1. 本实例心跳: 内部完成到期判定与周期自动重载 */
        sv_countdown_tick(s_can_cd);

        /* 2. 逐个查询到期标志 (读即清), 到时则打印时刻与实际间隔 */
        for (ctx.i = 0U; ctx.i < APP_CAN_CD_EVT_COUNT; ctx.i++) {
            if (sv_countdown_is_expired(s_can_cd, *s_can_cd_items[ctx.i].eid) == SV_TRUE) {
                ctx.now               = sv_os_get_tick_ms();
                ctx.delta             = ctx.now - s_can_cd_last_ms[ctx.i];
                s_can_cd_last_ms[ctx.i] = ctx.now;

                SV_LOG_INFO("[INFO] [CAN] cd %s expired t=%u delta=%ums",
                            s_can_cd_items[ctx.i].name,
                            (unsigned int)ctx.now, (unsigned int)ctx.delta);
            }
        }

        /* 3. 挂起一个心跳周期 */
        sv_os_delay_ms(APP_CAN_CD_TICK_MS);
    }
}

/**
 * @brief 初始化倒计时演示 (独立函数, 内部创建线程)
 *
 * @details 与 app_can_init() / app_can_period_tx_init_demo() 完全解耦, 内部依次完成:
 *          1. 创建倒计时实例 (从库静态实例池分配句柄)
 *          2. 注册 100ms / 500ms / 1s 三个周期事件 (轮询方式)
 *          3. 创建心跳线程 (10ms 节拍, 周期查询到期并打印)
 *
 * @note 本函数不被 app_can_init() 调用, 需由业务在初始化流程中显式调用
 *       (例如在 main.c / sv_user_app.c 中, 于 app_can_init() 之后调用)
 * @note 与 CAN 收发无耦合, 仅借用本文件作为演示挂载点
 *
 * @warning 一个倒计时实例**只能由一个线程** tick 与查询,
 *          本函数创建的线程是该实例的唯一宿主
 */
void app_can_countdown_demo_init(void)
{
    app_can_cd_ctx_t ctx = {
        .cfg = {
            .name      = SV_NULL,
            .mode      = SV_CD_MODE_PERIODIC,
            .period_ms = 0U,
            .repeat    = 0U,
            .cb        = SV_NULL,
            .cb_arg    = SV_NULL
        },
        .it  = SV_NULL,
        .eid = SV_CD_EID_INVALID,
        .i   = 0U
    };

    /* 1. 创建本线程的时间表 (返回句柄; 失败返回 SV_NULL) */
    s_can_cd = sv_countdown_create("can_cd");
    if (s_can_cd == SV_NULL) {
        SV_LOG_INFO("[ERROR] [CAN] cd create failed");
        return;
    }

    /* 2. 注册 100ms / 500ms / 1s 周期时间 (cb=SV_NULL → 轮询方式, 注册后立即计时) */
    for (ctx.i = 0U; ctx.i < APP_CAN_CD_EVT_COUNT; ctx.i++) {
        ctx.it            = &s_can_cd_items[ctx.i];
        ctx.cfg.name      = ctx.it->name;
        ctx.cfg.period_ms = ctx.it->period_ms;

        ctx.eid = sv_countdown_register(s_can_cd, &ctx.cfg);
        if (ctx.eid == SV_CD_EID_INVALID) {
            SV_LOG_INFO("[ERROR] [CAN] cd register %s failed", ctx.it->name);
            return;
        }
        *(ctx.it->eid) = ctx.eid;

        /* 记录起始时刻: 使首次 delta 为真实的首次周期, 而非系统启动至今的 tick 值 */
        s_can_cd_last_ms[ctx.i] = sv_os_get_tick_ms();
    }

    /* 3. 创建心跳线程 (1ms 节拍: 查询到期并打印) */
    {
        sv_thread_cfg_t task_cfg = {
            .name       = "can_cd",
            .entry      = app_can_cd_entry,
            .arg        = SV_NULL,
            .stack_size = APP_CAN_CD_STACK_SIZE,
            .priority   = APP_CAN_CD_PRIORITY,
        };
        sv_thread_t thread = sv_thread_create(&task_cfg);
        if (thread.handle == SV_NULL) {
            SV_LOG_INFO("[ERROR] [CAN] cd task create failed");
            return;
        }
        sv_thread_startup(thread);
        SV_LOG_INFO("[INFO] [CAN] cd started: %u events (100/500/1000ms)",
                    (unsigned int)APP_CAN_CD_EVT_COUNT);
    }
}

/**
 * @brief CAN1 通道初始化 (采用原厂 HAL, 指定管脚)
 * @note  管脚: PA00 → CAN1_TXD(TX), PA03 → CAN1_RXD(RX) (PA组, cpu_ch=1)
 *        参考 SDK: example/hal/can/can_tx
 */
void app_can1_pa00_tx_pa03_rx_init(void)
{
    CAN_FilterTypeDef filter;

    /* 1. 配置 CAN1 管脚复用 */
    HAL_PIN_Set(PAD_PA00, CAN1_TXD, PIN_PULLUP, 1);
    HAL_PIN_Set(PAD_PA03, CAN1_RXD, PIN_PULLUP, 1);

    /* 2. 使能 CAN1 时钟 (HCPU 域) */
    HAL_RCC_HCPU_enable2(HPSYS_RCC_ENR2_CAN1, 1);

    /* 3. 初始化 CAN1 (自动计算波特率时序) */
    s_hcan1.Instance = hwp_can1;
    if (HAL_CAN_CalcTiming(&s_hcan1, APP_CAN_BAUDRATE) < 0) {
        SV_LOG_INFO("[ERROR] [CAN] CAN1 bitrate calc failed");
        return;
    }
    if (HAL_CAN_Init(&s_hcan1) != HAL_OK) {
        SV_LOG_INFO("[ERROR] [CAN] CAN1 init failed");
        return;
    }

    /* 4. 配置接收滤波器 (同时接收标准帧和扩展帧) */

    /* 4.1 标准帧滤波器: 掩码全0 → 接收所有标准帧 (FilterBank 0) */
    filter.FilterId          = 0x0000;
    filter.FilterMask        = 0x0000;
    filter.FilterBank        = 0;
    filter.FilterActivation  = ENABLE;
    filter.IDECheckEnable    = ENABLE;
    filter.IDEValue          = CAN_ID_STD;
    if (HAL_CAN_ConfigFilter(&s_hcan1, &filter) != HAL_OK) {
        SV_LOG_INFO("[ERROR] [CAN] CAN1 std filter config failed");
        return;
    }

    /* 4.2 扩展帧滤波器: 掩码全0 → 接收所有扩展帧 (FilterBank 1) */
    filter.FilterBank        = 1;
    filter.IDEValue          = CAN_ID_EXT;
    if (HAL_CAN_ConfigFilter(&s_hcan1, &filter) != HAL_OK) {
        SV_LOG_INFO("[ERROR] [CAN] CAN1 ext filter config failed");
        return;
    }

    /* 5. 启动 CAN1 */
    if (HAL_CAN_Start(&s_hcan1) != HAL_OK) {
        SV_LOG_INFO("[ERROR] [CAN] CAN1 start failed");
        return;
    }

    SV_LOG_INFO("[INFO] [CAN] CAN1 initialized (PA00 TXD, PA03 RXD)");
}

/**
 * @brief CAN2 通道初始化 (采用原厂 HAL, 指定管脚)
 * @note  管脚: PA02 → CAN2_RXD(RX), PA11 → CAN2_TXD(TX) (PA组, cpu_ch=1)
 *        参考 SDK: example/hal/can/can_tx
 */
void app_can2_pa02_rx_pa11_tx_init(void)
{
    CAN_FilterTypeDef filter;

    /* 1. 配置 CAN2 管脚复用 */
    HAL_PIN_Set(PAD_PA02, CAN2_RXD, PIN_PULLUP, 1);
    HAL_PIN_Set(PAD_PA11, CAN2_TXD, PIN_PULLUP, 1);

    /* 2. 使能 CAN2 时钟 (HCPU 域) */
    HAL_RCC_HCPU_enable2(HPSYS_RCC_ENR2_CAN2, 1);

    /* 3. 初始化 CAN2 (自动计算波特率时序) */
    s_hcan2.Instance = hwp_can2;
    if (HAL_CAN_CalcTiming(&s_hcan2, APP_CAN_BAUDRATE) < 0) {
        SV_LOG_INFO("[ERROR] [CAN] CAN2 bitrate calc failed");
        return;
    }
    if (HAL_CAN_Init(&s_hcan2) != HAL_OK) {
        SV_LOG_INFO("[ERROR] [CAN] CAN2 init failed");
        return;
    }

    /* 4. 配置接收滤波器 (由 APP_CAN2_RX_FILTER_ALL 开关决定模式) */

#if (APP_CAN2_RX_FILTER_ALL == 1U)
    /* 4.1 标准帧滤波器: 掩码全0 → 接收所有标准帧 (FilterBank 0) */
    filter.FilterId          = 0x0000;
    filter.FilterMask        = 0x0000;
    filter.FilterBank        = 0;
    filter.FilterActivation  = ENABLE;
    filter.IDECheckEnable    = ENABLE;
    filter.IDEValue          = CAN_ID_STD;
    if (HAL_CAN_ConfigFilter(&s_hcan2, &filter) != HAL_OK) {
        SV_LOG_INFO("[ERROR] [CAN] CAN2 std filter config failed");
        return;
    }

    /* 4.2 扩展帧滤波器: 掩码全0 → 接收所有扩展帧 (FilterBank 1) */
    filter.FilterBank        = 1;
    filter.IDEValue          = CAN_ID_EXT;
    if (HAL_CAN_ConfigFilter(&s_hcan2, &filter) != HAL_OK) {
        SV_LOG_INFO("[ERROR] [CAN] CAN2 ext filter config failed");
        return;
    }
#else
    /* 4.1 只接收固定标准帧 ID 列表 (精确匹配, 掩码全1 → 11位必须全部匹配) */
    {
        static const sv_uint32_t std_ids[APP_CAN2_RX_STD_ID_COUNT] = APP_CAN2_RX_STD_IDS;
        sv_uint32_t idx;
        for (idx = 0U; idx < APP_CAN2_RX_STD_ID_COUNT; idx++) {
            filter.FilterId         = std_ids[idx];
            filter.FilterMask       = 0x7FFU;
            filter.FilterBank       = idx;
            filter.FilterActivation = ENABLE;
            filter.IDECheckEnable   = ENABLE;
            filter.IDEValue         = CAN_ID_STD;
            if (HAL_CAN_ConfigFilter(&s_hcan2, &filter) != HAL_OK) {
                SV_LOG_INFO("[ERROR] [CAN] CAN2 std filter[%u] config failed", (unsigned int)idx);
                return;
            }
        }
        SV_LOG_INFO("[INFO] [CAN] CAN2 rx fixed ID mode, count=%u", (unsigned int)APP_CAN2_RX_STD_ID_COUNT);
    }
#endif

    /* 5. 启动 CAN2 */
    if (HAL_CAN_Start(&s_hcan2) != HAL_OK) {
        SV_LOG_INFO("[ERROR] [CAN] CAN2 start failed");
        return;
    }

    /* 6. 使能 CAN2 接收中断 (中断中读取并打印收到数据) */
    NVIC_EnableIRQ(CAN2_IRQn);
    HAL_CAN_ActivateNotification(&s_hcan2, CAN_IT_RX_MSG_PENDING);

    SV_LOG_INFO("[INFO] [CAN] CAN2 initialized (PA02 RXD, PA11 TXD)");

    /* 6. 创建 CAN2 周期发送线程 (2s 一帧) */
    {
        sv_thread_cfg_t task_cfg = {
            .name       = "can2_tx",
            .entry      = app_can2_tx_entry,
            .arg        = SV_NULL,
            .stack_size = APP_CAN2_TX_STACK_SIZE,
            .priority   = APP_CAN2_TX_PRIORITY,
        };
        sv_thread_t thread = sv_thread_create(&task_cfg);
        if (thread.handle == SV_NULL) {
            SV_LOG_INFO("[ERROR] [CAN] CAN2 tx task create failed");
            return;
        }
        sv_thread_startup(thread);
        SV_LOG_INFO("[INFO] [CAN] CAN2 tx task started (2s interval)");
    }
}

/**
 * @brief 发送一帧 CAN 报文 (标准帧/扩展帧通用)
 * @param ide  帧类型: CAN_ID_STD 或 CAN_ID_EXT
 * @param id   ID: 标准帧填 11 位, 扩展帧填 29 位
 * @param data 8 字节数据指针
 */
static void app_can2_send_frame(uint8_t ide, uint32_t id, const uint8_t *data)
{
    CAN_TxHeaderTypeDef tx_header;

    if (ide == CAN_ID_EXT) {
        tx_header.StdId = 0;
        tx_header.ExtId = id;
        tx_header.IDE   = CAN_ID_EXT;
    } else {
        tx_header.StdId = id;
        tx_header.ExtId = 0;
        tx_header.IDE   = CAN_ID_STD;
    }
    tx_header.RTR = CAN_RTR_DATA;
    tx_header.DLC = 8;

    if (HAL_CAN_AddPrimaryTxMessage(&s_hcan2, &tx_header, data) != HAL_OK) {
        SV_LOG_INFO("[WARN] [CAN] CAN2 tx send failed IDE=%u ID=0x%08X",
                    (unsigned int)ide, (unsigned int)id);
    } else {
        SV_LOG_INFO("[INFO] [CAN] CAN2 tx sent IDE=%u ID=0x%08X len=%u",
                    (unsigned int)ide, (unsigned int)id, (unsigned int)tx_header.DLC);
    }
}

/**
 * @brief CAN2 周期发送线程入口 (每 2s 发送一帧标准帧 + 一帧扩展帧)
 * @note 参考 SDK: example/hal/can/can_tx 发送方式
 */
static void app_can2_tx_entry(void *argument)
{
    (void)argument;

    uint8_t tx_data_std[8];
    uint8_t tx_data_ext[8];
    uint8_t i;

    /* 标准帧数据: 0x01~0x08 */
    for (i = 0; i < 8; i++) {
        tx_data_std[i] = (uint8_t)(i + 1);
    }
    /* 扩展帧数据: 0xA1~0xA8, 便于在总线上区分 */
    for (i = 0; i < 8; i++) {
        tx_data_ext[i] = (uint8_t)(0xA1 + i);
    }

    SV_LOG_INFO("[INFO] [CAN] CAN2 tx task enter");

    while (1)
    {
        sv_os_delay_ms(APP_CAN2_TX_INTERVAL_MS);

        /* 发送标准帧 (11 位 ID) */
        app_can2_send_frame(CAN_ID_STD, APP_CAN2_TX_ID, tx_data_std);

        /* 发送扩展帧 (29 位 ID) */
        app_can2_send_frame(CAN_ID_EXT, APP_CAN2_TX_EXT_ID, tx_data_ext);
    }
}
#if 0
/**
 * @brief CAN2 接收中断服务函数
 * @note 中断入口, 调用 HAL_CAN_IRQHandler 分发到回调
 */
void CAN2_IRQHandler(void)
{
    HAL_CAN_IRQHandler(&s_hcan2);
}

/**
 * @brief CAN2 接收完成回调 (中断上下文)
 * @note 收到帧时在中断中读取数据并打印
 */
void HAL_CAN_RxMsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    CAN_RxHeaderTypeDef rx_header;
    uint8_t rx_data[8];

    /* 仅处理 CAN2 实例 */
    if (hcan->Instance != hwp_can2) {
        return;
    }

    /* 读取接收 FIFO 中所有帧 */
    while (HAL_CAN_GetRxFifoFillLevel(hcan) > 0)
    {
        if (HAL_CAN_GetRxMessage(hcan, &rx_header, rx_data) == HAL_OK) {
            /* 打印帧类型和帧 ID (标准帧 11 位 / 扩展帧 29 位) */
            if (rx_header.IDE == CAN_ID_EXT) {
                SV_LOG_INFO("[INFO] [CAN] RX EXT ID=0x%08X len=%u",
                            (unsigned int)rx_header.ExtId, (unsigned int)rx_header.DLC);
            } else {
                SV_LOG_INFO("[INFO] [CAN] RX STD ID=0x%03X len=%u",
                            (unsigned int)rx_header.StdId, (unsigned int)rx_header.DLC);
            }
        }
    }
}
#endif
