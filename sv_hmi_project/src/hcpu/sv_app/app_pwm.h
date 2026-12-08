/**
 * @file app_pwm.h
 * @brief PWM输出应用层接口定义
 * @date 2026-04-01
 */

#ifndef APP_PWM_H
#define APP_PWM_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "sv_server_pwm_out.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_APP_PWM extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief PWM输出通道枚举
 */
typedef enum {
    APP_PWM_OUT_LIGHT = 0,          /* 背光PWM输出 */
    APP_PWM_OUT_BUZZER,             /* 其他PWM输出 */
    APP_PWM_OUT_PB00,               /* PB00 PWM输出 (GPTIM3_CH1) */
    APP_PWM_OUT_MAX                 /* PWM输出通道个数 */
} app_pwm_out_channel_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化PWM输出模块
 */
EXTERN_APP_PWM void app_pwm_out_init(void);

/**
 * @brief PWM周期处理函数
 * @param period 周期时间（ms）
 */
EXTERN_APP_PWM void app_pwm_loop(sv_uint32_t period);

/**
 * @brief 初始化 PWM 模块
 * @details 初始化 PWM 硬件 + 创建 PWM 线程。
 *          参考 app_pulse_in_init 的简化写法, 一个 init 完成全部初始化。
 */
EXTERN_APP_PWM void app_pwm_init(void);

/**
 * @brief 直接调用原厂 HAL 控制 PB_00 (GPTIM3_CH1) 输出 100Hz/50% PWM
 * @details 参考官方例程 example_pwm.c, 绕开自研 server/bsp/hal 三层,
 *          直接用 bf0 HAL 接口操作 hwp_gptim3 + PAD_PB00。
 */
EXTERN_APP_PWM void app_pwm_pb00_raw_output(void);

/**
 * @brief 直接调用原厂 HAL 控制 PA51 (GPTIM1_CH2) 输出 100Hz/50% PWM
 * @details 参考官方例程 example_pwm.c, 绕开自研 server/bsp/hal 三层,
 *          直接用 bf0 HAL 接口操作 hwp_gptim1 + PAD_PA51。
 */
EXTERN_APP_PWM void app_pwm_pa51_raw_output(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_PWM_H */
