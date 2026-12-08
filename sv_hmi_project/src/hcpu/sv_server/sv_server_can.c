/**
 * @file sv_server_can.c
 * @brief CAN服务层实现(两级级联队列: BSP深32 → Server深256, Server TX队列128)
 * @date 2026-04-24
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_os.h"
#include "common_log.h"
#include "common_typedefs.h"
#include "sever_common_can.h"
#include "sv_server_can.h"
#include "sv_bsp_can.h"
#include "string.h"

/* ---- 内部 TX 发送调度器函数前向声明 (定义见文件末尾) ---- */
static sv_can_err_t sv_can_tx_sched_init(sv_uint8_t channel,
                                         const sv_can_tx_config_item_t *items,
                                         sv_uint8_t count);
static sv_can_err_t sv_can_tx_sched_deinit(sv_uint8_t channel);
static sv_can_err_t sv_can_tx_sched_tick(sv_uint8_t channel,
                                         sv_uint32_t now_ms,
                                         sv_can_message_t *out_frames,
                                         sv_uint8_t *out_count,
                                         sv_uint8_t max_out);
static sv_can_err_t sv_can_tx_sched_trigger(sv_uint8_t channel, sv_uint32_t can_id);
static sv_can_err_t sv_can_tx_sched_stop(sv_uint8_t channel, sv_uint32_t can_id);
static sv_can_err_t sv_can_tx_sched_update(sv_uint8_t channel,
                                           sv_uint32_t can_id,
                                           const sv_uint8_t *data,
                                           sv_uint8_t dlc);
static sv_uint32_t sv_can_tx_sched_next_deadline(void);

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief Server层CAN通道状态结构体
 */
typedef struct {
    sv_bool_t        initialized;      /* 通道是否已初始化       */
    sv_bool_t        running;          /* 通道是否已启动         */
    sv_queue_t       rx_queue;         /* 接收队列句柄(深256)    */
    sv_queue_t       tx_queue;         /* 发送队列句柄(深128)    */
} sv_server_can_channel_state_t;

/**
 * @brief 每通道"准备发送"挂起缓冲(环形FIFO)
 * @note 替代原单帧 tx_pend: 深度 SV_SERVER_CAN_TX_PEND_DEPTH(16),
 *       缓存因BSP邮箱忙而暂未下发成功的帧, 待空闲时按FIFO优先重发(不丢帧、保序)。
 */
typedef struct {
    sv_can_message_t buf[SV_SERVER_CAN_TX_PEND_DEPTH];  /* 帧缓存池   */
    sv_uint8_t       head;                              /* 出队索引   */
    sv_uint8_t       tail;                              /* 入队索引   */
    sv_uint8_t       count;                             /* 当前缓存数 */
} sv_server_can_tx_pend_t;

/**
 * @brief 按发送ID统计"发送失败"的映射表条目
 * @note 每次发送尝试失败(队满丢弃 / BSP邮箱忙)时按 can_id 累加;
 *       用于按ID定位总线异常来源, 最多记录 SV_SERVER_CAN_TX_FAIL_MAP_MAX 个不同ID。
 */
typedef struct {
    sv_uint32_t can_id;        /* 发送失败帧的 CAN 标识符 */
    sv_uint32_t fail_count;    /* 该 ID 累计发送失败次数   */
} sv_can_tx_fail_entry_t;

/* ---- 内部 TX 发送调度器 (sv_can_tx_sched_*) 私有类型 ---- */

/**
 * @brief 单条 TX 调度条目
 */
typedef struct {
    sv_uint32_t can_id;        /* CAN 标识符 */
    sv_uint8_t  priority;      /* 优先级, 数值小=高优先级 */
    sv_uint16_t send_count;    /* 剩余发送次数; 0xFFFF=HOLD 持续 */
    sv_uint16_t period_ms;     /* 发送周期(ms) */
    sv_uint8_t  tx_type;       /* SV_CAN_TX_TYPE_PERIODIC / SV_CAN_TX_TYPE_EVENT */
    sv_uint8_t  dlc;           /* 数据长度(经典CAN 0~8, CAN FD 0~64) */
    sv_uint8_t  data[SV_CAN_DATA_MAX_LEN];    /* 发送载荷, 有效长度由 dlc 指定 */
    sv_uint8_t  is_extended;   /* 1=扩展帧, 0=标准帧 */
    sv_uint8_t  is_remote;     /* 1=远程帧, 0=数据帧 */
    sv_uint8_t  is_fd;         /* 1=CAN FD帧, 0=经典CAN帧 */
    sv_uint32_t next_tick;     /* 下次发送节拍(ms) */
    sv_uint8_t  armed;         /* 事件条目激活标志: 1=激活, 0=待触发 */
    sv_uint8_t  used;          /* 槽位占用标志(最后写) */
} sv_can_tx_sched_item_t;

/**
 * @brief 每通道 TX 调度器状态
 */
typedef struct {
    sv_can_tx_sched_item_t items[SV_CAN_TX_SCHED_MAX_IDS];
    sv_uint8_t             count;       /* 当前注册条目数 */
    sv_uint32_t            base_tick;   /* 调度基准节拍(ms) */
} sv_can_tx_sched_t;

/**
 * @brief CAN服务层全局变量集合 (统一收纳本文件所有文件级变量, 便于管理查看)
 */
typedef struct {
    sv_server_can_tx_pend_t       s_tx_pend[SV_BSP_CAN_CHANNEL_MAX];                                    /* 各通道挂起缓冲 */
    sv_can_tx_fail_entry_t        s_tx_fail_map[SV_BSP_CAN_CHANNEL_MAX][SV_SERVER_CAN_TX_FAIL_MAP_MAX]; /* 各通道发送失败映射表 */
    sv_server_can_channel_state_t s_channel_state[SV_BSP_CAN_CHANNEL_MAX];                              /* 各通道状态数组 */
    volatile sv_uint32_t          s_server_rx_overflow_count[SV_BSP_CAN_CHANNEL_MAX];                   /* RX队列溢出计数 */
    volatile sv_uint32_t          s_server_tx_queue_full_count[SV_BSP_CAN_CHANNEL_MAX];                 /* TX入队失败计数 */
    volatile sv_uint32_t          s_server_tx_bsp_busy_count[SV_BSP_CAN_CHANNEL_MAX];                   /* TX下发失败计数 */
    volatile sv_uint32_t          s_server_tx_pend_drop_count[SV_BSP_CAN_CHANNEL_MAX];                  /* 挂起缓冲满丢帧计数 */
    sv_uint16_t                   s_server_std_ids[SV_BSP_CAN_CHANNEL_MAX][SV_BSP_CAN_MAX_STD_IDS];     /* 分类后标准帧ID缓存 */
    sv_uint32_t                   s_server_ext_ids[SV_BSP_CAN_CHANNEL_MAX][SV_BSP_CAN_MAX_EXT_IDS];     /* 分类后扩展帧ID缓存 */
    sv_thread_t                   s_can_task_handle;                                                    /* CAN轮询任务句柄 */
    sv_thread_t                   s_can_tx_sched_task_handle;                                           /* TX调度任务句柄 */
    sv_can_tx_sched_t             s_can_tx_sched[SV_BSP_CAN_CHANNEL_MAX];                               /* 每通道TX调度器状态 */
} s_can_var_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief CAN服务层全局变量 */
static s_can_var_t s_can_var;

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/**
 * @brief Server层TX队列处理函数(轮询下发到BSP层)
 * @param channel CAN通道号
 * @note 此函数仅供本文件内部使用, 在sv_server_can_task()中调用
 */
static void sv_server_can_tx_process(sv_uint8_t channel);

/* 挂起缓冲(深度16)出入队辅助函数 */
static sv_bool_t sv_can_tx_pend_push(sv_uint8_t channel, const sv_can_message_t *frame);
static sv_bool_t sv_can_tx_pend_pop(sv_uint8_t channel, sv_can_message_t *frame);

/* 按发送ID累加发送失败计数(用于统计) */
static void sv_can_tx_fail_inc(sv_uint8_t channel, sv_uint32_t can_id);

/**
 * @brief Server层RX队列处理函数(从BSP队列读取并转发到Server接收队列)
 * @param channel CAN通道号
 * @note 此函数仅供本文件内部使用, 在sv_server_can_task()中调用
 */
