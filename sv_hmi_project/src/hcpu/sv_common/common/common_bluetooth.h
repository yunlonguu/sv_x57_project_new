/**
 * @file common_bluetooth.h
 * @brief 蓝牙 通用层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 *
 * @note 本文件存放蓝牙跨层共享的类型 (无 server/bsp/hal 前缀)。
 */

#ifndef COMMON_BLUETOOTH_H
#define COMMON_BLUETOOTH_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_uart.h"   /* 复用 UART 公共枚举 (sv_bt_uart_link_cfg_t) */
#include "common_i2c.h"    /* 复用 I2C 公共枚举 (sv_bt_i2c_link_cfg_t)  */

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_COMMON_BLUETOOTH extern

/** @brief MAC地址字符串最大长度(含结束符) */
#define COMMON_BT_MAC_STR_LEN               18U

/** @brief MAC地址二进制长度(字节) */
#define COMMON_BT_MAC_BIN_LEN               6U
/** @brief 蓝牙设备名称最大长度(含结束符) */
#define COMMON_BT_NAME_MAX_LEN              32U
/** @brief 电话号码字符串最大长度(含结束符, 用于 PHONE_DIAL 参数约束) */
#define COMMON_BT_PHONE_NUM_MAX_LEN      32U
/** @brief PBAP 单条字段最大长度(含结束符), 与 BT_NOTIFY_PBAP_MAX_VCARD_SIZE(20)+1 对齐 */
#define SV_BT_PBAP_FIELD_MAX_LEN         21U
/** @brief PBAP 单类结果条目上限(电话本/通话记录各 128 条) */
#define SV_BT_PBAP_ENTRY_MAX             128U
/** @brief 已配对设备列表上限 */
#define SV_BT_PAIRED_DEV_MAX             16U
/** @brief 扫描结果列表上限 */
#define SV_BT_SCAN_RESULT_MAX            16U
/** @brief 歌名/歌手文本最大长度(含结束符, 与 SDK AVRCP_MAX_SONG_NAME_LEN 对齐) */
#define SV_BT_LYRICS_TEXT_MAX_LEN        128U

/** @brief BLE串行传输 cate_id: 版本请求/应答通道 (需与手机端一致)
 *  @note 与 SDK 侧 BLE_DFU_CATEID 同值 (见 bf0_sibles_serial_trans_service.h):
 *        手机端在此通道发 msg 40 版本请求, 板子回 msg 41 应答
 *        (两号对应 SDK DFU 协议的 DFU_IMAGE_PACKAGE_PACKET_REQ/_RSP, 见 dfu_protocol.h)
 *  @note 该 cate 在 SDK 中本属 DFU/OTA, 若日后启用 SDK DFU, HAL 侧本条注册会与之
 *        重复(同一 cate 只能注册一处), 届时需删除 HAL 侧注册 */
#define SV_BT_BLE_CATE_DFU               0x01U
/** @brief BLE串行传输单帧数据最大长度(字节, 协议长度域为uint16; 上行/下行通用) */
#define SV_BT_BLE_DATA_MAX_LEN           65535U

/**
 * @brief BLE上行数据通道是否由HAL层统一接管 (跨层开关)
 * @note 1 = HAL 负责串行传输服务初始化/广播/数据收包与槽缓冲,
 *           App 层同名 cate_id 注册必须关闭(各 App 文件按本宏门控);
 *       0 = HAL 不注册, 沿用 App 层各自注册 (过渡/回退用)
 * @note 同一个 cate_id 只能注册一处: SDK 分发"命中即 break", 重复注册时
 *       实际生效者取决于链接顺序(不可控)
 */
#define SV_BT_BLE_TAKEOVER_BY_HAL        1U

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief 蓝牙模块错误码 (范围: -100 ~ -199)
 */
typedef enum {
    SV_BT_OK                     = 1,       /* 操作成功                 */
    SV_BT_ERROR                  = -100,    /* 通用错误                 */
    SV_BT_ERROR_TIMEOUT          = -101,    /* 超时错误                 */
    SV_BT_ERROR_PARAM            = -102,    /* 参数错误                 */
    SV_BT_ERROR_NOT_INIT         = -103,    /* 未初始化                 */
    SV_BT_ERROR_BUSY             = -104,    /* 服务忙(有未完成命令)     */
    SV_BT_ERROR_SEND_FAILED      = -105,    /* 发送失败                 */
    SV_BT_ERROR_NO_RESPONSE      = -106,    /* 模组无响应               */
    SV_BT_ERROR_NOT_SUPPORT      = -107,    /* 功能未支持(预留/占位)    */
    SV_BT_ERROR_NOT_CONNECTED    = -108     /* 未连接(无可用链路)       */
} sv_bluetooth_err_t;
/**
 * @brief 蓝牙远端设备角色枚举 (跨层共享, 用于扫描结果/连接管理)
 * @note  与 hal_bluetooth.c 中 sv_bt_role_t 语义对齐:
 *        UNKNOWN = 无法识别, PHONE = 手机, EARPHONE = 耳机
 */
