/**
 * @file bsp_common_rtc.h
 * @brief RTC BSP层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef BSP_COMMON_RTC_H
#define BSP_COMMON_RTC_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_rtc.h"
#include "common_gpio.h"
#include "hal_common_rtc.h"
#include "hal_common_i2c.h"
#include "hal_common_spi.h"    /* sv_hal_spi_config_t (comm==SPI 有效)          */

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_COMMON_RTC extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief RTC通信引脚配置项 (含GPIO复用功能 + 上下拉)
 */
typedef struct {
    sv_uint32_t              pin;         /* 引脚编号 (原理图级)          */
    sv_gpio_alternate_func_t alt_func;    /* 复用功能                     */
    sv_gpio_pull_t           pull;        /* 上下拉配置                   */
} sv_bsp_rtc_pin_item_t;

/**
 * @brief RTC引脚映射组 (板载确定, 改硬件时同步修改)
 * @note 定义一种 RTC 连接方式所需的所有通信引脚
 */
typedef struct {
    sv_uint8_t                      pin_count;   /* 引脚数量                  */
    const sv_bsp_rtc_pin_item_t    *pins;        /* 引脚数组指针              */
} sv_bsp_rtc_pin_map_t;

/**
 * @brief RTC 外置通信总线配置共用体
 * @note 两个成员互斥, 由 sv_bsp_rtc_default_cfg_t.comm 决定哪个生效:
 *         comm == SV_RTC_COMM_I2C → i2c
 *         comm == SV_RTC_COMM_SPI → spi
 * @note 初始化(静态/运行期)时只允许指定其中一个成员(共用体约束),
 *       未指定成员按位为0, 读取未生效成员属逻辑错误
 * @note 内置 RTC 不使用本共用体, 其配置见 sv_bsp_rtc_default_cfg_t.rtc_cfg
 *       (内置/外置的切换点是 source 字段, 与 comm 是两级独立标签)
 */
typedef union {
    sv_hal_i2c_config_t     i2c;            /* I2C 总线配置 (comm==I2C 时有效) */
    sv_hal_spi_config_t     spi;            /* SPI 总线配置 (comm==SPI 时有效) */
} sv_bsp_rtc_bus_cfg_t;

/**
 * @brief RTC 默认配置结构体 (设备配置表表项)
 * @note source 字段为内置/外置切换点, 改此字段即可切换整条通路
 *       (内置/外置统一使用公共层 sv_rtc_source_t, 不再单独定义设备型号枚举)
 * @note 外置总线配置收进 bus_cfg 共用体, 按 comm 取用; 换总线无需增删本结构体字段
 */
typedef struct {
    sv_rtc_source_t         source;         /* 内置/外置选择 (切换点)       */
    sv_rtc_comm_t           comm;           /* 通信总线 (外置有效)          */
    sv_rtc_chip_type_t      chip_type;      /* 外置芯片型号 (内置填NONE)    */
    sv_hal_rtc_config_t     rtc_cfg;        /* HAL 配置 (source==INTERNAL) */
    sv_bsp_rtc_bus_cfg_t    bus_cfg;        /* 外置总线配置 (按 comm 取用)   */
} sv_bsp_rtc_default_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* BSP_COMMON_RTC_H */
