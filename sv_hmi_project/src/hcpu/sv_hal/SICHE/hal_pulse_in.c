/**
 * @file hal_pulse_in.c
 * @brief 脉冲输入硬件抽象层实现 (SF32LB58X, GPTIM/ATIM 输入捕获)
 * @date 2026-07-20
 *
 * 设计原则:
 *   1. HAL 负责所有运行时数据管理 (inited/started/min/max/sum/sample_count)
 *   2. HAL 内部维护平台资源表 (28条目, 数组下标=物理通道号, O(1)直接索引)
 *   3. HAL 直接操作硬件 (GPIO / Timer / NVIC), 通过 HAL GPT IC API 初始化通道
 *   4. ISR 在 HAL 内部实现并自包含派发，不依赖 HAL_GPT_IC_CaptureCallback (避免与
 *      drv_button.c 的强符号回调冲突)，也不暴露给上层
 *   5. BSP 层负责参数校验 + logical_ch→physical_ch 转换 + 调用转发
 *
 * 资源映射: physical_ch (0~27) → 资源表条目[physical_ch]
 *           timer_index = physical_ch / 4, ch_in_timer = physical_ch % 4
 *
 * 定时器映射 (由 hal_gpio_cfg.c 的 AF 映射确认):
 *   GPTMR0=GPTIM1, GPTMR1=GPTIM2, GPTMR2=GPTIM3,
 *   GPTMR3=GPTIM4, GPTMR4=GPTIM5, ATMR0=ATIM1, ATMR1=ATIM2
 *
 * 本模块接管全部 GPTIM1~5 + ATIM1~2 共 7 个定时器做脉冲输入捕获
 * (每个定时器 4 个捕获通道, 物理通道 0~27)。
 * 注意: 若 board.conf 开启 BSP_USING_GPTIM1~5, 会与 RT-Thread drv_hwtimer.c
 *       的 IRQHandler 重定义冲突, 故请勿在 board.conf 启用这些 GPTIM。
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "hal_pulse_in.h"
#include "hal_gpio.h"
#include "bf0_hal.h"
#include "bf0_hal_tim.h"
#include "bf0_hal_rcc.h"
#include "common_log.h"
#include "sv_os.h"          /* sv_malloc / sv_free / 信号量 */
#include <rtthread.h>       /* RT-Thread: rt_interrupt_enter/leave */

/* 资源表依赖 GPTIM3/4/5 + GPTIM3/4/5_IRQn (58x 专有), 57x 走 #else 空壳 */
#if defined(SV_BSP_SOC_SF32LB58X)

/* 内存屏障兜底: CMSIS 通常提供 __DMB(), 缺失时退化为内联 dmb 指令 */
#ifndef __DMB
  #define __DMB()   __asm__ volatile ("dmb" ::: "memory")
#endif
#include <string.h>

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief 最大通道数（与 HAL_PULSE_IN_CHANNEL_MAX 一致） */
#define HAL_PULSE_IN_CTX_MAX        HAL_PULSE_IN_CHANNEL_MAX

/** @brief 资源表条目数: (GPTMR0~4 + ATMR0~1) × 4个捕获通道 = 28 */
#define HAL_PULSE_IN_RESOURCE_MAX   28

/** @brief 定时器个数 (7) */
#define HAL_PULSE_IN_TIMER_MAX      7

/** @brief GPTIM3 定时器索引 (0=GPTIM1 .. 2=GPTIM3 ..) */
#define HAL_PULSE_IN_TIMER3_IDX     2

/** @brief GPTIM3 首个物理通道号 (physical_ch 8 = GPTIM3_CH1) */
#define HAL_PULSE_IN_TIMER3_BASE    8

/** @brief ATIM 定时器索引起始 (5=ATIM1, 6=ATIM2) */
#define HAL_PULSE_IN_ATIM_START_IDX    5U

/**
 * @brief GPTIM (16-bit) / ATIM (32-bit) 最大计数值
 * @note  GPTIM1~5 为 16-bit 计数器, ATIM1~2 为 32-bit 计数器。
 *        跨溢出计算周期时必须按各自位宽取模, 否则 ATIM 通道周期完全错误。
 */
#define HAL_PULSE_IN_GPT_PERIOD        (0xFFFFu)
#define HAL_PULSE_IN_ATIM_PERIOD       (0xFFFFFFFFu)

/**
 * @brief 定时器是否 32-bit ATIM
 * @note  GPTIM1~5 → 16-bit; ATIM1~2 → 32-bit
 */
#define HAL_PULSE_IN_IS_ATIM(ti)       ((sv_uint8_t)(ti) >= HAL_PULSE_IN_ATIM_START_IDX)

/** @brief 定时器计数频率: 1 MHz (每个 tick = 1 us) */
#define HAL_PULSE_IN_CLK_HZ         HAL_PULSE_TIMER_CLK_HZ

/** @brief 脉冲输入接收环形缓冲区容量 (元素个数, 每元素=一次捕获的 tick 数) */
#define HAL_PULSE_IN_RING_BUF_SIZE    64U

/** @brief RX 就绪信号量默认等待 tick: read 内部等待上限。
 *        设为 0 即非阻塞(有数据立即读, 无数据立即返回), 与 CAN 默认一致。 */
#ifndef HAL_PULSE_IN_RX_WAIT_TICKS
#define HAL_PULSE_IN_RX_WAIT_TICKS  (0U)
#endif

/** @brief ch_in_timer(0~3) → HAL GPT_CHANNEL_x (具名映射, 无函数调用) */
#define HAL_PULSE_IN_CH_MACRO(cc)                                  \
    (((cc) == 1) ? GPT_CHANNEL_2 :                                 \
     ((cc) == 2) ? GPT_CHANNEL_3 :                                 \
     ((cc) == 3) ? GPT_CHANNEL_4 : GPT_CHANNEL_1)

/* 前向声明: 私有辅助函数 */
static sv_uint8_t  hal_pulse_in_timer_core(sv_uint8_t ti);
static sv_uint32_t hal_pulse_in_max_period(sv_uint8_t ti);
static sv_uint8_t  hal_pulse_in_ic_polarity(sv_pulse_in_edge_t edge);
static void        hal_pulse_in_capture_isr(sv_uint8_t ti);

