/**
 * @file common_io_out.h
 * @brief 数字输出 (IO OUT) 通用层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 * @note 本文件定义与芯片无关的 IO 输出公共类型(输出配置);
 *       GPIO 引脚级类型见 common_gpio.h
 */

#ifndef COMMON_IO_OUT_H
#define COMMON_IO_OUT_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_gpio.h"    /* 依赖: sv_gpio_level_t / sv_gpio_pull_t / sv_gpio_out_type_t */

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_COMMON_IO_OUT extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief IO输出通用配置参数 (跨层共享)
 * @note BSP层板级默认值(sv_bsp_io_out_default_cfg_t.parm)与Server层通道配置均引用本类型;
 *       物理引脚号由板级映射表 sv_bsp_io_out_pin_map_t 提供, 不在本类型内
 */
typedef struct {
    sv_uint8_t          channel;            /* IO输出逻辑通道号 */
    sv_gpio_level_t     gpio_init_level;    /* 初始电平 */
    sv_gpio_pull_t      pull_config;        /* 上下拉配置 */
    sv_gpio_out_type_t  out_type;           /* 输出类型(推挽/开漏) */
} sv_io_out_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* COMMON_IO_OUT_H */
