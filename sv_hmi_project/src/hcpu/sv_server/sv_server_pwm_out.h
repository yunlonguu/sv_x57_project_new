/**
 * @file sv_server_pwm_out.h
 * @brief PWM输出服务层接口定义
 * @date 2026-01-14
 */

#ifndef SV_SERVER_PWM_OUT_H
#define SV_SERVER_PWM_OUT_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */

#include "common_typedefs.h"
#include "sever_common_pwm.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */

#define EXTERN_SV_SERVER_PWM_OUT extern

#define SV_PWM_OUT_FREQUENCY_MAX 1000000    /* PWM最大频率(Hz) */
#define SV_PWM_OUT_DUTY_MAX      100        /* PWM最大占空比(0-100, 表示0%-100%) */

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: Server 层类型 (sv_server_pwm_out_default_cfg_t) 已下移至
 *     sever_common_pwm.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化PWM输出服务
 * @return 0: 成功, 其他: 失败
 * @details 初始化PWM输出服务层数据结构，不包含硬件配置
 * @note 硬件配置需调用 sv_server_pwm_out_channel_init
 */
EXTERN_SV_SERVER_PWM_OUT sv_pwm_err_t sv_server_pwm_out_init(void);

/**
 * @brief 配置PWM输出通道
 * @param cfg PWM通道配置结构体指针
 * @return 0: 成功, 其他: 失败
 * @details 根据通道配置信息初始化PWM输出硬件
 */
EXTERN_SV_SERVER_PWM_OUT sv_pwm_err_t sv_server_pwm_out_channel_init(const sv_server_pwm_out_default_cfg_t *cfg);

/**
 * @brief 启动所有PWM输出通道
 * @return 0: 成功, 其他: 失败
 * @details 遍历所有已配置通道并启动PWM输出
 */
EXTERN_SV_SERVER_PWM_OUT sv_pwm_err_t sv_server_pwm_out_start(void);

/**
 * @brief 停止所有PWM输出通道
 * @return 0: 成功, 其他: 失败
 * @details 遍历所有已配置通道并停止PWM输出
 */
EXTERN_SV_SERVER_PWM_OUT sv_pwm_err_t sv_server_pwm_out_stop(void);

/**
 * @brief 反初始化PWM输出通道
 * @param pwm_channel PWM通道号
 * @return 0: 成功, 其他: 失败
 * @details 停止指定通道并释放BSP层硬件资源
 */
EXTERN_SV_SERVER_PWM_OUT sv_pwm_err_t sv_server_pwm_out_channel_deinit(sv_uint8_t pwm_channel);

/**
 * @brief 设置PWM输出频率
 * @param pwm_channel PWM通道号
 * @param frequency 频率值(Hz)
 * @return 0: 成功, 其他: 失败
 */
EXTERN_SV_SERVER_PWM_OUT sv_pwm_err_t sv_server_pwm_out_set_frequency(sv_uint8_t pwm_channel, sv_uint32_t frequency);

/**
 * @brief 设置PWM输出占空比
 * @param pwm_channel PWM通道号
 * @param duty 占空比
 * @return 0: 成功, 其他: 失败
 */
EXTERN_SV_SERVER_PWM_OUT sv_pwm_err_t sv_server_pwm_out_set_duty(sv_uint8_t pwm_channel, sv_uint16_t duty);

/**
 * @brief 获取PWM输出板载默认配置
 * @param channel PWM通道号
 * @return 默认配置指针（频率 + 占空比），NULL表示通道号无效
 */
EXTERN_SV_SERVER_PWM_OUT const sv_server_pwm_out_default_cfg_t *sv_server_pwm_out_get_default_cfg(sv_uint8_t channel);

#ifdef __cplusplus
}
#endif

#endif /* SV_SERVER_PWM_OUT_H */