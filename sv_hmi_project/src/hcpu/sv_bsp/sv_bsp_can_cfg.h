/**
 * @file sv_bsp_can_cfg.h
 * @brief CAN板级配置定义，包含通道映射表和配置获取接口
 * @date 2026-03-20
 */

#ifndef SV_BSP_CAN_CFG_H
#define SV_BSP_CAN_CFG_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sever_common_can.h"
#include "common_gpio.h"
#include "bsp_common_can.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_CAN_CFG extern


/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_can_channel_t / sv_bsp_can_map_t)
 *     已上移至 bsp_common_can.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 根据通道号获取CAN映射信息
 * @param channel 通道号
 * @return 映射信息指针，NULL表示未找到
 */
EXTERN_SV_BSP_CAN_CFG const sv_bsp_can_map_t* sv_bsp_can_cfg_get_map(sv_uint32_t channel);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_CAN_CFG_H */
