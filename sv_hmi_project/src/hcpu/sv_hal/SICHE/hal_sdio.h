/**
 * @file hal_sdio.h
 * @brief SDIO 硬件抽象层接口定义 (SICHE/SF32LB58X)
 * @date 2026-09-23
 * @note 职责: 仅 SDIO 控制器初始化/反初始化 (含上电等待与枚举就绪轮询);
 *       SDIO 数据收发(CMD52/CMD53)由第三方 WiFi 库内部完成, 不经本层 ——
 *       库已持有 SDIO function 句柄, 对本层无接口需求
 *       WiFi(模组驱动/第三方库/协议栈)相关逻辑在 BSP/Server 层, 不在本层
 *       GPIO(引脚复用/上下拉/电源/唤醒脚)由 BSP 层负责, 本层不碰 GPIO
 */

#ifndef HAL_SDIO_H
#define HAL_SDIO_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "hal_common_sdio.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_SDIO              extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: HAL 层类型 (sv_hal_sdio_channel_t / sv_hal_sdio_resource_t /
 *     sv_hal_sdio_config_t) 已上移至 hal_common_sdio.h,
 *     本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化 SDIO 控制器
 * @param[in] cfg 配置参数指针 (不可为 NULL, 含物理通道)
 * @retval SV_OK:成功, 其他:失败
 * @note  内部完成控制器初始化 + 时序控制(上电等待、枚举就绪轮询);
 *        电源与引脚(GPIO)由 BSP 层负责, 需先于本接口完成
 */
EXTERN_SV_HAL_SDIO sv_err_t hal_sdio_init(
    const sv_hal_sdio_config_t *cfg);

/**
 * @brief 反初始化 SDIO 控制器
 * @retval SV_OK:成功
 * @retval SV_ERROR:未初始化
 */
EXTERN_SV_HAL_SDIO sv_err_t hal_sdio_deinit(void);

#ifdef __cplusplus
}
#endif

#endif /* HAL_SDIO_H */
