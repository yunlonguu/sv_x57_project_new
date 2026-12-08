/**
 * @file sv_bsp_bluetooth_cfg.h
 * @brief BSP层蓝牙板级配置定义 (复用sv_bsp_uart通道)
 * @date 2026-06-03
 */

#ifndef SV_BSP_BLUETOOTH_CFG_H
#define SV_BSP_BLUETOOTH_CFG_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_gpio.h"
#include "common_uart.h"
#include "common_i2c.h"
#include "sv_bsp_bluetooth.h"
#include "bsp_common_bluetooth.h"

/* ======================================================================
 * 宏定义 (Macro Definitions) — 蓝牙板级常量 (修改硬件时仅需改此文件)
 * ====================================================================== */

/* ============================================================
 * 蓝牙板级配置 (直接使用 sv_bsp_common_cfg.h 下发的 SV_BT_*_CFG 宏)
 * 修改板级参数请统一编辑 sv_bsp_common_cfg.h 的蓝牙配置段
 * ============================================================ */
#include "sv_bsp_common_cfg.h"

/* 蓝牙处理模式配置          —— SV_BT_CFG_MODE_CFG
 *   可选值 (common 层 sv_bt_mode_t):
 *     SV_BT_MODE_MODULE (0) — 外接AT指令模组
 *     SV_BT_MODE_CHIP   (1) — 板载蓝牙芯片
 *
 * 蓝牙模组类型配置          —— SV_BT_CFG_MODULE_TYPE_CFG
 *   仅当 SV_BT_CFG_MODE_CFG == SV_BT_MODE_MODULE 时有效
 *   可选值: SV_BT_MODULE_BT936E (0, UART链路), SV_BT_MODULE_BT9572 (1)
 *
 * UART 物理通道            —— SV_BT_UART_PHYSICAL_CHANNEL_CFG
 * UART FIFO/DMA 使能        —— SV_BT_UART_FIFO_EN_CFG / SV_BT_UART_DMA_EN_CFG
 * UART TX/RX FIFO 触发水平  —— SV_BT_UART_TX_FIFO_LEVEL_CFG / SV_BT_UART_RX_FIFO_LEVEL_CFG
 * UART 波特率/数据位/停止位/校验/流控
 *                        —— SV_BT_UART_BAUDRATE_CFG / SV_BT_UART_DATA_BITS_CFG /
 *                           SV_BT_UART_STOP_BITS_CFG / SV_BT_UART_PARITY_CFG /
 *                           SV_BT_UART_FLOW_CONTROL_CFG
 *
 * I2C 物理通道/从机地址/速率/寻址
 *                        —— SV_BT_I2C_PHYSICAL_CHANNEL_CFG / SV_BT_I2C_SLAVE_ADDR_CFG /
 *                           SV_BT_I2C_SPEED_MODE_CFG / SV_BT_I2C_ADDRESSING_CFG
 *   (速率可选: SV_I2C_MODE_NORMAL(100k)/FAST(400k)/FAST_PLUS(1M);
 *    寻址可选: SV_I2C_ADDR_7BIT(0)/10BIT(1))
 */

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层蓝牙引脚类型 (sv_bsp_bt_pin_item_t / sv_bsp_bt_pin_map_t)
 *     已上移至 bsp_common_bluetooth.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 获取蓝牙模组控制引脚映射包装表
 * @return 引脚映射包装表指针 (只读, pin_count自动计算)
 */
const sv_bsp_bt_pin_map_t* sv_bsp_bluetooth_cfg_get_pin_map(void);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_BLUETOOTH_CFG_H */