static void sv_server_can_rx_process(sv_uint8_t channel);

/**
 * @brief CAN轮询任务入口函数
 * @param argument 任务参数(未使用)
 * @note 内部自循环, 周期性将BSP队列数据转发到Server队列, 同时将TX队列下发给BSP。
 *       由各通道的 running 标志控制该通道是否参与轮询。
 */
static void sv_server_can_task(void *argument);

/**
 * @brief CAN TX调度任务入口函数(独立线程)
 * @param argument 任务参数(未使用)
 * @note 内部自循环, 周期性推进各通道 TX 调度器, 将到期帧注入 Server TX 队列。
 *       与各通道的 running 标志无关, 仅对已注册了 TX 配置表的通道生效。
 */
static void sv_server_can_tx_sched_task(void *argument);

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化CAN服务层(创建轮询线程)
 * @return SV_CAN_OK:成功, 其他:失败
 * @note 应在任何 sv_server_can_channel_init() 之前调用, 仅需调用一次。
 *       内部创建自治线程, 循环执行 BSP→Server队列转发。
 */
sv_can_err_t sv_server_can_init(void)
{
    /*
     * 防重入: 轮询线程已存在时直接返回。
     * 原实现无条件 memset 状态并新建线程, 重复调用会泄漏线程且破坏通道状态。
     */
    if (s_can_var.s_can_task_handle.handle != SV_OS_NULL) {
        SV_LOG_INFO("[WARN] [CAN] sv_server_can_init: already initialized, skip");
        return SV_CAN_OK;
    }

    /* 清空通道状态 */
    (void)memset(s_can_var.s_channel_state, 0, sizeof(s_can_var.s_channel_state));

    /* 创建轮询任务 */
    {
        sv_thread_cfg_t can_task_cfg = {
            .name       = "sv_can_task",
            .entry      = sv_server_can_task,
            .arg        = SV_NULL,
            .stack_size = SV_SERVER_CAN_TASK_STACK_SIZE,
            .priority   = SV_SERVER_CAN_TASK_PRIORITY,
        };
        s_can_var.s_can_task_handle = sv_thread_create(&can_task_cfg);
    }
    if (s_can_var.s_can_task_handle.handle == SV_OS_NULL) {
        SV_LOG_INFO("[ERROR] [CAN] sv_server_can_init: Task create failed");
        return SV_CAN_ERROR;
    }
    sv_thread_startup(s_can_var.s_can_task_handle);

    /* 创建 TX 调度独立线程 (优先级 1): 推进 TX 调度器并注入 Server TX 队列 */
    {
        sv_thread_cfg_t tx_sched_task_cfg = {
            .name       = "sv_can_tx_sched_task",
            .entry      = sv_server_can_tx_sched_task,
            .arg        = SV_NULL,
            .stack_size = SV_SERVER_CAN_TX_SCHED_TASK_STACK_SIZE,
            .priority   = SV_SERVER_CAN_TX_SCHED_TASK_PRIORITY,
        };
        s_can_var.s_can_tx_sched_task_handle = sv_thread_create(&tx_sched_task_cfg);
    }
    if (s_can_var.s_can_tx_sched_task_handle.handle == SV_OS_NULL) {
        SV_LOG_INFO("[ERROR] [CAN] sv_server_can_init: TX sched task create failed");
        return SV_CAN_ERROR;
    }
    sv_thread_startup(s_can_var.s_can_tx_sched_task_handle);

    SV_LOG_INFO("[INFO] [CAN] sv_server_can_init: CAN service initialized");
    return SV_CAN_OK;
}

/**
 * @brief 反初始化CAN服务层(删除线程 + 反初始化所有通道)
 * @return SV_CAN_OK:成功, 其他:失败
 */
sv_can_err_t sv_server_can_deinit_all(void)
{
    /* 删除轮询任务 */
    if (s_can_var.s_can_task_handle.handle != SV_OS_NULL) {
        sv_thread_delete(s_can_var.s_can_task_handle);
        s_can_var.s_can_task_handle.handle = SV_OS_NULL;
    }

    /* 删除 TX 调度独立线程 */
    if (s_can_var.s_can_tx_sched_task_handle.handle != SV_OS_NULL) {
        sv_thread_delete(s_can_var.s_can_tx_sched_task_handle);
        s_can_var.s_can_tx_sched_task_handle.handle = SV_OS_NULL;
    }

    /* 反初始化所有已初始化的通道 */
    {
        sv_uint8_t ch;
        for (ch = 0; ch < SV_BSP_CAN_CHANNEL_MAX; ch++) {
            if (s_can_var.s_channel_state[ch].initialized) {
                if (sv_server_can_deinit(ch) != SV_CAN_OK) {
                    SV_LOG_INFO("[WARN] [CAN] sv_server_can_deinit_all: ch=%d deinit failed", ch);
                }
            }
        }
    }

    return SV_CAN_OK;
}

/**
 * @brief 初始化CAN通道(BSP初始化 + 创建Server接收/发送队列 + ID缓存)
 * @param cfg     Server层默认配置指针 (输入), 含通道参数(parm)与RX/TX配置表
 * @return SV_OK: 成功, 其他: 失败
 *
 * @note 内部逻辑:
 *       1. 从cfg->parm.channel提取通道号并校验
 *       2. 按帧格式将RX接收ID分类为标准帧/扩展帧列表(供BSP配置MCAN硬件滤波器)
 *       3. 组装sv_bsp_can_default_cfg_t并调用sv_bsp_can_channel_init完成底层初始化
 *       4. 创建Server层接收队列(深256, 元素=sv_can_message_t)
 *       5. 创建Server层发送队列(深512, 元素=sv_can_message_t)
 */
