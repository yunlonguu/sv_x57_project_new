/**
 * @file hal_sleep.c
 * @brief 休眠硬件抽象层实现
 * @date 2026-08-24
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "hal_sleep.h"
#include "common_gpio.h"

#include "common_log.h"

/* 低功耗/唤醒源所需头文件 (注意 bf0_hal.h 需先于 bf0_pm.h) */
#include "bf0_hal.h"
#include "bf0_hal_pmu.h"
#include "bf0_pin_const.h"
#include "system_bf0_ap.h"

#include <rtthread.h>
#include <rthw.h>

/* 57x 无 PA69/AON_PIN_MODE_DOUBLE_EDGE/RTC->PAWKUP 等 58x 低功耗资源,
   本阶段休眠功能不启用, 提供空壳保持链接 */
#if defined(SV_BSP_SOC_SF32LB58X)
#include <rtdevice.h>
#include <drivers/pm.h>

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief PA 组对应的 cpu_ch (SF32LB58X: PA→cpu_ch=1) */
#define HAL_SLEEP_CPU_CH_PA         (1)
/** @brief PB 组对应的 cpu_ch (SF32LB58X: PB→cpu_ch=0) */
#define HAL_SLEEP_CPU_CH_PB         (0)

/**
 * @brief 根据物理引脚号计算 CPU 域 (cpu_ch)
 * @param pin RT-Thread pin 号 (PB=96+引脚号, PA=引脚号)
 * @return PA→HAL_SLEEP_CPU_CH_PA(1), PB→HAL_SLEEP_CPU_CH_PB(0)
 */
#define HAL_SLEEP_GET_CPU_CH(pin) \
    (((pin) >= SV_SLEEP_PB_PIN_BASE) ? HAL_SLEEP_CPU_CH_PB : HAL_SLEEP_CPU_CH_PA)

/**
 * @brief 将通用唤醒触发模式映射为 bf0 AON 引脚唤醒模式
 * @param mode 通用唤醒触发模式 (common_sleep.h: sv_sleep_wakeup_mode_t)
 * @return bf0 AON_PinModeTypeDef, 非法值回退为 AON_PIN_MODE_POS_EDGE (默认上升沿)
 */
#define HAL_SLEEP_MAP_WAKEUP_MODE(mode) \
    (((mode) == SV_SLEEP_WAKEUP_MODE_HIGH) ? AON_PIN_MODE_HIGH : \
     ((mode) == SV_SLEEP_WAKEUP_MODE_LOW) ? AON_PIN_MODE_LOW : \
     ((mode) == SV_SLEEP_WAKEUP_MODE_NEG_EDGE) ? AON_PIN_MODE_NEG_EDGE : \
     ((mode) == SV_SLEEP_WAKEUP_MODE_DOUBLE_EDGE) ? AON_PIN_MODE_DOUBLE_EDGE : \
     AON_PIN_MODE_POS_EDGE)

/**
 * @brief 将通用上下拉配置映射为 bf0 PIN flags
 * @param pull 通用上下拉 (common_gpio.h: sv_gpio_pull_t)
 * @return bf0 PIN flags (PIN_PULLUP/PIN_PULLDOWN/PIN_NOPULL), 非法值回退为 PIN_NOPULL
 */
#define HAL_SLEEP_MAP_PIN_PULL(pull) \
    (((pull) == SV_GPIO_PULL_UP) ? PIN_PULLUP : \
     ((pull) == SV_GPIO_PULL_DOWN) ? PIN_PULLDOWN : \
     PIN_NOPULL)

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief 休眠物理通道资源结构体 (含硬件映射)
 */
typedef struct {
    sv_hal_sleep_channel_t  channel;        /* 物理通道号 */
    sv_sleep_wakeup_src_t   wakeup_src;     /* 唤醒源类型 */
    sv_uint8_t              wakeup_ch;      /* PMU 唤醒通道 (0~1) */
    sv_uint8_t              aon_wakeup_pin; /* AON 唤醒源 pin 号 */
    sv_uint32_t             gpio_pin;       /* 物理引脚号 (RT-Thread pin, PB59=155) */
    sv_gpio_pull_t          gpio_pull;      /* 引脚上下拉 */
    sv_uint32_t             gpio_reg;       /* bf0 pin 寄存器枚举 (PAD_PBxx) */
    sv_uint32_t             gpio_func;      /* bf0 GPIO 功能枚举 (GPIO_Bxx) */
} sv_hal_sleep_resource_t;

