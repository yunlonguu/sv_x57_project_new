/**
 * @file hal_can.c
 * @brief CAN硬件抽象层实现 (SiFli 平台: 轮询模式)
 * @date 2026-04-21
 */

#include "hal_can.h"
#include "bf0_hal_can.h"
#include "bf0_hal_cortex.h"
#include "bf0_hal_rcc.h"
#include <string.h>
#include "common_log.h"   /* SV_LOG_INFO */
#include "sv_os.h"          /* sv_malloc / sv_free */
#include <rtthread.h>       /* rt_interrupt_enter / rt_interrupt_leave */

/* 内存屏障兜底: CMSIS 通常提供 __DMB(), 缺失时退化为内联 dmb 指令 */
#ifndef __DMB
  #define __DMB()   __asm__ volatile ("dmb" ::: "memory")
#endif

/* SF32LB58X CAN 模式位映射:
 * bf0_hal_can.h 沿用 STM32 的 BTR (Bit Timing Register) 命名,
 * SF32LB58X 实际使用 CR (Control Register) 实现模式控制 */
#ifndef CAN_BTR_LBKM
#define CAN_BTR_LBKM    CAN_CR_LBMI   /* 回环模式 → CR.LBMI (内部回环使能) */
#endif
#ifndef CAN_BTR_SILM
#define CAN_BTR_SILM    CAN_CR_LOM    /* 静默模式 → CR.LOM (仅监听模式)   */
#endif

/** @brief CAN通道硬件资源映射表 (物理通道号即数组下标: 0=MCAN1, 1=MCAN4) */
static sv_hal_can_resource_t s_can_resource[SV_HAL_CAN_CHANNEL_MAX] = {
    {
        .base             = hwp_can1,
        .irq_num          = CAN1_IRQn,
        .clock_en         = HPSYS_RCC_ENR2_CAN1,
        .physical_channel = SV_HAL_CAN_CHANNEL_0,
    },
    {
        .base             = hwp_can2,
        .irq_num          = CAN2_IRQn,
        .clock_en         = HPSYS_RCC_ENR2_CAN2,
        .physical_channel = SV_HAL_CAN_CHANNEL_1,
    },
};

/* ======================================================================
 * 接收软件环形缓冲 (中断收, 任务读)
 * ====================================================================== */

/** @brief 每通道 RX 软件环形缓冲深度 (经典CAN建议 ≥ 硬件FIFO的数倍) */
#define SV_HAL_CAN_RX_RING_SIZE    32U

/** @brief 每通道 RX 环形缓冲结构
 *  @note  无锁 SPSC 设计:
 *        - head 仅由接收 ISR 写入, tail 仅由单一消费者任务读取并推进;
 *        - 满/空判据仅依赖指针差值, 不依赖共享计数变量, 因此 ISR 与任务
 *          之间无需临界区/互斥锁;
 *        - 满时 ISR 只能丢弃新帧 (不动 tail), 否则会变成双写破坏无锁前提;
 *        - buf/head/tail/overflow 均声明 volatile, 配合 __DMB() 屏障保证
 *          单核 Cortex-M 上的可见性与发布顺序。
 */
typedef struct {
    volatile sv_can_message_t *buf;   /* 帧存储(动态分配), 元素按 volatile 访问 */
    sv_uint32_t                size;  /* 环深度 (init 时设定, 只读) */
    volatile sv_uint32_t       head;  /* 写指针: 仅 ISR 修改 */
    volatile sv_uint32_t       tail;  /* 读指针: 仅消费者任务修改 */
    volatile sv_uint32_t       overflow; /* 溢出丢弃计数: 仅 ISR 修改 */
} sv_hal_can_rx_ring_t;

/** @brief 每通道独立 RX 环形缓冲, 下标 = 物理通道号 */
static sv_hal_can_rx_ring_t s_can_rx_ring[SV_HAL_CAN_CHANNEL_MAX];

/** @brief 每通道 RX 就绪信号量(计数): ISR 每入队一帧释放一次, 消费者每读一帧获取一次;
 *        计数语义与环中待读帧数一致, 由 hal_can_channel_init 在对应通道初始化时创建 */
