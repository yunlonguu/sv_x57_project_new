/**
 * @file sv_bsp_io_in_cfg.h
 * @brief IO输入板级配置定义，包含物理IO资源池和映射管理
 * @date 2026-03-23
 */

#ifndef SV_BSP_IO_IN_CFG_H
#define SV_BSP_IO_IN_CFG_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "bsp_common_io_in.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_IO_IN_CFG extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_io_in_channel_t / sv_bsp_io_in_map_t)
 *     已上移至 bsp_common_io_in.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 根据BSP层引脚ID获取IO输入映射信息
 * @param[in] channel IO输入逻辑通道号
 * @return 映射信息指针，NULL表示未找到
 * @note 此函数供BSP层内部使用
 */
EXTERN_SV_BSP_IO_IN_CFG const sv_bsp_io_in_map_t* sv_bsp_io_in_cfg_get_pin_map(sv_uint8_t channel);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_IO_IN_CFG_H */
