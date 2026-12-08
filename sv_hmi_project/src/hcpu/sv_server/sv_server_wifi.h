/**
 * @file sv_server_wifi.h
 * @brief WiFi 服务层接口声明 (状态机 + 事件轮询 + 事件回调分发 + TCP 数据通道)
 * @date 2026-09-23
 */

#ifndef SV_SERVER_WIFI_H
#define SV_SERVER_WIFI_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "sever_common_wifi.h"

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: Server 层类型 (sv_server_wifi_default_cfg_t) 已下移至 sever_common_wifi.h,
 *     本文件不再重复定义。 */

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_SERVER_WIFI                   extern

/** @brief 事件轮询任务栈大小 (字节) */
#define SV_SERVER_WIFI_TASK_STACK_SIZE          4096U

/** @brief 事件轮询任务优先级 */
#define SV_SERVER_WIFI_TASK_PRIORITY            3U

/** @brief 状态机轮询间隔 (ms): 状态推进 + TCP 重连退避 */
#define SV_SERVER_WIFI_POLL_INTERVAL_MS         100U

/** @brief 事件队列最大消息数 */
#define SV_SERVER_WIFI_EVENT_QUEUE_MAX_MSGS     16U

/** @brief 收帧任务栈大小 (字节) */
#define SV_SERVER_WIFI_RECV_TASK_STACK_SIZE     2048U

/** @brief 收帧缓冲区大小 (字节, 收流线程暂存区, 不得放任务栈) */
#define SV_SERVER_WIFI_RECV_BUF_SIZE            8192U

/** @brief 显示帧槽数量 (收流写入 / App 取用 / App 归还 三态流转) */
#define SV_SERVER_WIFI_FRAME_SLOT_NUM           2U

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 获取 WiFi 模块默认配置
 * @return 默认配置指针; NULL 表示获取失败
 * @note  从 BSP 层读取默认值并赋值到 Server 层结构体, 类型完全解耦
 */
EXTERN_SV_SERVER_WIFI const sv_server_wifi_default_cfg_t *
    sv_server_wifi_get_default_cfg(void);

/**
 * @brief 服务层 WiFi 模块初始化
 * @param[in] cfg 配置指针 (输入, 不可为 NULL)
 * @return SV_WIFI_OK:成功, 其他:失败
 * @note  完成: 创建事件队列 -> 调 BSP init -> 注册事件回调 -> 创建事件轮询线程
 */
EXTERN_SV_SERVER_WIFI sv_wifi_err_t sv_server_wifi_init(
    const sv_server_wifi_default_cfg_t *cfg);

/**
 * @brief 服务层 WiFi 模块反初始化
 * @return SV_WIFI_OK:成功
 * @note  停止任务 -> 释放 Server 层资源 -> 调用 BSP 反初始化
 */
EXTERN_SV_SERVER_WIFI sv_wifi_err_t sv_server_wifi_deinit(void);

/**
 * @brief 启动 WiFi 投屏 (发起连接并建立 TCP 通道)
 * @return SV_WIFI_OK:成功 (仅表示已发起, 结果由 STREAMING 事件通知)
 * @return SV_WIFI_ERROR_NOT_INIT:模块未初始化
 * @return SV_WIFI_ERROR_CONNECT_FAILED:发起连接失败
 */
EXTERN_SV_SERVER_WIFI sv_wifi_err_t sv_server_wifi_start(void);

/**
 * @brief 停止 WiFi 投屏 (断开 TCP + 断开链路 + 复位状态机)
 * @return SV_WIFI_OK:成功, 其他:失败
 */
EXTERN_SV_SERVER_WIFI sv_wifi_err_t sv_server_wifi_stop(void);

/**
 * @brief 向投屏服务器发送数据 (上行)
 * @param[in] data 待发送数据缓冲区 (不可为 NULL)
 * @param[in] len  数据长度 (字节)
 * @return SV_WIFI_OK:成功
 * @return SV_WIFI_ERROR_NOT_INIT:模块未初始化 / TCP 未建立
 * @return SV_WIFI_ERROR_SEND_FAILED:发送失败
 * @note  内部处理部分写入, 返回值 < len 需补发
 */
EXTERN_SV_SERVER_WIFI sv_wifi_err_t sv_server_wifi_send(
    const sv_uint8_t *data, sv_uint32_t len);

/**
 * @brief 检查服务层 WiFi 模块是否已初始化
 * @return SV_TRUE:已初始化, SV_FALSE:未初始化
 */
EXTERN_SV_SERVER_WIFI sv_bool_t sv_server_wifi_check_state(void);

/**
 * @brief 查询当前 WiFi 状态机状态
 * @return 当前状态 (sv_wifi_state_t)
 */
EXTERN_SV_SERVER_WIFI sv_wifi_state_t sv_server_wifi_get_state(void);

/**
 * @brief 从 WiFi 事件队列读取事件数据 (非阻塞)
 * @param[out] event 事件消息输出指针 (不可为 NULL)
 * @return SV_OS_OK:成功读取, SV_OS_ERROR:队列为空
 * @note  App 层通过此接口获取 WiFi 链路事件 (连接/断开/IP 就绪), 替代直接注册回调
 */
EXTERN_SV_SERVER_WIFI sv_err_t sv_server_wifi_read_msg(
    sv_wifi_event_msg_t *event);

/**
 * @brief 获取一帧解析好的显示数据 (非阻塞)
 * @param[out] frame 显示帧描述符输出指针 (不可为 NULL)
 * @return SV_WIFI_OK:成功取到一帧 (frame->data 指向 Server 内部帧缓存)
 * @return SV_WIFI_ERROR:暂无新帧
 * @note  Server 内部已完成网络包解析与组帧; 调用方拿到 frame->data 后
 *        直接交给 LVGL 显示, 使用完毕必须调用 sv_server_wifi_release_frame 归还
 */
EXTERN_SV_SERVER_WIFI sv_wifi_err_t sv_server_wifi_get_frame(
    sv_wifi_frame_t *frame);

/**
 * @brief 归还显示帧 (get 与 release 必须成对)
 * @param[in] frame 由 sv_server_wifi_get_frame 取得的帧描述符
 * @return SV_WIFI_OK:成功, 其他:失败
 * @note  归还后 Server 方可复用该帧缓冲, 归还前不会覆写正在显示的帧
 */
EXTERN_SV_SERVER_WIFI sv_wifi_err_t sv_server_wifi_release_frame(
    sv_wifi_frame_t *frame);

#ifdef __cplusplus
}
#endif

#endif /* SV_SERVER_WIFI_H */