/* 前向声明: 各定时器捕获回调函数原型 (实现见文件末尾中断服务函数区) */
static void hal_pulse_in_captureCallback_gptmr1(void);
static void hal_pulse_in_captureCallback_gptmr2(void);
static void hal_pulse_in_captureCallback_gptmr3(void);
static void hal_pulse_in_captureCallback_gptmr4(void);
static void hal_pulse_in_captureCallback_gptmr5(void);
static void hal_pulse_in_captureCallback_atmr1(void);
static void hal_pulse_in_captureCallback_atmr2(void);

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief HAL层资源表条目 (数组下标 = 统一物理通道号, O(1)直接索引)
 */
typedef struct {
    sv_gpio_alternate_func_t    gpio_func;      /* GPIO复用功能 (资源表自带) */
    GPT_TypeDef                 *timer_id;      /* 定时器基地址 (SV_NULL=被RT占用/不可用) */
    sv_uint8_t                  ch_in_timer;    /* 定时器内部通道 (0=CH1..3=CH4) */
    clock_name_t                clock_id;       /* 定时器时钟 (RCC_MOD_*) */
    sv_uint32_t                 irq_id;         /* 中断号 (IRQn) */
    sv_uint8_t                  logical_ch;     /* 对应的逻辑通道号 (init时填入) */
    sv_bool_t                   inited;         /* 是否已初始化 */
} hal_pulse_in_resource_t;

/**
 * @brief 脉冲输入接收环形缓冲区 (buf 动态分配, 无锁 SPSC: head 仅 ISR 写, tail 仅任务写)
 */
typedef struct {
    volatile sv_uint32_t *buf;   /* 样本存储(动态分配), 元素按 volatile 访问 */
    sv_uint32_t           size;  /* 环深度 (init 时设定, 只读) */
    volatile sv_uint32_t  head;  /* 写指针: 仅 ISR 修改 */
    volatile sv_uint32_t  tail;  /* 读指针: 仅消费者任务修改 */
} hal_pulse_in_ring_buf_t;

/**
 * @brief HAL 层通道运行时上下文（数据管理核心）
 * @note  s_channel_ctx[] 为静态数组; 仅内部 buf 动态分配
 */
typedef struct {
    sv_bool_t               started;        /* 通道已启动 */
    hal_pulse_in_ring_buf_t ring_buf;       /* 接收环形缓冲 (buf 动态分配) */
} hal_pulse_channel_ctx_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief HAL 模块全局初始化标志 */
static sv_bool_t s_hal_pulse_in_initialized = SV_FALSE;

/** @brief 通道运行时上下文数组 */
static hal_pulse_channel_ctx_t s_channel_ctx[HAL_PULSE_IN_CTX_MAX];

/** @brief 每逻辑通道 RX 就绪信号量(计数): ISR 每入队一样本释放一次, 消费者每读一样本获取一次;
 *        计数语义与环中待读样本数一致, 由 channel_init 在该逻辑通道初始化时创建 */
static sv_sem_t s_hal_pulse_in_rx_sem[HAL_PULSE_IN_CTX_MAX];
static const char *s_pulse_in_rx_sem_name[HAL_PULSE_IN_CTX_MAX] = {
    "pulse_in_rx0",
    "pulse_in_rx1",
    "pulse_in_rx2",
    "pulse_in_rx3",
};

/** @brief 每个定时器一个 HAL handle (下标 = timer_index) */
static GPT_HandleTypeDef s_timer_handle[HAL_PULSE_IN_TIMER_MAX];

/** @brief 定时器是否已 base-init */
static sv_bool_t s_timer_inited[HAL_PULSE_IN_TIMER_MAX];

/** @brief 每个物理通道上次捕获的计数值 (用于计算周期, 处理16-bit溢出) */
static sv_uint32_t s_capture_prev[HAL_PULSE_IN_RESOURCE_MAX];

/**
 * @brief 平台资源表
 * @note  GPTMRx→GPTIMx 映射见文件头.
 *        physical_ch 0~27 全部可被 HAL 接管 (GPTIM1~5 + ATIM1~2).
 *        所有定时器均为 HCPU 自由资源; board.conf 请勿启用 BSP_USING_GPTIMx 以免 IRQ 重定义。
 */
