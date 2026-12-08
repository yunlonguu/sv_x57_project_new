/**
 * @file app_pulse_in.h
 * @brief 脉冲输入应用层接口定义（简化版）
 * @date 2026-08-19
 */

#ifndef APP_PULSE_IN_H
#define APP_PULSE_IN_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_APP_PULSE_IN extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief 脉冲输入通道枚举
 */
typedef enum {
    APP_PULSE_IN_SPEED = 0,    /* 脉冲输入通道0 */
    APP_PULSE_IN_MAX
} app_pulse_in_channel_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化脉冲输入模块
 * @details 初始化 server 层 + 配置通道 + 启动采集,
 *          并创建一个线程每 1s 打印测量的脉宽/频率等信息
 */
EXTERN_APP_PULSE_IN void app_pulse_in_init(void);

/**
 * @brief 独立初始化 PB_01 (GPTIM3_CH2) 脉冲捕获 (原厂 HAL 中断模式)
 * @details 参考 sv_user_capt.c, 直接调用原厂 HAL, 不经过 server/bsp 层。
 *          配置 GPTIM3 为 1MHz 输入捕获, PB_01 复用为 GPTIM3_CH2, 上升沿捕获。
 */
EXTERN_APP_PULSE_IN void app_pulse_in_raw_capt_init(void);

/**
 * @brief 获取原厂 HAL 捕获的周期 (us)
 * @retval 周期值(us); 0 表示尚无有效捕获
 */
EXTERN_APP_PULSE_IN sv_uint32_t app_pulse_in_raw_capt_get_period_us(void);

/**
 * @brief 获取原厂 HAL 捕获的频率 (Hz)
 * @retval 频率值(Hz); 0 表示尚无有效捕获
 */
EXTERN_APP_PULSE_IN sv_uint32_t app_pulse_in_raw_capt_get_freq_hz(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_PULSE_IN_H */
