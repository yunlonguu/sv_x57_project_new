/**
 * @file common_can.h
 * @brief CAN 通用层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 *
 * @note 本文件存放 CAN 跨层共享类型 (无 server/bsp/hal 前缀)。
 *       HAL / BSP / Server 各层均直接使用这些统一定义, 避免层间数据转换。
 */

#ifndef COMMON_CAN_H
#define COMMON_CAN_H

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
#define EXTERN_SV_COMMON_CAN extern

/**
 * @brief CAN单帧数据缓冲区最大长度(字节)
 * @note 只保留此一个长度宏: 缓冲区统一按 CAN FD 上限 64 字节分配,
 *       经典CAN与CAN FD 共用, 保证接收到CAN FD长帧时不越界;
 *       实际有效长度由"帧格式(is_fd) + 帧内 dlc"共同决定:
 *         - is_fd=0(经典CAN): 有效长度 0 ~ 8 字节
 *         - is_fd=1(CAN FD) : 有效长度 0 ~ SV_CAN_DATA_MAX_LEN(64字节)
 */
#define SV_CAN_DATA_MAX_LEN       64U

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief CAN工作模式
 */
typedef enum {
    SV_CAN_MODE_NORMAL = 0,           /* 正常模式                     */
    SV_CAN_MODE_LOOPBACK,             /* 回环模式(自发自收, 用于自测)  */
    SV_CAN_MODE_SILENT,               /* 静默模式(只听不发)           */
    SV_CAN_MODE_SILENT_LOOPBACK       /* 静默回环模式                 */
} sv_can_mode_t;

/**
 * @brief CAN帧类型
 */
typedef enum {
    SV_CAN_FRAME_TYPE_DATA = 0,       /* 数据帧 */
    SV_CAN_FRAME_TYPE_REMOTE          /* 远程帧 */
} sv_can_frame_type_t;

/**
 * @brief CAN帧格式(ID类型)
 */
typedef enum {
    SV_CAN_FRAME_FORMAT_STD = 0,      /* 标准帧(11位ID) */
    SV_CAN_FRAME_FORMAT_EXT           /* 扩展帧(29位ID) */
} sv_can_frame_format_t;

/**
 * @brief CAN模块错误码 (范围: -100 ~ -199)
 * @note 各层CAN函数统一使用此枚举返回错误状态
 */
typedef enum {
    SV_CAN_OK              = 1,        /* 操作成功         */
    SV_CAN_ERROR           = -100,     /* 通用错误         */
    SV_CAN_ERROR_PARAM     = -101,     /* 参数错误         */
    SV_CAN_ERROR_INIT      = -102,     /* 初始化失败(MCAN) */
    SV_CAN_ERROR_GPIO      = -103,     /* GPIO引脚配置失败  */
    SV_CAN_ERROR_CHANNEL   = -104,     /* 无效通道号       */
    SV_CAN_ERROR_ALREADY   = -105,     /* 已初始化/重复操作 */
    SV_CAN_ERROR_NOT_INIT  = -106,     /* 未初始化         */
    SV_CAN_ERROR_FIFO_FULL = -107,     /* FIFO满           */
    SV_CAN_ERROR_FIFO_EMPTY= -108,     /* FIFO空           */
    SV_CAN_ERROR_NO_MEMORY = -109,     /* ID数量超上限     */
    SV_CAN_ERROR_HAL_FAIL  = -110      /* HAL层初始化失败  */
} sv_can_err_t;

/**
 * @brief CAN ID丢失检测方式
 * @note 用于判断CAN消息是否丢失的策略
 */
typedef enum {
    SV_CAN_LOSS_TYPE_TIME   = 0,    /* 时间丢失: 超过指定时间未收到数据则判定丢失 */
    SV_CAN_LOSS_TYPE_CYCLE,         /* 周期数丢失: 超过指定周期数未收到数据则判定丢失 */
    SV_CAN_LOSS_TYPE_TIME_CYCLE     /* 时间+周期数丢失: 同时满足时间和周期数条件才判定丢失 */
} sv_can_loss_type_t;

/**
 * @brief CAN TX 发送类型
 */
typedef enum {
    SV_CAN_TX_TYPE_PERIODIC = 0,   /* 周期发送 */
    SV_CAN_TX_TYPE_EVENT          /* 事件发送(由 trigger 激活) */
} sv_can_tx_type_t;

/* ======================================================================
 * 帧与配置结构体 (Frame & Configuration Structures)
 * ====================================================================== */

/**
 * @brief CAN通用配置参数 (跨层共享)
 * @note BSP层板级默认值(sv_bsp_can_default_cfg_t.parm)与Server层默认配置
 *       (sv_server_can_default_cfg_t.parm)均引用本类型
 */