typedef enum {
    SV_BT_DEV_ROLE_UNKNOWN  = 0,    /* 未知设备 (未识别出类型)           */
    SV_BT_DEV_ROLE_PHONE    = 1,    /* 手机 (CoD Major=0x02)             */
    SV_BT_DEV_ROLE_EARPHONE = 2     /* 耳机/音频设备 (CoD Major=0x04)    */
} sv_bt_dev_role_t;

/**
 * @brief 蓝牙处理模式枚举 (跨层共享)
 * @note  决定蓝牙的承载形态: 外接AT指令模组 或 板载蓝牙芯片
 */
typedef enum {
    SV_BT_MODE_MODULE = 0,     /* 蓝牙模组 (外接AT指令模组, 需链路配置) */
    SV_BT_MODE_CHIP   = 1,     /* 蓝牙芯片 (板载蓝牙芯片, 独立初始化)   */
    SV_BT_MODE_MAX
} sv_bt_mode_t;

/**
 * @brief 蓝牙模组类型枚举 (跨层共享, Server/BSP 通用模组型号标识)
 * @note  仅 sv_bt_mode_t == SV_BT_MODE_MODULE 时有效
 * @note  模组型号唯一决定其物理链路: 例如 BT936E 固定使用 UART
 */
typedef enum {
    SV_BT_MODULE_BT936E = 0,     /* BT936E系列模组 (UART链路) */
    SV_BT_MODULE_BT9572 = 1,     /* BT9572系列模组 */
    SV_BT_MODULE_MAX
} sv_bt_module_type_t;

/**
 * @brief 蓝牙UART链路配置 (跨层共享, 复用UART公共枚举)
 * @note 使用 UART 链路的模组 (如 BT936E) 使用本配置
 */
typedef struct {
    sv_uint32_t             physical_channel;   /* UART物理通道号          */
    sv_uint32_t             baudrate;           /* 波特率(bps)             */
    sv_uart_data_bits_t     data_bits;          /* 数据位                  */
    sv_uart_stop_bits_t     stop_bits;          /* 停止位                  */
    sv_uart_parity_t        parity;             /* 校验位                  */
    sv_uart_flow_control_t  flow_control;       /* 流控                    */
} sv_bt_uart_link_cfg_t;

/**
 * @brief 蓝牙I2C链路配置 (跨层共享, 复用I2C公共枚举)
 * @note 使用 I2C 链路的模组使用本配置 (当前无模组使用, 预留)
 */
typedef struct {
    sv_uint8_t          physical_channel;   /* I2C物理通道号           */
    sv_uint16_t         slave_addr;         /* 从机地址 (7/10位原始值) */
    sv_i2c_speed_mode_t speed_mode;         /* 速率模式 (100/400/1000kHz) */
    sv_i2c_addressing_t addressing;         /* 寻址模式 (7位/10位)     */
} sv_bt_i2c_link_cfg_t;

/**
 * @brief 蓝牙通讯链路配置集合 (跨层共享)
 * @note 由模组型号决定使用哪个成员 (如 BT936E → uart), 未使用的成员无效
 */
typedef struct {
    sv_bt_uart_link_cfg_t   uart;       /* UART链路参数 (BT936E 使用)     */
    sv_bt_i2c_link_cfg_t    i2c;        /* I2C链路参数  (预留)            */
} sv_bt_link_cfg_t;

/**
 * @brief 芯片模式配置 (预留, 跨层共享)
 */
typedef struct {
    sv_uint32_t     reserved;                       /* 预留字段            */
} sv_bt_chip_cfg_t;

/**
 * @brief 蓝牙通用配置结构体 (BSP/Server/App 各层共用)
 * @note 承载蓝牙模块的通用配置参数; 各层默认配置结构体统一以本类型作为成员,
 *       避免BSP层与Server层重复定义同构结构体
 * @note mode_cfg 仅在 bt_mode == SV_BT_MODE_MODULE 时使用,
 *       芯片模式下该结构无效 (chip 字段为后续扩展预留)
 * @note 链路(如UART)由模组型号决定, 故不再携带 comm_type
 */
