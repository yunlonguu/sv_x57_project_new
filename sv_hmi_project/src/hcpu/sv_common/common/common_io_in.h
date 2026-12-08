/**
 * @file common_io_in.h
 * @brief 数字输入 (IO IN) 通用层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 * @note 本文件定义与芯片无关的 IO 输入公共类型(输入配置 / 错误码 / 有效电平);
 *       GPIO 引脚级类型见 common_gpio.h
 */

#ifndef COMMON_IO_IN_H
#define COMMON_IO_IN_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_gpio.h"    /* 依赖: sv_gpio_pull_t / sv_gpio_level_t */

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_COMMON_IO_IN extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief IO输入通用配置参数 (跨层共享)
 * @note BSP层板级默认值(sv_bsp_io_in_default_cfg_t.parm)与Server层通道配置均引用本类型;
 *       物理引脚号由板级映射表 sv_bsp_io_in_map_t 提供, 不在本类型内
 */
typedef struct {
    sv_uint8_t      channel;        /* IO输入逻辑通道号 */
    sv_gpio_pull_t  pull_config;    /* 上下拉配置 */
} sv_io_in_cfg_t;

/**
 * @brief 数字输入模块错误码 (范围: -100 ~ -199)
 * @note 各层IO输入函数统一使用此枚举返回错误状态
 */
typedef enum {
    SV_IO_IN_OK                 = 1,        /* 操作成功             */
    SV_IO_IN_ERR_NONE           = 1,        /* 无错误 (兼容旧名)   */
    SV_IO_IN_ERROR              = -100,     /* 通用错误             */
    SV_IO_IN_ERR_OVER_NUM       = -101,     /* 超出引脚数量         */
    SV_IO_IN_ERR_NOT_CONFIG     = -102,     /* 未配置               */
    SV_IO_IN_ERR_ALLOC_FAIL     = -103,     /* 资源分配失败         */
    SV_IO_IN_ERROR_PARAM        = -104,     /* 参数错误             */
    SV_IO_IN_ERROR_CHANNEL_INVALID = -105,  /* 无效通道号           */
    SV_IO_IN_ERROR_NOT_INITIALIZED = -106,  /* 未初始化             */
    SV_IO_IN_ERROR_BSP_FAIL     = -107,     /* BSP层操作失败        */
    SV_IO_IN_ERROR_NOT_FOUND    = -108,     /* 未找到映射信息       */
    SV_IO_IN_ERROR_HAL_FAIL     = -109      /* HAL层操作失败        */
} sv_io_in_err_t;

/**
 * @brief 数字输入有效电平 (跨层共享)
 */
typedef enum {
    IO_IN_LOW = 0,    /* 低电平有效 */
    IO_IN_HIGH = 1    /* 高电平有效 */
} sv_io_in_active_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* COMMON_IO_IN_H */
