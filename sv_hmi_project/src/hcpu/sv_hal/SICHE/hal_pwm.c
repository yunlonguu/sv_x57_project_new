/**
 * @file hal_pwm.c
 * @brief PWM硬件抽象层实现 (SF32LB58X, 基于 bf0 HAL GPT/ATIM)
 * @date 2026-04-02
 */

#include "hal_pwm.h"
#include "sv_bsp_common_cfg.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "bf0_hal.h"
#include "bf0_hal_rcc.h"
#include "bf0_hal_tim.h"

/* 资源表依赖 GPTIM3/4/5 (58x 专有), 57x 只有 GPTIM1/2, 走 #else 空壳 */
#if defined(SV_BSP_SOC_SF32LB58X)

/* 内部配置宏定义 */
#define HAL_PWM_MIN_FREQUENCY       1       /* 最小频率(Hz) */
#define HAL_PWM_MAX_FREQUENCY       1000000 /* 最大频率(Hz) - 1MHz */
#define HAL_PWM_MAX_DUTY_CYCLE      10000   /* 最大占空比(100.00%) */
#define HAL_PWM_DUTY_TO_INTERNAL(x) ((x) * 100)  /* 外部值(0-100) → 内部值(0-10000) */
#define HAL_PWM_MIN_PERIOD_TICKS    3       /* ARR 最小计数值 */
#define HAL_PWM_MIN_PULSE_TICKS     2       /* CCR 最小计数值 */

/* 通过 gpio_pin 区分定时器所属 CPU 域, 而非定时器 ID (参考 hal_pulse_in.c) */
#define HAL_PWM_PIN_IS_PB(pin)      ((pin) >= 96U)
#define HAL_PWM_PIN_CORE_ID(pin)    (HAL_PWM_PIN_IS_PB(pin) ? CORE_ID_LCPU : CORE_ID_HCPU)

/* ======================================================================
 * 思澈 SF32LB58X 平台实现 - 基于 bf0 HAL GPT/ATIM
 * ====================================================================== */

/* 每定时器 4 通道, 共 7 个定时器(gptim1~5 + atim1~2) */
#define HAL_PWM_TIMER_MAX           7

/* ======================================================================
 * 内部类型定义
 * ====================================================================== */
typedef struct sv_hal_pwm_resource {
    sv_gpio_alternate_func_t gpio_func;   /* GPIO复用功能 (BSP已配置, 参考/日志用) */
    GPT_TypeDef             *instance;    /* 定时器实例 hwp_gptimX / hwp_atimX */
    uint32_t                 gpt_channel; /* GPT_CHANNEL_1..4 */
    sv_uint32_t              clock_id;    /* 定时器时钟 (RCC_MOD_GPTIMx / RCC_MOD_ATIMx) */
    GPT_HandleTypeDef        handle;      /* HAL句柄 (Base_Init/PWM_Init 填充) */
    uint32_t                 period_ns;   /* 当前周期(ns) */
    uint16_t                 duty_cycle;  /* 当前占空比(0-10000) */
    sv_pwm_polarity_t        polarity;    /* 当前输出极性 */
    sv_uint8_t               logical_ch;  /* 对应的逻辑通道号 (init时填入) */
    sv_bool_t                inited;      /* 是否已初始化 */
} sv_hal_pwm_resource_t;

/* 每定时器 Base_Init 守卫 (索引 = physical_ch / 4) */
static sv_bool_t s_pwm_timer_base_inited[HAL_PWM_TIMER_MAX] = { SV_FALSE };

/* ======================================================================
 * PWM硬件资源表 (按 physical_ch 顺序 0~27, O(1)下标索引)
 * 7个定时器(GPTMR1~5 + ATMR1~2) × 每个4通道(COMP_1~4)
 * 思澈平台 GPIO AF 复用无 COMP_0, 首通道为 COMP_1
 * ====================================================================== */
