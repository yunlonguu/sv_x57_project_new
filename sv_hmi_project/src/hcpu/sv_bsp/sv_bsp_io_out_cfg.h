/**
 * @file sv_bsp_io_out_cfg.h
 * @brief IO输出板级配置定义，包含引脚映射表和配置获取接口
 * @date 2026-03-20
 */

#ifndef SV_BSP_IO_OUT_CFG_H
#define SV_BSP_IO_OUT_CFG_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "bsp_common_io_out.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_IO_OUT_CFG extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_io_out_channel_t / sv_bsp_io_out_pin_map_t)
 *     已上移至 bsp_common_io_out.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 根据BSP层引脚ID获取GPIO映射信息
 * @param channel IO输出逻辑通道号
 * @return 映射信息指针，NULL表示未找到
 * @note 此函数供BSP层内部使用
 */
const sv_bsp_io_out_pin_map_t* sv_bsp_io_out_cfg_get_pin_map(sv_uint8_t channel);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_IO_OUT_CFG_H */
