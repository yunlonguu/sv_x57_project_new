/**
 * @file app_pwm.c
 * @brief PWM输出应用层实现
 * @date 2026-04-01
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_log.h"
#include "sv_event_action.h"
#include "sv_os.h"
#include "sv_user_app.h"
#include "sv_server_pwm_out.h"
#include "app_pwm.h"

/* 原厂 SDK HAL 接口 (直接操作硬件, 绕过自研 server/bsp/hal 三层) */
#include "bf0_hal.h"
#include "bf0_hal_tim.h"
#include "bf0_hal_rcc.h"
#include "bf0_hal_gpio.h"
#include "bf0_hal_pinmux.h"

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief 应用层PWM输出通道映射表
 * @note 定义应用层通道ID到BSP层通道索引的映射关系，实现应用层与BSP层解耦
 *       应用层使用自己的枚举ID，内部映射到对应的BSP层通道索引
 */
static const sv_uint8_t s_app_pwm_channel_map[APP_PWM_OUT_MAX] = {
    APP_PWM_OUT_LIGHT,   /* 通道0 - 背光PWM输出，映射到BSP通道索引0 */
    APP_PWM_OUT_BUZZER,  /* 通道1 - 其他PWM输出，映射到BSP通道索引1 */
   // APP_PWM_OUT_PB00     /* 通道2 - PB00 PWM输出，映射到BSP通道索引2 (GPTIM3_CH1) */
};

/* PWM测试用：占空比扫描状态 */
static sv_uint16_t s_test_duty = 0;     /* 当前占空比 */
static sv_int8_t   s_test_dir  = 1;     /* 方向: 1=递增, -1=递减 */

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

static void app_pwm_test_sweep(void);

/**
 * @brief 初始化PWM输出模块
 * @details 初始化PWM数据结构并配置应用层所需的PWM通道
 */
void app_pwm_out_init(void)
{
    sv_int8_t rtn;
    const sv_server_pwm_out_default_cfg_t *def_cfg;

    /* 初始化PWM输出服务层 */
    sv_server_pwm_out_init();

    /* 通道0: 背光 PWM (PB04 / GPTIM4_CH1) */
    def_cfg = sv_server_pwm_out_get_default_cfg(s_app_pwm_channel_map[APP_PWM_OUT_LIGHT]);
    if (def_cfg == NULL) {
        SV_LOG_INFO("APP PWM: 背光通道无默认配置");
    } else {
        rtn = sv_server_pwm_out_channel_init(def_cfg);
        if (rtn != SV_PWM_OK) {
            SV_LOG_INFO("APP PWM: 背光通道初始化失败: %d", rtn);
        }
    }
    /* 配置完成后统一启动所有已初始化通道 */
    rtn = sv_server_pwm_out_start();
    if (rtn != SV_PWM_OK) {
        SV_LOG_INFO("APP PWM启动失败: %d", rtn);
        return;
    }
}


/**
 * @brief 直接调用原厂 HAL 控制 PB_00 (GPTIM3_CH1) 输出 100Hz/50% PWM
 * @details 参考官方例程 example/hal_example/src/example/example_pwm.c
 *          完全绕开自研 server/bsp/hal 三层, 直接用 bf0 HAL 接口:
 *          定时器实例 hwp_gptim3, 通道 GPT_CHANNEL_1, 引脚 PAD_PB00 复用 GPTIM3_CH1
 */