static hal_pulse_in_resource_t s_pulse_resource[HAL_PULSE_IN_RESOURCE_MAX] = {
    /* physical_ch 0-3:  GPTMR1 = GPTIM1 CAPT_1~4 (HCPU, HAL 可用) */
    { .gpio_func = SV_GPIO_AF_GPTMR1_CAPT_1, .timer_id = (GPT_TypeDef *)hwp_gptim1, .ch_in_timer = 0, .clock_id = (clock_name_t)RCC_MOD_GPTIM1, .irq_id = GPTIM1_IRQn },
    { .gpio_func = SV_GPIO_AF_GPTMR1_CAPT_2, .timer_id = (GPT_TypeDef *)hwp_gptim1, .ch_in_timer = 1, .clock_id = (clock_name_t)RCC_MOD_GPTIM1, .irq_id = GPTIM1_IRQn },
    { .gpio_func = SV_GPIO_AF_GPTMR1_CAPT_3, .timer_id = (GPT_TypeDef *)hwp_gptim1, .ch_in_timer = 2, .clock_id = (clock_name_t)RCC_MOD_GPTIM1, .irq_id = GPTIM1_IRQn },
    { .gpio_func = SV_GPIO_AF_GPTMR1_CAPT_4, .timer_id = (GPT_TypeDef *)hwp_gptim1, .ch_in_timer = 3, .clock_id = (clock_name_t)RCC_MOD_GPTIM1, .irq_id = GPTIM1_IRQn },

    /* physical_ch 4-7:  GPTMR2 = GPTIM2 CAPT_1~4 (HCPU, HAL 可用) */
    { .gpio_func = SV_GPIO_AF_GPTMR2_CAPT_1, .timer_id = (GPT_TypeDef *)hwp_gptim2, .ch_in_timer = 0, .clock_id = (clock_name_t)RCC_MOD_GPTIM2, .irq_id = GPTIM2_IRQn },
    { .gpio_func = SV_GPIO_AF_GPTMR2_CAPT_2, .timer_id = (GPT_TypeDef *)hwp_gptim2, .ch_in_timer = 1, .clock_id = (clock_name_t)RCC_MOD_GPTIM2, .irq_id = GPTIM2_IRQn },
    { .gpio_func = SV_GPIO_AF_GPTMR2_CAPT_3, .timer_id = (GPT_TypeDef *)hwp_gptim2, .ch_in_timer = 2, .clock_id = (clock_name_t)RCC_MOD_GPTIM2, .irq_id = GPTIM2_IRQn },
    { .gpio_func = SV_GPIO_AF_GPTMR2_CAPT_4, .timer_id = (GPT_TypeDef *)hwp_gptim2, .ch_in_timer = 3, .clock_id = (clock_name_t)RCC_MOD_GPTIM2, .irq_id = GPTIM2_IRQn },

    /* physical_ch 8-11: GPTMR3 = GPTIM3 CAPT_1~4 (HCPU, HAL 可用) */
    { .gpio_func = SV_GPIO_AF_GPTMR3_CAPT_1, .timer_id = (GPT_TypeDef *)hwp_gptim3, .ch_in_timer = 0, .clock_id = (clock_name_t)RCC_MOD_GPTIM3, .irq_id = GPTIM3_IRQn },
    { .gpio_func = SV_GPIO_AF_GPTMR3_CAPT_2, .timer_id = (GPT_TypeDef *)hwp_gptim3, .ch_in_timer = 1, .clock_id = (clock_name_t)RCC_MOD_GPTIM3, .irq_id = GPTIM3_IRQn },
    { .gpio_func = SV_GPIO_AF_GPTMR3_CAPT_3, .timer_id = (GPT_TypeDef *)hwp_gptim3, .ch_in_timer = 2, .clock_id = (clock_name_t)RCC_MOD_GPTIM3, .irq_id = GPTIM3_IRQn },
    { .gpio_func = SV_GPIO_AF_GPTMR3_CAPT_4, .timer_id = (GPT_TypeDef *)hwp_gptim3, .ch_in_timer = 3, .clock_id = (clock_name_t)RCC_MOD_GPTIM3, .irq_id = GPTIM3_IRQn },

    /* physical_ch 12-15: GPTMR4 = GPTIM4 CAPT_1~4 (HCPU, HAL 可用) */
    { .gpio_func = SV_GPIO_AF_GPTMR4_CAPT_1, .timer_id = (GPT_TypeDef *)hwp_gptim4, .ch_in_timer = 0, .clock_id = (clock_name_t)RCC_MOD_GPTIM4, .irq_id = GPTIM4_IRQn },
    { .gpio_func = SV_GPIO_AF_GPTMR4_CAPT_2, .timer_id = (GPT_TypeDef *)hwp_gptim4, .ch_in_timer = 1, .clock_id = (clock_name_t)RCC_MOD_GPTIM4, .irq_id = GPTIM4_IRQn },
    { .gpio_func = SV_GPIO_AF_GPTMR4_CAPT_3, .timer_id = (GPT_TypeDef *)hwp_gptim4, .ch_in_timer = 2, .clock_id = (clock_name_t)RCC_MOD_GPTIM4, .irq_id = GPTIM4_IRQn },
    { .gpio_func = SV_GPIO_AF_GPTMR4_CAPT_4, .timer_id = (GPT_TypeDef *)hwp_gptim4, .ch_in_timer = 3, .clock_id = (clock_name_t)RCC_MOD_GPTIM4, .irq_id = GPTIM4_IRQn },

    /* physical_ch 16-19: GPTMR5 = GPTIM5 CAPT_1~4 (自由, HAL 可用) */
    { .gpio_func = SV_GPIO_AF_GPTMR5_CAPT_1, .timer_id = (GPT_TypeDef *)hwp_gptim5, .ch_in_timer = 0, .clock_id = (clock_name_t)RCC_MOD_GPTIM5, .irq_id = GPTIM5_IRQn },
    { .gpio_func = SV_GPIO_AF_GPTMR5_CAPT_2, .timer_id = (GPT_TypeDef *)hwp_gptim5, .ch_in_timer = 1, .clock_id = (clock_name_t)RCC_MOD_GPTIM5, .irq_id = GPTIM5_IRQn },
    { .gpio_func = SV_GPIO_AF_GPTMR5_CAPT_3, .timer_id = (GPT_TypeDef *)hwp_gptim5, .ch_in_timer = 2, .clock_id = (clock_name_t)RCC_MOD_GPTIM5, .irq_id = GPTIM5_IRQn },
    { .gpio_func = SV_GPIO_AF_GPTMR5_CAPT_4, .timer_id = (GPT_TypeDef *)hwp_gptim5, .ch_in_timer = 3, .clock_id = (clock_name_t)RCC_MOD_GPTIM5, .irq_id = GPTIM5_IRQn },

    /* physical_ch 20-23: ATMR1 = ATIM1 CAPT_1~4 (自由, HAL 可用) */
    { .gpio_func = SV_GPIO_AF_ATMR1_CAPT_1, .timer_id = (GPT_TypeDef *)hwp_atim1, .ch_in_timer = 0, .clock_id = (clock_name_t)RCC_MOD_ATIM1, .irq_id = ATIM1_IRQn },
    { .gpio_func = SV_GPIO_AF_ATMR1_CAPT_2, .timer_id = (GPT_TypeDef *)hwp_atim1, .ch_in_timer = 1, .clock_id = (clock_name_t)RCC_MOD_ATIM1, .irq_id = ATIM1_IRQn },
    { .gpio_func = SV_GPIO_AF_ATMR1_CAPT_3, .timer_id = (GPT_TypeDef *)hwp_atim1, .ch_in_timer = 2, .clock_id = (clock_name_t)RCC_MOD_ATIM1, .irq_id = ATIM1_IRQn },
    { .gpio_func = SV_GPIO_AF_ATMR1_CAPT_4, .timer_id = (GPT_TypeDef *)hwp_atim1, .ch_in_timer = 3, .clock_id = (clock_name_t)RCC_MOD_ATIM1, .irq_id = ATIM1_IRQn },

    /* physical_ch 24-27: ATMR2 = ATIM2 CAPT_1~4 (自由, HAL 可用) */
    { .gpio_func = SV_GPIO_AF_ATMR2_CAPT_1, .timer_id = (GPT_TypeDef *)hwp_atim2, .ch_in_timer = 0, .clock_id = (clock_name_t)RCC_MOD_ATIM2, .irq_id = ATIM2_IRQn },
    { .gpio_func = SV_GPIO_AF_ATMR2_CAPT_2, .timer_id = (GPT_TypeDef *)hwp_atim2, .ch_in_timer = 1, .clock_id = (clock_name_t)RCC_MOD_ATIM2, .irq_id = ATIM2_IRQn },
    { .gpio_func = SV_GPIO_AF_ATMR2_CAPT_3, .timer_id = (GPT_TypeDef *)hwp_atim2, .ch_in_timer = 2, .clock_id = (clock_name_t)RCC_MOD_ATIM2, .irq_id = ATIM2_IRQn },
    { .gpio_func = SV_GPIO_AF_ATMR2_CAPT_4, .timer_id = (GPT_TypeDef *)hwp_atim2, .ch_in_timer = 3, .clock_id = (clock_name_t)RCC_MOD_ATIM2, .irq_id = ATIM2_IRQn },
};