typedef struct {
    sv_bt_mode_t            bt_mode;        /* 蓝牙处理模式            */
    struct {
        sv_bt_module_type_t module;         /* 模组类型 (仅MODULE有效) */
        sv_bt_chip_cfg_t    chip;           /* 芯片模式配置(预留)      */
    } mode_cfg;
} sv_bluetooth_cfg_t;

/**
 * @brief 蓝牙命令类型 (统一承载 BT/BLE分类/设备槽位/媒体与电话动作)
 * @note  原 sv_bluetooth_cmd_type_t 枚举已扩展并更名为 sv_bt_cmd_id_t,
 *        所有分类信息(经典/低功耗、手机/耳机槽位、动作)直接体现在枚举值上。
 */
typedef enum {
    SV_BT_CMD_QUERY_VERSION        = 0,     /* 查询版本号                 */
    SV_BT_CMD_SET_NAME             = 1,     /* 设置设备名称               */
    SV_BT_CMD_START_SCAN           = 3,     /* 开始扫描(兼容旧接口)       */
    SV_BT_CMD_STOP_SCAN            = 4,     /* 停止扫描                   */
    SV_BT_CMD_SEND_DATA            = 7,     /* 发送数据                   */
    SV_BT_CMD_SOFT_RESET           = 8,     /* 软复位                     */
    SV_BT_CMD_QUERY_MAC_BT         = 9,     /* 查询经典蓝牙MAC            */
    SV_BT_CMD_QUERY_MAC_BLE        = 10,    /* 查询低功耗蓝牙MAC          */
    SV_BT_CMD_QUERY_NAME_BT        = 11,    /* 查询经典蓝牙名称           */
    SV_BT_CMD_QUERY_NAME_BLE       = 12,    /* 查询低功耗蓝牙名称         */
    SV_BT_CMD_START_SCAN_BT        = 13,    /* 启动经典蓝牙扫描           */
    SV_BT_CMD_START_SCAN_BLE       = 14,    /* 启动低功耗蓝牙扫描         */
    SV_BT_CMD_CONNECT_PHONE        = 15,    /* 连接手机                   */
    SV_BT_CMD_CONNECT_EARPHONE1    = 16,    /* 连接耳机1                  */
    SV_BT_CMD_CONNECT_EARPHONE2    = 17,    /* 连接耳机2                  */
    SV_BT_CMD_DISCONNECT_PHONE     = 18,    /* 断开手机                   */
    SV_BT_CMD_DISCONNECT_EARPHONE1 = 19,    /* 断开耳机1                  */
    SV_BT_CMD_DISCONNECT_EARPHONE2 = 20,    /* 断开耳机2                  */
    SV_BT_CMD_QUERY_BT_PAIR        = 21,    /* 查询经典蓝牙配对信息       */
    SV_BT_CMD_CLEAR_BT_PAIR        = 22,    /* 清除经典蓝牙配对信息       */
    SV_BT_CMD_MEDIA_PREV           = 23,    /* 上一曲                     */
    SV_BT_CMD_MEDIA_NEXT           = 24,    /* 下一曲                     */
    SV_BT_CMD_MEDIA_PLAY           = 25,    /* 播放音乐                   */
    SV_BT_CMD_MEDIA_PAUSE          = 26,    /* 暂停音乐                   */
    SV_BT_CMD_PHONE_DIAL           = 27,    /* 拨打电话(带号码参数)       */
    SV_BT_CMD_PHONE_ANSWER         = 28,    /* 接听电话                   */
    SV_BT_CMD_PBAP_ACCESS          = 29,    /* 通讯录访问(PBAP)           */
    SV_BT_CMD_PBAP_DISCONNECT      = 30,    /* 停止通讯录上报             */
    SV_BT_CMD_QUERY_MISSED_CALL    = 31,    /* 未接电话查询(PBAP_MCH)     */
    SV_BT_CMD_QUERY_ANSWERED_CALL  = 32,    /* 已接电话查询(PBAP_ICH)     */
    SV_BT_CMD_QUERY_DIALED_CALL    = 33,    /* 已拨电话查询(PBAP_OCH)     */
    SV_BT_CMD_QUERY_ALL_CALL       = 34,    /* 全部通话记录查询(PBAP_CCH) */
    SV_BT_CMD_DELETE_BT_PAIR_DEV   = 35,    /* 删除指定经典蓝牙配对设备   */
    SV_BT_CMD_HFP_DIAL             = 36,    /* HFP拨号(通过手机)          */
    SV_BT_CMD_INTERCOM_START       = 37,    /* 启动双耳机对讲             */
    SV_BT_CMD_INTERCOM_STOP        = 38,    /* 停止双耳机对讲             */

    SV_BT_CMD_MAX
} sv_bluetooth_cmd_type_t;
/**
 * @brief 蓝牙事件类型 (模组主动上报 + 命令执行结果)
 */