sv_can_err_t sv_server_can_channel_init(const sv_server_can_default_cfg_t *cfg)
{
    sv_uint8_t          channel;
    sv_can_err_t        rtnCode;
    sv_uint8_t          std_cnt = 0;
    sv_uint8_t          ext_cnt = 0;
    sv_uint8_t          i;
    sv_bsp_can_default_cfg_t bsp_cfg;

    /* 参数检查 */
    if (cfg == SV_NULL) {
        return SV_CAN_ERROR_PARAM;
    }

    channel = cfg->parm.channel;
    if (channel >= SV_BSP_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_PARAM;
    }
    if (cfg->rx_config_items == SV_NULL && cfg->rx_config_count != 0) {
        return SV_CAN_ERROR_PARAM;
    }
    if (cfg->rx_config_count > SV_SERVER_CAN_MAX_IDS) {
        return SV_CAN_ERROR_NO_MEMORY;
    }

    /* 检查是否已初始化 */
    if (s_can_var.s_channel_state[channel].initialized) {
        return SV_CAN_OK;
    }

    /* 按 frame_format 将接收ID分类为标准帧/扩展帧 (供BSP配置MCAN硬件滤波器) */
    for (i = 0; i < cfg->rx_config_count; i++) {
        if (cfg->rx_config_items[i].frame_format == SV_CAN_FRAME_FORMAT_STD) {
            /* 标准帧ID (11位: 0x000 ~ 0x7FF) */
            if (std_cnt >= SV_BSP_CAN_MAX_STD_IDS) {
                return SV_CAN_ERROR_NO_MEMORY;
            }
            s_can_var.s_server_std_ids[channel][std_cnt] =
                (sv_uint16_t)(cfg->rx_config_items[i].can_id & 0x7FFU);
            std_cnt++;
        } else {
            /* 扩展帧ID (29位) */
            if (ext_cnt >= SV_BSP_CAN_MAX_EXT_IDS) {
                return SV_CAN_ERROR_NO_MEMORY;
            }
            s_can_var.s_server_ext_ids[channel][ext_cnt] = cfg->rx_config_items[i].can_id;
            ext_cnt++;
        }
    }

    /* 组装BSP层初始化入参: 通道参数(整块拷贝, 保留上层可能覆盖的值) + 已分类的RX ID列表 */
    bsp_cfg.parm           = cfg->parm;
    bsp_cfg.rx_std_id_list = s_can_var.s_server_std_ids[channel];
    bsp_cfg.rx_std_count   = std_cnt;
    bsp_cfg.rx_ext_id_list = s_can_var.s_server_ext_ids[channel];
    bsp_cfg.rx_ext_count   = ext_cnt;

    /* 调用BSP层初始化通道(引脚+HAL init+BSP队列深32) */
    rtnCode = sv_bsp_can_channel_init(&bsp_cfg);
    if (rtnCode != SV_CAN_OK) {
        return rtnCode;
    }

    /* ===== 第三阶段: 创建Server层接收队列(深256) ===== */
    s_can_var.s_channel_state[channel].rx_queue = sv_queue_create(&(sv_queue_cfg_t){
        .name     = "can_rx",
        .msg_size = sizeof(sv_can_message_t),
        .max_msgs = SV_SERVER_CAN_QUEUE_DEPTH
    });
    if (s_can_var.s_channel_state[channel].rx_queue.handle == SV_OS_NULL) {
        /* 队列创建失败, 反初始化BSP层 */
        if (sv_bsp_can_channel_deinit(channel) != SV_CAN_OK) {
            SV_LOG_INFO("[WARN] [CAN] sv_server_can_channel_init: ch=%d BSP deinit failed (rx queue failed)", channel);
        }
        return SV_CAN_ERROR_NO_MEMORY;
    }

    /* ===== 第四阶段: 创建Server层发送队列(深128) ===== */
    s_can_var.s_channel_state[channel].tx_queue = sv_queue_create(&(sv_queue_cfg_t){
        .name     = "can_tx",
        .msg_size = sizeof(sv_can_message_t),
        .max_msgs = SV_SERVER_CAN_TX_QUEUE_DEPTH
    });
    if (s_can_var.s_channel_state[channel].tx_queue.handle == SV_OS_NULL) {
        /* TX队列创建失败, 清理已分配资源 */
        sv_queue_delete(s_can_var.s_channel_state[channel].rx_queue);
        s_can_var.s_channel_state[channel].rx_queue.handle = SV_OS_NULL;
        if (sv_bsp_can_channel_deinit(channel) != SV_CAN_OK) {
            SV_LOG_INFO("[WARN] [CAN] sv_server_can_channel_init: ch=%d BSP deinit failed (tx queue failed)", channel);
        }
        return SV_CAN_ERROR_NO_MEMORY;
    }

    /* 初始化溢出计数器 */
    s_can_var.s_server_rx_overflow_count[channel]   = 0;
    s_can_var.s_server_tx_queue_full_count[channel] = 0;
    s_can_var.s_server_tx_bsp_busy_count[channel]   = 0;

    /* 标记本通道已初始化(默认停止状态) */
    s_can_var.s_channel_state[channel].initialized = SV_TRUE;
    s_can_var.s_channel_state[channel].running     = SV_FALSE;

    /* 注册 TX 发送调度表(可选能力: 周期/事件发送调度) */
    if ((cfg->tx_config_items != SV_NULL) && (cfg->tx_config_count > 0U)) {
        sv_can_err_t sched_rtn = sv_can_tx_sched_init(channel,
                                                      cfg->tx_config_items,
                                                      cfg->tx_config_count);
        if (sched_rtn != SV_CAN_OK) {
            SV_LOG_INFO("[WARN] [CAN] sv_server_can_channel_init: ch=%d TX sched register failed(%d)",
                        channel, sched_rtn);
        }
    }

    return SV_CAN_OK;
}

sv_can_err_t sv_server_can_deinit(sv_uint8_t channel)
{
    sv_can_err_t rtnCode;

    /* 参数检查 */
    if (channel >= SV_BSP_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_PARAM;
    }

    /* 检查是否已初始化 */
    if (!s_can_var.s_channel_state[channel].initialized) {
        return SV_CAN_ERROR_NOT_INIT;
    }

    /* 停止本通道(如果还在运行) */
    if (s_can_var.s_channel_state[channel].running) {
        /* 禁用BSP层中断 */
        if (sv_bsp_can_stop(channel) != SV_CAN_OK) {
            SV_LOG_INFO("[WARN] [CAN] sv_server_can_deinit: ch=%d BSP stop failed", channel);
        }

        /* 清空BSP队列残留数据 */
        {
            sv_can_message_t dummy;
            while (sv_bsp_can_read_msg(channel, &dummy) == SV_CAN_OK) {
                /* 丢弃队列中残留的数据 */
            }
        }

        s_can_var.s_channel_state[channel].running = SV_FALSE;
    }

    /* 删除Server接收队列 */
    if (s_can_var.s_channel_state[channel].rx_queue.handle != SV_OS_NULL) {
        sv_queue_delete(s_can_var.s_channel_state[channel].rx_queue);
        s_can_var.s_channel_state[channel].rx_queue.handle = SV_OS_NULL;
    }

    /* 删除Server发送队列 */
    if (s_can_var.s_channel_state[channel].tx_queue.handle != SV_OS_NULL) {
        sv_queue_delete(s_can_var.s_channel_state[channel].tx_queue);
        s_can_var.s_channel_state[channel].tx_queue.handle = SV_OS_NULL;
    }

    /* 调用BSP层反初始化(释放GPIO/BSP队列等资源) */
    rtnCode = sv_bsp_can_channel_deinit(channel);
    if (rtnCode != SV_CAN_OK) {
        return rtnCode;
    }

    /* 反初始化 TX 发送调度器(清理该通道调度状态) */
    (void)sv_can_tx_sched_deinit(channel);

    /* 清理Server层数据 */
    s_can_var.s_server_rx_overflow_count[channel]   = 0;
    s_can_var.s_server_tx_queue_full_count[channel] = 0;
    s_can_var.s_server_tx_bsp_busy_count[channel]   = 0;

    /* 清除状态标志 */
    (void)memset(&s_can_var.s_channel_state[channel], 0, sizeof(sv_server_can_channel_state_t));

    return SV_CAN_OK;
}

sv_can_err_t sv_server_can_start(void)
{
    sv_uint8_t channel;

    for (channel = 0; channel < SV_BSP_CAN_CHANNEL_MAX; channel++) {
        /* 检查是否已初始化 */
        if (!s_can_var.s_channel_state[channel].initialized) {
            continue;
        }

        /* 已在运行, 无需重复启动 */
        if (s_can_var.s_channel_state[channel].running) {
            continue;
        }

        /* 清空Server接收队列残留数据 */
        (void)sv_queue_reset(s_can_var.s_channel_state[channel].rx_queue);

        /* 清空Server发送队列残留数据 */
        (void)sv_queue_reset(s_can_var.s_channel_state[channel].tx_queue);

        /* 清空挂起缓冲, 避免与本次启动后的新帧串序 */
        s_can_var.s_tx_pend[channel].head  = 0U;
        s_can_var.s_tx_pend[channel].tail  = 0U;
        s_can_var.s_tx_pend[channel].count = 0U;

        /* 重置溢出计数 */
        s_can_var.s_server_rx_overflow_count[channel]   = 0;
        s_can_var.s_server_tx_queue_full_count[channel] = 0;
        s_can_var.s_server_tx_bsp_busy_count[channel]   = 0;
        s_can_var.s_server_tx_pend_drop_count[channel]  = 0;

        /* 清空按ID统计的发送失败映射表 */
        (void)memset(&s_can_var.s_tx_fail_map[channel], 0, sizeof(s_can_var.s_tx_fail_map[channel]));

        /* 使能BSP层中断(ISR可触发, 数据入BSP队列) */
        if (sv_bsp_can_start(channel) != SV_CAN_OK) {
            SV_LOG_INFO("[ERROR] [CAN] sv_server_can_start: ch=%d BSP start failed", channel);
            continue;
        }

        /* 清空BSP队列残留数据(丢弃旧帧, 需在start之后以避免信号量超时等待) */
        {
            sv_can_message_t dummy;
            while (sv_bsp_can_read_msg(channel, &dummy) == SV_CAN_OK) {
                /* 丢弃队列中残留的旧数据 */
            }
        }
        s_can_var.s_channel_state[channel].running = SV_TRUE;
    }

    return SV_CAN_OK;
}