static sv_hal_pwm_resource_t s_pwm_resource[SV_HAL_PWM_RESOURCE_MAX] = {
    /* physical_ch 0-3:  GPTMR1 → hwp_gptim1 */
    { .gpio_func = SV_GPIO_AF_GPTMR1_COMP_1, .instance = hwp_gptim1, .gpt_channel = GPT_CHANNEL_1, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM1 },
    { .gpio_func = SV_GPIO_AF_GPTMR1_COMP_2, .instance = hwp_gptim1, .gpt_channel = GPT_CHANNEL_2, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM1 },
    { .gpio_func = SV_GPIO_AF_GPTMR1_COMP_3, .instance = hwp_gptim1, .gpt_channel = GPT_CHANNEL_3, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM1 },
    { .gpio_func = SV_GPIO_AF_GPTMR1_COMP_4, .instance = hwp_gptim1, .gpt_channel = GPT_CHANNEL_4, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM1 },
    /* physical_ch 4-7:  GPTMR2 → hwp_gptim2 */
    { .gpio_func = SV_GPIO_AF_GPTMR2_COMP_1, .instance = hwp_gptim2, .gpt_channel = GPT_CHANNEL_1, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM2 },
    { .gpio_func = SV_GPIO_AF_GPTMR2_COMP_2, .instance = hwp_gptim2, .gpt_channel = GPT_CHANNEL_2, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM2 },
    { .gpio_func = SV_GPIO_AF_GPTMR2_COMP_3, .instance = hwp_gptim2, .gpt_channel = GPT_CHANNEL_3, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM2 },
    { .gpio_func = SV_GPIO_AF_GPTMR2_COMP_4, .instance = hwp_gptim2, .gpt_channel = GPT_CHANNEL_4, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM2 },
    /* physical_ch 8-11:  GPTMR3 → hwp_gptim3 */
    { .gpio_func = SV_GPIO_AF_GPTMR3_COMP_1, .instance = hwp_gptim3, .gpt_channel = GPT_CHANNEL_1, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM3 },
    { .gpio_func = SV_GPIO_AF_GPTMR3_COMP_2, .instance = hwp_gptim3, .gpt_channel = GPT_CHANNEL_2, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM3 },
    { .gpio_func = SV_GPIO_AF_GPTMR3_COMP_3, .instance = hwp_gptim3, .gpt_channel = GPT_CHANNEL_3, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM3 },
    { .gpio_func = SV_GPIO_AF_GPTMR3_COMP_4, .instance = hwp_gptim3, .gpt_channel = GPT_CHANNEL_4, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM3 },
    /* physical_ch 12-15: GPTMR4 → hwp_gptim4 */
    { .gpio_func = SV_GPIO_AF_GPTMR4_COMP_1, .instance = hwp_gptim4, .gpt_channel = GPT_CHANNEL_1, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM4 },
    { .gpio_func = SV_GPIO_AF_GPTMR4_COMP_2, .instance = hwp_gptim4, .gpt_channel = GPT_CHANNEL_2, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM4 },
    { .gpio_func = SV_GPIO_AF_GPTMR4_COMP_3, .instance = hwp_gptim4, .gpt_channel = GPT_CHANNEL_3, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM4 },
    { .gpio_func = SV_GPIO_AF_GPTMR4_COMP_4, .instance = hwp_gptim4, .gpt_channel = GPT_CHANNEL_4, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM4 },
    /* physical_ch 16-19: GPTMR5 → hwp_gptim5 */
    { .gpio_func = SV_GPIO_AF_GPTMR5_COMP_1, .instance = hwp_gptim5, .gpt_channel = GPT_CHANNEL_1, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM5 },
    { .gpio_func = SV_GPIO_AF_GPTMR5_COMP_2, .instance = hwp_gptim5, .gpt_channel = GPT_CHANNEL_2, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM5 },
    { .gpio_func = SV_GPIO_AF_GPTMR5_COMP_3, .instance = hwp_gptim5, .gpt_channel = GPT_CHANNEL_3, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM5 },
    { .gpio_func = SV_GPIO_AF_GPTMR5_COMP_4, .instance = hwp_gptim5, .gpt_channel = GPT_CHANNEL_4, .clock_id = (sv_uint32_t)RCC_MOD_GPTIM5 },
    /* physical_ch 20-23: ATMR1 → hwp_atim1 */
    { .gpio_func = SV_GPIO_AF_ATMR1_COMP_1, .instance = (GPT_TypeDef *)hwp_atim1, .gpt_channel = GPT_CHANNEL_1, .clock_id = (sv_uint32_t)RCC_MOD_ATIM1 },
    { .gpio_func = SV_GPIO_AF_ATMR1_COMP_2, .instance = (GPT_TypeDef *)hwp_atim1, .gpt_channel = GPT_CHANNEL_2, .clock_id = (sv_uint32_t)RCC_MOD_ATIM1 },
    { .gpio_func = SV_GPIO_AF_ATMR1_COMP_3, .instance = (GPT_TypeDef *)hwp_atim1, .gpt_channel = GPT_CHANNEL_3, .clock_id = (sv_uint32_t)RCC_MOD_ATIM1 },
    { .gpio_func = SV_GPIO_AF_ATMR1_COMP_4, .instance = (GPT_TypeDef *)hwp_atim1, .gpt_channel = GPT_CHANNEL_4, .clock_id = (sv_uint32_t)RCC_MOD_ATIM1 },
    /* physical_ch 24-27: ATMR2 → hwp_atim2 */
    { .gpio_func = SV_GPIO_AF_ATMR2_COMP_1, .instance = (GPT_TypeDef *)hwp_atim2, .gpt_channel = GPT_CHANNEL_1, .clock_id = (sv_uint32_t)RCC_MOD_ATIM2 },
    { .gpio_func = SV_GPIO_AF_ATMR2_COMP_2, .instance = (GPT_TypeDef *)hwp_atim2, .gpt_channel = GPT_CHANNEL_2, .clock_id = (sv_uint32_t)RCC_MOD_ATIM2 },
    { .gpio_func = SV_GPIO_AF_ATMR2_COMP_3, .instance = (GPT_TypeDef *)hwp_atim2, .gpt_channel = GPT_CHANNEL_3, .clock_id = (sv_uint32_t)RCC_MOD_ATIM2 },
    { .gpio_func = SV_GPIO_AF_ATMR2_COMP_4, .instance = (GPT_TypeDef *)hwp_atim2, .gpt_channel = GPT_CHANNEL_4, .clock_id = (sv_uint32_t)RCC_MOD_ATIM2 },
};

