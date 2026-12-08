/**
 * @file bsp_common_nvm.h
 * @brief NVM BSP层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef BSP_COMMON_NVM_H
#define BSP_COMMON_NVM_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_nvm.h"        /* sv_nvm_bus_cfg_t / sv_nvm_comm_t 等跨层类型
                                * (其成员 sv_hal_*_config_t 由 common_nvm.h 引入) */
#include "common_gpio.h"       /* sv_gpio_alternate_func_t / sv_gpio_pull_t     */

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_COMMON_NVM extern

/** @brief NVM 内部配置信息表容量 (下标为设备类型 SV_NVM_TYPE_*, 与并行设备数无关) */
#define SV_BSP_NVM_MAX_DEVICES          8

/* ---------- NVM 芯片容量参数 (BSP 内部地址路由用; 板级默认值见 sv_bsp_common_cfg.h) ---------- */
/* AT24C08 EEPROM (1KB, I2C) */
#define BSP_NVM_AT24C08_TOTAL_SIZE       1024U            /* AT24C08 总容量(字节)             */
#define BSP_NVM_AT24C08_PAGE_SIZE        16U              /* AT24C08 页大小(字节)             */

/* AT24C16 EEPROM (2KB, I2C) */
#define BSP_NVM_AT24C16_TOTAL_SIZE       2048U            /* AT24C16 总容量(字节)             */
#define BSP_NVM_AT24C16_PAGE_SIZE        16U              /* AT24C16 页大小(字节)             */

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief NVM通信引脚配置项 (含GPIO复用功能 + 上下拉)
 */
typedef struct {
    sv_uint32_t              pin;         /* 引脚编号 (原理图级)          */
    sv_gpio_alternate_func_t alt_func;    /* 复用功能                     */
    sv_gpio_pull_t           pull;        /* 上下拉配置                   */
} sv_bsp_nvm_pin_item_t;

/**
 * @brief NVM引脚映射组 (板载确定, 改硬件时同步修改)
 * @note 定义一种 NVM 芯片型号所需的所有通信引脚
 */
typedef struct {
    sv_uint8_t                      pin_count;   /* 引脚数量                  */
    const sv_bsp_nvm_pin_item_t    *pins;        /* 引脚数组指针              */
} sv_bsp_nvm_pin_map_t;

/**
 * @brief 板载 NVM (EEPROM) 设备配置 (单一设备, 不支持多片并行)
 * @note 通信参数与设备参数, 由 BSP 内部板级宏填充;
 *       comm 为"标签", 决定 bus_cfg 中哪个总线成员生效 (I2C/SPI/UART 三选一);
 *       换总线只需改 comm + 初始化 bus_cfg 的对应成员, 本结构体字段不变
 */
typedef struct {
    sv_nvm_model_t        model;                                    /* NVM 芯片型号                      */
    sv_nvm_type_t         nvm_type;                                 /* NVM 类型 (板载/扩展)             */
    sv_nvm_comm_t         comm;                                     /* 通信方式: bus_cfg 的取值标签      */
    sv_nvm_bus_cfg_t      bus_cfg;                                  /* 通信总线配置 (按 comm 取用)        */
    sv_uint32_t           total_size;                               /* 总容量(字节)                      */
    sv_uint32_t           page_size;                                /* 物理页大小(字节)                  */
} sv_bsp_nvm_dev_cfg_t;

/**
 * @brief BSP层 MCU 扩展NVM 设备配置 (单一设备)
 * @note 与 EEPROM 表分离, 扩展NVM 不参与芯片型号枚举
 */
typedef struct {
    sv_uint32_t         total_size;         /* 总容量(字节)                   */
    sv_uint32_t         page_size;          /* 物理页大小(字节)               */
} sv_bsp_ext_nvm_cfg_t;

/**
 * @brief 通用 NVM 默认配置 (板载 NVM + 扩展NVM)
 * @note 包含所有编译进固件的 NVM 设备型号信息
 */
typedef struct {
    sv_bsp_nvm_dev_cfg_t    nvm;                                    /* 板载 NVM (EEPROM) 配置            */
    sv_bsp_ext_nvm_cfg_t    ext_nvm;                                /* 扩展 NVM (MCU内部Flash) 配置      */
} sv_bsp_nvm_default_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* BSP_COMMON_NVM_H */
