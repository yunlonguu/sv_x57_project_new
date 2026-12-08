/**
 * @file hal_sleep.h
 * @brief 休眠硬件抽象层接口定义
 * @date 2026-08-24
 */

#ifndef SV_HAL_SLEEP_H
#define SV_HAL_SLEEP_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bsp_common_cfg.h"
#include "common_typedefs.h"
#include "hal_common_sleep.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_SLEEP extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: HAL 层类型 (sv_hal_sleep_channel_t / sv_hal_sleep_config_t)
 *     已上移至 hal_common_sleep.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化休眠模块
 * @param cfg 休眠配置参数 (输入)
 * @return SV_SLEEP_OK:成功，其他:失败
 */
EXTERN_SV_HAL_SLEEP sv_sleep_err_t hal_sleep_init(const sv_hal_sleep_config_t *cfg);

/**
 * @brief 反初始化休眠模块
 * @return SV_SLEEP_OK:成功，其他:失败
 */
EXTERN_SV_HAL_SLEEP sv_sleep_err_t hal_sleep_deinit(void);

/**
 * @brief 启动休眠 (使能休眠/唤醒资源)
 * @return SV_SLEEP_OK:成功，其他:失败
 */
EXTERN_SV_HAL_SLEEP sv_sleep_err_t hal_sleep_start(void);

/**
 * @brief 停止休眠 (禁用休眠/唤醒资源)
 * @return SV_SLEEP_OK:成功，其他:失败
 */
EXTERN_SV_HAL_SLEEP sv_sleep_err_t hal_sleep_stop(void);

/**
 * @brief 进入低功耗 (遍历所有已配置通道, 执行实际休眠/关机流程)
 * @return SV_SLEEP_OK:成功，其他:失败
 */
EXTERN_SV_HAL_SLEEP sv_sleep_err_t hal_sleep_enter(void);

/**
 * @brief 退出低功耗 (从休眠/关机中唤醒恢复)
 * @return SV_SLEEP_OK:成功，其他:失败
 */
EXTERN_SV_HAL_SLEEP sv_sleep_err_t hal_sleep_exit(void);

#ifdef __cplusplus
}
#endif

#endif /* SV_HAL_SLEEP_H */