typedef enum {
    SV_BT_EVENT_READY            = 0,       /* 蓝牙就绪                 */
    SV_BT_EVENT_CONNECT_PHONE    = 1,       /* 连接手机                 */
    SV_BT_EVENT_CONNECT_EAR1     = 2,       /* 连接耳机1                */
    SV_BT_EVENT_CONNECT_EAR2     = 3,       /* 连接耳机2                */
    SV_BT_EVENT_DISCONN_PHONE    = 4,       /* 断开手机                 */
    SV_BT_EVENT_DISCONN_EAR1     = 5,       /* 断开耳机1                */
    SV_BT_EVENT_DISCONN_EAR2     = 6,       /* 断开耳机2                */
    SV_BT_EVENT_DATA_RECEIVED    = 7,       /* 收到数据                 */
    SV_BT_EVENT_SCAN_RESULT      = 8,       /* 扫描结果                 */
    SV_BT_EVENT_CMD_DONE         = 9,       /* 表示事件命令已经执行完    */
    SV_BT_EVENT_PBAP_PHONEBOOK   = 10,      /* 电话本(联系人)结果       */
    SV_BT_EVENT_PBAP_CALLLOG     = 11,      /* 通话记录(所有)结果       */
    SV_BT_EVENT_PBAP_STAT        = 12,      /* PBAP 通道连接/断开状态   */
    SV_BT_EVENT_QUERY_PAIR       = 13,      /* 查询配对信息结果         */
    SV_BT_EVENT_DELETE_PAIR      = 14,      /* 删除(全部)配对信息结果   */
    SV_BT_EVENT_DELETE_PAIR_DEV  = 15,      /* 删除指定配对设备结果     */
    SV_BT_EVENT_MEDIA_PREV       = 16,      /* 上一曲                   */
    SV_BT_EVENT_MEDIA_NEXT       = 17,      /* 下一曲                   */
    SV_BT_EVENT_MEDIA_STATUS     = 18,      /* 音乐播放状态(停止/播放/暂停) */
    SV_BT_EVENT_LYRICS           = 19,      /* 歌词结果                 */
    SV_BT_EVENT_PLIST_INFO       = 20,      /* 配对信息结果             */
    SV_BT_EVENT_DELETE_PLIST     = 21,      /* 删除所有配对信息结果     */
    SV_BT_EVENT_DELETE_PLIST_MAC = 22,      /* 删除指定配对信息         */
    SV_BT_EVENT_LOCAL_NAME       = 23,      /* 收到本地蓝牙名称         */
    SV_BT_EVENT_LOCAL_MAC        = 24,      /* 收到本地蓝牙MAC地址      */
    SV_BT_EVENT_CALLLOG_MISSED   = 25,      /* 未接电话记录结果         */
    SV_BT_EVENT_CALLLOG_ANSWERED = 26,      /* 已接电话记录结果         */
    SV_BT_EVENT_CALLLOG_DIALED   = 27,      /* 已拨电话记录结果         */
    SV_BT_EVENT_CALLLOG_ALL      = 28,      /* 全部通话记录结果         */
    SV_BT_AT_EVENT_NONE          = 29,      /* 无对应事件(AT关键字已识别但无事件可上报, 仅记录日志) */
    SV_BT_EVENT_BLE_STATE        = 30       /* BLE连接状态变化(广播中/已连接/已断开) */
} sv_bluetooth_event_type_t;

/**
 * @brief 接收数据事件
 */
typedef struct {
    sv_uint8_t      *data;                        /* 数据指针                */
    sv_uint32_t      len;                         /* 数据长度                */
} sv_bt_event_data_t;

/**
 * @brief 单条扫描结果
 */
typedef struct {
    sv_uint8_t             mac[COMMON_BT_MAC_STR_LEN];  /* MAC地址                 */
    sv_uint8_t             name[COMMON_BT_NAME_MAX_LEN];/* 设备名称                */
    sv_int8_t               rssi;                        /* 信号强度(dBm)           */
    sv_uint8_t             is_valid;                     /* 1=有效 0=无效           */
    sv_bt_dev_role_t       dev_role;                     /* 设备角色: 手机/耳机/未知 */
} sv_bt_event_scan_data_t;

