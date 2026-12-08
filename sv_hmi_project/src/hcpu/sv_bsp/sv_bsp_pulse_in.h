/**
 * @file sv_bsp_pulse_in.h
 * @brief 脉冲输入板级支持包接口定义
 * @date 2026-07-20
 *
 * 7 个精简接口:
 *   1. init(void)               全局初始化（无参）
 *   2. get_default_cfg(ch)      获取默认配置（静态参考值）
 *   3. channel_init(cfg)        逐通道初始化（GPIO + HAL IC）
 *   4. deinit(ch)               反初始化
 *   5. channel_start(ch)        启动输入捕获
 *   6. channel_stop(ch)         停止输入捕获
 *   7. read(ch, &data)          读取累计数据 + 清零（原子操作）
 */

#ifndef SV_BSP_PULSE_IN_H
#define SV_BSP_PULSE_IN_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_gpio.h"
#include "common_pulse_in.h"
#include "bsp_common_pulse_in.h"
#include "sv_bsp_pulse_in_cfg.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */

/** @brief BSP层脉冲输入函数导出声明 */
#define EXTERN_SV_BSP_PULSE_IN extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_pulse_in_default_cfg_t / sv_bsp_pulse_in_channel_t /
 *     sv_bsp_pulse_in_map_t) 已上移至 bsp_common_pulse_in.h;
 *     读取数据载体 sv_pulse_in_capture_t 定义在公共层 common_pulse_in.h,
 *     本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化脉冲输入模块（全局，无参）
 * @note  1MHz 计数频率, 实际定时器由 HAL 资源表决定 (GPTIM5/ATIM1/ATIM2, 自由定时器)
 *        仅配置定时器基础（分频/模式/NVIC），不配置具体通道
 * @retval SV_PULSE_IN_OK       成功
 * @retval SV_PULSE_IN_ERROR    已初始化/配置失败
 */
EXTERN_SV_BSP_PULSE_IN sv_pulse_in_err_t sv_bsp_pulse_in_init(void);

/**
 * @brief 获取指定通道的默认配置（只读静态值）
 * @param channel  通道号
 * @retval 非NULL  成功, 返回默认配置指针（指向静态内存，不可修改）
 * @retval NULL    通道号无效
 */
EXTERN_SV_BSP_PULSE_IN const sv_bsp_pulse_in_default_cfg_t *sv_bsp_pulse_in_get_default_cfg(sv_uint8_t channel);

/**
 * @brief 初始化指定脉冲输入通道（GPIO pinmux + HAL IC 通道配置）
 * @param cfg  通道配置指针, 即板级默认配置表项(见 sv_bsp_pulse_in_get_default_cfg)
 * @retval SV_PULSE_IN_OK             成功
 * @retval SV_PULSE_IN_ERROR_PARAM    参数错误/通道号无效
 * @retval SV_PULSE_IN_ERROR          HAL层配置失败
 */
EXTERN_SV_BSP_PULSE_IN sv_pulse_in_err_t sv_bsp_pulse_in_channel_init(const sv_bsp_pulse_in_default_cfg_t *cfg);

/**
 * @brief 反初始化指定脉冲输入通道
 * @param channel  通道号
 * @retval SV_PULSE_IN_OK             成功
 * @retval SV_PULSE_IN_ERROR_PARAM    参数错误
 * @retval SV_PULSE_IN_ERROR_NOT_INITIALIZED 通道未配置
 */
EXTERN_SV_BSP_PULSE_IN sv_pulse_in_err_t sv_bsp_pulse_in_deinit(sv_uint8_t channel);

/**
 * @brief 启动指定通道的输入捕获（中断模式）
 * @param channel  通道号
 * @retval SV_PULSE_IN_OK             成功
 * @retval SV_PULSE_IN_ERROR_PARAM    参数错误
 * @retval SV_PULSE_IN_ERROR_NOT_INITIALIZED 通道未配置
 */
EXTERN_SV_BSP_PULSE_IN sv_pulse_in_err_t sv_bsp_pulse_in_channel_start(sv_uint8_t channel);

/**
 * @brief 停止指定通道的输入捕获
 * @param channel  通道号
 * @retval SV_PULSE_IN_OK             成功
 * @retval SV_PULSE_IN_ERROR_PARAM    参数错误
 * @retval SV_PULSE_IN_ERROR_NOT_INITIALIZED 通道未配置
 */
EXTERN_SV_BSP_PULSE_IN sv_pulse_in_err_t sv_bsp_pulse_in_channel_stop(sv_uint8_t channel);

/**
 * @brief 读取指定通道的累计脉冲数据（原子操作，读取后内部统计自动清零）
 * @param channel  通道号
 * @param data     输出数据指针
 * @retval SV_TRUE  读取成功, 本周期有脉冲数据
 * @retval SV_FALSE 无数据/通道未配置/通道无效/参数错误
 */
EXTERN_SV_BSP_PULSE_IN sv_bool_t sv_bsp_pulse_in_read(sv_uint8_t channel, sv_pulse_in_capture_t *data);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_PULSE_IN_H */