static sv_sem_t s_hal_can_rx_sem[SV_HAL_CAN_CHANNEL_MAX];
static const char *s_can_rx_sem_name[SV_HAL_CAN_CHANNEL_MAX] = {
    "can_rx0",
    "can_rx1",
};

/* RX 就绪信号量默认等待 tick: read_msg 内部阻塞上限(超时退化为周期轮询);
 * 不对外暴露超时参数, 由 HAL 内部固定。 */
#ifndef SV_HAL_CAN_RX_WAIT_TICKS
#define SV_HAL_CAN_RX_WAIT_TICKS  (0U)
#endif

/* ----------------------------------------------------------------------
 * 内部辅助函数 (Internal Helpers)
 * ---------------------------------------------------------------------- */

/**
 * @brief 配置 CAN 接收滤波器 (SiFli SF32LB58X, 掩码模式)
 * @note  根据配置中的标准/扩展帧 ID 列表建立精确匹配滤波器(掩码全 1);
 *        若未配置任何 ID, 则建立两条 "接收全部" 滤波器(标准帧 + 扩展帧),
 *        否则硬件默认不接收任何报文, 轮询读将永远为空。
 *        滤波器 Bank 范围 0~15, 超出部分忽略。
 */
static void s_can_config_filters(CAN_HandleTypeDef *hcan, const sv_hal_can_config_t *config)
{
    CAN_FilterTypeDef s_can_filter;
    sv_uint32_t       filter_bank;
    sv_uint32_t       i;

    (void)memset(&s_can_filter, 0, sizeof(s_can_filter));

    filter_bank = 0U;

    /* 标准帧精确匹配滤波器 */
    for (i = 0U; i < (sv_uint32_t)config->std_count && filter_bank < 16U; i++) {
        s_can_filter.FilterId         = (sv_uint32_t)config->std_id_list[i];
        s_can_filter.FilterMask       = 0x7FFU;          /* 标准帧掩码: 11 位全参与 */
        s_can_filter.FilterBank       = filter_bank;
        s_can_filter.FilterActivation = ENABLE;
        s_can_filter.IDECheckEnable   = ENABLE;
        s_can_filter.IDEValue         = CAN_ID_STD;
        (void)HAL_CAN_ConfigFilter(hcan, &s_can_filter);
        filter_bank++;
    }

    /* 扩展帧精确匹配滤波器 */
    for (i = 0U; i < (sv_uint32_t)config->ext_count && filter_bank < 16U; i++) {
        s_can_filter.FilterId         = config->ext_id_list[i];
        s_can_filter.FilterMask       = 0x1FFFFFFFU;     /* 扩展帧掩码: 29 位全参与 */
        s_can_filter.FilterBank       = filter_bank;
        s_can_filter.FilterActivation = ENABLE;
        s_can_filter.IDECheckEnable   = ENABLE;
        s_can_filter.IDEValue         = CAN_ID_EXT;
        (void)HAL_CAN_ConfigFilter(hcan, &s_can_filter);
        filter_bank++;
    }

    /* 未配置任何过滤 ID → 建立 "接收全部" 滤波器, 否则硬件不接收任何报文 */
    if (filter_bank == 0U) {
        s_can_filter.FilterId         = 0U;
        s_can_filter.FilterMask       = 0U;              /* 掩码为 0 → 不关心任何位 */
        s_can_filter.FilterBank       = filter_bank;
        s_can_filter.FilterActivation = ENABLE;
        s_can_filter.IDECheckEnable   = ENABLE;
        s_can_filter.IDEValue         = CAN_ID_STD;
        (void)HAL_CAN_ConfigFilter(hcan, &s_can_filter);
        filter_bank++;

        s_can_filter.FilterBank       = filter_bank;
        s_can_filter.IDEValue         = CAN_ID_EXT;
        (void)HAL_CAN_ConfigFilter(hcan, &s_can_filter);
    }
}

/* ======================================================================
 * 内部辅助: 由 HAL 句柄反查物理通道 (回调只给 hcan 指针)
 * ====================================================================== */