void app_pwm_pb00_raw_output(void)
{
    GPT_HandleTypeDef htim = {0};
    GPT_ClockConfigTypeDef clock_config = {0};
    GPT_OC_InitTypeDef oc_config = {0};

    const sv_uint32_t freq_hz = 100;   /* 100Hz */
    const sv_uint16_t duty    = 50;    /* 50% */

    sv_uint32_t period_ns;
    sv_uint32_t clk_mhz;
    sv_uint32_t max_period;
    sv_uint32_t period_ticks;
    sv_uint32_t psc;
    sv_uint32_t period;
    sv_uint32_t pulse;

    /* 1. 填 HAL 句柄 */
    htim.Instance     = hwp_gptim3;
    htim.core         = CORE_ID_LCPU;   /* GPTIM3 属于 LCPU 外设 */
    htim.Channel      = GPT_CHANNEL_1;
    htim.Init.Prescaler     = 0;
    htim.Init.CounterMode   = GPT_COUNTERMODE_UP;
    htim.Init.Period        = 0;

    /* 2. Base 初始化 (原厂 HAL 内部按 Instance 自动使能 GPTIM3 时钟) */
    if (HAL_GPT_Base_Init(&htim) != HAL_OK) {
        SV_LOG_INFO("[APP PWM raw] Base_Init failed");
        return;
    }

    /* 3. 时钟源配置 */
    clock_config.ClockSource = GPT_CLOCKSOURCE_INTERNAL;
    if (HAL_GPT_ConfigClockSource(&htim, &clock_config) != HAL_OK) {
        SV_LOG_INFO("[APP PWM raw] ConfigClockSource failed");
        return;
    }

    /* 4. PWM 模式初始化 */
    if (HAL_GPT_PWM_Init(&htim) != HAL_OK) {
        SV_LOG_INFO("[APP PWM raw] PWM_Init failed");
        return;
    }

    /* 5. 通道配置 (PWM1 模式, 高有效) */
    oc_config.OCMode     = GPT_OCMODE_PWM1;
    oc_config.Pulse      = 0;
    oc_config.OCPolarity = GPT_OCPOLARITY_HIGH;
    oc_config.OCFastMode = GPT_OCFAST_DISABLE;
    if (HAL_GPT_PWM_ConfigChannel(&htim, &oc_config, GPT_CHANNEL_1) != HAL_OK) {
        SV_LOG_INFO("[APP PWM raw] ConfigChannel failed");
        return;
    }

    /* 6. 使能更新请求源 */
    __HAL_GPT_URS_ENABLE(&htim);

    /* 7. 计算周期/占空比 (参考官方例程 pwm_set 的换算逻辑) */
    period_ns = 1000000000UL / freq_hz;               /* 周期(ns) */
    clk_mhz   = HAL_RCC_GetPCLKFreq(htim.core, 1) / 1000000UL;
    max_period = IS_GPT_ADVANCED_INSTANCE(htim.Instance) ? 0xFFFFFFFFUL : 0xFFFFUL;

    period_ticks = (sv_uint32_t)((sv_uint64_t)period_ns * clk_mhz / 1000UL);
    psc          = period_ticks / max_period + 1;
    period       = period_ticks / psc;
    if (period < 3) {
        period = 3;
    }
    __HAL_GPT_SET_PRESCALER(&htim, psc - 1);
    __HAL_GPT_SET_AUTORELOAD(&htim, period - 1);

    pulse = (sv_uint32_t)((sv_uint64_t)period_ns * duty * clk_mhz / psc / 100UL / 1000UL);
    if (pulse < 2) {
        pulse = 2;
    } else if (pulse > period) {
        pulse = period;
    }
    __HAL_GPT_SET_COMPARE(&htim, GPT_CHANNEL_1, pulse - 1);

    /* 8. 触发更新事件, 重载 PSC/ARR 影子寄存器 */
    HAL_GPT_GenerateEvent(&htim, GPT_EVENTSOURCE_UPDATE);

    /* 9. 引脚复用: PAD_PB00 → GPTIM3_CH1 (定时器复用, cpu_ch=1) */
    HAL_PIN_Set(PAD_PB00, GPTIM3_CH1, PIN_NOPULL, 1);

    /* 10. 启动 PWM */
    HAL_GPT_PWM_Start(&htim, GPT_CHANNEL_1);
    SV_LOG_INFO("[APP PWM raw] PB_00 PWM start OK: freq=%uHz, duty=%u%%, psc=%u, period=%u, pulse=%u",
                (unsigned)freq_hz, (unsigned)duty, (unsigned)psc,
                (unsigned)period, (unsigned)pulse);

    uint32_t clk_en;
    clk_en    = (hwp_lpsys_rcc->ENR1 & LPSYS_RCC_ENR1_GPTIM3) ? 1U : 0U;
    /* 重新使能时钟以恢复 PWM 输出 */
    if (clk_en == 0U)
    {
        HAL_RCC_EnableModule(RCC_MOD_GPTIM3);
        clk_en = (hwp_lpsys_rcc->ENR1 & LPSYS_RCC_ENR1_GPTIM3) ? 1U : 0U;
        SV_LOG_INFO("[APP PWM] GPTIM3 clock was OFF, re-enabled (CLK=%d)", (int)clk_en);
    }
}