sv_can_err_t sv_server_can_stop(void)
{
    sv_uint8_t channel;

    for (channel = 0; channel < SV_BSP_CAN_CHANNEL_MAX; channel++) {
        /* 检查是否已初始化 */
        if (!s_can_var.s_channel_state[channel].initialized) {
            continue;
        }

        /* 未运行, 无需停止 */
        if (!s_can_var.s_channel_state[channel].running) {
            continue;
        }

        /* 禁用BSP层中断(ISR不再触发) */
        if (sv_bsp_can_stop(channel) != SV_CAN_OK) {
            SV_LOG_INFO("[WARN] [CAN] sv_server_can_stop: ch=%d BSP stop failed", channel);
        }

        /* 清空BSP队列残留数据 */
        {
            sv_can_message_t dummy;
            while (sv_bsp_can_read_msg(channel, &dummy) == SV_CAN_OK) {
                /* 丢弃队列中残留的数据 */
            }
        }

        /* 清空Server接收队列 */
        (void)sv_queue_reset(s_can_var.s_channel_state[channel].rx_queue);

        /* 清空Server发送队列 */
        (void)sv_queue_reset(s_can_var.s_channel_state[channel].tx_queue);

        s_can_var.s_channel_state[channel].running = SV_FALSE;
    }

    return SV_CAN_OK;
}

/**
 * @brief 从Server接收队列读取一帧数据(App层调用, 内部固定非阻塞)
 * @param channel CAN通道号 (输入)
 * @param frame   输出帧缓冲区指针 (输出)
 * @return 本次从队列中读取到的消息数量 (0=队列空, 1=读到1帧)
 *
 * @note 仅需传入通道号和数据缓冲区指针, 内部固定非阻塞(timeout=0)
 */
sv_uint32_t sv_server_can_read_msg(sv_uint8_t channel,
                                     sv_can_message_t *frame)
{
    /* 参数检查 */
    if (channel >= SV_BSP_CAN_CHANNEL_MAX || frame == SV_NULL) {
        return 0U;
    }

    /* 检查通道是否已初始化 */
    if (!s_can_var.s_channel_state[channel].initialized) {
        return 0U;
    }

    /* 检查队列是否存在 */
    if (s_can_var.s_channel_state[channel].rx_queue.handle == SV_OS_NULL) {
        return 0U;
    }

    /* 非阻塞方式从Server接收队列读取一帧 */
    if (sv_queue_recv(s_can_var.s_channel_state[channel].rx_queue, frame, sizeof(sv_can_message_t)) == SV_OS_OK) {
        return 1U;   /* 成功读到1帧 */
    } else {
        return 0U;   /* 队列空 */
    }
}

/**
 * @brief 发送CAN消息(写入Server TX队列, 异步非阻塞)
 * @param channel CAN通道号 (输入)
 * @param frame   待发送的CAN帧指针 (输入)
 * @return SV_OK:入队成功, SV_ERROR_PARAM:参数错误, SV_ERROR:未初始化/队列入队失败
 *
 * @note 仅将帧写入Server TX队列即返回, 不等待硬件发送完成(异步模式)
 */
sv_can_err_t sv_server_can_write_msg(sv_uint8_t channel,
                                   const sv_can_message_t *frame)
{
    sv_err_t qRtn;

    /* 1. 参数校验 */
    if (channel >= SV_BSP_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_PARAM;
    }
    if (!s_can_var.s_channel_state[channel].initialized || !s_can_var.s_channel_state[channel].running) {
        return SV_CAN_ERROR;
    }
    if (frame == SV_NULL) {
        return SV_CAN_ERROR_PARAM;
    }

    /* 2. 写入Server TX队列 (非阻塞) */
    qRtn = sv_queue_send(s_can_var.s_channel_state[channel].tx_queue, frame, sizeof(sv_can_message_t));
    if (qRtn != SV_OS_OK) {
        s_can_var.s_server_tx_queue_full_count[channel]++;  /* TX队列满, 帧未入队即丢 */
        sv_can_tx_fail_inc(channel, frame->id);   /* 按ID统计发送失败 */
        return SV_CAN_ERROR;
    }

    return SV_CAN_OK;
}

/**
 * @brief CAN轮询任务: 从BSP队列一次性读完全部帧并转发到Server队列 + 下发TX队列到BSP
 * @param argument 任务参数(未使用)
 *
 * @note 内部自循环(自治线程):
 *       RX方向: 调用 sv_bsp_can_read_msg (内部等待本通道 RX 就绪信号量, 不暴露超时参数)
 *               一次性读空各通道软件环并转发到 Server RX 队列;
 *               无帧时退化为 HAL 内部默认周期轮询
 *       TX方向: 循环从Server TX队列取帧下发到BSP→HAL→硬件
 */

/**
 * @brief 推进 TX 调度器并将到期帧注入 Server TX 队列
 * @param channel CAN通道号
 *
 * @note 取当前系统节拍 -> sv_can_tx_sched_tick 收集本 tick 到期帧(已按 priority 升序)
 *       -> 逐帧 sv_server_can_write_msg 注入 TX 队列; 队列满告警跳过(调度器已推进 next_tick,
 *       下一 tick 重试)。本函数由独立 TX 调度线程 sv_server_can_tx_sched_task 周期性调用,
 *       注入的帧由主轮询线程的 sv_server_can_tx_process 异步下发到 BSP。
 */
static void sv_server_can_tx_sched_pump(sv_uint8_t channel)
{
    sv_uint32_t        now_ms;
    sv_uint8_t         tx_out_count;
    sv_uint8_t         f;
    sv_can_message_t   tx_out_frames[SV_CAN_TX_SCHED_TICK_MAX_OUT];

    now_ms = (sv_uint32_t)sv_os_get_tick_ms();
    if (sv_can_tx_sched_tick(channel, now_ms, tx_out_frames,
                             &tx_out_count, SV_CAN_TX_SCHED_TICK_MAX_OUT) != SV_CAN_OK) {
        return;
    }

    for (f = 0U; f < tx_out_count; f++) {
        if (sv_server_can_write_msg(channel, &tx_out_frames[f]) != SV_CAN_OK) {
            //SV_LOG_INFO("[WARN] [CAN] sv_server_can_tx_sched_pump: ch=%d TX sched enqueue full, drop id=0x%X",
                        //channel, tx_out_frames[f].id);
        }
    }
}

static void sv_server_can_task(void *argument)
{
    sv_uint8_t channel;

    (void)argument;

    while (1) {
        /* 遍历所有已初始化且已启动的通道
         * RX 就绪信号量已由 sv_bsp_can_read_msg 内部处理(不暴露超时参数):
         * 有帧时近乎零延迟读入, 无帧时退化为 HAL 内部默认周期轮询。 */
        for (channel = 0; channel < SV_BSP_CAN_CHANNEL_MAX; channel++) {
            if (!s_can_var.s_channel_state[channel].initialized ||
                !s_can_var.s_channel_state[channel].running) {
                continue;
            }

            /* RX处理: 从BSP队列一次性读空并转发到Server接收队列 */
            sv_server_can_rx_process(channel);

            /*
             * ===== TX处理: 从TX队列取出帧下发到BSP层 =====
             * 循环直到TX队列为空(与RX的一次性读完策略一致)
             * (TX 调度器的到期帧由独立线程 sv_server_can_tx_sched_task 注入本队列)
             */
            sv_server_can_tx_process(channel);
        }

        /* 任务延时, 避免死循环占满CPU (BSP层内部有信号量阻塞, 此处为兜底保护) */
        sv_os_delay_ms(SV_SERVER_CAN_POLL_INTERVAL_MS);
    }
}