static sv_hal_can_channel_t s_can_channel_from_handle(CAN_HandleTypeDef *hcan)
{
    sv_hal_can_channel_t ch;

    for (ch = 0U; ch < SV_HAL_CAN_CHANNEL_MAX; ch++) {
        if (&s_can_resource[ch].handle == hcan) {
            return ch;
        }
    }
    return SV_HAL_CAN_CHANNEL_MAX;
}
#if 1
/* ======================================================================
 * 中断服务程序 — 覆盖启动文件弱桩, 转交 HAL 统一处理
 * ====================================================================== */
void CAN1_IRQHandler(void)
{
    /* 维护 RT-Thread 中断嵌套计数: 中断内可能释放信号量(sv_sem_release_from_isr
     * → rt_sem_release → 调度器), 缺失 enter/leave 会导致调度器误判上下文,
     * 在中断栈上直接做线程切换而崩溃。 */
    rt_interrupt_enter();
    HAL_CAN_IRQHandler(&s_can_resource[SV_HAL_CAN_CHANNEL_0].handle);
    rt_interrupt_leave();
}

void CAN2_IRQHandler(void)
{
    rt_interrupt_enter();
    HAL_CAN_IRQHandler(&s_can_resource[SV_HAL_CAN_CHANNEL_1].handle);
    rt_interrupt_leave();
}

/**
 * @brief CAN RX 接收挂起回调 (SDK 弱函数, 此处用强定义覆盖)
 * @note  中断上下文: 立即把硬件 RX FIFO 中所有帧搬到软件环, 抗突发。
 */
void HAL_CAN_RxMsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    sv_hal_can_channel_t  ch   = s_can_channel_from_handle(hcan);
    sv_hal_can_rx_ring_t *ring;
    CAN_RxHeaderTypeDef   rx_header;
    uint8_t               rx_data[8];
    sv_can_message_t      frame;
    sv_uint8_t            i;
    sv_uint32_t           next;     /* 下一写指针(临时) */
    if (ch >= SV_HAL_CAN_CHANNEL_MAX) {
        return;
    }

    /* 注意: 本回调在中断上下文执行, 严禁调用 SV_LOG_INFO/rt_kprintf 等
     * 耗时或可能阻塞的函数, 否则会导致连续接收时中断被长时间占用,
     * 后续帧无法再进中断。数据日志统一在 App 层线程打印。 */

    ring = &s_can_rx_ring[ch];
    (void)memset(&rx_header, 0, sizeof(rx_header));
    (void)memset(rx_data, 0, sizeof(rx_data));

    /* 循环搬空硬件 RX FIFO */
    while (HAL_CAN_GetRxFifoFillLevel(hcan) > 0U) {
        if (HAL_CAN_GetRxMessage(hcan, &rx_header, rx_data) != HAL_OK) {
            break;
        }
        (void)memset(&frame, 0, sizeof(frame));
        if (rx_header.IDE == CAN_ID_EXT) {
            frame.id          = rx_header.ExtId;
            frame.is_extended = 1U;
        } else {
            frame.id          = rx_header.StdId;
            frame.is_extended = 0U;
        }
        /* 帧类型分类: 远程帧(RTR=1) / 数据帧(RTR=0) */
        frame.is_remote = (rx_header.RTR == CAN_RTR_REMOTE) ? 1U : 0U;
        frame.dlc = (sv_uint8_t)rx_header.DLC;

        for (i = 0U; i < rx_header.DLC && i < 8U; i++) {
            frame.data[i] = rx_data[i];
        }

        /* 无锁 SPSC: head 仅本 ISR 写, tail 仅任务写, 二者互不竞争。
         * 满判据用指针差值; 满时只能丢弃新帧(不动 tail), 否则会破坏无锁前提。 */
        next = (ring->head + 1U) % ring->size;
        if (next == ring->tail) {
            ring->overflow++;
        } else {
            ring->buf[ring->head] = frame;   /* volatile 写: 数据先落内存 */
            __DMB();                          /* 屏障: 确保数据写完再发布写指针 */
            ring->head = next;               /* volatile 写: 发布写指针 */
            (void)sv_sem_release_from_isr(s_hal_can_rx_sem[ch]);  /* 计数: 每入队一帧释放一次 */
        }
    }
}
#endif
/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化CAN模块
 * @retval SV_CAN_OK 成功
 * @details 复位模块内部软件状态(各通道RX环形缓冲控制字段), 应在通道初始化前调用一次;
 *          环形缓冲 buf 指针不清空, 避免重复调用时泄漏已分配内存;
 *          CAN 时钟/外设配置由 hal_can_channel_init 按通道完成
 */