/**
 * @brief 直接调用原厂 HAL 控制 PA51 (GPTIM1_CH2) 输出 100Hz/50% PWM
 * @details 参考官方例程 example_pwm.c, 绕开自研 server/bsp/hal 三层,
 *          直接用 bf0 HAL 接口操作 hwp_gptim1 + PAD_PA51。
 *          定时器实例 hwp_gptim1, 通道 GPT_CHANNEL_2, 引脚 PAD_PA51 复用 GPTIM1_CH2。
 */
void app_pwm_pa51_raw_output(void)
{
    GPT_HandleTypeDef htim = {0};
    GPT_ClockConfigTypeDef clock_config = {0};
    GPT_OC_InitTypeDef oc_config = {0};

    const sv_uint32_t freq_hz = 100;   /* 100Hz */
    const sv_uint16_t duty    = 50;    /* 50% */

    sv_uint32_t period_ns;
    sv_uint32_t clk_mhz;
    sv_uint32_t max_period;
    sv_uint32_t period_ticks;
    sv_uint32_t psc;
    sv_uint32_t period;
    sv_uint32_t pulse;

    /* 1. 填 HAL 句柄 */
    htim.Instance     = hwp_gptim1;
    htim.core         = CORE_ID_HCPU;
    htim.Channel      = GPT_CHANNEL_2;
    htim.Init.Prescaler     = 0;
    htim.Init.CounterMode   = GPT_COUNTERMODE_UP;
    htim.Init.Period        = 0;

    /* 2. Base 初始化 (原厂 HAL 内部按 Instance 自动使能 GPTIM1 时钟) */
    if (HAL_GPT_Base_Init(&htim) != HAL_OK) {
        SV_LOG_INFO("[APP PWM PA51] Base_Init failed");
        return;
    }

    /* 3. 时钟源配置 */
    clock_config.ClockSource = GPT_CLOCKSOURCE_INTERNAL;
    if (HAL_GPT_ConfigClockSource(&htim, &clock_config) != HAL_OK) {
        SV_LOG_INFO("[APP PWM PA51] ConfigClockSource failed");
        return;
    }

    /* 4. PWM 模式初始化 */
    if (HAL_GPT_PWM_Init(&htim) != HAL_OK) {
        SV_LOG_INFO("[APP PWM PA51] PWM_Init failed");
        return;
    }

    /* 5. 通道配置 (PWM1 模式, 高有效) */
    oc_config.OCMode     = GPT_OCMODE_PWM1;
    oc_config.Pulse      = 0;
    oc_config.OCPolarity = GPT_OCPOLARITY_HIGH;
    oc_config.OCFastMode = GPT_OCFAST_DISABLE;
    if (HAL_GPT_PWM_ConfigChannel(&htim, &oc_config, GPT_CHANNEL_2) != HAL_OK) {
        SV_LOG_INFO("[APP PWM PA51] ConfigChannel failed");
        return;
    }

    /* 6. 使能更新请求源 */
    __HAL_GPT_URS_ENABLE(&htim);

    /* 7. 计算周期/占空比 */
    period_ns  = 1000000000UL / freq_hz;               /* 周期(ns) */
    clk_mhz    = HAL_RCC_GetPCLKFreq(htim.core, 1) / 1000000UL;
    max_period = IS_GPT_ADVANCED_INSTANCE(htim.Instance) ? 0xFFFFFFFFUL : 0xFFFFUL;

    period_ticks = (sv_uint32_t)((sv_uint64_t)period_ns * clk_mhz / 1000UL);
    psc          = period_ticks / max_period + 1;
    period       = period_ticks / psc;
    if (period < 3) {
        period = 3;
    }
    __HAL_GPT_SET_PRESCALER(&htim, psc - 1);
    __HAL_GPT_SET_AUTORELOAD(&htim, period - 1);

    pulse = (sv_uint32_t)((sv_uint64_t)period_ns * duty * clk_mhz / psc / 100UL / 1000UL);
    if (pulse < 2) {
        pulse = 2;
    } else if (pulse > period) {
        pulse = period;
    }
    __HAL_GPT_SET_COMPARE(&htim, GPT_CHANNEL_2, pulse - 1);

    /* 8. 触发更新事件, 重载 PSC/ARR 影子寄存器 */
    HAL_GPT_GenerateEvent(&htim, GPT_EVENTSOURCE_UPDATE);

    /* 9. 引脚复用: PAD_PA51 → GPTIM1_CH2 (PA组, cpu_ch=1) */
    HAL_PIN_Set(PAD_PA51, GPTIM1_CH2, PIN_NOPULL, 1);

    /* 10. 启动 PWM */
    HAL_GPT_PWM_Start(&htim, GPT_CHANNEL_2);

    SV_LOG_INFO("[APP PWM PA51] PA51 PWM start OK: freq=%uHz, duty=%u%%, psc=%u, period=%u, pulse=%u",
                (unsigned)freq_hz, (unsigned)duty, (unsigned)psc,
                (unsigned)period, (unsigned)pulse);
}

