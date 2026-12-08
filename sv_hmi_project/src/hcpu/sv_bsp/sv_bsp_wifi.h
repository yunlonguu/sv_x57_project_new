/**
 * @file sv_bsp_wifi.h
 * @brief BSP 层 WiFi 模块接口声明 (板级配置 + 链路管理 + 事件中转)
 * @date 2026-09-23
 */

#ifndef SV_BSP_WIFI_H
#define SV_BSP_WIFI_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_wifi.h"
#include "bsp_common_wifi.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_WIFI              extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_wifi_default_cfg_t / sv_bsp_wifi_pin_item_t /
 *     sv_bsp_wifi_pin_map_t) 已上移至 bsp_common_wifi.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 获取 WiFi 板级默认配置
 * @return 默认配置指针 (只读); NULL 表示获取失败
 * @note 数据来源于 sv_bsp_wifi_cfg.c 板级常量表, 无需初始化即可调用
 */
EXTERN_SV_BSP_WIFI const sv_bsp_wifi_default_cfg_t *
    sv_bsp_wifi_get_default_cfg(void);

/**
 * @brief BSP 层 WiFi 模块初始化
 * @param[in] cfg 初始化配置指针 (不可为 NULL, 由 get_default_cfg 获取后修改)
 * @return SV_WIFI_OK:成功, 其他:失败
 * @note  内部完成板级配置解析 + 调用 hal_sdio_init(物理通道) + 第三方库(WiFi)初始化
 */
EXTERN_SV_BSP_WIFI sv_wifi_err_t sv_bsp_wifi_init(
    const sv_bsp_wifi_default_cfg_t *cfg);

/**
 * @brief BSP 层 WiFi 模块反初始化
 * @return SV_WIFI_OK:成功
 * @note  逆序清理: 第三方库反初始化 -> hal_sdio_deinit
 */
EXTERN_SV_BSP_WIFI sv_wifi_err_t sv_bsp_wifi_deinit(void);

/**
 * @brief 启动 WiFi (按角色启用 STA / SoftAP)
 * @return SV_WIFI_OK:成功, 其他:失败
 */
EXTERN_SV_BSP_WIFI sv_wifi_err_t sv_bsp_wifi_start(void);

/**
 * @brief 停止 WiFi
 * @return SV_WIFI_OK:成功, 其他:失败
 */
EXTERN_SV_BSP_WIFI sv_wifi_err_t sv_bsp_wifi_stop(void);

/**
 * @brief 连接 AP (仅 STA 模式有效)
 * @return SV_WIFI_OK:成功 (结果由 CONNECTED 事件异步通知)
 * @return SV_WIFI_ERROR_NOT_INIT:模块未初始化
 * @return SV_WIFI_ERROR_CONNECT_FAILED:发起连接失败
 */
EXTERN_SV_BSP_WIFI sv_wifi_err_t sv_bsp_wifi_connect(void);

/**
 * @brief 断开 AP 连接 (仅 STA 模式有效)
 * @return SV_WIFI_OK:成功, 其他:失败
 */
EXTERN_SV_BSP_WIFI sv_wifi_err_t sv_bsp_wifi_disconnect(void);

/**
 * @brief 查询 BSP 层 WiFi 当前状态
 * @return 当前状态 (sv_wifi_state_t)
 */
EXTERN_SV_BSP_WIFI sv_wifi_state_t sv_bsp_wifi_get_state(void);

/**
 * @brief 设置 BSP 层 WiFi 事件回调
 * @param callback 事件回调函数指针 (传入 SV_NULL 可清除)
 * @note  BSP 不持有业务, 事件直接透传到上层 (Server)
 */
EXTERN_SV_BSP_WIFI void sv_bsp_wifi_event_callback(
    sv_wifi_event_callback_t callback);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_WIFI_H */
