/**
 * @file sv_bsp_pwm_out.h
 * @brief PWM输出板级支持包接口定义
 * @date 2026-03-20
 */

#ifndef SV_BSP_PWM_OUT_H
#define SV_BSP_PWM_OUT_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "bsp_common_pwm.h"
#include "sv_bsp_pwm_out_cfg.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_PWM_OUT extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_pwm_out_default_cfg_t / sv_bsp_pwm_out_channel_t /
 *     sv_bsp_pwm_out_channel_map_t / sv_bsp_pwm_out_info_t) 已上移至
 *     bsp_common_pwm.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化PWM输出模块数据结构
 * @return 0:成功，其他:失败
 * @details 只初始化数据结构，不配置硬件
 * @note 硬件配置需调用sv_bsp_pwm_out_channel_init
 */
EXTERN_SV_BSP_PWM_OUT sv_pwm_err_t sv_bsp_pwm_out_init(void);

/**
 * @brief 配置PWM输出通道（按需初始化）
 * @param config PWM配置信息指针，包含通道号、频率、占空比
 * @return 0:成功，其他:失败
 * @details 根据配置信息初始化单个PWM通道，包括GPIO和PWM定时器配置
 */
EXTERN_SV_BSP_PWM_OUT sv_pwm_err_t sv_bsp_pwm_out_channel_init(const sv_bsp_pwm_out_default_cfg_t *config);

/**
 * @brief 反初始化PWM输出通道
 * @param channel PWM通道号
 * @return 0:成功，其他:失败
 * @details 停止指定通道的PWM输出并调用HAL层deinit，清空该通道软件状态
 */
EXTERN_SV_BSP_PWM_OUT sv_pwm_err_t sv_bsp_pwm_out_channel_deinit(sv_uint8_t channel);

/**
 * @brief 获取PWM输出板载默认配置
 * @param channel PWM通道号
 * @return 默认配置指针，NULL表示通道号无效
 * @note 不同通道可拥有独立的默认配置
 */
EXTERN_SV_BSP_PWM_OUT const sv_bsp_pwm_out_default_cfg_t *sv_bsp_pwm_out_get_default_cfg(sv_uint8_t channel);

/**
 * @brief 设置PWM输出频率
 * @param channel PWM通道号
 * @param freq 频率(Hz)
 * @return 0:成功，其他:失败
 */
EXTERN_SV_BSP_PWM_OUT sv_pwm_err_t sv_bsp_pwm_out_set_frequency(sv_uint8_t channel, sv_uint32_t freq);

/**
 * @brief 设置PWM输出占空比
 * @param channel PWM通道号
 * @param duty 占空比(0-100, 表示0%-100%)
 * @return 0:成功，其他:失败
 */
EXTERN_SV_BSP_PWM_OUT sv_pwm_err_t sv_bsp_pwm_out_set_duty(sv_uint8_t channel, sv_uint16_t duty);

/**
 * @brief 获取PWM输出信息
 * @param channel PWM通道号
 * @param pwm_info PWM信息结构体指针
 * @return 0:成功，其他:失败
 */
EXTERN_SV_BSP_PWM_OUT sv_pwm_err_t sv_bsp_pwm_out_get_info(sv_uint8_t channel, sv_bsp_pwm_out_info_t *pwm_info);

/**
 * @brief 启动PWM输出
 * @param channel PWM通道号
 * @return 0:成功，其他:失败
 */
EXTERN_SV_BSP_PWM_OUT sv_pwm_err_t sv_bsp_pwm_out_start(sv_uint8_t channel);

/**
 * @brief 停止PWM输出
 * @param channel PWM通道号
 * @return 0:成功，其他:失败
 */
EXTERN_SV_BSP_PWM_OUT sv_pwm_err_t sv_bsp_pwm_out_stop(sv_uint8_t channel);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_PWM_OUT_H */
