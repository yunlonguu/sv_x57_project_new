/**
 * @file hal_common_sdio.h
 * @brief SDIO HAL层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef HAL_COMMON_SDIO_H
#define HAL_COMMON_SDIO_H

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
#define EXTERN_SV_HAL_COMMON_SDIO extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief HAL 层 SDIO 物理通道枚举 (SDIO 控制器)
 * @note  取值与 SDK SDHCI 实例索引一致: SDIO1 → 索引 0, SDIO2 → 索引 1
 */
typedef enum {
    SV_HAL_SDIO_CHANNEL_SDIO1 = 0,   /* SDIO1 / SDMMC1 */
    SV_HAL_SDIO_CHANNEL_SDIO2 = 1,   /* SDIO2 / SDMMC2 */
    SV_HAL_SDIO_CHANNEL_MAX
} sv_hal_sdio_channel_t;

/**
 * @brief SDIO 通道硬件资源 (物理通道 → 控制器映射)
 * @note  下标 = 物理通道号 (与 sv_hal_can_resource_t 同构)
 */
typedef struct {
    sv_hal_sdio_channel_t    physical_channel; /* 物理通道                     */
    sv_uint8_t               sdhci_idx;        /* SDK SDHCI 实例索引           */
    const char              *ctrl_name;        /* SDIO 控制器名 (日志用)       */
    sv_bool_t                is_inited;        /* 控制器已初始化 (init 时置位) */
} sv_hal_sdio_resource_t;

/**
 * @brief SDIO 硬件配置结构体
 * @note  WiFi/第三方库等业务参数不属于本层, 本层只描述 SDIO 控制器本身
 */
typedef struct {
    sv_hal_sdio_channel_t physical_channel;    /* 物理通道 (SDIO 控制器) */
} sv_hal_sdio_config_t;

#ifdef __cplusplus
}
#endif

#endif /* HAL_COMMON_SDIO_H */