/**
 * @brief 扫描结果条目 (数据数组 + 个数)
 * @note data 为定长数组; count 为实际有效条数(<= SV_BT_SCAN_RESULT_MAX)
 */
typedef struct {
    sv_bt_event_scan_data_t data[SV_BT_SCAN_RESULT_MAX];   /* 扫描结果数据 */
    sv_uint16_t             count;                         /* 实际个数     */
} sv_bt_event_scan_item_t;

/**
 * @brief 电话本(联系人)单条结果 — 由 SV_BT_EVENT_PBAP_PHONEBOOK 逐条承载
 */
typedef struct {
    sv_uint8_t  number[SV_BT_PBAP_FIELD_MAX_LEN]; /* 号码 */
    sv_uint8_t  name[SV_BT_PBAP_FIELD_MAX_LEN];   /* 姓名 */
    sv_int8_t   is_invalid;                       /* 1=无效/未填 0=有效 */
} sv_bt_event_call_book_data_t;

/**
 * @brief 电话本(联系人)条目 (数据数组 + 个数)
 * @note data 为定长数组; count 为实际有效条数(<= SV_BT_PBAP_ENTRY_MAX)
 */
typedef struct {
    sv_bt_event_call_book_data_t data[SV_BT_PBAP_ENTRY_MAX];   /* 联系人数据 */
    sv_uint16_t                  count;                        /* 实际个数   */
} sv_bt_event_call_book_item_t;

/**
 * @brief 通话记录单条结果 — 由 SV_BT_EVENT_PBAP_CALLLOG 逐条承载
 */
typedef struct {
    sv_uint8_t  number[SV_BT_PBAP_FIELD_MAX_LEN]; /* 号码 */
    sv_uint8_t  name[SV_BT_PBAP_FIELD_MAX_LEN];   /* 姓名 */
    sv_uint8_t  time[SV_BT_PBAP_FIELD_MAX_LEN];   /* 时间 */
    sv_int8_t   is_invalid;                       /* 1=无效/未填 0=有效 */
} sv_bt_event_call_record_data_t;

/**
 * @brief 通话记录条目 (数据数组 + 个数)
 * @note data 为定长数组; count 为实际有效条数(<= SV_BT_PBAP_ENTRY_MAX)
 */
typedef struct {
    sv_bt_event_call_record_data_t data[SV_BT_PBAP_ENTRY_MAX];   /* 通话记录数据 */
    sv_uint16_t                    count;                        /* 实际个数     */
} sv_bt_event_call_record_item_t;

/**
 * @brief PBAP 通道连接/断开状态 — 由 SV_BT_EVENT_PBAP_STAT 承载
 */
typedef struct {
    sv_uint8_t  connected;    /* 断开状态: 1=PBAP 已连接  0=已断开            */
    sv_uint8_t  is_valid;     /* 是否有效: 1=状态数据有效(st!=NULL) 0=无效    */
} sv_bt_event_pbap_stat_t;

/**
 * @brief BLE 上行数据通道状态 (跨层共享, 与具体业务无关)
 * @note 状态由 HAL 层数据通道维护, 经 BSP/Server 逐层透传供上层查询
 * @note 定义在事件数据结构之前: sv_bt_event_ble_state_t 依赖本枚举
 */
typedef enum {
    SV_BT_BLE_STATE_IDLE      = 0,   /* 空闲: 通道未启动                 */
    SV_BT_BLE_STATE_ADV       = 1,   /* 广播中: 等待手机连接             */
    SV_BT_BLE_STATE_STREAMING = 2,   /* 数据中: 已连接并接收上行数据     */
    SV_BT_BLE_STATE_ERROR     = 3    /* 错误: 通道异常(恢复策略待定)     */
} sv_bt_ble_state_t;

/**
 * @brief BLE 通道连接状态 — 由 SV_BT_EVENT_BLE_STATE 承载
 * @note state 取 sv_bt_ble_state_t, 其中 STREAMING = 已连接手机(可下发数据)
 */
typedef struct {
    sv_bt_ble_state_t  state;      /* BLE 通道状态 (sv_bt_ble_state_t) */
    sv_uint8_t         is_valid;   /* 是否有效: 1=状态有效 0=无效      */
    sv_uint16_t        mtu;        /* 协商后的 ATT MTU: 未协商 = 23,
                                      协商完成 = 手机请求值(通常 247);
                                      上层据此判断"链路握手是否完成/单包能装多大" */
} sv_bt_event_ble_state_t;