/* ======================================================================
 * 内部辅助函数
 * ====================================================================== */

/* 周期性/占空比换算: ns → 定时器计数值(psc/ARR/CCR) */
static void hal_pwm_apply_timing(sv_hal_pwm_resource_t *res,
                                 uint32_t period_ns,
                                 uint16_t duty_internal)
{
    GPT_HandleTypeDef *htim = &res->handle;
    uint32_t clk_mhz = HAL_RCC_GetPCLKFreq(htim->core, 1) / 1000000UL;
    uint32_t max_period = IS_GPT_ADVANCED_INSTANCE(htim->Instance)
                          ? 0xFFFFFFFFUL : 0xFFFFUL;
    uint64_t period_ticks = (uint64_t)period_ns * clk_mhz / 1000ULL;
    uint32_t psc = (uint32_t)(period_ticks / max_period) + 1;
    uint32_t period = (uint32_t)(period_ticks / psc);
    if (period < HAL_PWM_MIN_PERIOD_TICKS) {
        period = HAL_PWM_MIN_PERIOD_TICKS;
    }

    __HAL_GPT_SET_PRESCALER(htim, psc - 1);
    __HAL_GPT_SET_AUTORELOAD(htim, period - 1);

    uint32_t pulse_ns = (uint32_t)((uint64_t)period_ns * duty_internal
                                    / HAL_PWM_MAX_DUTY_CYCLE);
    uint64_t pulse_ticks = (uint64_t)pulse_ns * clk_mhz / psc / 1000ULL;
    uint32_t pulse = (uint32_t)pulse_ticks;
    if (pulse < HAL_PWM_MIN_PULSE_TICKS) {
        pulse = HAL_PWM_MIN_PULSE_TICKS;
    } else if (pulse > period) {
        pulse = period;
    }
    __HAL_GPT_SET_COMPARE(htim, res->gpt_channel, pulse - 1);

    /* 触发更新事件, 重载 PSC/ARR 影子寄存器 */
    HAL_GPT_GenerateEvent(htim, GPT_EVENTSOURCE_UPDATE);

    res->period_ns  = period_ns;
    res->duty_cycle = duty_internal;
}