/**
 * @brief PWM占空比扫描测试（10%步进）
 * @details 占空比每次变化10%，在0%~100%之间往复扫描，直接调用server层接口
 */
static void app_pwm_test_sweep(void)
{
    /* 每次步进10% */
    s_test_duty += s_test_dir * 10;

    /* 到达100%时反向递减 */
    if (s_test_duty >= 100) {
        s_test_duty = 100;
        s_test_dir = -1;
    }
    /* 到达0%时反向递增 */
    else if (s_test_duty == 0) {
        s_test_dir = 1;
    }

    /* 直接调用server层设置占空比 */
    sv_server_pwm_out_set_duty(s_app_pwm_channel_map[APP_PWM_OUT_LIGHT],  s_test_duty);
   // sv_server_pwm_out_set_duty(s_app_pwm_channel_map[APP_PWM_OUT_BUZZER],  s_test_duty);
}

/* ======================================================================
 * PWM 独立线程实现
 * ====================================================================== */

/** PWM 线程周期 (ms) */
#define APP_PWM_THREAD_PERIOD_MS  1000

/**
 * @brief PWM 独立线程入口函数
 * @details 循环执行占空比扫描测试 (初始化由 app_pwm_init 完成)
 */
static void app_pwm_thread_entry(void *parameter)
{
    (void)parameter;

    /* 进入控制循环 */
    while (1) {
        //app_pwm_test_sweep();
        sv_os_delay_ms(APP_PWM_THREAD_PERIOD_MS);
    }
}

/**
 * @brief 初始化 PWM 模块
 * @details 初始化 PWM 硬件 + 创建 PWM 线程
 *          (参考 app_pulse_in_init 的简化写法, 一个 init 完成全部初始化)
 */
void app_pwm_init(void)
{
    /* 1. 初始化 PWM 硬件 (server 层 + 配置通道 + 启动 + 注册事件回调) */
    app_pwm_out_init();

    /* 2. 创建 PWM 线程 */
    sv_thread_t thread = sv_thread_create(&(sv_thread_cfg_t){
        .name       = "pwm_thread",
        .entry      = app_pwm_thread_entry,
        .arg        = SV_OS_NULL,
        .stack_size = SV_PWM_THREAD_STACK_SIZE,
        .priority   = SV_PWM_THREAD_PRIORITY
    });

    if (thread.handle != SV_OS_NULL) {
        sv_thread_startup(thread);
        SV_LOG_INFO("PWM thread created and started");
    } else {
        SV_LOG_INFO("Failed to create PWM thread");
    }
}
