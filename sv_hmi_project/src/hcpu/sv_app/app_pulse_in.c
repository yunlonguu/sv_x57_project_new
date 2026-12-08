/**
 * @file app_pulse_in.c
 * @brief 脉冲输入应用层实现（简化版）
 * @date 2026-08-19
 *
 * 简化说明:
 *   - 仅保留 app_pulse_in_init() 一个对外接口
 *   - init 内部: 初始化 server 层 + 配置通道 + 注册回调 + 启动采集
 *   - 创建一个打印线程, 每 1s 打印测量的脉宽/频率等信息
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_os.h"
#include "app_pulse_in.h"
#include "sv_server_pulse_in.h"
#include "common_log.h"   /* 日志宏 SV_LOG_INFO 定义于此 */

/* 原厂 SDK HAL 接口 (直接硬件捕获, 参考 sv_user_capt.c) */
#include "bf0_hal.h"
#include "bf0_hal_tim.h"
#include "bf0_hal_rcc.h"
#include <rtthread.h>       /* rt_interrupt_enter/leave */

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief 打印线程栈大小(字节) */
#define APP_PULSE_IN_PRINT_STACK_SIZE   1024U

/** @brief 打印线程优先级 */
#define APP_PULSE_IN_PRINT_PRIORITY     20U

/** @brief 打印周期(ms) */
#define APP_PULSE_IN_PRINT_PERIOD_MS    1000U

/* ======================================================================
 * 原厂 HAL 输入捕获 (PB_01, GPTIM3_CH2) — 独立于 server 层
 * ====================================================================== */

/** @brief 捕获定时器计数频率: 1 MHz (1 tick = 1 us) */
#define APP_CAPT_TIMER_CLK_HZ           (1000000U)

/** @brief GPTIM3 是 16-bit 计数器, 最大计数值 */
#define APP_CAPT_MAX_PERIOD             (0xFFFFU)

/** @brief 捕获通道硬件配置: PB_01 → GPTIM3_CH2 */
#define APP_CAPT_PAD                    PAD_PB01
#define APP_CAPT_PAD_FUNC               GPTIM3_CH2
#define APP_CAPT_HAL_CH                 GPT_CHANNEL_2
#define APP_CAPT_INSTANCE               hwp_gptim3
#define APP_CAPT_IRQn                   GPTIM3_IRQn

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief 最新测量结果（回调写入，打印线程读取） */
static sv_server_pulse_in_result_t s_latest_result = {0};

/** @brief 打印线程句柄 */
static sv_thread_t s_print_thread = { SV_OS_NULL };

/* ======================================================================
 * 原厂 HAL 输入捕获私有变量
 * ====================================================================== */

/** @brief 捕获定时器句柄 (GPTIM3) */
static GPT_HandleTypeDef s_capt_handle = {0};

/** @brief 定时器基础是否已初始化 */
static sv_uint32_t s_capt_timer_inited = 0;

/** @brief 捕获结果: 上次/当前计数值, 周期(ticks), 已启动标志 */
static volatile sv_uint32_t s_capt_prev         = 0;
static volatile sv_uint32_t s_capt_curr         = 0;
static volatile sv_uint32_t s_capt_period_ticks = 0;
static sv_uint32_t           s_capt_started     = 0;

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

static void app_pulse_in_data_callback(const sv_server_pulse_in_result_t *result);
static void app_pulse_in_print_thread(void *parameter);
static void app_pulse_in_raw_capt_print_thread(void *parameter);

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化脉冲输入模块
 * @details 初始化 server 层 + 配置通道 + 注册回调 + 启动采集 + 创建打印线程
 */
