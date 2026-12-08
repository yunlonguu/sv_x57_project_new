/**
 * @file sever_common_io_out.h
 * @brief GPIO/IO Server 层输出 (OUT) 公共类型定义
 * @date 2026-01-13
 *
 * @note 无前缀共享类型见 common_io_out.h (GPIO引脚级类型见 common_gpio.h);
 *       BSP 层输出类型见 bsp_common_io_out.h。
 */

#ifndef SEVER_COMMON_IO_OUT_H
#define SEVER_COMMON_IO_OUT_H

#include "common_typedefs.h"
#include "common_gpio.h"
#include "common_io_out.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief Server层IO输出默认配置结构体 (统一复用通用配置 sv_io_out_cfg_t)
 * @note 与BSP层共用公共层 sv_io_out_cfg_t; 硬件映射(physical_pin)为板级专有, 不下发本层
 */
typedef struct {
    sv_io_out_cfg_t parm;               /* IO输出通用配置参数 */
} sv_server_io_out_default_cfg_t;

#ifdef __cplusplus
}
#endif

#endif /* SEVER_COMMON_IO_OUT_H */