/* ======================================================================
 * 私有辅助逻辑 (直接以宏/内联形式实现, 无独立函数体)
 * ====================================================================== */

/** @brief 向环形缓冲写入一个样本 (满则丢弃), 返回是否成功入队 */
static sv_bool_t hal_pulse_in_ring_push(hal_pulse_in_ring_buf_t *rb, sv_uint32_t val)
{
    sv_uint32_t next;

    if (rb == SV_NULL || rb->buf == SV_NULL || rb->size == 0U) {
        return SV_FALSE;
    }

    /* 无锁 SPSC: head 仅 ISR 写, tail 仅任务写, 二者互不竞争。
     * 满判据用指针差值; 满时只能丢弃新样本(不动 tail), 否则会破坏无锁前提。 */
    next = (rb->head + 1U) % rb->size;
    if (next == rb->tail) {
        return SV_FALSE;     /* 溢出丢弃 */
    }
    rb->buf[rb->head] = val;        /* volatile 写: 数据先落内存 */
    __DMB();                        /* 屏障: 确保数据写完再发布写指针 */
    rb->head = next;                /* volatile 写: 发布写指针 */
    return SV_TRUE;
}

/** @brief 从环形缓冲弹出一个样本 (空则失败), 返回是否成功出队 */
static sv_bool_t hal_pulse_in_ring_pop(hal_pulse_in_ring_buf_t *rb, sv_uint32_t *val)
{
    if (rb == SV_NULL || val == SV_NULL || rb->buf == SV_NULL || rb->size == 0U) {
        return SV_FALSE;
    }

    /* 无锁 SPSC: tail 仅消费者任务修改, head 仅 ISR 修改 */
    if (rb->tail == rb->head) {
        return SV_FALSE;     /* 空 */
    }
    __DMB();                        /* 屏障: 确保读到 ISR 已发布的数据 */
    *val = rb->buf[rb->tail];
    rb->tail = (rb->tail + 1U) % rb->size;
    return SV_TRUE;
}

/**
 * @brief 获取定时器所属 CPU 时钟域
 * @param[in] ti 定时器索引 (0=GPTIM1 .. 4=GPTIM5, 5=ATIM1, 6=ATIM2)
 * @return CORE_ID_HCPU / CORE_ID_LCPU
 * @note 时钟域是"定时器"的属性, 不是"引脚"的属性。
 *       SF32LB58X: GPTIM1/2 与 ATIM1/2 在 HCPU 域, GPTIM3/4/5 在 LCPU 域。
 *       必须用对应 core 的 PCLK 计算预分频, 否则分频错误导致测频结果整体偏移。
 */
static sv_uint8_t hal_pulse_in_timer_core(sv_uint8_t ti)
{
    switch (ti) {
    case 2U:            /* GPTIM3 */
    case 3U:            /* GPTIM4 */
    case 4U:            /* GPTIM5 */
        return (sv_uint8_t)CORE_ID_LCPU;

    case 0U:            /* GPTIM1 */
    case 1U:            /* GPTIM2 */
    case 5U:            /* ATIM1  */
    case 6U:            /* ATIM2  */
    default:
        return (sv_uint8_t)CORE_ID_HCPU;
    }
}

/**
 * @brief 获取定时器最大计数值 (计数溢出回绕基准)
 * @note  GPTIM (16-bit) → 0xFFFF; ATIM (32-bit) → 0xFFFFFFFF
 */
static sv_uint32_t hal_pulse_in_max_period(sv_uint8_t ti)
{
    return HAL_PULSE_IN_IS_ATIM(ti) ? HAL_PULSE_IN_ATIM_PERIOD : HAL_PULSE_IN_GPT_PERIOD;
}

/**
 * @brief 边沿类型 → HAL 输入捕获极性
 */
static sv_uint8_t hal_pulse_in_ic_polarity(sv_pulse_in_edge_t edge)
{
    switch (edge) {
    case SV_PULSE_IN_EDGE_FALLING:
        return (sv_uint8_t)GPT_ICPOLARITY_FALLING;

    case SV_PULSE_IN_EDGE_BOTH:
    case SV_PULSE_IN_EDGE_RISING:
    default:
        return (sv_uint8_t)GPT_ICPOLARITY_RISING;
    }
}

/**
 * @brief 定时器捕获中断通用派发 (处理该定时器 4 个捕获通道)
 * @param[in] ti 定时器索引 (0~6)
 * @note 中断上下文执行: 禁止打印日志、禁止阻塞调用
 * @note 周期 = 当前捕获值 - 上次捕获值 (自由计数, 处理跨溢出回绕)
 */
