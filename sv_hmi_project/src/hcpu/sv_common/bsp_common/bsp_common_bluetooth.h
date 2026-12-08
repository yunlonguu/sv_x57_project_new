/**
 * @file bsp_common_bluetooth.h
 * @brief 蓝牙 BSP层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef BSP_COMMON_BLUETOOTH_H
#define BSP_COMMON_BLUETOOTH_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_bluetooth.h"
#include "common_gpio.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_COMMON_BLUETOOTH extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP层蓝牙模块默认配置结构体 (板级常量汇总)
 * @note 统一复用通用配置 sv_bluetooth_cfg_t, 包装一层以便 BSP 层独立扩展
 *       而不影响公共类型
 * @note 根据bt_mode选择对应配置:
 *       MODULE→parm.mode_cfg.module 模组类型
 *       CHIP→parm.mode_cfg.chip (复用 common 层 sv_bt_chip_cfg_t)
 * @note 链路(如UART)由模组型号决定, 链路参数(波特率/数据位/停止位/校验/流控等)
 *       不在本结构体中透传, 由BSP内部按模组型号从板级常量直接取用, 上层无需感知
 */
typedef struct {
    sv_bluetooth_cfg_t parm;    /* 蓝牙通用配置参数 */
} sv_bsp_bluetooth_default_cfg_t;

/**
 * @brief 蓝牙模组引脚映射表项
 * @note  引脚编号(pin)填0表示未使用，后续根据硬件原理图修改
 */
typedef struct {
    sv_uint32_t              pin;            /* 引脚编号 (原理图级)          */
    sv_gpio_mode_t           gpio_mode;      /* GPIO模式                     */
    sv_gpio_alternate_func_t alt_func;       /* 复用功能                     */
    sv_gpio_pull_t           pull;           /* 上下拉配置                   */
} sv_bsp_bt_pin_item_t;

/**
 * @brief 蓝牙模组引脚映射包装表
 * @note  pin_count通过sizeof自动计算, 增删引脚无需手动修改
 */
typedef struct {
    sv_uint8_t                   pin_count;  /* 引脚数量 (sizeof自动计算)   */
    const sv_bsp_bt_pin_item_t  *pins;       /* 引脚数组指针                */
} sv_bsp_bt_pin_map_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* BSP_COMMON_BLUETOOTH_H */