/* ======================================================================
 * 公共函数实现
 * ====================================================================== */

/**
 * @brief 初始化PWM模块
 * @retval SV_PWM_OK 成功
 * @details 复位模块内部软件状态(各通道运行字段 + 定时器Base初始化守卫),
 *          应在通道初始化前调用一次;
 *          定时器时钟/Base 配置由 hal_pwm_channel_init 按通道完成
 */
sv_pwm_err_t hal_pwm_init(void)
{
    sv_uint8_t i;

    /* 复位通道运行状态 (定时器时钟/Base 按需在通道初始化时配置) */
    for (i = 0U; i < SV_HAL_PWM_RESOURCE_MAX; i++) {
        s_pwm_resource[i].period_ns  = 0U;
        s_pwm_resource[i].duty_cycle = 0U;
        s_pwm_resource[i].logical_ch = 0U;
        s_pwm_resource[i].inited     = SV_FALSE;
    }

    /* 复位定时器Base守卫, 使通道初始化时重新执行 Base/Clock/PWM_Init */
    for (i = 0U; i < HAL_PWM_TIMER_MAX; i++) {
        s_pwm_timer_base_inited[i] = SV_FALSE;
    }

    SV_LOG_INFO("[HAL PWM] module init OK, channel_max=%d, timer_max=%d",
                SV_HAL_PWM_CHANNEL_MAX, HAL_PWM_TIMER_MAX);
    return SV_PWM_OK;
}

/**
 * @brief 配置并使能单个PWM通道（思澈平台）
 * @param[in] cfg PWM通道配置参数指针 (内含 logical_channel + physical_ch)
 * @retval SV_PWM_OK 成功
 * @retval SV_PWM_ERROR_PARAM 参数错误
 * @retval SV_PWM_ERROR 定时器Base/时钟源/通道配置失败
 * @retval SV_PWM_ERROR_FREQUENCY 频率为0
 */
sv_pwm_err_t hal_pwm_channel_init(const sv_hal_pwm_config_t *cfg)
{
    sv_hal_pwm_resource_t *res;
    uint8_t timer_idx;
    GPT_ClockConfigTypeDef clock_config = {0};
    GPT_OC_InitTypeDef oc_config = {0};

    if (cfg == NULL || cfg->physical_ch >= SV_PWM_PHYSICAL_CH_MAX) {
        SV_LOG_INFO("[HAL PWM] channel init failed: cfg=%p, physical_ch=%d (max=%d)",
                    (void *)cfg, (int)cfg->physical_ch, SV_PWM_PHYSICAL_CH_MAX);
        return SV_PWM_ERROR_PARAM;
    }

    res = &s_pwm_resource[cfg->physical_ch];
    timer_idx = (uint8_t)(cfg->physical_ch / 4);

    /* 1. 填 HAL 句柄 */
    res->handle.Instance     = res->instance;
    res->handle.core         = HAL_PWM_PIN_CORE_ID(cfg->gpio_pin);
    res->handle.Channel      = res->gpt_channel;
    res->handle.Init.Prescaler   = 0;
    res->handle.Init.CounterMode = GPT_COUNTERMODE_UP;
    res->handle.Init.Period      = 0;

    /* 2. 每定时器只做一次 Base/Clock/PWM 初始化 */
    if (!s_pwm_timer_base_inited[timer_idx]) {
        /* 自由定时器时钟被 drv_common.c 默认关闭, 必须手动开启,
         * 否则定时器不计数, PWM 输出停留在空闲态 (表现为不可控/固定高电平)。
         * 参考 hal_pulse_in.c 的做法。 */
        HAL_RCC_EnableModule((RCC_MODULE_TYPE)res->clock_id);

        if (HAL_GPT_Base_Init(&res->handle) != HAL_OK) {
            SV_LOG_INFO("[HAL PWM] Base_Init failed physical_ch=%d",
                        (int)cfg->physical_ch);
            return SV_PWM_ERROR;
        }
        clock_config.ClockSource = GPT_CLOCKSOURCE_INTERNAL;
        if (HAL_GPT_ConfigClockSource(&res->handle, &clock_config) != HAL_OK) {
            SV_LOG_INFO("[HAL PWM] ConfigClockSource failed physical_ch=%d",
                        (int)cfg->physical_ch);
            return SV_PWM_ERROR;
        }
        if (HAL_GPT_PWM_Init(&res->handle) != HAL_OK) {
            SV_LOG_INFO("[HAL PWM] PWM_Init failed physical_ch=%d",
                        (int)cfg->physical_ch);
            return SV_PWM_ERROR;
        }
        s_pwm_timer_base_inited[timer_idx] = SV_TRUE;
    }

    /* 3. 频率校验 */
    if (cfg->frequency_hz == 0) {
        SV_LOG_INFO("[HAL PWM] frequency is 0");
        return SV_PWM_ERROR_FREQUENCY;
    }

    /* 4. 通道配置 (带极性映射) */
    oc_config.OCMode     = GPT_OCMODE_PWM1;
    oc_config.Pulse      = 0;
    oc_config.OCPolarity = (cfg->polarity == SV_PWM_POLARITY_INVERTED)
                           ? GPT_OCPOLARITY_LOW : GPT_OCPOLARITY_HIGH;
    oc_config.OCFastMode = GPT_OCFAST_DISABLE;
    if (HAL_GPT_PWM_ConfigChannel(&res->handle, &oc_config, res->gpt_channel) != HAL_OK) {
        SV_LOG_INFO("[HAL PWM] ConfigChannel failed physical_ch=%d",
                    (int)cfg->physical_ch);
        return SV_PWM_ERROR;
    }

    /* 5. 填充运行时字段 */
    res->logical_ch = cfg->logical_channel;
    res->polarity   = cfg->polarity;

    /* 6. 应用周期 + 占空比 (不启动，由 hal_pwm_start 显式启动) */
    hal_pwm_apply_timing(res, 1000000000UL / cfg->frequency_hz,
                         HAL_PWM_DUTY_TO_INTERNAL(cfg->duty_cycle));

    res->inited = SV_TRUE;

    SV_LOG_INFO("[HAL PWM] ch=%d init OK, freq=%uHz, duty=%u, polarity=%d",
                (int)cfg->physical_ch, cfg->frequency_hz,
                cfg->duty_cycle, (int)cfg->polarity);

    return SV_PWM_OK;
}