static void hal_pulse_in_capture_isr(sv_uint8_t ti)
{
    GPT_TypeDef  *inst;
    sv_uint32_t   sr;
    sv_uint32_t   dier;
    sv_uint32_t   max_period;
    sv_uint8_t    cc;

    if (ti >= HAL_PULSE_IN_TIMER_MAX) {
        return;
    }

    inst = (GPT_TypeDef *)s_timer_handle[ti].Instance;
    if (inst == SV_NULL) {
        return;
    }

    sr         = inst->SR;
    dier       = inst->DIER;
    max_period = hal_pulse_in_max_period(ti);

    for (cc = 0U; cc < 4U; cc++) {
        sv_uint32_t              flag_bit;
        sv_uint32_t              cap_val;
        sv_uint32_t              prev;
        sv_uint32_t              period;
        sv_uint8_t               physical_ch;
        hal_pulse_in_resource_t *res;

        flag_bit = (sv_uint32_t)(1U << (cc + 1U));   /* CC1IF=bit1 .. CC4IF=bit4 */

        if ((sr & flag_bit) == 0U) {
            continue;
        }
        if ((dier & flag_bit) == 0U) {
            inst->SR &= ~flag_bit;                   /* 非本模块通道: 仅清标志 */
            continue;
        }

        physical_ch = (sv_uint8_t)((sv_uint32_t)ti * 4U + cc);
        res         = &s_pulse_resource[physical_ch];

        switch (cc) {
        case 0U:  cap_val = inst->CCR1; break;
        case 1U:  cap_val = inst->CCR2; break;
        case 2U:  cap_val = inst->CCR3; break;
        default:  cap_val = inst->CCR4; break;
        }

        inst->SR &= ~flag_bit;                       /* 先清标志, 避免高频率下丢中断 */

        if (res->inited != SV_TRUE) {
            continue;
        }

        prev = s_capture_prev[physical_ch];
        if (cap_val >= prev) {
            period = cap_val - prev;
        } else {
            period = (max_period - prev) + cap_val + 1U;   /* 跨溢出回绕 */
        }
        s_capture_prev[physical_ch] = cap_val;

        if (res->logical_ch < HAL_PULSE_IN_CTX_MAX) {
            hal_pulse_channel_ctx_t *ctx = &s_channel_ctx[res->logical_ch];

            if (ctx->started == SV_TRUE) {
                if (hal_pulse_in_ring_push(&ctx->ring_buf, period) == SV_TRUE) {
                    (void)sv_sem_release_from_isr(s_hal_pulse_in_rx_sem[res->logical_ch]);
                }
            }
        }
    }
}







/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

sv_pulse_in_err_t hal_pulse_in_init(void)
{
    /* 模块级初始化: 定时器基础初始化已下沉到 hal_pulse_in_channel_init 中懒执行,
     * 此处仅置位模块就绪标志并清零静态上下文 */
    (void)memset(s_channel_ctx, 0, sizeof(s_channel_ctx));
    (void)memset(s_capture_prev, 0, sizeof(s_capture_prev));
    (void)memset(s_timer_handle, 0, sizeof(s_timer_handle));
    (void)memset(s_timer_inited, 0, sizeof(s_timer_inited));

    /* 注意: 不清零 s_pulse_in_rx_sem / s_pulse_in_rx_sem_name,
     * 避免重复 init 时丢失已创建的信号量句柄与名称 */

    s_hal_pulse_in_initialized = SV_TRUE;

    return SV_PULSE_IN_OK;
}

/**
 * @brief 通道初始化上下文 (集中管理本函数多个局部变量)
 */
typedef struct {
    hal_pulse_in_resource_t *res;       /* 资源表条目          */
    GPT_HandleTypeDef       *h;         /* 定时器句柄          */
    hal_pulse_channel_ctx_t *ctx;       /* 逻辑通道运行时上下文 */
    sv_uint8_t               ti;        /* 定时器索引          */
    sv_uint32_t              pclk;      /* 定时器时钟频率(Hz)  */
    sv_uint32_t              hal_ch;    /* HAL 通道宏          */
    sv_uint8_t               filter;    /* IC 滤波寄存器值     */
} hal_pulse_in_init_ctx_t;