static void sv_server_can_tx_sched_task(void *argument)
{
    sv_uint8_t  channel;
    sv_uint32_t now_ms;
    sv_uint32_t next_tick;
    sv_uint32_t remaining;

    (void)argument;

    while (1) {
        /* 遍历所有已初始化且已启动的通道: 推进 TX 调度器并注入 Server TX 队列 */
        for (channel = 0; channel < SV_BSP_CAN_CHANNEL_MAX; channel++) {
            if (!s_can_var.s_channel_state[channel].initialized ||
                !s_can_var.s_channel_state[channel].running) {
                continue;
            }
            sv_server_can_tx_sched_pump(channel);
        }

        /* 按"到下一个到期节拍的剩余时间"精确休眠: 唤醒时刻对齐调度网格,
         * 消除原先固定 1ms 采样带来的相位抖动(表现为偶发 9ms/11ms), 使周期帧严格按周期发送 */
        now_ms    = (sv_uint32_t)sv_os_get_tick_ms();
        next_tick = sv_can_tx_sched_next_deadline();
        if (next_tick == 0xFFFFFFFFU) {
            /* 无活动条目: 兜底轮询, 避免空转占满 CPU, 同时保持对新触发项的响应 */
            sv_os_delay_ms(SV_SERVER_CAN_POLL_INTERVAL_MS);
        } else if (next_tick <= now_ms) {
            /* 已过期(被高优任务/中断延迟错过): 让出 1 个 tick 后进入下一轮, 不忙等 */
            sv_os_delay_ms(SV_SERVER_CAN_POLL_INTERVAL_MS);
        } else {
            remaining = next_tick - now_ms;
            if (remaining > SV_SERVER_CAN_TX_SCHED_MAX_DELAY_MS) {
                remaining = SV_SERVER_CAN_TX_SCHED_MAX_DELAY_MS;
            }
            sv_os_delay_ms(remaining);
        }
    }
}

/**
 * @brief 清空指定通道的Server队列(RX + TX)
 * @param channel CAN通道号 (输入)
 * @return SV_OK=成功, 其他=失败
 */
sv_can_err_t sv_server_can_clear_queue(sv_uint8_t channel)
{
    /* 参数检查 */
    if (channel >= SV_BSP_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_PARAM;
    }

    /* 检查通道是否已初始化 */
    if (!s_can_var.s_channel_state[channel].initialized) {
        return SV_CAN_ERROR_NOT_INIT;
    }

    /* 重置Server接收队列 */
    if (s_can_var.s_channel_state[channel].rx_queue.handle != SV_OS_NULL) {
        (void)sv_queue_reset(s_can_var.s_channel_state[channel].rx_queue);
    }

    /* 重置Server发送队列 */
    if (s_can_var.s_channel_state[channel].tx_queue.handle != SV_OS_NULL) {
        (void)sv_queue_reset(s_can_var.s_channel_state[channel].tx_queue);
    }

    /* 清空挂起缓冲 */
    s_can_var.s_tx_pend[channel].head  = 0U;
    s_can_var.s_tx_pend[channel].tail  = 0U;
    s_can_var.s_tx_pend[channel].count = 0U;

    /* 重置溢出计数 */
    s_can_var.s_server_rx_overflow_count[channel]   = 0;
    s_can_var.s_server_tx_queue_full_count[channel] = 0;
    s_can_var.s_server_tx_bsp_busy_count[channel]   = 0;
    s_can_var.s_server_tx_pend_drop_count[channel]  = 0;

    /* 清空按ID统计的发送失败映射表 */
    (void)memset(&s_can_var.s_tx_fail_map[channel], 0, sizeof(s_can_var.s_tx_fail_map[channel]));

    return SV_CAN_OK;
}

/**
 * @brief 获取发送链路丢帧统计(用于丢帧环节定位)
 * @param channel    CAN通道号 (输入)
 * @param queue_full 输出: App写入时TX队列满导致的丢帧数 (帧未入队)
 * @param bsp_busy   输出: 邮箱忙累计次数
 * @return SV_CAN_OK:成功, SV_CAN_ERROR_PARAM:参数错误
 *
 * @note bsp_busy 语义已变更: 修复后邮箱忙不再丢帧, 而是暂存为挂起帧下周期重发,
 *       故该计数表示"邮箱忙/重试次数"而非丢帧数, 用于观察总线拥塞程度。
 *       queue_full 仍为真实丢帧(帧未入队)。
 */
sv_can_err_t sv_server_can_get_tx_drop_count(sv_uint8_t  channel,
                                             sv_uint32_t *queue_full,
                                             sv_uint32_t *bsp_busy)
{
    if (channel >= SV_BSP_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_PARAM;
    }
    if ((queue_full == SV_NULL) || (bsp_busy == SV_NULL)) {
        return SV_CAN_ERROR_PARAM;
    }

    *queue_full = s_can_var.s_server_tx_queue_full_count[channel];
    *bsp_busy   = s_can_var.s_server_tx_bsp_busy_count[channel];

    return SV_CAN_OK;
}

/**
 * @brief 获取指定发送ID的累计发送失败次数(用于统计)
 * @param channel CAN通道号
 * @param can_id  待查询的 CAN 标识符
 * @param count   输出: 该 ID 累计发送失败次数(找不到该 ID 时返回 0)
 * @return SV_CAN_OK=成功, SV_CAN_ERROR_PARAM=通道无效或 count 指针为空
 * @note 失败计数在每次发送尝试失败(队满丢弃 / BSP邮箱忙)时按 can_id 累加,
 *       由 sv_server_can_write_msg / sv_server_can_tx_process 内部调用 sv_can_tx_fail_inc 维护。
 */
sv_can_err_t sv_server_can_get_tx_fail_count(sv_uint8_t  channel,
                                             sv_uint32_t can_id,
                                             sv_uint32_t *count)
{
    sv_uint8_t i;

    if (channel >= SV_BSP_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_PARAM;
    }
    if (count == SV_NULL) {
        return SV_CAN_ERROR_PARAM;
    }

    for (i = 0U; i < SV_SERVER_CAN_TX_FAIL_MAP_MAX; i++) {
        if (s_can_var.s_tx_fail_map[channel][i].can_id == can_id) {
            *count = s_can_var.s_tx_fail_map[channel][i].fail_count;
            return SV_CAN_OK;
        }
    }

    *count = 0U;  /* 该 ID 从未发送失败 */
    return SV_CAN_OK;
}

/**
 * @brief 获取CAN板载默认配置
 * @param channel CAN通道号
 * @return 默认配置指针（通道参数: 波特率 + CANFD使能 + 工作模式），NULL表示通道号无效
 * @note 从BSP层读取默认值并赋值到Server层结构体，类型完全解耦;
 *       RX/TX 配置表指针不在本函数填充(表由 App/板级持有), 调用者需在拷贝后自行赋值
 * @warning 返回指向内部static缓冲区的指针, 非线程安全。
 *          调用者应在下次调用前完成数据拷贝, 避免数据被覆盖。
 */
const sv_server_can_default_cfg_t *sv_server_can_get_default_cfg(sv_uint8_t channel)
{
    static sv_server_can_default_cfg_t s_cfg;
    const sv_bsp_can_default_cfg_t *bsp_cfg = sv_bsp_can_get_default_cfg(channel);

    if (bsp_cfg == NULL) {
        return NULL;
    }

    s_cfg.parm.channel  = channel;
    s_cfg.parm.baudrate = bsp_cfg->parm.baudrate;
    s_cfg.parm.canfd_en = bsp_cfg->parm.canfd_en;
    s_cfg.parm.mode     = bsp_cfg->parm.mode;

    /* ID配置表由上层填充; 显式清零, 避免复用static缓冲时残留上一次的指针/计数 */
    s_cfg.rx_config_items = SV_NULL;
    s_cfg.rx_config_count = 0U;
    s_cfg.tx_config_items = SV_NULL;
    s_cfg.tx_config_count = 0U;

    return &s_cfg;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief Server层TX队列处理函数(写前查空闲 + 写失败入挂起缓冲重发, 不丢帧)
 * @param channel CAN通道号
 * @note 此函数仅供本文件内部使用, 在sv_server_can_task()中调用
 *
 * @note 发送策略(深度16的"准备发送"挂起缓冲 s_can_var.s_tx_pend[]):
 *   1) 循环条件: sv_bsp_can_is_tx_idle() 为真(硬件邮箱空闲)才进入发送。
 *   2) 出队顺序: 先查挂起缓冲是否为空 ——
 *        - 非空: 优先发送挂起缓冲中的帧(保证 FIFO 顺序, 不丢帧);
 *        - 为空: 从 Server TX 队列(sv_queue_recv)取一帧发送。
 *   3) 若 sv_bsp_can_write_msg 返回 BUSY(查空闲→写之间存在状态窗口),
 *      将该帧回存挂起缓冲(深度16, 满则丢帧并计数), 退出本轮;
 *      下一轮空闲时挂起缓冲非空, 仍优先发送(不会插队到新帧之前)。
 */
