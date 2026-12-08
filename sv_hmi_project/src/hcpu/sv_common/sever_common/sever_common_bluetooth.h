/**
 * @file sever_common_bluetooth.h
 * @brief 蓝牙 Server 层公共类型定义 (跨层统一)
 * @date 2026-06-03
 *
 * @note 蓝牙跨层共享类型 (sv_bluetooth_err_t / sv_bt_mode_t / sv_bt_link_cfg_t /
 *       sv_bt_event_* / sv_bluetooth_cmd_cfg_t 等无前缀类型) 已下移至通用层
 *       common_bluetooth.h, 本文件仅保留 Server 层专属 (sv_bt_sever_*) 类型。
 */

#ifndef SEVER_COMMON_BLUETOOTH_H
#define SEVER_COMMON_BLUETOOTH_H

#include "common_typedefs.h"
#include "common_bluetooth.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief Server层蓝牙状态机状态
 * @note IDLE  : 空闲, 当前无未完成的命令等待 (无 AT 事件响应)
 *       BUSY  : 忙碌, 命令已下发且响应未结束
 *       ERROR : 错误 (预留, 恢复策略待定; 当前仅登记状态)
 * @note 状态维护见 sv_server_bluetooth.c (仅模块内部使用, 不对外提供查询接口)
 */
typedef enum {
    SV_SERVER_BT_STATE_IDLE = 0,     /* 空闲                     */
    SV_SERVER_BT_STATE_BUSY,         /* 忙碌: 等待响应中         */
    SV_SERVER_BT_STATE_ERROR         /* 错误(预留)               */
} sv_server_bt_state_t;

/**
 * @brief Server层蓝牙命令表项 (命令 → 超时时间 + 支持打断)
 * @note 供 sv_server_bluetooth_default_cfg_t.cmd_timeout_map 使用;
 *       App 层可自行组织命令表覆盖默认值
 * @note 命令表按"直接寻址"组织: 数组下标 = 命令枚举值(sv_bluetooth_cmd_type_t),
 *       数组长度需 >= SV_BT_CMD_MAX; 槽位无效判据为 timeout_ms == 0
 */
typedef struct {
    sv_bluetooth_cmd_type_t cmd_type;        /* 命令 (与数组下标一致)         */
    sv_uint32_t             timeout_ms;      /* 超时时间(ms), 0=槽位无效      */
    sv_uint8_t              allow_when_busy; /* 支持打断: 1=忙碌时也允许下发   */
} sv_server_bt_cmd_timeout_item_t;

/**
 * @brief Server层蓝牙默认配置结构体 (通用配置 + Server层算法配置)
 * @note parm 统一复用通用配置 sv_bluetooth_cfg_t, 包装一层以便 Server 层独立扩展
 *       而不影响公共类型; 与 BSP 层同名成员结构完全对齐
 * @note Server 层算法配置 —— 命令表 (命令 / 超时时间 / 支持打断), 按直接寻址组织:
 *       - cmd_timeout_map 置 NULL (或 cmd_timeout_count 为 0) 时, 使用 Server 内部默认命令表;
 *       - App 层可填入自定义命令表 (cmd_timeout_map + cmd_timeout_count) 覆盖默认值,
 *         自定义表下标同样必须是命令枚举值, cmd_timeout_count 为表长度(需 >= SV_BT_CMD_MAX)
 */
typedef struct {
    sv_bluetooth_cfg_t                     parm;              /* 蓝牙通用配置参数          */
    sv_bluetooth_event_callback_t          event_cb;          /* 事件回调(初始化时注册, 可空) */
    const sv_server_bt_cmd_timeout_item_t *cmd_timeout_map;   /* 命令超时表(可空=用默认表) */
    sv_uint8_t                             cmd_timeout_count; /* 命令超时表项数量          */
} sv_server_bluetooth_default_cfg_t;

/* 注: 原 Server 层事件数据容器 (sv_sever_bt_data_t / sv_sever_bt_event_msg_t) 已删除 ——
 *     Server 层不再缓存/累积事件数据, 事件经回调直接上报上层;
 *     列表类数据(扫描/PBAP/配对)的累积由上层(如 HMI 数据层)自行维护。 */

#ifdef __cplusplus
}
#endif

#endif /* SEVER_COMMON_BLUETOOTH_H */