/**
 * @brief 设备连接状态 — 由手机/耳机连接/断开事件承载
 */
typedef struct {
    sv_uint8_t  status;       /* 连接状态: 1=已连接 0=已断开                  */
    sv_uint8_t  is_valid;     /* 是否有效: 1=状态有效 0=无效                  */
} sv_bt_event_conn_stat_t;

/**
 * @brief 音乐信息事件 — 由 SV_BT_EVENT_LYRICS 承载
 * @note  歌名/歌手为定长静态数组, 上报方拷贝文本并保证以 '\0' 结尾, 无指针生命周期问题
 *        song_len/singer_len 为实际文本长度(不含结束符)
 *        total_time 标准 AVRCP 不提供, 预留字段默认填 0
 */
typedef struct {
    sv_uint8_t  song_name[SV_BT_LYRICS_TEXT_MAX_LEN];   /* 歌名文本 (定长, 含结束符) */
    sv_uint32_t song_len;                               /* 歌名实际长度 (不含结束符) */
    sv_uint8_t  singer_name[SV_BT_LYRICS_TEXT_MAX_LEN]; /* 歌手文本 (定长, 含结束符) */
    sv_uint32_t singer_len;                             /* 歌手实际长度 (不含结束符) */
    sv_uint32_t total_time;                             /* 歌曲总时长(ms), 0=未知    */
    sv_uint32_t cur_time;                               /* 当前播放进度(ms)          */
} sv_bt_event_lyrics_t;

/**
 * @brief 本地蓝牙名称事件 — 由 SV_BT_EVENT_LOCAL_NAME 承载
 */
typedef struct {
    sv_uint8_t  name[COMMON_BT_NAME_MAX_LEN];  /* 本地蓝牙名称           */
    sv_uint8_t  is_valid;                       /* 1=名称有效 0=无效     */
} sv_bt_event_local_name_t;

/**
 * @brief 本地蓝牙MAC地址事件 — 由 SV_BT_EVENT_LOCAL_MAC 承载
 */
typedef struct {
    sv_uint8_t  mac[COMMON_BT_MAC_BIN_LEN];  /* 本地蓝牙MAC地址(6字节)   */
    sv_uint8_t  is_valid;                    /* 1=MAC有效 0=无效         */
} sv_bt_event_local_mac_t;

/**
 * @brief 单条已配对设备信息 — 由 SV_BT_EVENT_QUERY_PAIR 列表承载
 */
typedef struct {
    sv_uint8_t  mac[COMMON_BT_MAC_STR_LEN];        /* MAC地址(字符串)        */
    sv_uint8_t  name[COMMON_BT_NAME_MAX_LEN];      /* 设备名称               */
    sv_uint8_t  is_valid;                           /* 1=本条有效 0=无效(空槽位) */
} sv_bt_event_paired_data_t;

/**
 * @brief 已配对设备条目 (数据数组 + 个数)
 * @note data 为定长数组; count 为实际有效条数(<= SV_BT_PAIRED_DEV_MAX)
 */
typedef struct {
    sv_bt_event_paired_data_t data[SV_BT_PAIRED_DEV_MAX];   /* 配对设备数据 */
    sv_uint16_t               count;                        /* 实际个数     */
} sv_bt_event_paired_item_t;

/**
 * @brief 删除配对结果 — 由 SV_BT_EVENT_DELETE_PAIR / DELETE_PAIR_DEV 共用
 */
typedef struct {
    sv_uint8_t  result;    /* 0=成功 非0=失败 */
    sv_uint8_t  is_valid;  /* 1=结果有效 0=无效 */
} sv_bt_event_pair_del_t;

/**
 * @brief 命令执行完成事件
 */
typedef struct {
    sv_bluetooth_cmd_type_t cmd_type;   /* 完成的命令类型            */
    sv_int8_t               rtn_code;   /* 返回码(0=成功, 负=错误)   */
    sv_uint8_t             *resp_data;  /* 响应数据指针(可为NULL)    */
    sv_uint32_t             resp_len;   /* 响应数据长度              */
} sv_bt_event_cmd_done_t;

/**
 * @brief 媒体播放状态取值 — sv_bt_event_media_status_t.status 的取值
 * @note 与 AVRCP 上报的 +PLAYSTAT 状态值一致:
 *       0~2 精确对应; 3(FastForwarding)/4(FastRewinding) 按播放处理
 */