static void sv_server_can_tx_process(sv_uint8_t channel)
{
    sv_can_message_t frame;
    sv_bool_t        got;

    /* 仅当硬件邮箱空闲时才发送; 否则保留挂起缓冲/队列, 下一 tick 重试 */
    while (sv_bsp_can_is_tx_idle(channel)) {
        got = SV_FALSE;

        /* 1) 挂起缓冲非空: 优先发送(保证 FIFO, 不丢帧) */
        if (sv_can_tx_pend_pop(channel, &frame)) {
            got = SV_TRUE;
        } else {
            /* 2) 挂起缓冲为空: 从 Server TX 队列取一帧 */
            if (sv_queue_recv(s_can_var.s_channel_state[channel].tx_queue,
                              &frame, sizeof(sv_can_message_t)) == SV_OS_OK) {
                got = SV_TRUE;
            }
        }

        if (!got) {
            break;  /* 挂起缓冲与队列均无数据, 退出循环 */
        }

        /* 下发到BSP层(同步调用, BSP→HAL→硬件) */
        if (sv_bsp_can_write_msg(channel, &frame) != SV_CAN_OK) {
            /* 邮箱忙: 回存挂起缓冲, 下一轮优先重发 */
            s_can_var.s_server_tx_bsp_busy_count[channel]++;
            sv_can_tx_fail_inc(channel, frame.id);   /* 按ID统计发送失败 */
            if (!sv_can_tx_pend_push(channel, &frame)) {
                /* 挂起缓冲已满: 丢弃该帧并计数(极端情况: 深度16仍被占满) */
                s_can_var.s_server_tx_pend_drop_count[channel]++;
            }
            break;  /* 邮箱忙, 本轮退出 */
        }
    }
}

/**
 * @brief 向通道挂起缓冲压入一帧(深度 SV_SERVER_CAN_TX_PEND_DEPTH)
 * @return SV_TRUE=成功, SV_FALSE=缓冲已满
 */
static sv_bool_t sv_can_tx_pend_push(sv_uint8_t channel, const sv_can_message_t *frame)
{
    if (s_can_var.s_tx_pend[channel].count >= SV_SERVER_CAN_TX_PEND_DEPTH) {
        return SV_FALSE;
    }
    s_can_var.s_tx_pend[channel].buf[s_can_var.s_tx_pend[channel].tail] = *frame;
    s_can_var.s_tx_pend[channel].tail = (sv_uint8_t)((s_can_var.s_tx_pend[channel].tail + 1U) %
                                          SV_SERVER_CAN_TX_PEND_DEPTH);
    s_can_var.s_tx_pend[channel].count++;
    return SV_TRUE;
}

/**
 * @brief 从通道挂起缓冲弹出一帧(深度 SV_SERVER_CAN_TX_PEND_DEPTH)
 * @return SV_TRUE=成功(出队一帧), SV_FALSE=缓冲为空
 */
static sv_bool_t sv_can_tx_pend_pop(sv_uint8_t channel, sv_can_message_t *frame)
{
    if (s_can_var.s_tx_pend[channel].count == 0U) {
        return SV_FALSE;
    }
    *frame = s_can_var.s_tx_pend[channel].buf[s_can_var.s_tx_pend[channel].head];
    s_can_var.s_tx_pend[channel].head = (sv_uint8_t)((s_can_var.s_tx_pend[channel].head + 1U) %
                                           SV_SERVER_CAN_TX_PEND_DEPTH);
    s_can_var.s_tx_pend[channel].count--;
    return SV_TRUE;
}

/**
 * @brief 按发送ID累加一次发送失败计数(用于统计)
 * @param channel CAN通道号
 * @param can_id  发送失败帧的 CAN 标识符
 * @note 在每次发送尝试失败(队满丢弃 / BSP邮箱忙)时调用;
 *       若该 ID 已记录则累加, 否则占用一个新条目(满则忽略, 不影响其它统计)。
 */
static void sv_can_tx_fail_inc(sv_uint8_t channel, sv_uint32_t can_id)
{
    sv_uint8_t i;
    sv_uint8_t free_slot = SV_SERVER_CAN_TX_FAIL_MAP_MAX;  /* 无效值 */

    for (i = 0U; i < SV_SERVER_CAN_TX_FAIL_MAP_MAX; i++) {
        if (s_can_var.s_tx_fail_map[channel][i].can_id == can_id) {
            s_can_var.s_tx_fail_map[channel][i].fail_count++;
            return;  /* 命中已有条目, 累加后返回 */
        }
        if ((s_can_var.s_tx_fail_map[channel][i].can_id == 0U) &&
            (free_slot == SV_SERVER_CAN_TX_FAIL_MAP_MAX)) {
            free_slot = i;  /* 记录第一个空闲条目, 用于新ID */
        }
    }

    /* 未命中: 占用空闲条目(初始化 can_id 并计数=1); 满则丢弃本次统计 */
    if (free_slot < SV_SERVER_CAN_TX_FAIL_MAP_MAX) {
        s_can_var.s_tx_fail_map[channel][free_slot].can_id     = can_id;
        s_can_var.s_tx_fail_map[channel][free_slot].fail_count = 1U;
    }
}

/**
 * @brief Server层RX队列处理函数(从BSP队列读取并转发到Server接收队列)
 * @param channel CAN通道号
 * @note 此函数仅供本文件内部使用, 在sv_server_can_task()中调用
 *       一次性读空BSP队列并转发到Server RX队列, 队列满则递增溢出计数
 */
static void sv_server_can_rx_process(sv_uint8_t channel)
{
    sv_can_err_t     rtnCode;
    sv_can_message_t frame;

    while (1) {
        rtnCode = sv_bsp_can_read_msg(channel, &frame);
        if (rtnCode != SV_CAN_OK) {
            break;  /* BSP队列空或出错, 停止读取本通道 */
        }

        /* 写入Server接收队列(非阻塞) */
        if (sv_queue_send(s_can_var.s_channel_state[channel].rx_queue, &frame, sizeof(sv_can_message_t)) != SV_OS_OK) {
            /* Server接收队列满, 递增溢出计数 */
            s_can_var.s_server_rx_overflow_count[channel]++;
        }
    }
}

/* ======================================================================
 * CAN TX 调度器(独立骨架, 与 sv_period_sched_lib 并行共存, 不接入现有发送链路)
 * ----------------------------------------------------------------------
 * 设计要点:
 *   - 128 项素数表: 每个注册的 TX ID 按"注册顺序"取一个素数作为首发错峰偏移,
 *     count > 128 时返回 SV_CAN_ERROR_NO_MEMORY(不取模回绕)。
 *   - 周期发送: next_tick = base_tick + prime[注册序号], 之后按 send_period_ms 推进。
 *   - 优先级仲裁: 同一调度节拍内多个 id 待发时, sv_can_tx_sched_tick 收集后按
 *     priority 升序排列输出(数值小=高优先级), 调用方按序下发即高优先级先发。
 *   - 事件条目: 由 trigger 置 armed=1 激活, stop 清 armed=0; 未激活不参与收集。
 *   - 本骨架仅定义数据结构/素数表/接口(函数体留 TODO), 不创建线程、不接入 can_poll。
 * ====================================================================== */

/** @brief 128 项素数表(按注册顺序取用, 第 i 个 id 用 s_can_prime_table[i]) */
static const sv_uint16_t s_can_prime_table[SV_CAN_TX_SCHED_PRIME_TABLE_SIZE] = {
    /* 1-16 */
    2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53,
    /* 17-32 */
    59, 61, 67, 71, 73, 79, 83, 89, 97, 101, 103, 107, 109, 113, 127, 131,
    /* 33-48 */
    137, 139, 149, 151, 157, 163, 167, 173, 179, 181, 191, 193, 197, 199, 211, 223,
    /* 49-64 */
    227, 229, 233, 239, 241, 251, 257, 263, 269, 271, 277, 281, 283, 293, 307, 311,
    /* 65-80 */
    313, 317, 331, 337, 347, 349, 353, 359, 367, 373, 379, 383, 389, 397, 401, 409,
    /* 81-96 */
    419, 421, 431, 433, 439, 443, 449, 457, 461, 463, 467, 479, 487, 491, 499, 503,
    /* 97-112 */
    509, 521, 523, 541, 547, 557, 563, 569, 571, 577, 587, 593, 599, 601, 607, 613,
    /* 113-128 */
    617, 619, 631, 641, 643, 647, 653, 659, 661, 673, 677, 683, 691, 701, 709, 719
};

