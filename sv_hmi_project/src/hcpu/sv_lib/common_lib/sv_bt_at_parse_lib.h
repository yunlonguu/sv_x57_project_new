/**
 * @file sv_bt_at_parse_lib.h
 * @brief 蓝牙AT指令响应解析库 (内部状态机, 零上下文暴露)
 * @date 2026-07-08
 */

#ifndef SV_BT_AT_PARSE_LIB_H
#define SV_BT_AT_PARSE_LIB_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "sever_common_bluetooth.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BT_AT_PARSE_LIB           extern

/** @brief 接收缓冲区大小(字节) */
#define SV_BT_AT_PARSE_BUF_SIZE             1024U

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief AT解析库初始化配置
 */
typedef struct {
    sv_bluetooth_event_callback_t callback;     /**< 事件回调函数指针 */
} sv_bt_at_parse_init_cfg_t;

/**
 * @brief 命令期望配置 (调用后开始超时计时)
 */
typedef struct {
    sv_bluetooth_cmd_type_t  cmd_type;          /**< 命令类型              */
    sv_uint32_t              timeout_ms;        /**< 超时时间(毫秒)        */
} sv_bt_at_parse_event_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化AT解析库 (内部静态上下文, 单例)
 * @param[in] cfg 初始化配置指针 (含事件回调)
 * @note 重复调用会覆盖原有配置
 */
EXTERN_SV_BT_AT_PARSE_LIB void sv_bt_at_parse_init(
    const sv_bt_at_parse_init_cfg_t *cfg);

/**
 * @brief 添加命令期望 (发送AT命令后调用, 开始超时计时)
 * @param[in] event_cfg 命令期望配置 (命令类型 + 超时时间)
 * @note 内部记录当前tick作为超时起点, 后续feed时自动做超时判断
 *       重复调用会覆盖前一个未完成的期望
 */
EXTERN_SV_BT_AT_PARSE_LIB void sv_bt_add_at_parse_event(
    const sv_bt_at_parse_event_cfg_t *event_cfg);

/**
 * @brief 喂入接收数据并解析 (周期调用, 如放在BT轮询任务中)
 * @param[in] data  原始接收数据指针
 * @param[in] len   数据长度
 * @note 内部自动完成:
 *       - 拼接分片数据到内部的接收缓冲区
 *       - 按 \\r\\n 提取完整行
 *       - 解析AT响应 -> 匹配当前 pending_cmd
 *       - 匹配成功 -> 通过 callback 上报事件
 *       - 超时 -> 通过 callback 上报 SV_BT_EVENT_CMD_DONE (rtn_code=SV_BT_ERROR_TIMEOUT)
 */
EXTERN_SV_BT_AT_PARSE_LIB void sv_bt_at_parse_feed(
    const sv_uint8_t *data,
    sv_uint32_t       len);

#ifdef __cplusplus
}
#endif

#endif /* SV_BT_AT_PARSE_LIB_H */
