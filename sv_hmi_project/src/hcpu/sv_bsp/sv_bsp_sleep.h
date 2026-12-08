/**
 * @file sv_bsp_sleep.h
 * @brief 休眠板级支持包接口定义
 * @date 2026-08-24
 */

#ifndef SV_BSP_SLEEP_H
#define SV_BSP_SLEEP_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_sleep.h"
#include "bsp_common_sleep.h"
#include "sv_bsp_sleep_cfg.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_SLEEP extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_sleep_default_cfg_t / sv_bsp_sleep_wakeup_ch_t /
 *     sv_bsp_sleep_wakeup_map_t) 已上移至 bsp_common_sleep.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 获取休眠板载默认配置
 * @param ch 休眠唤醒通道ID (输入)
 * @return 默认配置指针，NULL表示通道号无效
 * @note 不同唤醒通道可拥有独立的默认配置
 */
EXTERN_SV_BSP_SLEEP const sv_bsp_sleep_default_cfg_t *sv_bsp_sleep_get_default_cfg(sv_uint8_t ch);

/**
 * @brief 初始化休眠模块
 * @param config 休眠配置参数 (输入)
 * @return SV_SLEEP_OK:成功，其他:失败
 */
EXTERN_SV_BSP_SLEEP sv_sleep_err_t sv_bsp_sleep_init(const sv_bsp_sleep_default_cfg_t *config);

/**
 * @brief 进入休眠 (按配置进入深度休眠或关机)
 * @return SV_SLEEP_OK:成功，其他:失败
 * @note TODO: 校验初始化状态, 根据 s_sleep_config_info.cfg.mode 执行实际休眠流程
 */
EXTERN_SV_BSP_SLEEP sv_sleep_err_t sv_bsp_sleep_enter(void);

/**
 * @brief 启动休眠 (按配置进入深度休眠或关机)
 * @return SV_SLEEP_OK:成功，其他:失败
 */
EXTERN_SV_BSP_SLEEP sv_sleep_err_t sv_bsp_sleep_start(void);

/**
 * @brief 停止休眠 (退出休眠状态/阻止休眠)
 * @return SV_SLEEP_OK:成功，其他:失败
 */
EXTERN_SV_BSP_SLEEP sv_sleep_err_t sv_bsp_sleep_stop(void);

/**
 * @brief 退出低功耗 (从休眠/关机中唤醒恢复)
 * @return SV_SLEEP_OK:成功，其他:失败
 * @note TODO: 恢复时钟/电源/外设, 退出低功耗状态
 */
EXTERN_SV_BSP_SLEEP sv_sleep_err_t sv_bsp_sleep_exit(void);

/**
 * @brief 反初始化休眠模块
 * @return SV_SLEEP_OK:成功，其他:失败
 */
EXTERN_SV_BSP_SLEEP sv_sleep_err_t sv_bsp_sleep_deinit(void);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_SLEEP_H */