/**
 * @brief 初始化 CAN TX 调度器(注册配置 + 按注册顺序分配素数首发错峰偏移)
 * @param channel CAN通道号
 * @param items   待注册 TX 配置数组指针
 * @param count   配置数量
 * @return SV_CAN_OK=成功, SV_CAN_ERROR_CHANNEL=通道无效,
 *         SV_CAN_ERROR_PARAM=参数错误, SV_CAN_ERROR_NO_MEMORY=数量超 128
 *
 * @note 第 i 个 id 取 s_can_prime_table[i] 作为首发错峰偏移(next_tick = base_tick + prime);
 *       count > SV_CAN_TX_SCHED_PRIME_TABLE_SIZE 时返回 SV_CAN_ERROR_NO_MEMORY, 不取模回绕。
 *       周期条目: 注册即可用; 事件条目: armed=0 待触发, 由 trigger/stop 控制。
 */
static sv_can_err_t sv_can_tx_sched_init(sv_uint8_t channel,
                                         const sv_can_tx_config_item_t *items,
                                         sv_uint8_t count)
{
    sv_uint8_t i;
    sv_uint8_t copy_len;

    if (channel >= SV_BSP_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_CHANNEL;
    }
    if ((items == SV_NULL) || (count == 0U)) {
        return SV_CAN_ERROR_PARAM;
    }
    if (count > SV_CAN_TX_SCHED_PRIME_TABLE_SIZE) {
        return SV_CAN_ERROR_NO_MEMORY;
    }

    /* 清空该通道旧状态, 从头注册; base_tick 锚定注册时刻, 使素数错峰偏移相对"现在"计算 */
    s_can_var.s_can_tx_sched[channel].count     = 0U;
    s_can_var.s_can_tx_sched[channel].base_tick = (sv_uint32_t)sv_os_get_tick_ms();

    for (i = 0U; i < count; i++) {
        sv_can_tx_sched_item_t *it = &s_can_var.s_can_tx_sched[channel].items[i];

        it->can_id      = items[i].can_id;
        it->priority    = items[i].priority;
        it->send_count  = items[i].send_count;
        it->period_ms   = items[i].send_period_ms;
        it->tx_type     = (sv_uint8_t)items[i].tx_type;
        it->dlc         = items[i].dlc;
        copy_len        = (items[i].dlc < SV_CAN_DATA_MAX_LEN)
                          ? items[i].dlc : (sv_uint8_t)SV_CAN_DATA_MAX_LEN;
        (void)memcpy(it->data, items[i].data, (sv_uint32_t)copy_len);
        it->is_extended = (items[i].frame_format == SV_CAN_FRAME_FORMAT_EXT)   ? 1U : 0U;
        it->is_remote   = (items[i].frame_type   == SV_CAN_FRAME_TYPE_REMOTE) ? 1U : 0U;
        it->is_fd       = (items[i].is_fd != 0U) ? 1U : 0U;

        /* 首发错峰偏移: 按注册顺序取素数表, 之后按周期推进 */
        it->next_tick   = s_can_var.s_can_tx_sched[channel].base_tick + (sv_uint32_t)s_can_prime_table[i];

        /* 周期条目注册即可用; 事件条目待触发 */
        it->armed       = (items[i].tx_type == SV_CAN_TX_TYPE_EVENT) ? 0U : 1U;
        it->used        = 1U;
    }

    s_can_var.s_can_tx_sched[channel].count = count;
    return SV_CAN_OK;
}

/**
 * @brief 反初始化 CAN TX 调度器(清空该通道所有条目)
 * @param channel CAN通道号
 * @return SV_CAN_OK=成功, SV_CAN_ERROR_CHANNEL=通道无效
 */
static sv_can_err_t sv_can_tx_sched_deinit(sv_uint8_t channel)
{
    sv_uint8_t i;

    if (channel >= SV_BSP_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_CHANNEL;
    }

    /* 清零该通道调度状态(used=0, count=0, base_tick=0) */
    for (i = 0U; i < SV_CAN_TX_SCHED_MAX_IDS; i++) {
        s_can_var.s_can_tx_sched[channel].items[i].used = 0U;
    }
    s_can_var.s_can_tx_sched[channel].count     = 0U;
    s_can_var.s_can_tx_sched[channel].base_tick = 0U;
    return SV_CAN_OK;
}

/**
 * @brief 推进调度(收集当前节拍到期条目并按优先级升序输出)
 * @param channel     CAN通道号
 * @param now_ms      当前节拍(ms)
 * @param out_frames  输出帧缓冲区(由调用方提供)
 * @param out_count   输出: 实际到期条目数
 * @param max_out     输出缓冲区最大容量
 * @return SV_CAN_OK=成功, SV_CAN_ERROR_CHANNEL=通道无效,
 *         SV_CAN_ERROR_PARAM=参数错误
 *
 * @note 仅收集 next_tick <= now_ms 且 armed 合法的条目;
 *       输出前按 priority 升序排序(数值小=高优先级), 调用方按序下发即高优先级先发。
 */
static sv_can_err_t sv_can_tx_sched_tick(sv_uint8_t channel,
                                         sv_uint32_t now_ms,
                                         sv_can_message_t *out_frames,
                                         sv_uint8_t *out_count,
                                         sv_uint8_t max_out)
{
    sv_uint8_t i;
    sv_uint8_t n = 0U;
    sv_uint8_t idx[SV_CAN_TX_SCHED_MAX_IDS];
    sv_uint8_t j;
    sv_uint8_t k;
    sv_uint8_t tmp;
    sv_uint8_t copy_len;
    sv_uint16_t period;
    sv_can_tx_sched_item_t *it;

    if (channel >= SV_BSP_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_CHANNEL;
    }
    if ((out_frames == SV_NULL) || (out_count == SV_NULL) || (max_out == 0U)) {
        return SV_CAN_ERROR_PARAM;
    }

    *out_count = 0U;

    /* 1. 收集当前节拍到期且已激活的条目 */
    for (i = 0U; i < s_can_var.s_can_tx_sched[channel].count; i++) {
        it = &s_can_var.s_can_tx_sched[channel].items[i];
        if (!it->used || (it->armed == 0U)) {
            continue;
        }
        if ((sv_int32_t)(now_ms - it->next_tick) < 0) {
            continue;   /* 未到期 */
        }
        if (n < max_out) {
            idx[n] = i;
            n++;
        }
    }

    /* 2. 按 priority 升序排序(数值小=高优先级): 简单选择排序 */
    for (j = 0U; j < n; j++) {
        for (k = j + 1U; k < n; k++) {
            if (s_can_var.s_can_tx_sched[channel].items[idx[k]].priority <
                s_can_var.s_can_tx_sched[channel].items[idx[j]].priority) {
                tmp    = idx[j];
                idx[j] = idx[k];
                idx[k] = tmp;
            }
        }
    }

    /* 3. 输出帧 + 推进 next_tick / send_count */
    for (i = 0U; i < n; i++) {
        it     = &s_can_var.s_can_tx_sched[channel].items[idx[i]];
        period = (it->period_ms == 0U) ? 1U : it->period_ms;

        out_frames[i].id          = it->can_id;
        out_frames[i].dlc         = it->dlc;
        out_frames[i].is_extended = it->is_extended;
        out_frames[i].is_remote   = it->is_remote;
        out_frames[i].is_fd       = it->is_fd;
        copy_len = (it->dlc < SV_CAN_DATA_MAX_LEN)
                   ? it->dlc : (sv_uint8_t)SV_CAN_DATA_MAX_LEN;
        (void)memcpy(out_frames[i].data, it->data, (sv_uint32_t)copy_len);

        if (it->send_count == 0xFFFFU) {
            it->next_tick += (sv_uint32_t)period;          /* HOLD 持续 */
        } else if (it->send_count > 0U) {
            it->send_count--;
            if (it->send_count == 0U) {
                it->armed     = 0U;                        /* 发完: 转 idle(保留配置) */
                it->next_tick = 0xFFFFFFFFU;
            } else {
                it->next_tick += (sv_uint32_t)period;
            }
        } else {
            it->armed     = 0U;                            /* 防御性: 不应被收集 */
            it->next_tick = 0xFFFFFFFFU;
        }
    }

    *out_count = n;
    return SV_CAN_OK;
}