typedef enum {
    SV_BT_MEDIA_STOPPED = 0,    /* 停止     */
    SV_BT_MEDIA_PLAYING = 1,    /* 播放中   */
    SV_BT_MEDIA_PAUSED  = 2     /* 暂停     */
} sv_bt_media_status_t;

/**
 * @brief 媒体播放状态事件 — 由 SV_BT_EVENT_MEDIA_STATUS 承载
 */
typedef struct {
    sv_bt_media_status_t status;    /* 播放状态 (sv_bt_media_status_t) */
} sv_bt_event_media_status_t;

/**
 * @brief 蓝牙回调数据结构体 (所有事件数据平铺, App 根据 event 类型选择有效字段)
 */
typedef struct {
    sv_bt_event_data_t                  data;           /* 数据事件                */
    sv_bt_event_scan_data_t             scan;           /* 扫描事件                */
    sv_bt_event_cmd_done_t              cmd_done;       /* 命令执行完成(仅 CMD_DONE 时有效) */
    sv_bt_event_call_book_data_t        call_book;      /* 电话本结果(仅 PBAP_PHONEBOOK 时有效) */
    sv_bt_event_call_record_data_t      call_record;    /* 通话记录结果(仅 PBAP_CALLLOG 时有效) */
    sv_bt_event_pbap_stat_t             pbap_stat;      /* PBAP 连接/断开(仅 PBAP_STAT 时有效) */
    sv_bt_event_paired_data_t             pair_list;      /* 配对列表(仅 QUERY_PAIR 时有效) */
    sv_bt_event_pair_del_t              pair_del;       /* 删除配对结果(仅 DELETE_PAIR/DELETE_PAIR_DEV 时有效) */
    sv_bt_event_lyrics_t                lyrics;         /* 歌词结果(仅 LYRICS 时有效) */
    sv_bt_event_local_name_t            local_name;     /* 本地名称(仅 LOCAL_NAME 时有效) */
    sv_bt_event_local_mac_t             local_mac;      /* 本地MAC(仅 LOCAL_MAC 时有效)   */
    sv_bt_event_conn_stat_t             phone_conn;     /* 手机连接状态(仅 CONNECT/DISCONN_PHONE 时有效) */
    sv_bt_event_conn_stat_t             ear1_conn;      /* 耳机1连接状态(仅 CONNECT/DISCONN_EAR1 时有效) */
    sv_bt_event_conn_stat_t             ear2_conn;      /* 耳机2连接状态(仅 CONNECT/DISCONN_EAR2 时有效) */
    sv_bt_event_media_status_t          media_status;   /* 媒体状态(仅 MEDIA_STATUS 时有效) */
    sv_bt_event_ble_state_t             ble_state;      /* BLE连接状态(仅 BLE_STATE 时有效) */
} sv_bluetooth_calb_data_t;

/**
 * @brief 蓝牙数据模型 (跨层共享: 列表类为"数据数组 + 个数"条目 + 各单条事件数据)
 * @note 与 sv_bluetooth_calb_data_t 的区别: 列表类字段(scan/call_book/call_record/pair_list)
 *       为条目类型(内含数据数组与 count), 供维护列表的上层使用;
 *       其余单条事件字段与 calb_data 同名同义
 * @note 各列表上限(宏): scan = SV_BT_SCAN_RESULT_MAX,
 *       call_book / call_record = SV_BT_PBAP_ENTRY_MAX, pair_list = SV_BT_PAIRED_DEV_MAX;
 *       各列表的实际有效条数由条目内的 count 表示
 */
