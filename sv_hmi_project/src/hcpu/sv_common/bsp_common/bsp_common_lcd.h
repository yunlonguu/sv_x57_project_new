/**
 * @file bsp_common_lcd.h
 * @brief LCD BSP层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef BSP_COMMON_LCD_H
#define BSP_COMMON_LCD_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_lcd.h"
#include "common_gpio.h"
#include "hal_common_i2c.h"    /* sv_hal_i2c_config_t  (解码器 comm==I2C 有效)  */
#include "hal_common_uart.h"   /* sv_hal_uart_config_t (解码器 comm==UART 有效) */

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_COMMON_LCD extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief LCD 引脚映射表项
 * @note 一个管脚一组: gpio_pin + 复用功能 + 上下拉
 */
typedef struct {
    sv_uint32_t             gpio_pin;   /* GPIO 引脚编号(统一总编号, 与 sv_hal_gpio_config_t.gpio_pin 一致) */
    sv_gpio_alternate_func_t alt_func;  /* 复用功能 */
    sv_gpio_pull_t          pull;       /* 上下拉配置 */
} sv_bsp_lcd_pin_t;

/**
 * @brief LCD 引脚映射表 (按 interface 区分)
 */
typedef struct {
    sv_lcd_interface_t        interface;          /* 接口类型 */
    const sv_bsp_lcd_pin_t  *pins;                /* 引脚数组指针(指向板级静态引脚表) */
    sv_uint8_t               pin_count;          /* 实际引脚数 */
} sv_bsp_lcd_pin_map_t;

/**
 * @brief 视频引脚映射表项
 */
typedef struct {
    sv_uint32_t             gpio_pin;   /* GPIO 引脚编号(统一总编号, 与 sv_hal_gpio_config_t.gpio_pin 一致) */
    sv_gpio_alternate_func_t alt_func;  /* 复用功能 */
    sv_gpio_pull_t          pull;       /* 上下拉配置 */
} sv_bsp_lcd_video_pin_t;

/**
 * @brief 视频引脚映射表 (按 通道号 区分)
 */
typedef struct {
    sv_uint8_t                   video_ch;          /* 视频通道号(0=CH1,1=CH2) */
    const sv_bsp_lcd_video_pin_t *pins;            /* 引脚数组指针(指向板级静态引脚表) */
    sv_uint8_t                  pin_count;         /* 实际引脚数 */
} sv_bsp_lcd_video_pin_map_t;

/**
 * @brief LCD 视频解码器通信总线配置共用体
 * @note 两个成员互斥, 由 sv_bsp_lcd_video_hw_ch_cfg_t.comm 决定哪个生效:
 *         comm == SV_LCD_DECODER_COMM_I2C  → i2c
 *         comm == SV_LCD_DECODER_COMM_UART → uart
 * @note 初始化时只允许指定其中一个成员(共用体约束),
 *       未指定成员按位为0, 读取未生效成员属逻辑错误
 * @note 换总线只需改 comm + 初始化对应成员, 结构体字段不变
 */
typedef union {
    sv_hal_i2c_config_t        i2c;         /* I2C  通信参数 (comm==I2C  时有效) */
    sv_hal_uart_config_t       uart;        /* UART 通信参数 (comm==UART 时有效) */
} sv_bsp_lcd_bus_cfg_t;

/**
 * @brief 视频硬件通道配置结构体
 * @note 每个硬件通道包含解码器类型、通信方式及对应参数
 *       decoder==NONE 表示该通道无需外接解码芯片
 *       comm 为"标签", 决定 bus_cfg 中哪个总线成员生效
 * @note 解码器 I2C 器件地址不在此配置, 由板级宏 (SV_LCD_DECODER_CHx_ADDR_CFG)
 *       在 sv_bsp_lcd.c 初始化时按通道号直接取用
 */
typedef struct {
    sv_video_decoder_t         decoder;         /* 通道视频解码器类型               */
    sv_lcd_decoder_comm_t      comm;            /* 通信方式: bus_cfg 的取值标签     */
    sv_bsp_lcd_bus_cfg_t       bus_cfg;         /* 通信总线参数 (按 comm 取用)      */
} sv_bsp_lcd_video_hw_ch_cfg_t;

/**
 * @brief BSP层板载LCD配置结构体
 * @note 按视频硬件通道组织，每个通道独立配置解码器和通信方式
 */
typedef struct {
    sv_bsp_lcd_video_hw_ch_cfg_t    channels[SV_LCD_VIDEO_CH_MAX - 1];             /* 视频硬件通道数组 (CH1+CH2)   */
} sv_bsp_lcd_board_cfg_t;

/**
 * @brief BSP层LCD默认配置结构体（板级全量配置）
 * @note 包含LCD通道表(屏参)、UI通道表、视频通道表
 */
typedef struct {
    sv_lcd_table_t          lcd_table;      /* LCD通道配置表          */
    sv_lcd_ui_table_t       ui_table;       /* UI通道配置表           */
    sv_lcd_video_table_t    video_table;    /* 视频通道配置表         */
} sv_bsp_lcd_default_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* BSP_COMMON_LCD_H */