sv_can_err_t hal_can_init(void)
{
    sv_hal_can_channel_t ch;

    for (ch = 0U; ch < SV_HAL_CAN_CHANNEL_MAX; ch++) {
        /* 仅复位控制字段, 保留 buf/size (首次分配后不再重建) */
        s_can_rx_ring[ch].head     = 0U;
        s_can_rx_ring[ch].tail     = 0U;
        s_can_rx_ring[ch].overflow = 0U;
    }

    SV_LOG_INFO("[HAL_CAN] module init OK, channel_max=%d", (int)SV_HAL_CAN_CHANNEL_MAX);
    return SV_CAN_OK;
}

/**
 * @brief 配置并使能单个CAN通道（思澈平台）
 * @param[in] cfg CAN通道配置指针
 * @retval SV_CAN_OK 成功
 * @retval SV_CAN_ERROR_PARAM 参数错误
 * @retval SV_CAN_ERROR_CHANNEL 无效通道
 * @retval SV_CAN_ERROR_INIT HAL 初始化/位时序计算/启动失败
 * @details 使能时钟 -> 动态分配RX环形缓冲 -> 创建RX信号量 -> 位时序计算
 *          -> HAL_CAN_Init -> 配置滤波器 -> HAL_CAN_Start
 */
sv_can_err_t hal_can_channel_init(sv_hal_can_config_t *cfg)
{
    CAN_HandleTypeDef *hcan;
    sv_hal_can_channel_t physical_channel;
    sv_hal_can_rx_ring_t *ring;

    if (cfg == SV_NULL) {
        return SV_CAN_ERROR_PARAM;
    }
    physical_channel = cfg->physical_channel;
    if (physical_channel >= SV_HAL_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_CHANNEL;
    }
    if (s_can_resource[physical_channel].base == SV_NULL) {
        return SV_CAN_ERROR_CHANNEL;
    }

    hcan = &s_can_resource[physical_channel].handle;

    /* 如果已初始化，直接返回成功 */
    if (hcan->Instance != SV_NULL) {
        SV_LOG_INFO("[HAL_CAN] channel %d already initialized", (int)physical_channel);
        return SV_CAN_OK;
    }

    SV_LOG_INFO("[HAL_CAN] channel %d init start (baudrate=%u mode=%d)",
                (int)physical_channel, (unsigned int)cfg->baudrate, (int)cfg->mode);

    /* 使能 CAN 时钟 */
    HAL_RCC_HCPU_enable2(s_can_resource[physical_channel].clock_en, 1);
    SV_LOG_INFO("[HAL_CAN] channel %d clock enabled", (int)physical_channel);

    /* 动态分配该通道 RX 软件环形缓冲 (仅首次分配) */
    ring = &s_can_rx_ring[physical_channel];
    if (ring->buf == SV_NULL) {
        ring->buf = (sv_can_message_t *)sv_malloc(
                        SV_HAL_CAN_RX_RING_SIZE * sizeof(sv_can_message_t));
        if (ring->buf == SV_NULL) {
            SV_ASSERT(0);
            HAL_RCC_HCPU_enable2(s_can_resource[physical_channel].clock_en, 0);
            return SV_CAN_ERROR_INIT;
        }
        ring->size = SV_HAL_CAN_RX_RING_SIZE;
    }
    /* 仅复位控制字段, 不清 buf 指针 (无锁 SPSC: head 仅 ISR 写, tail 仅任务写) */
    ring->head     = 0U;
    ring->tail     = 0U;
    ring->overflow = 0U;

    /* 每个通道初始化时创建自己的 RX 就绪计数信号量(初始0); 已创建则复用 */
    if (s_hal_can_rx_sem[physical_channel].handle == SV_OS_NULL) {
        sv_sem_cfg_t sem_cfg = {
            .name          = s_can_rx_sem_name[physical_channel],
            .initial_count = 0U,
        };
        s_hal_can_rx_sem[physical_channel] = sv_sem_create(&sem_cfg);
    }

    /* 设置 HAL 句柄 */
    (void)memset(hcan, 0, sizeof(CAN_HandleTypeDef));
    hcan->Instance = s_can_resource[physical_channel].base;

    /* 动态计算位时序 (Prescaler/BS1/BS2/SJW), 由 SDK 根据 48MHz 时钟源与目标波特率自动求解 */
    if (HAL_CAN_CalcTiming(hcan, cfg->baudrate) < 0) {
        SV_LOG_INFO("[HAL_CAN] channel %d bitrate calc failed (baudrate=%u)",
                    (int)physical_channel, (unsigned int)cfg->baudrate);
        hcan->Instance = SV_NULL;
        HAL_RCC_HCPU_enable2(s_can_resource[physical_channel].clock_en, 0);
        return SV_CAN_ERROR_INIT;
    }
    SV_LOG_INFO("[HAL_CAN] channel %d bitrate=%u, prescaler=%u",
                (int)physical_channel, (unsigned int)cfg->baudrate,
                (unsigned int)hcan->Init.Prescaler);

    /* 工作模式映射 (cfg->mode → HAL Init.Mode) */
    switch (cfg->mode) {
        case SV_CAN_MODE_LOOPBACK:
            hcan->Init.Mode = CAN_MODE_LOOPBACK;
            break;
        case SV_CAN_MODE_SILENT:
            hcan->Init.Mode = CAN_MODE_SILENT;
            break;
        case SV_CAN_MODE_SILENT_LOOPBACK:
            hcan->Init.Mode = CAN_MODE_SILENT_LOOPBACK;
            break;
        case SV_CAN_MODE_NORMAL:
        default:
            hcan->Init.Mode = CAN_MODE_NORMAL;
            break;
    }

    /* 调用 SiFli HAL 初始化 */
    if (HAL_CAN_Init(hcan) != HAL_OK) {
        SV_LOG_INFO("[HAL_CAN] channel %d HAL_CAN_Init failed", (int)physical_channel);
        hcan->Instance = SV_NULL;
        HAL_RCC_HCPU_enable2(s_can_resource[physical_channel].clock_en, 0);
        return SV_CAN_ERROR_INIT;
    }
    SV_LOG_INFO("[HAL_CAN] channel %d HAL_CAN_Init ok", (int)physical_channel);

    /* 配置接收滤波器 (必须, 否则硬件不接收任何报文) */
    s_can_config_filters(hcan, cfg);
    SV_LOG_INFO("[HAL_CAN] channel %d filters configured (std=%u ext=%u)",
                (int)physical_channel,
                (unsigned int)cfg->std_count, (unsigned int)cfg->ext_count);

    /* 启动 CAN (释放复位, 进入轮询监听状态) */
    if (HAL_CAN_Start(hcan) != HAL_OK) {
        SV_LOG_INFO("[HAL_CAN] channel %d HAL_CAN_Start failed", (int)physical_channel);
        hcan->Instance = SV_NULL;
        HAL_RCC_HCPU_enable2(s_can_resource[physical_channel].clock_en, 0);
        return SV_CAN_ERROR_INIT;
    }
    SV_LOG_INFO("[HAL_CAN] channel %d init done", (int)physical_channel);

    return SV_CAN_OK;
}