void app_pulse_in_init(void)
{
    sv_pulse_in_err_t ret;
    sv_server_pulse_in_default_cfg_t pulse_in_cfg = {0};

    /* 1. 初始化服务层 (BSP 全局 init + 创建轮询任务) */
    ret = sv_server_pulse_in_init();
    if (ret != SV_PULSE_IN_OK) {
        SV_LOG_INFO("[APP] pulse_in server init FAILED (err: %d)\n", ret);
        return;
    }

    /* 2. 配置脉冲输入通道 */
    pulse_in_cfg.parm.logical_ch = APP_PULSE_IN_SPEED;
    pulse_in_cfg.period_ms       = 2;                          /* 2ms 周期 */
    pulse_in_cfg.sample_num      = 20;                         /* 采样 20 次 */
    pulse_in_cfg.filter_type     = SV_PULSE_IN_FILTER_TYPE2;   /* 去极值滤波 */
    pulse_in_cfg.value_type      = SV_PULSE_IN_VALUE_FILTER;

    ret = sv_server_pulse_in_channel_init(&pulse_in_cfg);
    if (ret != SV_PULSE_IN_OK) {
        SV_LOG_INFO("[APP] pulse_in channel config FAILED (err: %d)\n", ret);
        return;
    }

    /* 3. 注册数据回调 */
    (void)sv_server_pulse_in_register_callback(APP_PULSE_IN_SPEED, app_pulse_in_data_callback);

    /* 4. 启动采集 */
    ret = sv_server_pulse_in_start();
    if (ret != SV_PULSE_IN_OK) {
        SV_LOG_INFO("[APP] pulse_in start FAILED (err: %d)\n", ret);
        return;
    }

    /* 5. 创建打印线程 (每 1s 打印测量数据) */
    s_print_thread = sv_thread_create(&(sv_thread_cfg_t){
        .name       = "pulse_print",
        .entry      = app_pulse_in_print_thread,
        .arg        = SV_OS_NULL,
        .stack_size = APP_PULSE_IN_PRINT_STACK_SIZE,
        .priority   = APP_PULSE_IN_PRINT_PRIORITY
    });

    if (s_print_thread.handle == SV_OS_NULL) {
        SV_LOG_INFO("[APP] pulse_in print thread create FAILED\n");
        return;
    }

    sv_thread_startup(s_print_thread);
    SV_LOG_INFO("[APP] pulse_in init OK, print thread started\n");
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief 脉冲测量数据回调 (Server 层任务上下文调用, 应快速返回)
 */
static void app_pulse_in_data_callback(const sv_server_pulse_in_result_t *result)
{
    if (result == NULL) {
        return;
    }

    /* 快速拷贝最新结果 */
    s_latest_result = *result;
}

/**
 * @brief 打印线程入口: 每 1s 打印测量的脉宽/频率等信息
 */
static void app_pulse_in_print_thread(void *parameter)
{
    (void)parameter;

    while (1) {
        sv_os_delay_ms(APP_PULSE_IN_PRINT_PERIOD_MS);

        if (s_latest_result.is_valid == SV_TRUE) {
            /* 有信号: 打印频率、采样数
             * 注: 平均脉宽(us) ≈ 1000000 / freq_hz (频率与周期互为倒数) */
            SV_LOG_INFO("[APP] pulse_in ch%d: freq=%u Hz, sample=%u, period=%u us\n",
                        (int)s_latest_result.channel,
                        (unsigned)s_latest_result.freq_hz,
                        (unsigned)s_latest_result.sample_count,
                        (unsigned)(s_latest_result.freq_hz > 0 ?
                                   1000000U / s_latest_result.freq_hz : 0U));
        } else {
            /* 无信号 */
            SV_LOG_INFO("[APP] pulse_in ch%d: no signal\n",
                        (int)s_latest_result.channel);
        }
    }
}

/* ======================================================================
 * 原厂 HAL 输入捕获实现 (PB_01, GPTIM3_CH2)
 * 参考 sv_user_capt.c, 独立于 server 层, 直接操作硬件
 * ====================================================================== */

/**
 * @brief 初始化 GPTIM3 定时器基础 (仅首次调用)
 * @details 配置 1MHz 计数时钟 + 输入捕获模式 + 中断
 */
static void app_pulse_in_capt_timer_init(void)
{
    GPT_ClockConfigTypeDef clock_config = {0};
    sv_uint32_t pclk;

    if (s_capt_timer_inited) {
        return;
    }

    s_capt_handle.Instance = (GPT_TypeDef *)APP_CAPT_INSTANCE;
    s_capt_handle.core     = CORE_ID_LCPU;   /* GPTIM3 属于 LCPU 外设 */
    s_capt_handle.Channel  = APP_CAPT_HAL_CH;

    pclk = HAL_RCC_GetPCLKFreq(CORE_ID_LCPU, 1);
    s_capt_handle.Init.Prescaler         = (pclk / APP_CAPT_TIMER_CLK_HZ) - 1;
    s_capt_handle.Init.CounterMode       = GPT_COUNTERMODE_UP;
    s_capt_handle.Init.Period            = APP_CAPT_MAX_PERIOD;
    s_capt_handle.Init.RepetitionCounter = 0;

    if (HAL_GPT_Base_Init(&s_capt_handle) != HAL_OK) {
        SV_LOG_INFO("[APP capt] Base_Init failed\n");
        return;
    }

    clock_config.ClockSource = GPT_CLOCKSOURCE_INTERNAL;
    if (HAL_GPT_ConfigClockSource(&s_capt_handle, &clock_config) != HAL_OK) {
        SV_LOG_INFO("[APP capt] ConfigClockSource failed\n");
        return;
    }

    if (HAL_GPT_IC_Init(&s_capt_handle) != HAL_OK) {
        SV_LOG_INFO("[APP capt] IC_Init failed\n");
        return;
    }

    __HAL_GPT_URS_ENABLE(&s_capt_handle);

    HAL_NVIC_SetPriority(APP_CAPT_IRQn, 3, 0);
    HAL_NVIC_EnableIRQ(APP_CAPT_IRQn);

    s_capt_timer_inited = 1;
    SV_LOG_INFO("[APP capt] GPTIM3 base init OK, pclk=%u Hz\n", (unsigned)pclk);
}

/**
 * @brief 独立初始化 PB_01 (GPTIM3_CH2) 脉冲捕获 (原厂 HAL 中断模式)
 * @details 直接调用原厂 HAL, 不经过 server/bsp 层:
 *          1. 首次初始化 GPTIM3 定时器基础
 *          2. 配置 PB_01 pinmux 为 GPTIM3_CH2
 *          3. 配置 CH2 为上升沿输入捕获
 *          4. 启动中断捕获
 */
void app_pulse_in_raw_capt_init(void)
{
    GPT_IC_InitTypeDef ic_config = {0};

    /* 1. 定时器基础初始化 (仅首次) */
    app_pulse_in_capt_timer_init();

    /* 2. 配置 pinmux: PB_01 → GPTIM3_CH2 (定时器复用, cpu_ch=1, 与 sv_user_capt.c 一致) */
    HAL_PIN_Set(APP_CAPT_PAD, APP_CAPT_PAD_FUNC, PIN_PULLUP, 1);

    /* 3. 配置捕获通道: 上升沿, 直连, 不分频, 无滤波 */
    ic_config.ICPolarity  = GPT_ICPOLARITY_RISING;
    ic_config.ICSelection = GPT_ICSELECTION_DIRECTTI;
    ic_config.ICPrescaler = GPT_ICPSC_DIV1;
    ic_config.ICFilter    = 0;

    if (HAL_GPT_IC_ConfigChannel(&s_capt_handle, &ic_config, APP_CAPT_HAL_CH) != HAL_OK) {
        SV_LOG_INFO("[APP capt] IC_ConfigChannel failed\n");
        return;
    }

    /* 4. 清空测量数据 */
    s_capt_prev         = 0;
    s_capt_curr         = 0;
    s_capt_period_ticks = 0;

    /* 5. 启动中断捕获 */
    HAL_GPT_IC_Start_IT(&s_capt_handle, APP_CAPT_HAL_CH);
    s_capt_started = 1;

    SV_LOG_INFO("[APP capt] PB_01 (GPTIM3_CH2) raw capture start OK\n");

    /* 6. 创建打印线程 (每 1s 打印一次捕获结果) */
    {
        sv_thread_t thread = sv_thread_create(&(sv_thread_cfg_t){
            .name       = "capt_print",
            .entry      = app_pulse_in_raw_capt_print_thread,
            .arg        = SV_OS_NULL,
            .stack_size = 1024U,
            .priority   = 20U
        });

        if (thread.handle != SV_OS_NULL) {
            sv_thread_startup(thread);
        } else {
            SV_LOG_INFO("[APP capt] create print thread failed\n");
        }
    }
}

/**
 * @brief 获取原厂 HAL 捕获的周期 (us)
 * @retval 周期值(us); 0 表示尚无有效捕获
 */
sv_uint32_t app_pulse_in_raw_capt_get_period_us(void)
{
    return (sv_uint32_t)s_capt_period_ticks;
}

/**
 * @brief 获取原厂 HAL 捕获的频率 (Hz)
 * @retval 频率值(Hz); 0 表示尚无有效捕获
 */
sv_uint32_t app_pulse_in_raw_capt_get_freq_hz(void)
{
    sv_uint32_t period = (sv_uint32_t)s_capt_period_ticks;

    if (period == 0) {
        return 0;
    }
    return APP_CAPT_TIMER_CLK_HZ / period;
}

/**
 * @brief 原厂 HAL 捕获结果打印线程
 * @details 每 1s 打印一次捕获到的周期(us)和频率(Hz)
 */
static void app_pulse_in_raw_capt_print_thread(void *parameter)
{
    (void)parameter;

    while (1) {
        sv_uint32_t period_us = app_pulse_in_raw_capt_get_period_us();
        sv_uint32_t freq_hz   = app_pulse_in_raw_capt_get_freq_hz();

        if (period_us == 0) {
            SV_LOG_INFO("[APP capt] PB_01 no signal\n");
        } else {
            SV_LOG_INFO("[APP capt] PB_01 period=%u us, freq=%u Hz\n",
                        (unsigned)period_us, (unsigned)freq_hz);
        }

        sv_os_delay_ms(1000);
    }
}

/* ======================================================================
 * GPTIM3 中断服务函数 + 捕获回调
 * ====================================================================== */

/**
 * @brief GPTIM3 中断入口 (raw_capt 测试代码专用)
 * @details 捕获中断 → HAL_GPT_IRQHandler → HAL_GPT_IC_CaptureCallback
 * @note 已禁用: GPTIM3_IRQHandler 与 hal_pulse_in.c:865 的正式 HAL 实现重名,
 *       链接时报 multiple definition。
 *       两者硬件相同 (均为 PB_01 / GPTIM3_CH2), 且 BSP 配置表
 *       (sv_bsp_pulse_in_cfg.c) 已将该硬件分配给 server 层正式路径,
 *       故此处关闭, 统一由 HAL 层的 ISR 处理。
 *       如需恢复本测试代码: 改回 1, 并同步将 sv_user_app.c 的调用
 *       改回 app_pulse_in_raw_capt_init(), 同时需处理与 server 层的硬件冲突。
 */
#if 0
void GPTIM3_IRQHandler(void)
{
    rt_interrupt_enter();
    HAL_GPT_IRQHandler(&s_capt_handle);
    rt_interrupt_leave();
}
#endif
/**
 * @brief 捕获完成回调 (由 HAL_GPT_IRQHandler 自动调用)
 * @details 读取 CCR 寄存器获取捕获时刻计数值, 与上一次相减得到周期,
 *          自动处理 16-bit 计数器溢出。中断上下文, 保持简短。
 */
void HAL_GPT_IC_CaptureCallback(GPT_HandleTypeDef *htim)
{
    sv_uint32_t cap_val;

    SV_LOG_INFO("[APP capt] capture callback enter\n");

    if (htim == NULL || htim->Instance != (GPT_TypeDef *)APP_CAPT_INSTANCE) {
        return;
    }

    /*
     * 注意: 中断回调里 htim->Channel 的值是 HAL_GPT_ACTIVE_CHANNEL_x,
     * 与 GPT_CHANNEL_x 数值不同, 不能直接用 GPT_CHANNEL_x 比较!
     * 本实现为单通道 (仅 CH2), 无需按通道分发, 直接读 CCR 即可。
     */
    cap_val = __HAL_GPT_GET_COMPARE(htim, APP_CAPT_HAL_CH);

    s_capt_prev = s_capt_curr;
    s_capt_curr = cap_val;

    /* 计算周期, 处理 16-bit 溢出 */
    if (s_capt_curr > s_capt_prev) {
        s_capt_period_ticks = s_capt_curr - s_capt_prev;
    } else {
        s_capt_period_ticks = (APP_CAPT_MAX_PERIOD - s_capt_prev) + s_capt_curr + 1;
    }
}