/**
 * @brief HAL层休眠模块管理结构体
 * @note 按物理通道管理配置及有效标志
 */
typedef struct {
    sv_hal_sleep_config_t   cfg[SV_HAL_SLEEP_CHANNEL_MAX];   /* 各物理通道配置 (init 时存储) */
    sv_bool_t               inited[SV_HAL_SLEEP_CHANNEL_MAX]; /* 各物理通道配置有效标志 */
} sv_hal_sleep_mgr_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief 休眠物理通道硬件资源映射表 (按 AON 唤醒源 PIN0~PIN11 排列) */
static sv_hal_sleep_resource_t s_sleep_resource[SV_HAL_SLEEP_CHANNEL_MAX] = {
    /* PIN0  (PB54) */
    { .channel = SV_HAL_SLEEP_CHANNEL_0, .wakeup_src = SV_SLEEP_WAKEUP_SRC_IO, .wakeup_ch = 0, .aon_wakeup_pin = 0,  .gpio_pin = 150, .gpio_pull = SV_GPIO_PULL_NONE, .gpio_reg = PAD_PB54, .gpio_func = GPIO_B54 },
    /* PIN1  (PB55) */
    { .channel = SV_HAL_SLEEP_CHANNEL_1, .wakeup_src = SV_SLEEP_WAKEUP_SRC_IO, .wakeup_ch = 0, .aon_wakeup_pin = 1,  .gpio_pin = 151, .gpio_pull = SV_GPIO_PULL_NONE, .gpio_reg = PAD_PB55, .gpio_func = GPIO_B55 },
    /* PIN2  (PB56) */
    { .channel = SV_HAL_SLEEP_CHANNEL_2, .wakeup_src = SV_SLEEP_WAKEUP_SRC_IO, .wakeup_ch = 0, .aon_wakeup_pin = 2,  .gpio_pin = 152, .gpio_pull = SV_GPIO_PULL_NONE, .gpio_reg = PAD_PB56, .gpio_func = GPIO_B56 },
    /* PIN3  (PB57) */
    { .channel = SV_HAL_SLEEP_CHANNEL_3, .wakeup_src = SV_SLEEP_WAKEUP_SRC_IO, .wakeup_ch = 1, .aon_wakeup_pin = 3,  .gpio_pin = 153, .gpio_pull = SV_GPIO_PULL_NONE, .gpio_reg = PAD_PB57, .gpio_func = GPIO_B57 },
    /* PIN4  (PB58) */
    { .channel = SV_HAL_SLEEP_CHANNEL_4, .wakeup_src = SV_SLEEP_WAKEUP_SRC_IO, .wakeup_ch = 0, .aon_wakeup_pin = 4,  .gpio_pin = 154, .gpio_pull = SV_GPIO_PULL_NONE, .gpio_reg = PAD_PB58, .gpio_func = GPIO_B58 },
    /* PIN5  (PB59) */
    { .channel = SV_HAL_SLEEP_CHANNEL_5, .wakeup_src = SV_SLEEP_WAKEUP_SRC_IO, .wakeup_ch = 0, .aon_wakeup_pin = 5,  .gpio_pin = 155, .gpio_pull = SV_GPIO_PULL_DOWN, .gpio_reg = PAD_PB59, .gpio_func = GPIO_B59 },
    /* PIN6  (PA64) */
    { .channel = SV_HAL_SLEEP_CHANNEL_6, .wakeup_src = SV_SLEEP_WAKEUP_SRC_IO, .wakeup_ch = 0, .aon_wakeup_pin = 6,  .gpio_pin = 64,  .gpio_pull = SV_GPIO_PULL_NONE, .gpio_reg = PAD_PA64, .gpio_func = GPIO_A64 },
    /* PIN7  (PA65) */
    { .channel = SV_HAL_SLEEP_CHANNEL_7, .wakeup_src = SV_SLEEP_WAKEUP_SRC_IO, .wakeup_ch = 0, .aon_wakeup_pin = 7,  .gpio_pin = 65,  .gpio_pull = SV_GPIO_PULL_NONE, .gpio_reg = PAD_PA65, .gpio_func = GPIO_A65 },
    /* PIN8  (PA66) */
    { .channel = SV_HAL_SLEEP_CHANNEL_8, .wakeup_src = SV_SLEEP_WAKEUP_SRC_IO, .wakeup_ch = 0, .aon_wakeup_pin = 8,  .gpio_pin = 66,  .gpio_pull = SV_GPIO_PULL_NONE, .gpio_reg = PAD_PA66, .gpio_func = GPIO_A66 },
    /* PIN9  (PA67) */
    { .channel = SV_HAL_SLEEP_CHANNEL_9, .wakeup_src = SV_SLEEP_WAKEUP_SRC_IO, .wakeup_ch = 0, .aon_wakeup_pin = 9,  .gpio_pin = 67,  .gpio_pull = SV_GPIO_PULL_NONE, .gpio_reg = PAD_PA67, .gpio_func = GPIO_A67 },
    /* PIN10 (PA68) */
    { .channel = SV_HAL_SLEEP_CHANNEL_10, .wakeup_src = SV_SLEEP_WAKEUP_SRC_IO, .wakeup_ch = 0, .aon_wakeup_pin = 10, .gpio_pin = 68,  .gpio_pull = SV_GPIO_PULL_NONE, .gpio_reg = PAD_PA68, .gpio_func = GPIO_A68 },
    /* PIN11 (PA69) */
    { .channel = SV_HAL_SLEEP_CHANNEL_11, .wakeup_src = SV_SLEEP_WAKEUP_SRC_IO, .wakeup_ch = 0, .aon_wakeup_pin = 11, .gpio_pin = 69,  .gpio_pull = SV_GPIO_PULL_NONE, .gpio_reg = PAD_PA69, .gpio_func = GPIO_A69 },
};

