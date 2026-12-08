/**
 * @file common_wifi.h
 * @brief WiFi 通用层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 * @note 供 Server / BSP / HAL 三层共享, 定义错误码、角色、状态机、事件与帧类型
 */

#ifndef COMMON_WIFI_H
#define COMMON_WIFI_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_COMMON_WIFI extern

/** @brief SSID 最大长度 (含结束符) */
#define COMMON_WIFI_SSID_MAX_LEN            33U

/** @brief 密码最大长度 (含结束符) */
#define COMMON_WIFI_PASSWORD_MAX_LEN        65U

/** @brief IP 地址字符串最大长度 (含结束符, IPv4 点分十进制) */
#define COMMON_WIFI_IP_STR_LEN              16U

/** @brief 单次扫描结果最大条目数 */
#define SV_WIFI_SCAN_RESULT_MAX             16U

/** @brief 单个网络包最大长度 (字节, 供 HAL/BSP 收包缓冲使用) */
#define SV_WIFI_PACKET_MAX                  1600U

/** @brief 单帧显示数据最大长度 (字节, 与投屏帧上限对齐)
 *  @note 128KB: 800x480 复杂画面 JPEG 可达 68KB+, 64KB 会导致首包 total_len 校验失败
 *        (日志 total_len=65545~68152 invalid, drop) */
#define SV_WIFI_FRAME_MAX                   (128U * 1024U)

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief WiFi 模块错误码 (范围: -100 ~ -199)
 */
typedef enum {
    SV_WIFI_OK                      = 1,        /* 操作成功                 */
    SV_WIFI_ERROR                   = -100,     /* 通用错误                 */
    SV_WIFI_ERROR_TIMEOUT           = -101,     /* 超时错误                 */
    SV_WIFI_ERROR_PARAM             = -102,     /* 参数错误                 */
    SV_WIFI_ERROR_NOT_INIT          = -103,     /* 未初始化                 */
    SV_WIFI_ERROR_BUSY              = -104,     /* 忙 (队列满/重入)         */
    SV_WIFI_ERROR_CONNECT_FAILED    = -105,     /* 连接失败                 */
    SV_WIFI_ERROR_DISCONNECTED      = -106,     /* 链路已断开               */
    SV_WIFI_ERROR_SEND_FAILED       = -107,     /* 发送失败                 */
    SV_WIFI_ERROR_NO_MEMORY         = -108      /* 内存不足                 */
} sv_wifi_err_t;

/**
 * @brief WiFi 工作角色枚举 (跨层共享)
 * @note  STA    : 设备作为站点连接外部 AP (如手机热点)
 *        SOFTAP : 设备作为热点, 手机连接入设备
 */
typedef enum {
    SV_WIFI_ROLE_STA    = 0,        /* 站点模式: 连接外部 AP         */
    SV_WIFI_ROLE_SOFTAP = 1,        /* 软 AP 模式: 设备作为热点      */
    SV_WIFI_ROLE_MAX
} sv_wifi_role_t;

/**
 * @brief WiFi 链路/会话状态枚举 (Server 层状态机)
 * @note  IDLE → CONNECTING → CONNECTED → NETIF_READY → TCP_CONNECTED → STREAMING
 */
typedef enum {
    SV_WIFI_STATE_IDLE          = 0,    /* 空闲, 未连接                 */
    SV_WIFI_STATE_CONNECTING    = 1,    /* 连接 AP 中                   */
    SV_WIFI_STATE_CONNECTED     = 2,    /* AP 已连接 (链路 up)          */
    SV_WIFI_STATE_NETIF_READY   = 3,    /* 网卡就绪, 已获取 IP          */
    SV_WIFI_STATE_TCP_CONNECTED = 4,    /* TCP 通道已建立               */
    SV_WIFI_STATE_STREAMING     = 5     /* 投屏数据流传输中             */
} sv_wifi_state_t;

/**
 * @brief WiFi 事件类型枚举 (HAL/BSP → Server → App)
 */
typedef enum {
    SV_WIFI_EVENT_READY         = 0,    /* 模块就绪                     */
    SV_WIFI_EVENT_CONNECTED     = 1,    /* AP 连接成功                  */
    SV_WIFI_EVENT_DISCONNECTED  = 2,    /* AP 断开                      */
    SV_WIFI_EVENT_GOT_IP        = 3,    /* 获取到 IP (网卡就绪)         */
    SV_WIFI_EVENT_SCAN_RESULT   = 4,    /* 扫描结果                     */
    SV_WIFI_EVENT_DATA_RECEIVED = 5,    /* 收到数据                     */
    SV_WIFI_EVENT_TCP_CONNECTED = 6,    /* TCP 通道建立成功             */
    SV_WIFI_EVENT_TCP_CLOSED    = 7     /* TCP 通道关闭                 */
} sv_wifi_event_type_t;