sv_pulse_in_err_t hal_pulse_in_channel_init(const sv_hal_pulse_in_config_t *cfg)
{
    GPT_ClockConfigTypeDef   clock_config = {0};
    GPT_IC_InitTypeDef       ic_config    = {0};
    hal_pulse_in_init_ctx_t  c;

    /* 1. 参数校验 */
    if (cfg == SV_NULL) {
        return SV_PULSE_IN_ERROR_PARAM;
    }
    if (cfg->physical_ch >= HAL_PULSE_IN_RESOURCE_MAX) {
        return SV_PULSE_IN_ERROR_PARAM;
    }
    if (cfg->logical_ch >= HAL_PULSE_IN_CTX_MAX) {
        return SV_PULSE_IN_ERROR_PARAM;
    }

    c.res = &s_pulse_resource[cfg->physical_ch];
    if (c.res->timer_id == SV_NULL) {
        return SV_PULSE_IN_ERROR_NOT_SUPPORTED;
    }

    c.ti     = (sv_uint8_t)(cfg->physical_ch / 4U);
    c.h      = &s_timer_handle[c.ti];
    c.ctx    = &s_channel_ctx[cfg->logical_ch];
    c.hal_ch = HAL_PULSE_IN_CH_MACRO(c.res->ch_in_timer);

    /* 2. 定时器基础初始化 (懒初始化: 同一定时器只初始化一次)
     *    时钟域按定时器编号判定 (GPTIM1/2+ATIM1/2→HCPU, GPTIM3/4/5→LCPU),
     *    计数频率统一 1MHz (每个 tick = 1us) */
    if (s_timer_inited[c.ti] != SV_TRUE) {
        /* 必须先开时钟再访问定时器寄存器, 否则寄存器写入无效 */
        HAL_RCC_EnableModule((RCC_MODULE_TYPE)c.res->clock_id);

        c.h->Instance = c.res->timer_id;
        c.h->core     = hal_pulse_in_timer_core(c.ti);
        c.h->Channel  = HAL_PULSE_IN_CH_MACRO(0);

        c.pclk = HAL_RCC_GetPCLKFreq(c.h->core, 1);
        if (c.pclk < HAL_PULSE_IN_CLK_HZ) {
            SV_LOG_INFO("[HAL pulse] timer%d pclk=%u too low", (int)c.ti, (unsigned)c.pclk);
            return SV_PULSE_IN_ERROR;
        }

        c.h->Init.Prescaler         = (c.pclk / HAL_PULSE_IN_CLK_HZ) - 1U;
        c.h->Init.CounterMode       = GPT_COUNTERMODE_UP;
        c.h->Init.Period            = hal_pulse_in_max_period(c.ti);
        c.h->Init.RepetitionCounter = 0;

        if (HAL_GPT_Base_Init(c.h) != HAL_OK) {
            SV_LOG_INFO("[HAL pulse] timer%d Base_Init failed", (int)c.ti);
            return SV_PULSE_IN_ERROR;
        }

        clock_config.ClockSource = GPT_CLOCKSOURCE_INTERNAL;
        if (HAL_GPT_ConfigClockSource(c.h, &clock_config) != HAL_OK) {
            SV_LOG_INFO("[HAL pulse] timer%d ConfigClockSource failed", (int)c.ti);
            return SV_PULSE_IN_ERROR;
        }

        if (HAL_GPT_IC_Init(c.h) != HAL_OK) {
            SV_LOG_INFO("[HAL pulse] timer%d IC_Init failed", (int)c.ti);
            return SV_PULSE_IN_ERROR;
        }

        /* 仅溢出/捕获事件产生中断, 避免无关事件频繁打断 */
        __HAL_GPT_URS_ENABLE(c.h);

        HAL_NVIC_SetPriority((IRQn_Type)c.res->irq_id, 3, 0);
        HAL_NVIC_EnableIRQ((IRQn_Type)c.res->irq_id);

        s_timer_inited[c.ti] = SV_TRUE;

        SV_LOG_INFO("[HAL pulse] timer%d base init OK, pclk=%u Hz, prescaler=%u",
                    (int)c.ti, (unsigned)c.pclk, (unsigned)c.h->Init.Prescaler);
    }

    /* 3. 分配接收环形缓冲 (首次初始化时) */
    if (c.ctx->ring_buf.buf == SV_NULL) {
        volatile sv_uint32_t *buf;

        buf = (volatile sv_uint32_t *)sv_malloc(HAL_PULSE_IN_RING_BUF_SIZE * sizeof(sv_uint32_t));
        if (buf == SV_NULL) {
            SV_LOG_INFO("[HAL pulse] ch%d ring buf alloc failed", (int)cfg->logical_ch);
            return SV_PULSE_IN_ERROR;
        }
        (void)memset((void *)buf, 0, HAL_PULSE_IN_RING_BUF_SIZE * sizeof(sv_uint32_t));

        c.ctx->ring_buf.buf  = buf;
        c.ctx->ring_buf.size = HAL_PULSE_IN_RING_BUF_SIZE;
        c.ctx->ring_buf.head = 0U;
        c.ctx->ring_buf.tail = 0U;
    }

    /* 4. 创建接收计数信号量 (首次初始化时, 初值 0)
     *    与 hal_can.c 保持一致的写法: sv_sem_t 为结构体, 判空用 .handle */
    if (s_hal_pulse_in_rx_sem[cfg->logical_ch].handle == SV_OS_NULL) {
        sv_sem_cfg_t sem_cfg = {
            .name          = s_pulse_in_rx_sem_name[cfg->logical_ch],
            .initial_count = 0U,
        };

        s_hal_pulse_in_rx_sem[cfg->logical_ch] = sv_sem_create(&sem_cfg);
        if (s_hal_pulse_in_rx_sem[cfg->logical_ch].handle == SV_OS_NULL) {
            SV_LOG_INFO("[HAL pulse] ch%d rx sem create failed", (int)cfg->logical_ch);
            return SV_PULSE_IN_ERROR;
        }
    }

    /* 5. 配置捕获通道
     *    极性由 cfg->edge 决定; 滤波由 cfg->filter_mode/filter_time_us 决定
     *    (ICFilter 为 4-bit 字段, 上限 15; 1MHz 计数下 1 个 tick = 1us) */
    if ((cfg->filter_mode == SV_PULSE_IN_FILTER_NONE) || (cfg->filter_time_us == 0U)) {
        c.filter = 0U;
    } else if (cfg->filter_time_us > 15U) {
        c.filter = 15U;
    } else {
        c.filter = (sv_uint8_t)cfg->filter_time_us;
    }

    ic_config.ICPolarity  = hal_pulse_in_ic_polarity(cfg->edge);
    ic_config.ICSelection = GPT_ICSELECTION_DIRECTTI;
    ic_config.ICPrescaler = GPT_ICPSC_DIV1;
    ic_config.ICFilter    = c.filter;

    if (HAL_GPT_IC_ConfigChannel(c.h, &ic_config, c.hal_ch) != HAL_OK) {
        SV_LOG_INFO("[HAL pulse] ch%d IC_ConfigChannel failed", (int)cfg->logical_ch);
        return SV_PULSE_IN_ERROR;
    }

    c.res->logical_ch = cfg->logical_ch;
    c.res->inited     = SV_TRUE;

    /* 复位上次捕获值, 避免复用通道时首帧周期异常 */
    s_capture_prev[cfg->physical_ch] = 0U;
    c.ctx->ring_buf.head             = 0U;
    c.ctx->ring_buf.tail             = 0U;

    /* 6. init 即启动捕获中断
     * @warning 必须保留: 上层 sv_bsp_pulse_in_start() 在全项目无调用点,
     *          捕获仅依赖本处启动, 移除会导致脉冲输入功能整体失效 */
    if (HAL_GPT_IC_Start_IT(c.h, c.hal_ch) != HAL_OK) {
        SV_LOG_INFO("[HAL pulse] ch%d IC_Start_IT failed", (int)cfg->logical_ch);
        return SV_PULSE_IN_ERROR;
    }
    c.ctx->started = SV_TRUE;

    SV_LOG_INFO("[HAL pulse] ch%d init OK, physical_ch=%d, ti=%d, ch_in_timer=%d",
                (int)cfg->logical_ch, (int)cfg->physical_ch,
                (int)c.ti, (int)c.res->ch_in_timer);

    return SV_PULSE_IN_OK;
}

