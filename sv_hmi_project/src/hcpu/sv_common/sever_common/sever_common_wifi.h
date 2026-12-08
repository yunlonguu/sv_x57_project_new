/**
 * @file sever_common_wifi.h
 * @brief WiFi Server 层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-23
 * @note 原无前缀公共类型与宏已按命名规范迁至通用层 common_wifi.h,
 *       本文件保留 Server 层专属 (sv_server_*) 类型
 */

#ifndef SEVER_COMMON_WIFI_H
#define SEVER_COMMON_WIFI_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_wifi.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_SEVER_COMMON_WIFI extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief Server 层 WiFi 默认配置结构体 (与 BSP 类型解耦)
 */
typedef struct {
    sv_wifi_role_t   role;                                  /* 工作角色 STA/SoftAP    */
    sv_uint8_t       ssid[COMMON_WIFI_SSID_MAX_LEN];        /* SSID (含结束符)        */
    sv_uint8_t       password[COMMON_WIFI_PASSWORD_MAX_LEN];/* 密码 (含结束符)        */
    sv_uint8_t       server_ip[COMMON_WIFI_IP_STR_LEN];     /* 投屏服务器 IP          */
    sv_uint16_t      server_port;                           /* 投屏服务器端口         */
} sv_server_wifi_default_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* SEVER_COMMON_WIFI_H */