sv_can_err_t hal_can_deinit(sv_hal_can_channel_t physical_channel)
{
    CAN_HandleTypeDef    *hcan;
    sv_hal_can_rx_ring_t *ring;

    if (physical_channel >= SV_HAL_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_CHANNEL;
    }
    if (s_can_resource[physical_channel].base == SV_NULL) {
        return SV_CAN_ERROR_CHANNEL;
    }

    hcan = &s_can_resource[physical_channel].handle;

    /* 未初始化则直接返回 */
    if (hcan->Instance == SV_NULL) {
        return SV_CAN_OK;
    }

    SV_LOG_INFO("[HAL_CAN] channel %d deinit start", (int)physical_channel);

    /* 先停止 CAN 外设 */
    (void)HAL_CAN_Stop(hcan);

    /* 反初始化 CAN 外设 */
    (void)HAL_CAN_DeInit(hcan);

    /* 清除句柄 */
    hcan->Instance = SV_NULL;

    /* 释放 RX 软件环形缓冲 */
    ring = &s_can_rx_ring[physical_channel];
    if (ring->buf != SV_NULL) {
        sv_free((void *)ring->buf);
        ring->buf      = SV_NULL;
        ring->size     = 0U;
        ring->head     = 0U;
        ring->tail     = 0U;
        ring->overflow = 0U;
    }

    /* 删除本通道 RX 信号量 (避免句柄泄漏); 仅当句柄有效时删除 */
    if (s_hal_can_rx_sem[physical_channel].handle != SV_OS_NULL) {
        (void)sv_sem_delete(s_hal_can_rx_sem[physical_channel]);
        s_hal_can_rx_sem[physical_channel].handle = SV_OS_NULL;
    }

    /* 关闭 CAN 时钟 */
    HAL_RCC_HCPU_enable2(s_can_resource[physical_channel].clock_en, 0);

    SV_LOG_INFO("[HAL_CAN] channel %d deinit done", (int)physical_channel);

    return SV_CAN_OK;
}