/** @brief HAL层休眠模块管理结构体 (按物理通道管理配置及有效标志) */
static sv_hal_sleep_mgr_t s_sleep_mgr;

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief 根据物理通道号获取休眠资源表项
 * @param ch 物理通道号
 * @return 资源表项指针，NULL表示通道号无效
 */
static sv_hal_sleep_resource_t* hal_sleep_get_resource(sv_uint8_t ch)
{
    if (ch >= SV_HAL_SLEEP_CHANNEL_MAX) {
        return SV_NULL;
    }

    return &s_sleep_resource[ch];
}

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化休眠模块 (仅存储配置, 不初始化硬件)
 * @param cfg 休眠配置参数 (输入)
 * @return SV_SLEEP_OK:成功，其他:失败
 * @note 只校验并备份配置到 s_sleep_mgr.cfg,
 *       实际管脚/唤醒源等硬件资源在 hal_sleep_enter 时才初始化
 */
sv_sleep_err_t hal_sleep_init(const sv_hal_sleep_config_t *cfg)
{
    if (cfg == SV_NULL) {
        SV_LOG_INFO("[HAL SLEEP] init fail: cfg NULL");
        return SV_SLEEP_ERROR_PARAM;
    }
    if (cfg->physical_channel >= SV_HAL_SLEEP_CHANNEL_MAX) {
        SV_LOG_INFO("[HAL SLEEP] init fail: ch %u out of range", (unsigned int)cfg->physical_channel);
        return SV_SLEEP_ERROR_PARAM;
    }
    if (cfg->mode >= SV_SLEEP_MODE_MAX) {
        SV_LOG_INFO("[HAL SLEEP] init fail: invalid mode %d", (int)cfg->mode);
        return SV_SLEEP_ERROR_PARAM;
    }
    if (cfg->wakeup_src >= SV_SLEEP_WAKEUP_SRC_MAX) {
        SV_LOG_INFO("[HAL SLEEP] init fail: invalid wakeup_src %d", (int)cfg->wakeup_src);
        return SV_SLEEP_ERROR_PARAM;
    }

    /* 仅存储配置到对应物理通道 */
    s_sleep_mgr.cfg[cfg->physical_channel] = *cfg;
    s_sleep_mgr.inited[cfg->physical_channel] = SV_TRUE;

    SV_LOG_INFO("[HAL SLEEP] init: ch=%u mode=%d wakeup_src=%d wakeup_mode=%d",
                (unsigned int)cfg->physical_channel, (int)cfg->mode,
                (int)cfg->wakeup_src, (int)cfg->wakeup_mode);

    return SV_SLEEP_OK;
}

/**
 * @brief 反初始化休眠模块
 * @return SV_SLEEP_OK:成功，其他:失败
 * @note TODO: 释放休眠模块占用的硬件资源, 禁用唤醒源等
 */
