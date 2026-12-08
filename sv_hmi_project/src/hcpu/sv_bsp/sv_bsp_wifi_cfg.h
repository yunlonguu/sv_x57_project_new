/**
 * @file sv_bsp_wifi_cfg.h
 * @brief BSP 层 WiFi 板级配置定义 (引脚映射表)
 * @date 2026-09-23
 */

#ifndef SV_BSP_WIFI_CFG_H
#define SV_BSP_WIFI_CFG_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_gpio.h"
#include "bsp_common_wifi.h"
#include "sv_bsp_wifi.h"

/* ======================================================================
 * 宏定义 (Macro Definitions) — WiFi 板级常量 (修改硬件时仅需改此文件)
 * ====================================================================== */

/* ============================================================
 * WiFi 板级配置 (直接使用 sv_bsp_common_cfg.h 下发的 SV_WIFI_*_CFG 宏)
 * 修改板级参数请统一编辑 sv_bsp_common_cfg.h 的 WiFi 配置段
 * ============================================================ */
#include "sv_bsp_common_cfg.h"

/* 工作角色配置       —— SV_WIFI_ROLE_CFG
 *   可选值 (common 层 sv_wifi_role_t):
 *     SV_WIFI_ROLE_STA    (0) — 站点模式, 连接外部 AP
 *     SV_WIFI_ROLE_SOFTAP (1) — 软 AP 模式, 设备作为热点
 *
 * AP SSID / 密码     —— SV_WIFI_SSID_CFG / SV_WIFI_PASSWORD_CFG
 * SoftAP 信道        —— SV_WIFI_CHANNEL_CFG
 * 投屏服务器 IP/端口  —— SV_WIFI_SERVER_IP_CFG / SV_WIFI_SERVER_PORT_CFG
 * 单帧最大长度        —— SV_WIFI_FRAME_MAX_CFG
 */

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_wifi_pin_item_t / sv_bsp_wifi_pin_map_t)
 *     已上移至 bsp_common_wifi.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 获取 WiFi 控制引脚映射包装表
 * @return 引脚映射包装表指针 (只读, pin_count 自动计算)
 */
const sv_bsp_wifi_pin_map_t *sv_bsp_wifi_cfg_get_pin_map(void);

/**
 * @brief 获取 WiFi 板级默认配置 (角色/SSID/密码/信道/投屏服务器/帧上限)
 * @return 板级默认配置指针 (只读, 不可改写)
 * @note  数据来源于本文件板级常量表, 无需初始化即可调用
 */
const sv_bsp_wifi_default_cfg_t *sv_bsp_wifi_cfg_get_default_cfg(void);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_WIFI_CFG_H */