sv_can_err_t hal_can_start(sv_hal_can_channel_t physical_channel)
{
    CAN_HandleTypeDef *hcan;

    if (physical_channel >= SV_HAL_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_CHANNEL;
    }
    if (s_can_resource[physical_channel].base == SV_NULL) {
        return SV_CAN_ERROR_CHANNEL;
    }

    hcan = &s_can_resource[physical_channel].handle;
    if (hcan->Instance == SV_NULL) {
        return SV_CAN_ERROR_NOT_INIT;
    }

    /* 使能外设级 RX 接收中断 (硬件 IE 位, 否则不产生 IRQ) */
    if (HAL_CAN_ActivateNotification(hcan, CAN_IT_RX_MSG_PENDING) != HAL_OK) {
        SV_LOG_INFO("[HAL_CAN] channel %d activate RX notification failed", (int)physical_channel);
        return SV_CAN_ERROR_INIT;
    }

    /* 使能 CPU 级 NVIC 中断 */
    HAL_NVIC_EnableIRQ((IRQn_Type)s_can_resource[physical_channel].irq_num);

    SV_LOG_INFO("[HAL_CAN] channel %d RX interrupt enabled (irq=%d)",
                (int)physical_channel, (int)s_can_resource[physical_channel].irq_num);
    return SV_CAN_OK;
}

sv_can_err_t hal_can_stop(sv_hal_can_channel_t physical_channel)
{
    if (physical_channel >= SV_HAL_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_CHANNEL;
    }
    if (s_can_resource[physical_channel].base == SV_NULL) {
        return SV_CAN_ERROR_CHANNEL;
    }

    /* 关闭外设级 RX 接收中断 */
    (void)HAL_CAN_DeactivateNotification(&s_can_resource[physical_channel].handle,
                                         CAN_IT_RX_MSG_PENDING);

    HAL_NVIC_DisableIRQ((IRQn_Type)s_can_resource[physical_channel].irq_num);
    return SV_CAN_OK;
}

sv_can_err_t hal_can_write_msg(sv_hal_can_channel_t physical_channel,
                               const sv_can_message_t *frame)
{
    CAN_TxHeaderTypeDef  tx_header;
    uint32_t             tx_data[2];
    CAN_HandleTypeDef   *hcan;
    HAL_StatusTypeDef    hal_status;
    uint8_t              i;

    /* 参数检查 */
    if (physical_channel >= SV_HAL_CAN_CHANNEL_MAX || frame == SV_NULL) {
        return SV_CAN_ERROR_PARAM;
    }
    if (s_can_resource[physical_channel].base == SV_NULL) {
        return SV_CAN_ERROR_CHANNEL;
    }

    hcan = &s_can_resource[physical_channel].handle;
    if (hcan->Instance == SV_NULL) {
        return SV_CAN_ERROR_NOT_INIT;
    }

    /* 构建 TX header */
    (void)memset(&tx_header, 0, sizeof(tx_header));
    if (frame->is_extended) {
        tx_header.ExtId = frame->id;
        tx_header.IDE   = CAN_ID_EXT;
    } else {
        tx_header.StdId = frame->id;
        tx_header.IDE   = CAN_ID_STD;
    }
    /* 帧类型分类: 远程帧(RTR=1, 请求数据) / 数据帧(RTR=0, 携带数据) */
    tx_header.RTR = (frame->is_remote) ? CAN_RTR_REMOTE : CAN_RTR_DATA;
    tx_header.DLC = frame->dlc;

    /* 构建 TX data (8 bytes → 2 × uint32_t) */
    (void)memset(tx_data, 0, sizeof(tx_data));
    for (i = 0; i < frame->dlc && i < 8U; i++) {
        ((uint8_t *)tx_data)[i] = frame->data[i];
    }

    /* 调用 SiFli HAL 发送 */
    hal_status = HAL_CAN_AddSecondaryTxMessage(hcan, &tx_header, (uint8_t *)tx_data);
    if (hal_status == HAL_OK) {
        return SV_CAN_OK;
    } else if (hal_status == HAL_BUSY) {
        return SV_CAN_ERROR;
    }
    return SV_CAN_ERROR;
}