sv_sleep_err_t hal_sleep_deinit(void)
{
    sv_uint8_t ch;

    /* 复位所有物理通道配置有效标志 */
    for (ch = 0; ch < SV_HAL_SLEEP_CHANNEL_MAX; ch++) {
        s_sleep_mgr.inited[ch] = SV_FALSE;
    }

    /* TODO: 释放休眠相关硬件资源, 禁用唤醒源等 */

    SV_LOG_INFO("[HAL SLEEP] deinit done");

    return SV_SLEEP_OK;
}

/**
 * @brief 启动休眠 (使能休眠/唤醒资源)
 * @return SV_SLEEP_OK:成功，其他:失败
 * @note TODO: 使能 PMU 唤醒源/唤醒通道, 为进入休眠做准备
 */
sv_sleep_err_t hal_sleep_start(void)
{
    /* TODO: 使能唤醒源/唤醒通道 */

    SV_LOG_INFO("[HAL SLEEP] start");

    return SV_SLEEP_OK;
}

/**
 * @brief 停止休眠 (禁用休眠/唤醒资源)
 * @return SV_SLEEP_OK:成功，其他:失败
 * @note TODO: 禁用 PMU 唤醒源/唤醒通道, 阻止系统进入休眠
 */
sv_sleep_err_t hal_sleep_stop(void)
{
    /* TODO: 禁用唤醒源/唤醒通道 */

    SV_LOG_INFO("[HAL SLEEP] stop");

    return SV_SLEEP_OK;
}

/**
 * @brief 进入低功耗 (执行实际休眠/关机流程)
 * @return SV_SLEEP_OK:成功，其他:失败
 * @note 进入前初始化唤醒管脚; 根据 s_sleep_mgr.cfg.mode 执行实际休眠/关机
 *       - DEEP: 使能 AON 唤醒源, 注册深度休眠策略, 让系统进入深度休眠
 *       - SHUTDOWN: 选择并使能唤醒脚, 写死 PMU/RTC 寄存器, 调用 HAL_PMU_EnterShutdown
 */