typedef struct {
    sv_uint8_t    channel;    /* CAN通道号     */
    sv_uint32_t   baudrate;   /* 波特率(bps)   */
    sv_bool_t     canfd_en;   /* CANFD使能     */
    sv_can_mode_t mode;       /* 工作模式      */
} sv_can_cfg_t;

/**
 * @brief CAN帧结构(RX输出 / TX输入)
 * @note data 统一按 SV_CAN_DATA_MAX_LEN(64字节) 分配, 经典CAN与CAN FD 共用,
 *       有效数据长度由帧格式(is_fd)与 dlc 共同决定
 */
typedef struct {
    sv_uint32_t id;                          /**< CAN标识符(标准帧11位 / 扩展帧29位) */
    sv_uint8_t  dlc;                         /**< 数据长度码(经典CAN 0~8, CAN FD 0~64) */
    sv_uint8_t  data[SV_CAN_DATA_MAX_LEN];   /**< 数据域, 有效长度由 dlc 指定 */
    sv_uint8_t  is_extended;                 /**< 帧ID类型: 1=扩展帧, 0=标准帧 */
    sv_uint8_t  is_remote;                   /**< 帧类型:   1=远程帧, 0=数据帧 */
    sv_uint8_t  is_fd;                       /**< 帧格式:   1=CAN FD帧, 0=经典CAN帧 */
} sv_can_message_t;

/**
 * @brief Server层CAN RX接收ID配置项
 * @note 包含ID、帧格式(标准/扩展)、帧类型(数据/远程)、周期、丢失方式、时间阈值、周期数阈值
 *
 * 丢失检测逻辑(根据loss_type):
 *   - SV_CAN_LOSS_TYPE_TIME:     仅使用 loss_time_ms 阈值
 *   - SV_CAN_LOSS_TYPE_CYCLE:    使用 loss_cycle_count 阈值(换算时间=cycle_ms*count)
 *   - SV_CAN_LOSS_TYPE_TIME_CYCLE: 同时满足时间和周期数条件才判定丢失
 */
typedef struct {
    sv_uint32_t                  can_id;            /* CAN标识符         */
    sv_can_frame_format_t        frame_format;      /* 帧ID类型(标准/扩展) */
    sv_can_frame_type_t          frame_type;        /* 帧类型(数据/远程)  */
    sv_uint16_t                  cycle_ms;          /* 周期(ms)          */
    sv_can_loss_type_t           loss_type;         /* 丢失检测方式      */
    sv_uint16_t                  loss_time_ms;      /* 时间阈值(ms)      */
    sv_uint8_t                   loss_cycle_count;  /* 周期数阈值        */
} sv_can_rx_config_item_t;

/**
 * @brief CAN TX 发送配置项(挂在 sv_server_can_default_cfg_t 下)
 * @note 参数含: can_id、帧格式(经典CAN/CAN FD)、帧ID类型(标准/扩展)、帧类型(数据/远程)、
 *       发送类型(周期/事件)、发送次数、发送周期、优先级等
 *       send_count 语义: 0=单次, >0=连发N次后转 idle, 0xFFFF=HOLD 持续发送
 *       priority 语义: 数值小=高优先级; 同一调度节拍内多 id 待发时按 priority 升序发送
 *       data 统一按 SV_CAN_DATA_MAX_LEN(64字节) 分配, 经典CAN帧与FD帧共用,
 *       帧格式由 is_fd 区分, 有效载荷长度按格式确定(经典CAN ≤ 8, CAN FD ≤ 64)
 */
typedef struct {
    sv_uint32_t           can_id;          /* CAN 标识符 */
    sv_can_frame_format_t frame_format;    /* 标准/扩展帧 */
    sv_can_frame_type_t   frame_type;      /* 数据/远程帧 */
    sv_uint8_t            is_fd;           /* 帧格式: 1=CAN FD帧, 0=经典CAN帧 */
    sv_can_tx_type_t      tx_type;         /* 周期/事件 */
    sv_uint16_t           send_count;      /* 发送次数: 0=单次, >0=连发N次, 0xFFFF=HOLD持续 */
    sv_uint16_t           send_period_ms;  /* 发送周期(ms); 事件条目可填0 */
    sv_uint8_t            priority;        /* 优先级, 数值小=高优先级 */
    sv_uint8_t            dlc;             /* 数据长度(经典CAN 0~8, CAN FD 0~64) */
    sv_uint8_t            data[SV_CAN_DATA_MAX_LEN]; /* 发送载荷, 有效长度由 dlc 指定 */
} sv_can_tx_config_item_t;

#ifdef __cplusplus
}
#endif

#endif /* COMMON_CAN_H */