sv_pulse_in_err_t hal_pulse_in_channel_deinit(sv_uint8_t physical_ch)
{
    hal_pulse_in_resource_t *res;
    hal_pulse_channel_ctx_t *ctx;
    GPT_HandleTypeDef       *h;
    sv_uint8_t               ti;
    sv_uint8_t               cc;

    if (physical_ch >= HAL_PULSE_IN_RESOURCE_MAX) {
        return SV_PULSE_IN_ERROR_PARAM;
    }

    res = &s_pulse_resource[physical_ch];
    if (res->inited != SV_TRUE) {
        return SV_PULSE_IN_ERROR;
    }
    if (res->logical_ch >= HAL_PULSE_IN_CTX_MAX) {
        return SV_PULSE_IN_ERROR_PARAM;
    }

    ti  = (sv_uint8_t)(physical_ch / 4U);
    h   = &s_timer_handle[ti];
    ctx = &s_channel_ctx[res->logical_ch];

    /* 1. 停止本通道捕获 */
    (void)HAL_GPT_IC_Stop_IT(h, HAL_PULSE_IN_CH_MACRO(res->ch_in_timer));
    ctx->started = SV_FALSE;

    /* 2. 释放本逻辑通道的缓冲区与信号量 */
    if (ctx->ring_buf.buf != SV_NULL) {
        sv_free((void *)ctx->ring_buf.buf);
        ctx->ring_buf.buf  = SV_NULL;
        ctx->ring_buf.size = 0U;
        ctx->ring_buf.head = 0U;
        ctx->ring_buf.tail = 0U;
    }

    if (s_hal_pulse_in_rx_sem[res->logical_ch].handle != SV_OS_NULL) {
        (void)sv_sem_delete(s_hal_pulse_in_rx_sem[res->logical_ch]);
        s_hal_pulse_in_rx_sem[res->logical_ch].handle = SV_OS_NULL;
    }

    res->inited = SV_FALSE;

    /* 3. 同一定时器上已无其他在用通道时, 关闭定时器与时钟 */
    for (cc = 0U; cc < 4U; cc++) {
        if (s_pulse_resource[(sv_uint8_t)((sv_uint32_t)ti * 4U + cc)].inited == SV_TRUE) {
            return SV_PULSE_IN_OK;      /* 仍有通道在用, 保留定时器 */
        }
    }

    (void)HAL_GPT_IC_DeInit(h);
    HAL_NVIC_DisableIRQ((IRQn_Type)res->irq_id);
    HAL_RCC_DisableModule((RCC_MODULE_TYPE)res->clock_id);
    s_timer_inited[ti] = SV_FALSE;

    SV_LOG_INFO("[HAL pulse] physical_ch%d deinit OK, timer%d released",
                (int)physical_ch, (int)ti);

    return SV_PULSE_IN_OK;
}

sv_pulse_in_err_t hal_pulse_in_channel_start(sv_uint8_t physical_ch)
{
    hal_pulse_in_resource_t *res;
    hal_pulse_channel_ctx_t *ctx;
    GPT_HandleTypeDef       *h;
    sv_uint8_t               ti;

    if (physical_ch >= HAL_PULSE_IN_RESOURCE_MAX) {
        return SV_PULSE_IN_ERROR_PARAM;
    }

    res = &s_pulse_resource[physical_ch];
    if (res->inited != SV_TRUE) {
        return SV_PULSE_IN_ERROR;
    }
    if (res->logical_ch >= HAL_PULSE_IN_CTX_MAX) {
        return SV_PULSE_IN_ERROR_PARAM;
    }

    ti  = (sv_uint8_t)(physical_ch / 4U);
    h   = &s_timer_handle[ti];
    ctx = &s_channel_ctx[res->logical_ch];

    if (ctx->started == SV_TRUE) {
        return SV_PULSE_IN_OK;          /* 幂等: 已启动直接返回成功 */
    }

    /* 复位基准值并清空残留样本, 避免停机期间的数据污染统计 */
    s_capture_prev[physical_ch] = 0U;
    ctx->ring_buf.head          = 0U;
    ctx->ring_buf.tail          = 0U;

    if (HAL_GPT_IC_Start_IT(h, HAL_PULSE_IN_CH_MACRO(res->ch_in_timer)) != HAL_OK) {
        SV_LOG_INFO("[HAL pulse] ch%d IC_Start_IT failed", (int)physical_ch);
        return SV_PULSE_IN_ERROR;
    }
    ctx->started = SV_TRUE;

    return SV_PULSE_IN_OK;
}

sv_pulse_in_err_t hal_pulse_in_channel_stop(sv_uint8_t physical_ch)
{
    hal_pulse_in_resource_t *res;
    hal_pulse_channel_ctx_t *ctx;
    GPT_HandleTypeDef       *h;
    sv_uint8_t               ti;

    if (physical_ch >= HAL_PULSE_IN_RESOURCE_MAX) {
        return SV_PULSE_IN_ERROR_PARAM;
    }

    res = &s_pulse_resource[physical_ch];
    if (res->inited != SV_TRUE) {
        return SV_PULSE_IN_ERROR;
    }
    if (res->logical_ch >= HAL_PULSE_IN_CTX_MAX) {
        return SV_PULSE_IN_ERROR_PARAM;
    }

    ti  = (sv_uint8_t)(physical_ch / 4U);
    h   = &s_timer_handle[ti];
    ctx = &s_channel_ctx[res->logical_ch];

    if (ctx->started != SV_TRUE) {
        return SV_PULSE_IN_OK;          /* 幂等: 未启动直接返回成功 */
    }

    if (HAL_GPT_IC_Stop_IT(h, HAL_PULSE_IN_CH_MACRO(res->ch_in_timer)) != HAL_OK) {
        SV_LOG_INFO("[HAL pulse] ch%d IC_Stop_IT failed", (int)physical_ch);
        return SV_PULSE_IN_ERROR;
    }
    ctx->started = SV_FALSE;

    return SV_PULSE_IN_OK;
}

/**
 * @brief 读取统计上下文 (集中管理本函数多个局部变量)
 */
typedef struct {
    hal_pulse_channel_ctx_t *ctx;       /* 逻辑通道上下文 */
    hal_pulse_in_ring_buf_t *rb;        /* 环形缓冲       */
    sv_sem_t                 sem;       /* 接收信号量     */
    sv_uint32_t              sample;    /* 当前弹出的样本 */
    sv_uint8_t               logical_ch;/* 逻辑通道号     */
} hal_pulse_in_read_ctx_t;