typedef struct {
    sv_bt_event_scan_item_t             scan;           /* 扫描结果列表(数据数组 + 个数) */
    sv_bt_event_cmd_done_t              cmd_done;       /* 命令执行完成(仅 CMD_DONE 时有效) */
    sv_bt_event_call_book_item_t        call_book;      /* 电话本列表(数据数组 + 个数)   */
    sv_bt_event_call_record_item_t      call_record;    /* 通话记录列表(数据数组 + 个数) */
    sv_bt_event_pbap_stat_t             pbap_stat;      /* PBAP 连接/断开(仅 PBAP_STAT 时有效) */
    sv_bt_event_paired_item_t           pair_list;      /* 配对列表(数据数组 + 个数)     */
    sv_bt_event_pair_del_t              pair_del;       /* 删除配对结果(仅 DELETE_PAIR/DELETE_PAIR_DEV 时有效) */
    sv_bt_event_lyrics_t                lyrics;         /* 歌词结果(仅 LYRICS 时有效) */
    sv_bt_event_local_name_t            local_name;     /* 本地名称(仅 LOCAL_NAME 时有效) */
    sv_bt_event_local_mac_t             local_mac;      /* 本地MAC(仅 LOCAL_MAC 时有效)   */
    sv_bt_event_conn_stat_t             phone_conn;     /* 手机连接状态(仅 CONNECT/DISCONN_PHONE 时有效) */
    sv_bt_event_conn_stat_t             ear1_conn;      /* 耳机1连接状态(仅 CONNECT/DISCONN_EAR1 时有效) */
    sv_bt_event_conn_stat_t             ear2_conn;      /* 耳机2连接状态(仅 CONNECT/DISCONN_EAR2 时有效) */
    sv_bt_event_media_status_t          media_status;   /* 媒体状态(仅 MEDIA_STATUS 时有效) */
    sv_bt_event_ble_state_t             ble_state;      /* BLE连接状态(仅 BLE_STATE 时有效) */
} sv_bluetooth_data_t;

/**
 * @brief 蓝牙事件数据结构体 (底层→上层 回调的参数类型)
 * @note  内部 data 为 sv_bluetooth_calb_data_t (单条类型);
 *        列表类事件(扫描/PBAP/配对)逐条上报, 需要列表的上层自行累积
 */
typedef struct {
    sv_bluetooth_event_type_t event;              /* 事件类型                */
    sv_bluetooth_calb_data_t  data;
} sv_bluetooth_event_data_t;

/**
 * @brief 蓝牙事件回调函数类型
 * @param event 事件数据指针 (输入, 单条事件; 指针仅在本次回调内有效)
 * @note 回调在底层上下文中执行(外挂模组: AT解析上下文; 内置协议栈: BLE协议栈上下文):
 *       禁止阻塞/耗时操作/操作LVGL, 禁止在回调内下发蓝牙命令;
 *       需长期保存数据必须在回调内自行拷贝
 */
typedef void (*sv_bluetooth_event_callback_t)(sv_bluetooth_event_data_t *event);

/**
 * @brief BLE 上行数据句柄 (纯数据描述, 严禁携带显示/LVGL 等平台类型)
 * @note cate_id 用于区分业务通道: 当前仅 SOL2.0 投屏命令通道
 *       (SV_BT_BLE_CATE_DFU, 0x01), 由投屏中间件解析;
 *       数据缓冲由 HAL 层内部维护(多槽), 本句柄仅在"回调内 ~ 归还前"有效,
 *       未及时归还时 data 指针可能被后续数据覆写
 */
typedef struct {
    sv_uint8_t     *data;           /* 数据起始地址                     */
    sv_uint32_t     len;            /* 数据长度(字节)                   */
    sv_uint8_t      cate_id;        /* BLE串行传输通道ID(业务区分)      */
    sv_uint16_t     seq;            /* 帧序号(递增, 供丢帧/跳帧判断)    */
    sv_uint32_t     timestamp_ms;   /* 数据就绪时刻(tick, ms)           */
} sv_bt_ble_data_t;

/**
 * @brief BLE 上行数据就绪回调类型 (HAL 收完整帧后逐层上交, 直达用户)
 * @param data 数据句柄指针 (输入, 非空; cate_id 区分业务, data/len 为数据与长度)
 * @note 回调在 BLE 协议栈上下文中执行:
 *       禁止阻塞、禁止耗时操作、禁止直接操作 LVGL/显示;
 *       句柄为栈上副本(勿保存指针), 其 data 指向 HAL 槽缓冲,
 *       仅在"回调内 ~ 归还前"有效: 用完必须调用 release 归还,
 *       否则槽位长期占用(慢消费最终导致丢帧);
 *       若需跨回调长期持有数据, 必须在回调内自行拷贝
 */
typedef void (*sv_bt_ble_data_callback_t)(sv_bt_ble_data_t *data);

/**
 * @brief 蓝牙命令配置结构体 (App→Server层入参, 用户只关心命令类型和参数)
 */
typedef struct {
    sv_bluetooth_cmd_type_t cmd_type;             /* 命令类型                */
    struct {
        const void     *data;                     /* 参数数据 (字符串/数值指针) */
        sv_uint32_t     len;                      /* 数据长度                */
    } params;
} sv_bluetooth_cmd_cfg_t;

#ifdef __cplusplus
}
#endif

#endif /* COMMON_BLUETOOTH_H */