/**
 * @brief 接收数据事件载荷结构体
 */
typedef struct {
    sv_uint8_t      *data;              /* 数据指针 (回调内需立即拷贝)  */
    sv_uint32_t      len;               /* 数据长度                     */
} sv_wifi_event_data_t;

/**
 * @brief IP 就绪事件载荷结构体
 */
typedef struct {
    sv_uint8_t       ip[COMMON_WIFI_IP_STR_LEN];    /* IP 地址 (点分十进制) */
    sv_uint8_t       is_valid;                      /* 1=有效 0=无效        */
} sv_wifi_event_ip_t;

/**
 * @brief 连接/断开状态载荷结构体
 */
typedef struct {
    sv_uint8_t       status;            /* 连接状态: 1=已连接 0=已断开  */
    sv_uint8_t       is_valid;          /* 1=有效 0=无效                */
} sv_wifi_event_conn_t;

/**
 * @brief 单条扫描结果
 */
typedef struct {
    sv_uint8_t       ssid[COMMON_WIFI_SSID_MAX_LEN];/* SSID                 */
    sv_int8_t        rssi;                          /* 信号强度 (dBm)       */
    sv_uint8_t       is_valid;                      /* 1=有效 0=无效        */
} sv_wifi_event_scan_item_t;

/**
 * @brief 扫描结果列表
 */
typedef struct {
    sv_wifi_event_scan_item_t list[SV_WIFI_SCAN_RESULT_MAX]; /* 扫描结果列表 */
    sv_uint8_t                count;                         /* 实际有效数量 */
} sv_wifi_event_scan_t;

/**
 * @brief WiFi 事件载荷 (所有事件数据平铺, 按 event 类型取有效成员)
 */
typedef struct {
    sv_wifi_event_data_t        data;       /* 数据事件 (DATA_RECEIVED)        */
    sv_wifi_event_ip_t          ip;         /* IP 就绪 (GOT_IP)                */
    sv_wifi_event_conn_t        conn;       /* 连接状态 (CONNECTED/DISCONNECTED)*/
    sv_wifi_event_scan_item_t   scan;       /* 单条扫描结果 (SCAN_RESULT)      */
} sv_wifi_event_info_t;

/**
 * @brief WiFi 事件回调参数 (HAL/BSP → Server 之间传递)
 */
typedef struct {
    sv_wifi_event_type_t        event;      /* 事件类型                        */
    sv_wifi_event_info_t        info;       /* 事件数据                        */
} sv_wifi_event_t;

/**
 * @brief Server 层 WiFi 事件消息 (队列消息体, Server → App 传递)
 */
typedef struct {
    sv_wifi_event_type_t        event;      /* 事件类型                        */
    sv_wifi_event_info_t        info;       /* 事件数据                        */
} sv_wifi_event_msg_t;

/**
 * @brief 显示数据类型枚举 (与 ble_user_data_type_t 语义对齐)
 */
typedef enum {
    SV_WIFI_DATA_JPEG     = 0,      /* JPEG 图片帧                  */
    SV_WIFI_DATA_MP3      = 1,      /* 音频帧                       */
    SV_WIFI_DATA_NAV_INFO = 2,      /* 导航信息帧                   */
    SV_WIFI_DATA_MAX
} sv_wifi_data_type_t;

/**
 * @brief 显示帧描述符 (Server 解析网络包后输出给 App 用于显示)
 * @note  data 指向 Server 内部帧缓存, 使用完毕必须调用 release 归还,
 *        释放前 Server 不会复用该缓冲 (防止写出正在显示的帧)
 */
typedef struct {
    sv_uint8_t          *data;      /* 帧数据地址 (只读, 不可改写)   */
    sv_uint32_t          len;       /* 帧数据长度 (字节)             */
    sv_wifi_data_type_t  type;      /* 数据类型                      */
    sv_uint32_t          index;     /* 帧槽索引 (归还时用于定位)     */
} sv_wifi_frame_t;

/**
 * @brief WiFi 事件回调函数类型
 * @param event 事件数据指针 (输入)
 * @note 回调在 SDK/驱动上下文中执行, 不应做耗时操作
 */
typedef void (*sv_wifi_event_callback_t)(sv_wifi_event_t *event);

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* COMMON_WIFI_H */