/**
 * @brief 读取单个脉冲样本
 * @param[in]  physical_ch 物理通道
 * @param[out] data        单次样本数据 (sum/max/min 均为该样本周期值, count 恒为 1)
 * @return SV_TRUE:读到 1 个样本; SV_FALSE:无样本或未初始化
 * @note 一次调用只取一个样本, 不做窗口聚合。上层如需统计一段时间内的平均值,
 *       应循环调用本接口直到返回 SV_FALSE, 自行累加 sum/count。
 * @note 信号量计数值与环中待读样本数严格一一对应:
 *       每 take 一次信号量即弹出一个样本, 不会取空也不会残留。
 * @warning 上层若仍按"一次调用读完全部样本"使用 (如每 2ms 仅调用一次),
 *          环中未读走的样本会持续累积直至溢出 (默认容量 64),
 *          最终读到的是数毫秒前的陈旧数据, 且溢出为静默丢弃、无任何标志。
 *          因此上层必须配套改为"循环读到空"或显著提高调用频率。
 */
sv_bool_t hal_pulse_in_read(sv_uint8_t physical_ch, sv_pulse_in_capture_t *data)
{
    hal_pulse_in_read_ctx_t c;

    if ((physical_ch >= HAL_PULSE_IN_RESOURCE_MAX) || (data == SV_NULL)) {
        return SV_FALSE;
    }

    if (s_pulse_resource[physical_ch].inited != SV_TRUE) {
        return SV_FALSE;
    }

    c.logical_ch = s_pulse_resource[physical_ch].logical_ch;
    if (c.logical_ch >= HAL_PULSE_IN_CTX_MAX) {
        return SV_FALSE;
    }

    c.ctx = &s_channel_ctx[c.logical_ch];
    c.rb  = &c.ctx->ring_buf;
    c.sem = s_hal_pulse_in_rx_sem[c.logical_ch];

    if ((c.rb->buf == SV_NULL) || (c.sem.handle == SV_OS_NULL)) {
        return SV_FALSE;
    }

    /* 1. 等待一个样本 (默认非阻塞: HAL_PULSE_IN_RX_WAIT_TICKS = 0) */
    if (sv_sem_take_timeout(c.sem, (sv_tick_t)HAL_PULSE_IN_RX_WAIT_TICKS) != SV_OS_OK) {
        return SV_FALSE;                /* 当前无样本 */
    }

    /* 2. 弹出该样本 (信号量已消耗一个, 环中必有对应样本) */
    if (hal_pulse_in_ring_pop(c.rb, &c.sample) != SV_TRUE) {
        return SV_FALSE;
    }

    /* 3. 单次样本: sum/max/min 均为该样本周期值, count 恒为 1 */
    data->sum_pulse_width = c.sample;
    data->sample_count    = 1U;
    data->max_pulse_width = c.sample;
    data->min_pulse_width = c.sample;
    data->is_valid        = SV_TRUE;

    return SV_TRUE;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/* ======================================================================
 * 中断服务函数 (全部 GPTIM1~5 + ATIM1~2, 共 7 个定时器)
 * 每个定时器拥有独立具名的捕获回调, 各自处理本定时器的 4 个捕获通道 (CH1~CH4)
 * ====================================================================== */

/* 每个定时器独立具名的捕获回调, 各自内联本定时器 4 个捕获通道 (CH1~CH4) 的处理逻辑 */

/* 各定时器回调统一转发到通用派发函数; 中断上下文内禁止打印日志 */

static void hal_pulse_in_captureCallback_gptmr1(void)
{
    hal_pulse_in_capture_isr(0U);       /* GPTIM1 */
}

static void hal_pulse_in_captureCallback_gptmr2(void)
{
    hal_pulse_in_capture_isr(1U);       /* GPTIM2 */
}

static void hal_pulse_in_captureCallback_gptmr3(void)
{
    hal_pulse_in_capture_isr(2U);       /* GPTIM3 */
}

static void hal_pulse_in_captureCallback_gptmr4(void)
{
    hal_pulse_in_capture_isr(3U);       /* GPTIM4 */
}

static void hal_pulse_in_captureCallback_gptmr5(void)
{
    hal_pulse_in_capture_isr(4U);       /* GPTIM5 */
}

static void hal_pulse_in_captureCallback_atmr1(void)
{
    hal_pulse_in_capture_isr(5U);       /* ATIM1  */
}

static void hal_pulse_in_captureCallback_atmr2(void)
{
    hal_pulse_in_capture_isr(6U);       /* ATIM2  */
}

void GPTIM1_IRQHandler(void)
{
    rt_interrupt_enter();
    hal_pulse_in_captureCallback_gptmr1();
    rt_interrupt_leave();
}
void GPTIM2_IRQHandler(void)
{
    rt_interrupt_enter();
    hal_pulse_in_captureCallback_gptmr2();
    rt_interrupt_leave();
}
void GPTIM3_IRQHandler(void)
{
    rt_interrupt_enter();
    hal_pulse_in_captureCallback_gptmr3();
    rt_interrupt_leave();
}
void GPTIM4_IRQHandler(void)
{
    rt_interrupt_enter();
    hal_pulse_in_captureCallback_gptmr4();
    rt_interrupt_leave();
}

void GPTIM5_IRQHandler(void)
{
    rt_interrupt_enter();
    hal_pulse_in_captureCallback_gptmr5();
    rt_interrupt_leave();
}

void ATIM1_IRQHandler(void)
{
    rt_interrupt_enter();
    hal_pulse_in_captureCallback_atmr1();
    rt_interrupt_leave();
}

void ATIM2_IRQHandler(void)
{
    rt_interrupt_enter();
    hal_pulse_in_captureCallback_atmr2();
    rt_interrupt_leave();
}

#else  /* SV_BSP_SOC_SF32LB57X: GPTIM3/4/5 不存在, 脉冲输入未启用 */

#include "hal_pulse_in.h"
sv_pulse_in_err_t hal_pulse_in_init(void) { return SV_PULSE_IN_OK; }
sv_pulse_in_err_t hal_pulse_in_channel_init(const sv_hal_pulse_in_config_t *cfg)
{ (void)cfg; return SV_PULSE_IN_OK; }
sv_pulse_in_err_t hal_pulse_in_channel_deinit(sv_uint8_t physical_ch)
{ (void)physical_ch; return SV_PULSE_IN_OK; }
sv_pulse_in_err_t hal_pulse_in_channel_start(sv_uint8_t physical_ch)
{ (void)physical_ch; return SV_PULSE_IN_OK; }
sv_pulse_in_err_t hal_pulse_in_channel_stop(sv_uint8_t physical_ch)
{ (void)physical_ch; return SV_PULSE_IN_OK; }

#endif /* SV_BSP_SOC_SF32LB58X */