/**
 * @brief 触发事件条目(置 armed=1, 允许被收集发送)
 * @param channel CAN通道号
 * @param can_id  事件条目的 CAN 标识符
 * @return SV_CAN_OK=成功, SV_CAN_ERROR_CHANNEL=通道无效,
 *         SV_CAN_ERROR_PARAM=未找到该 id
 */
static sv_can_err_t sv_can_tx_sched_trigger(sv_uint8_t channel, sv_uint32_t can_id)
{
    sv_uint8_t i;
    sv_can_tx_sched_item_t *it;

    if (channel >= SV_BSP_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_CHANNEL;
    }

    for (i = 0U; i < s_can_var.s_can_tx_sched[channel].count; i++) {
        it = &s_can_var.s_can_tx_sched[channel].items[i];
        if (it->used && (it->can_id == can_id)) {
            it->armed     = 1U;          /* 激活, 允许被收集发送 */
            it->next_tick = 0U;          /* 最小延迟: 下一 tick 即到期 */
            return SV_CAN_OK;
        }
    }
    return SV_CAN_ERROR_PARAM;           /* 未找到该 id */
}

/**
 * @brief 停止事件条目(清 armed=0, 不再参与收集)
 * @param channel CAN通道号
 * @param can_id  事件条目的 CAN 标识符
 * @return SV_CAN_OK=成功, SV_CAN_ERROR_CHANNEL=通道无效,
 *         SV_CAN_ERROR_PARAM=未找到该 id
 */
static sv_can_err_t sv_can_tx_sched_stop(sv_uint8_t channel, sv_uint32_t can_id)
{
    sv_uint8_t i;
    sv_can_tx_sched_item_t *it;

    if (channel >= SV_BSP_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_CHANNEL;
    }

    for (i = 0U; i < s_can_var.s_can_tx_sched[channel].count; i++) {
        it = &s_can_var.s_can_tx_sched[channel].items[i];
        if (it->used && (it->can_id == can_id)) {
            it->armed     = 0U;          /* 去激活 */
            it->next_tick = 0xFFFFFFFFU;  /* 回到待触发, 不再参与收集 */
            return SV_CAN_OK;
        }
    }
    return SV_CAN_ERROR_PARAM;           /* 未找到该 id */
}

/**
 * @brief 计算所有通道中最早到期的 TX 调度条目节拍
 * @return 最早 next_tick(ms); 无活动条目时返回 0xFFFFFFFFU
 * @note 仅统计 已初始化且已启动 通道中 used && armed 的条目。
 *       供 TX 调度线程按"到下一个到期时刻的剩余时间"精确休眠, 使发射对齐调度网格。
 */
static sv_uint32_t sv_can_tx_sched_next_deadline(void)
{
    sv_uint8_t  ch;
    sv_uint8_t  i;
    sv_uint32_t min_tick = 0xFFFFFFFFU;

    for (ch = 0U; ch < SV_BSP_CAN_CHANNEL_MAX; ch++) {
        if (!s_can_var.s_channel_state[ch].initialized || !s_can_var.s_channel_state[ch].running) {
            continue;
        }
        for (i = 0U; i < s_can_var.s_can_tx_sched[ch].count; i++) {
            if (s_can_var.s_can_tx_sched[ch].items[i].used &&
                (s_can_var.s_can_tx_sched[ch].items[i].armed != 0U) &&
                (s_can_var.s_can_tx_sched[ch].items[i].next_tick < min_tick)) {
                min_tick = s_can_var.s_can_tx_sched[ch].items[i].next_tick;
            }
        }
    }
    return min_tick;
}

/**
 * @brief 触发事件条目 (对外公开接口, App 层调用)
 * @param channel CAN通道号
 * @param can_id  事件条目的 CAN 标识符
 * @return SV_CAN_OK=成功, SV_CAN_ERROR_CHANNEL=通道无效,
 *         SV_CAN_ERROR_PARAM=未找到该 id
 */
sv_can_err_t sv_server_can_tx_sched_trigger(sv_uint8_t channel, sv_uint32_t can_id)
{
    return sv_can_tx_sched_trigger(channel, can_id);
}

/**
 * @brief 停止事件条目 (对外公开接口, App 层调用)
 * @param channel CAN通道号
 * @param can_id  事件条目的 CAN 标识符
 * @return SV_CAN_OK=成功, SV_CAN_ERROR_CHANNEL=通道无效,
 *         SV_CAN_ERROR_PARAM=未找到该 id
 */
sv_can_err_t sv_server_can_tx_sched_stop(sv_uint8_t channel, sv_uint32_t can_id)
{
    return sv_can_tx_sched_stop(channel, can_id);
}

/**
 * @brief 更新指定 TX 条目的发送载荷(仅覆盖 dlc/data, 不影响发送节奏)
 * @param channel CAN通道号
 * @param can_id  目标条目的 CAN 标识符
 * @param data    新载荷指针(允许 SV_NULL: 仅更新 dlc, 载荷保持不变)
 * @param dlc     新数据长度: 经典CAN帧 0~8, CAN FD帧 0~64
 * @return SV_CAN_OK=成功, SV_CAN_ERROR_CHANNEL=通道无效,
 *         SV_CAN_ERROR_PARAM=参数错误(dlc 超限或未找到该 id)
 * @note 仅覆盖条目的 dlc/data, 不修改 next_tick/send_count/armed, 发送节奏保持不变;
 *       dlc 超过条目帧格式上限时直接拒绝(经典CAN帧>8 / FD帧>64), 不做静默截断。
 *       data 为内部静态条目, 与 TX 调度线程存在并发访问(与 trigger/stop 同级风险),
 *       建议避开对应帧的到期时刻调用, 或仅更新本任务独占的条目。
 */
static sv_can_err_t sv_can_tx_sched_update(sv_uint8_t channel,
                                           sv_uint32_t can_id,
                                           const sv_uint8_t *data,
                                           sv_uint8_t dlc)
{
    sv_uint8_t i;                       /* 条目遍历索引 */
    sv_can_tx_sched_item_t *it;         /* 当前命中的调度条目 */

    if (channel >= SV_BSP_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_CHANNEL;
    }

    for (i = 0U; i < s_can_var.s_can_tx_sched[channel].count; i++) {
        it = &s_can_var.s_can_tx_sched[channel].items[i];
        if (it->used && (it->can_id == can_id)) {
            /* 有效长度上限按条目自身帧格式判定: 经典CAN数据域固定上限8字节(CAN2.0B规范),
             * CAN FD按统一缓冲区上限 SV_CAN_DATA_MAX_LEN(64字节) */
            if (dlc > ((it->is_fd != 0U) ? (sv_uint8_t)SV_CAN_DATA_MAX_LEN : 8U)) {
                return SV_CAN_ERROR_PARAM;       /* dlc 超过该帧格式上限 */
            }
            if (data != SV_NULL) {
                (void)memcpy(it->data, data, (sv_uint32_t)dlc);
            }
            it->dlc = dlc;
            return SV_CAN_OK;
        }
    }
    return SV_CAN_ERROR_PARAM;           /* 未找到该 id */
}

/**
 * @brief 更新指定 TX 条目的发送载荷 (对外公开接口, App 层调用)
 * @param channel CAN通道号
 * @param can_id  目标条目的 CAN 标识符
 * @param data    新载荷指针(允许 SV_NULL: 仅更新 dlc)
 * @param dlc     新数据长度: 经典CAN帧 0~8, CAN FD帧 0~64
 * @return SV_CAN_OK=成功, SV_CAN_ERROR_CHANNEL=通道无效,
 *         SV_CAN_ERROR_PARAM=参数错误(dlc 超限或未找到该 id)
 */
sv_can_err_t sv_server_can_tx_sched_update(sv_uint8_t channel,
                                           sv_uint32_t can_id,
                                           const sv_uint8_t *data,
                                           sv_uint8_t dlc)
{
    return sv_can_tx_sched_update(channel, can_id, data, dlc);
}