sv_sleep_err_t hal_sleep_enter(void)
{
    sv_hal_sleep_resource_t *res;
    sv_uint8_t ch;
    sv_uint8_t cpu_ch;
    sv_uint32_t pin_flags;
    AON_PinModeTypeDef aon_mode;
    HAL_StatusTypeDef status;
    sv_bool_t shutdown_required = SV_FALSE;

    /* 遍历所有已配置通道, 逐个初始化唤醒管脚并配置唤醒源 */
    for (ch = 0; ch < SV_HAL_SLEEP_CHANNEL_MAX; ch++) {
        /* 仅处理已通过 hal_sleep_init 存储配置的通道 */
        if (!s_sleep_mgr.inited[ch]) {
            continue;
        }

        /* 根据物理通道获取资源表项 */
        res = hal_sleep_get_resource(ch);
        if (res == SV_NULL) {
            continue;
        }

        /* 唤醒触发模式 (由 BSP 层通过 wakeup_mode 传入) */
        aon_mode = HAL_SLEEP_MAP_WAKEUP_MODE(s_sleep_mgr.cfg[ch].wakeup_mode);

        SV_LOG_INFO("[HAL SLEEP] enter ch=%u: mode=%d wakeup_src=%d aon_pin=%u gpio_pin=%u",
                    (unsigned int)ch, (int)s_sleep_mgr.cfg[ch].mode,
                    (int)res->wakeup_src, (unsigned int)res->aon_wakeup_pin,
                    (unsigned int)res->gpio_pin);

        /* ============ 1. 进入休眠前配置唤醒管脚 (仅 IO 唤醒需要) ============ */
        if (res->wakeup_src == SV_SLEEP_WAKEUP_SRC_IO) {
            /* 计算 CPU 域 (PA→1, PB→0) */
            cpu_ch = HAL_SLEEP_GET_CPU_CH(res->gpio_pin);

            /* 上下拉映射 (sv_gpio_pull_t → bf0 PIN flags) */
            pin_flags = HAL_SLEEP_MAP_PIN_PULL(res->gpio_pull);

            /* 引脚复用 + 上下拉 (cpu_ch 由引脚号计算) */
            HAL_PIN_Set(res->gpio_reg, (pin_function)res->gpio_func, pin_flags, cpu_ch);
            /* 设置输入模式 */
            rt_pin_mode(res->gpio_pin, PIN_MODE_INPUT);

            SV_LOG_INFO("[HAL SLEEP] ch=%u wakeup pin configured (pin=%u pull=%d)",
                        (unsigned int)ch, (unsigned int)res->gpio_pin, (int)res->gpio_pull);
        }

        /* ============ 2. 配置唤醒源 ============ */
        if (s_sleep_mgr.cfg[ch].mode == SV_SLEEP_MODE_SHUTDOWN) {
            /* 关机里程: 仅配置唤醒脚, 关机动作循环后统一执行一次 */
            HAL_PMU_SelectWakeupPin(res->wakeup_ch, res->aon_wakeup_pin);
            HAL_PMU_EnablePinWakeup(res->wakeup_ch, aon_mode);
            shutdown_required = SV_TRUE;

            SV_LOG_INFO("[HAL SLEEP] ch=%u shutdown wakeup src enabled (wakeup_ch=%u aon_pin=%u)",
                        (unsigned int)ch, (unsigned int)res->wakeup_ch,
                        (unsigned int)res->aon_wakeup_pin);
        } else {
            /* 深度休眠里程: 使能 AON 唤醒源 (HPAON_WAKEUP_SRC_PIN0 + aon_wakeup_pin) */
            status = HAL_HPAON_EnableWakeupSrc(
                        (HPAON_WakeupSrcTypeDef)(HPAON_WAKEUP_SRC_PIN0 + res->aon_wakeup_pin),
                        aon_mode);
            if (status != HAL_OK) {
                SV_LOG_INFO("[HAL SLEEP] ch=%u enable wakeup src failed: %d", (unsigned int)ch, (int)status);
                return SV_SLEEP_ERROR;
            }

            SV_LOG_INFO("[HAL SLEEP] ch=%u deep wakeup src enabled (aon_pin=%u)",
                        (unsigned int)ch, (unsigned int)res->aon_wakeup_pin);

            /* TODO: 注册深度休眠策略 + 切换运行频率, 由 PM 框架进入 DEEP
             *   rt_pm_policy_register(...);
             *   rt_pm_run_enter(PM_RUN_MODE_MEDIUM_SPEED); */
        }
    }

    /* ============ 3. 关机动作只执行一次 (参考 coremark) ============ */
    if (shutdown_required) {
        /* 写死 PMU/RTC 寄存器 (关机里程固定值) */
        hwp_rtc->PAWKUP = 0x003F003F;
        hwp_pmuc->WKUP_CNT = 0x000F000F;

        /* 关中断后进入关机, 只能通过唤醒脚唤醒 */
        rt_hw_interrupt_disable();
        SV_LOG_INFO("[HAL SLEEP] entering SHUTDOWN...");
        HAL_PMU_EnterShutdown();

        /* 关机后不会执行到这里; 被唤醒(冷启动)则返回 */
        SV_LOG_INFO("[HAL SLEEP] wakeup from shutdown");
    }

    return SV_SLEEP_OK;
}

/**
 * @brief 退出低功耗 (从休眠/关机中唤醒恢复)
 * @return SV_SLEEP_OK:成功，其他:失败
 * @note TODO: 恢复时钟/电源/外设, 退出低功耗状态
 */
sv_sleep_err_t hal_sleep_exit(void)
{
    /* TODO: 恢复时钟/电源/外设, 退出低功耗状态 */

    SV_LOG_INFO("[HAL SLEEP] exit low-power");

    return SV_SLEEP_OK;
}

#else  /* SV_BSP_SOC_SF32LB57X: 休眠功能未启用 */

#include "hal_sleep.h"
sv_sleep_err_t hal_sleep_init(const sv_hal_sleep_config_t *cfg) { (void)cfg; return SV_SLEEP_OK; }
sv_sleep_err_t hal_sleep_deinit(void) { return SV_SLEEP_OK; }
sv_sleep_err_t hal_sleep_start(void) { return SV_SLEEP_OK; }
sv_sleep_err_t hal_sleep_stop(void)  { return SV_SLEEP_OK; }
sv_sleep_err_t hal_sleep_enter(void) { return SV_SLEEP_OK; }
sv_sleep_err_t hal_sleep_exit(void)  { return SV_SLEEP_OK; }

#endif /* SV_BSP_SOC_SF32LB58X */