/**
 * @brief 反初始化PWM模块
 * @param[in] physical_ch 统一物理通道号 (0~27)
 * @retval 0 成功
 * @retval -1 参数错误
 * @details O(1)直接索引资源表, 停止PWM输出并清除状态
 */
sv_pwm_err_t hal_pwm_deinit(sv_uint8_t physical_ch)
{
    sv_hal_pwm_resource_t *res;

    if (physical_ch >= SV_PWM_PHYSICAL_CH_MAX) {
        return SV_PWM_ERROR_PARAM;
    }

    res = &s_pwm_resource[physical_ch];

    if (!res->inited) {
        return SV_PWM_OK;
    }

    HAL_GPT_PWM_Stop(&res->handle, res->gpt_channel);

    res->period_ns  = 0;
    res->duty_cycle = 0;
    res->inited     = SV_FALSE;

    return SV_PWM_OK;
}

/**
 * @brief 设置PWM输出频率
 * @param[in] physical_ch 统一物理通道号 (0~27)
 * @param[in] freq 目标频率(Hz)
 * @details O(1)直接索引资源表, 更新频率的同时按当前占空比重新计算脉宽
 */
sv_pwm_err_t hal_pwm_out_set_frequency(sv_uint8_t physical_ch, sv_uint32_t freq)
{
    sv_hal_pwm_resource_t *res;

    if (physical_ch >= SV_PWM_PHYSICAL_CH_MAX) {
        return SV_PWM_ERROR_PARAM;
    }

    res = &s_pwm_resource[physical_ch];

    if (!res->inited) {
        return SV_PWM_ERROR_PARAM;
    }

    if (freq == 0) {
        return SV_PWM_ERROR_FREQUENCY;
    }

    hal_pwm_apply_timing(res, 1000000000UL / freq, res->duty_cycle);

    return SV_PWM_OK;
}

/**
 * @brief 设置PWM输出占空比
 * @param[in] physical_ch 统一物理通道号 (0~27)
 * @param[in] duty 占空比(0-100, 表示0%-100%)
 * @details O(1)直接索引资源表
 */