sv_can_err_t hal_can_read_msg(sv_hal_can_channel_t physical_channel,
                               sv_can_message_t *frame)
{
    sv_hal_can_rx_ring_t *ring;

    /* 参数检查 */
    if (physical_channel >= SV_HAL_CAN_CHANNEL_MAX || frame == SV_NULL) {
        return SV_CAN_ERROR_PARAM;
    }
    if (s_can_resource[physical_channel].base == SV_NULL) {
        return SV_CAN_ERROR_CHANNEL;
    }
    if (s_can_resource[physical_channel].handle.Instance == SV_NULL) {
        return SV_CAN_ERROR_NOT_INIT;
    }

    ring = &s_can_rx_ring[physical_channel];

    /* 阻塞等待本通道 RX 就绪信号量 (由 ISR 每入队一帧释放一次, 计数语义)。
     * 超时(内部默认 SV_HAL_CAN_RX_WAIT_TICKS)且环仍空则返回 EMPTY, 退化为周期轮询。
     * 裸机平台无 OS, 跳过等待直接走下面的无锁读。 */
    if (sv_sem_take_timeout(s_hal_can_rx_sem[physical_channel], SV_HAL_CAN_RX_WAIT_TICKS) != SV_OS_OK) {
        return SV_CAN_ERROR_FIFO_EMPTY;
    }

    /* 无锁 SPSC 读: head 仅 ISR 写, tail 仅本任务写, 二者不需互斥。
     * 空判据用指针差值 (head == tail), 不依赖共享计数变量。
     * 约定: 每个通道只允许单一消费者任务调用本接口, 多任务并发读会破坏
     *       无锁前提 (多读者需自行加锁)。 */
    if (ring->head == ring->tail) {
        return SV_CAN_ERROR_FIFO_EMPTY;
    }

    *frame = ring->buf[ring->tail];    /* volatile 读: 数据先取出 */
    __DMB();                           /* 屏障: 确保数据读完再发布读指针 */
    ring->tail = (ring->tail + 1U) % ring->size;   /* 发布读指针 */

    return SV_CAN_OK;
}

/**
 * @brief 查询CAN发送邮箱是否空闲(可写入)
 * @param physical_channel 物理通道号 (输入)
 * @return SV_TRUE: 发送邮箱空闲(可写), SV_FALSE: 邮箱忙/通道无效
 *
 * @note 内部调用 SDK 的 HAL_CAN_IsTxMessagePending: 返回非0表示有 TX 帧挂起(忙),
 *       取反即"空闲"。Server 层发送前应先查此接口, 空闲才下发, 避免触发 HAL_BUSY。
 */
sv_bool_t hal_can_is_tx_idle(sv_hal_can_channel_t physical_channel)
{
    CAN_HandleTypeDef *hcan;

    if (physical_channel >= SV_HAL_CAN_CHANNEL_MAX) {
        return SV_FALSE;
    }
    if (s_can_resource[physical_channel].base == SV_NULL) {
        return SV_FALSE;
    }

    hcan = &s_can_resource[physical_channel].handle;
    if (hcan->Instance == SV_NULL) {
        return SV_FALSE;
    }

    /* IsTxMessagePending 返回非0 = 有帧挂起(忙); 取反即空闲 */
    return (HAL_CAN_IsTxMessagePending(hcan) == 0U) ? SV_TRUE : SV_FALSE;
}
