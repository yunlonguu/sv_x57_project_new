/**
 * @file bsp_common_wifi.h
 * @brief WiFi BSP层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef BSP_COMMON_WIFI_H
#define BSP_COMMON_WIFI_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_wifi.h"
#include "common_gpio.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_COMMON_WIFI extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief WiFi 控制引脚映射表项
 * @note 字段布局与 LCD 引脚表(sv_bsp_lcd_pin_t)保持一致: gpio_pin + alt_func + pull;
 *       额外保留 gpio_mode —— 本模块引脚既有复用脚(SDIO2 信号), 又有普通 GPIO
 *       控制脚(电源使能=输出 / 唤醒输出=输出 / 唤醒输入=输入), 方向需在表中区分
 * @note 引脚编号(gpio_pin)填 0 表示未使用, 后续根据硬件原理图修改
 */
typedef struct {
    sv_uint32_t              gpio_pin;      /* GPIO引脚编号 (原理图级)      */
    sv_gpio_mode_t           gpio_mode;     /* GPIO模式 (复用/输入/输出)    */
    sv_gpio_alternate_func_t alt_func;      /* 引脚复用功能(GPIO脚填AF_GPIO) */
    sv_gpio_pull_t           pull;          /* 上下拉配置                   */
} sv_bsp_wifi_pin_item_t;

/**
 * @brief WiFi 控制引脚映射包装表
 * @note  pin_count 通过 sizeof 自动计算, 增删引脚无需手动修改
 */
typedef struct {
    sv_uint8_t                     pin_count;   /* 引脚数量 (sizeof 自动计算) */
    const sv_bsp_wifi_pin_item_t  *pins;        /* 引脚数组指针               */
} sv_bsp_wifi_pin_map_t;

/**
 * @brief BSP 层 WiFi 默认配置 (板级常量汇总)
 * @note  SSID/密码/角色/信道/服务器地址均由板级配置宏填充,
 *        上层无需感知板级细节
 */
typedef struct {
    sv_wifi_role_t   role;                                  /* 工作角色 STA/SoftAP      */
    sv_uint8_t       ssid[COMMON_WIFI_SSID_MAX_LEN];        /* SSID (含结束符)          */
    sv_uint8_t       password[COMMON_WIFI_PASSWORD_MAX_LEN];/* 密码 (含结束符)          */
    sv_uint8_t       channel;                               /* 信道 (仅 SoftAP 有效)    */
    sv_uint8_t       server_ip[COMMON_WIFI_IP_STR_LEN];     /* 投屏服务器 IP (TCP 对端) */
    sv_uint16_t      server_port;                           /* 投屏服务器端口           */
    sv_uint32_t      frame_max;                             /* 单帧最大长度 (字节)      */
} sv_bsp_wifi_default_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* BSP_COMMON_WIFI_H */