sv_pwm_err_t hal_pwm_out_set_duty(sv_uint8_t physical_ch, sv_uint16_t duty)
{
    sv_hal_pwm_resource_t *res;

    if (physical_ch >= SV_PWM_PHYSICAL_CH_MAX) {
        SV_LOG_INFO("[HAL PWM] hal_pwm_out_set_duty: physical_ch=%d invalid", physical_ch);
        return SV_PWM_ERROR_PARAM;
    }

    res = &s_pwm_resource[physical_ch];

    if (!res->inited) {
        SV_LOG_INFO("[HAL PWM] hal_pwm_out_set_duty: physical_ch=%d not init", physical_ch);
        return SV_PWM_ERROR_PARAM;
    }

    /* 外部0-100 → 内部0-10000 */
    duty = HAL_PWM_DUTY_TO_INTERNAL(duty);

    /* 边界保护 */
    if (duty > HAL_PWM_MAX_DUTY_CYCLE) {
        duty = HAL_PWM_MAX_DUTY_CYCLE;
    }

    res->duty_cycle = (uint16_t)duty;
    hal_pwm_apply_timing(res, res->period_ns, res->duty_cycle);

    return SV_PWM_OK;
}

/**
 * @brief 启动PWM输出
 * @param[in] physical_ch 统一物理通道号 (0~27)
 * @details O(1)直接索引资源表, 未初始化时静默返回
 */
sv_pwm_err_t hal_pwm_start(sv_uint8_t physical_ch)
{
    sv_hal_pwm_resource_t *res;

    if (physical_ch >= SV_PWM_PHYSICAL_CH_MAX) {
        return SV_PWM_ERROR_PARAM;
    }

    res = &s_pwm_resource[physical_ch];

    if (!res->inited) {
        return SV_PWM_ERROR_PARAM;
    }

    HAL_GPT_PWM_Start(&res->handle, res->gpt_channel);

    SV_LOG_INFO("[HAL PWM] start: timer=%d, ch=%d (physical_ch=%d)",
                (int)(physical_ch / 4), (int)(physical_ch % 4 + 1),
                (int)physical_ch);

    return SV_PWM_OK;
}

/**
 * @brief 停止PWM输出
 * @param[in] physical_ch 统一物理通道号 (0~27)
 * @details O(1)直接索引资源表, 未初始化时静默返回
 */
sv_pwm_err_t hal_pwm_stop(sv_uint8_t physical_ch)
{
    sv_hal_pwm_resource_t *res;

    if (physical_ch >= SV_PWM_PHYSICAL_CH_MAX) {
        return SV_PWM_ERROR_PARAM;
    }

    res = &s_pwm_resource[physical_ch];

    if (!res->inited) {
        return SV_PWM_ERROR_PARAM;
    }

    HAL_GPT_PWM_Stop(&res->handle, res->gpt_channel);

    return SV_PWM_OK;
}

#else  /* SV_BSP_SOC_SF32LB57X: GPTIM3/4/5 不存在, PWM 未启用 */

#include "hal_pwm.h"
sv_pwm_err_t hal_pwm_init(void) { return SV_PWM_OK; }
sv_pwm_err_t hal_pwm_channel_init(const sv_hal_pwm_config_t *cfg) { (void)cfg; return SV_PWM_OK; }
sv_pwm_err_t hal_pwm_deinit(sv_uint8_t physical_ch) { (void)physical_ch; return SV_PWM_OK; }
sv_pwm_err_t hal_pwm_out_set_frequency(sv_uint8_t physical_ch, sv_uint32_t freq)
{ (void)physical_ch; (void)freq; return SV_PWM_OK; }
sv_pwm_err_t hal_pwm_out_set_duty(sv_uint8_t physical_ch, sv_uint16_t duty)
{ (void)physical_ch; (void)duty; return SV_PWM_OK; }
sv_pwm_err_t hal_pwm_start(sv_uint8_t physical_ch) { (void)physical_ch; return SV_PWM_OK; }
sv_pwm_err_t hal_pwm_stop(sv_uint8_t physical_ch) { (void)physical_ch; return SV_PWM_OK; }

#endif /* SV_BSP_SOC_SF32LB58X */
