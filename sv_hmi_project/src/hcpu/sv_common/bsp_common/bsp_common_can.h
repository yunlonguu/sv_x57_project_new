/**
 * @file bsp_common_can.h
 * @brief CAN BSP层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef BSP_COMMON_CAN_H
#define BSP_COMMON_CAN_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_can.h"
#include "common_gpio.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_COMMON_CAN extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP层CAN通道枚举
 */
typedef enum {
    SV_BSP_CAN_CHANNEL0 = 0,    /* CAN通道0 */
    SV_BSP_CAN_CHANNEL1,        /* CAN通道1 */
    SV_BSP_CAN_CHANNEL2,        /* CAN通道2 */
    SV_BSP_CAN_CHANNEL3,        /* CAN通道3 */
    SV_BSP_CAN_CHANNEL_MAX      /* 通道总数 */
} sv_bsp_can_channel_t;

/**
 * @brief CAN通道完整映射表结构体（全量预定义）
 * @note 包含通道的App层→BSP层→HAL层映射关系及引脚复用信息
 */
typedef struct {
    sv_uint8_t              logical_channel; /* 逻辑通道(App层)   */
    sv_uint8_t              physical_channel;/* 物理通道(HAL层)  */
    sv_uint32_t             tx_pin;          /* TX引脚            */
    sv_gpio_alternate_func_t tx_func;        /* TX复用功能        */
    sv_uint32_t             rx_pin;          /* RX引脚            */
    sv_gpio_alternate_func_t rx_func;        /* RX复用功能        */
    sv_uint32_t             stby_pin;        /* STBY引脚(待机控制) */
    sv_gpio_alternate_func_t stby_func;      /* STBY复用功能      */
} sv_bsp_can_map_t;

/**
 * @brief BSP层CAN默认配置结构体 (板载默认参数 + 通道初始化入参)
 * @note parm 为板级默认参数(板载真值, 由 sv_bsp_can_get_default_cfg() 提供);
 *       rx_*_id_list/count 为本次初始化要写入 MCAN 硬件滤波器的 RX ID 表,
 *       由上层 (Server) 按帧格式分类后填充 —— 板载默认表中该字段为 NULL/0
 * @note 作为 sv_bsp_can_channel_init() 入参时, 本结构体必须是调用者自有的副本,
 *       不可直接修改 sv_bsp_can_get_default_cfg() 的返回值(会污染板载默认值)
 */
typedef struct {
    sv_can_cfg_t        parm;                /* CAN通用配置参数 (板级默认值)   */
    const sv_uint16_t  *rx_std_id_list;      /* 标准帧ID列表 (RX 滤波器)      */
    sv_uint8_t          rx_std_count;        /* 标准帧ID数量                  */
    const sv_uint32_t  *rx_ext_id_list;      /* 扩展帧ID列表 (RX 滤波器)      */
    sv_uint8_t          rx_ext_count;        /* 扩展帧ID数量                  */
} sv_bsp_can_default_cfg_t;

#ifdef __cplusplus
}
#endif

#endif /* BSP_COMMON_CAN_H */
