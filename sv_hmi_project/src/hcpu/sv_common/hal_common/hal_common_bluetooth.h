/**
 * @file hal_common_bluetooth.h
 * @brief 蓝牙 HAL层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef HAL_COMMON_BLUETOOTH_H
#define HAL_COMMON_BLUETOOTH_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_bluetooth.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_COMMON_BLUETOOTH extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief HAL层蓝牙配置结构体
 * @note 工作模式复用 common 层 sv_bt_mode_t (MODULE/CHIP), HAL不再单独定义模式枚举
 * @note 链路参数类型复用 common 层 sv_bt_link_cfg_t (含UART/I2C),
 *       HAL不再单独定义链路结构体, 避免与 common 层重复
 * @note module_cfg 中有效成员由模组型号决定 (如 BT936E → uart)
 * @note module_cfg 仅 SV_BT_MODE_MODULE 时生效 (CHIP模式为板载蓝牙, 无外部链路)
 */
typedef struct {
    sv_bt_mode_t             mode;       /* 蓝牙工作模式             */
    sv_bt_link_cfg_t         module_cfg; /* 模组模式链路配置         */
} sv_hal_bluetooth_config_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* HAL_COMMON_BLUETOOTH_H */
