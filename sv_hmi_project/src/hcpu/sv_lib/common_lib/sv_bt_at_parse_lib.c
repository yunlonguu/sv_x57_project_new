/**
 * @file sv_bt_at_parse_lib.c
 * @brief 蓝牙AT指令响应解析库实现 (内部状态机)
 * @date 2026-07-08
 * @note  关键字依据 《BT936E_AT关键字解析说明.md》 (来源: FSC-BT936D使用说明书1.1)
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bt_at_parse_lib.h"
#include "common_typedefs.h"
#include "common_log.h"
#include "sv_os.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/* ======================================================================
 * 内部宏定义 (Internal Macros)
 * ====================================================================== */

/** @brief 行结束标记 */
#define SV_BT_AT_CR                         '\r'
#define SV_BT_AT_LF                         '\n'

/** @brief AT结果关键字匹配长度 */
#define SV_BT_AT_OK_LEN                     2U
#define SV_BT_AT_ERROR_LEN                  5U
#define SV_BT_AT_ERR_LEN                    3U

/** @brief 事件前缀首字符 (模组部分事件用 '-'/'~' 替代 '+' 区分多路耳机) */
#define SV_BT_AT_PFX_CHAR_PLUS              '+'
#define SV_BT_AT_PFX_CHAR_MINUS             '-'
#define SV_BT_AT_PFX_CHAR_TILDE             '~'

/** @brief 列表结束标记 (+SCAN=E / +PLIST=E / +PBDATA=E) */
#define SV_BT_AT_LIST_END_CHAR              'E'
#define SV_BT_AT_LIST_END_LEN               1U

/* ---- 通用指示 (Events 6.1) ---- */
#define SV_BT_AT_PREFIX_PWRSTAT             "+PWRSTAT="
#define SV_BT_AT_PREFIX_SCAN                "+SCAN="
#define SV_BT_AT_PREFIX_ADV                 "+ADV="
#define SV_BT_AT_PREFIX_PAIRREQ             "+PAIRREQ="
#define SV_BT_AT_PREFIX_PAIRED              "+PAIRED="
#define SV_BT_AT_PREFIX_SPKVOL              "+SPKVOL="

/* ---- HFP 指示 (Events 6.2) ---- */
#define SV_BT_AT_PREFIX_HFPSTAT             "+HFPSTAT="
#define SV_BT_AT_PREFIX_HFPCID              "+HFPCID="
#define SV_BT_AT_PREFIX_HFPCIE              "+HFPCIE="
#define SV_BT_AT_PREFIX_HFPDEV              "+HFPDEV="
#define SV_BT_AT_PREFIX_HFPAUDIO            "+HFPAUDIO="
#define SV_BT_AT_PREFIX_HFPSIG              "+HFPSIG="
#define SV_BT_AT_PREFIX_HFPROAM             "+HFPROAM="
#define SV_BT_AT_PREFIX_HFPBATT             "+HFPBATT="
#define SV_BT_AT_PREFIX_HFPNET              "+HFPNET="
#define SV_BT_AT_PREFIX_HFPMANU             "+HFPMANU="
#define SV_BT_AT_PREFIX_HFPNUM              "+HFPNUM="
#define SV_BT_AT_PREFIX_HFPIBR              "+HFPIBR="
#define SV_BT_AT_PREFIX_HFPRING             "+HFPRING="
#define SV_BT_AT_PREFIX_HFPVR               "+HFPVR="
#define SV_BT_AT_PREFIX_HFPCFG              "+HFPCFG="

/* ---- A2DP/AVRCP 指示 (Events 6.3) ---- */
#define SV_BT_AT_PREFIX_A2DPSTAT            "+A2DPSTAT="
#define SV_BT_AT_PREFIX_A2DPDEV             "+A2DPDEV="
#define SV_BT_AT_PREFIX_AVRCPSTAT           "+AVRCPSTAT="
#define SV_BT_AT_PREFIX_PLAYSTAT            "+PLAYSTAT="
#define SV_BT_AT_PREFIX_TRACKSTAT           "+TRACKSTAT="
#define SV_BT_AT_PREFIX_TRACKINFO           "+TRACKINFO="
#define SV_BT_AT_PREFIX_CTPAUSE             "+CTPAUSE"
#define SV_BT_AT_PREFIX_CTPLAY              "+CTPLAY"
#define SV_BT_AT_PREFIX_CTSTOP              "+CTSTOP"
#define SV_BT_AT_PREFIX_CTBACK              "+CTBACK"
#define SV_BT_AT_PREFIX_CTFWD               "+CTFWD"

/* ---- PBAP 指示 (Events 6.4) ---- */
#define SV_BT_AT_PREFIX_PBSTAT              "+PBSTAT="
#define SV_BT_AT_PREFIX_PBCNT               "+PBCNT="
#define SV_BT_AT_PREFIX_PBDATA              "+PBDATA="

/* ---- SPP / GATT / iAP2 / AAP 指示 (Events 6.5 / 6.6) ---- */
#define SV_BT_AT_PREFIX_SPPSTAT             "+SPPSTAT="
#define SV_BT_AT_PREFIX_SPPDATA             "+SPPDATA="
#define SV_BT_AT_PREFIX_GATTSTAT            "+GATTSTAT="
#define SV_BT_AT_PREFIX_GATTDATA            "+GATTDATA="
#define SV_BT_AT_PREFIX_IAPSTAT             "+IAPSTAT="
#define SV_BT_AT_PREFIX_IAPDATA             "+IAPDATA="
#define SV_BT_AT_PREFIX_AAPSTAT             "+AAPSTAT="
#define SV_BT_AT_PREFIX_AAPDATA             "+AAPDATA="

/* ---- 查询类响应 (指令回包, 作 CMD_DONE 数据) ---- */
#define SV_BT_AT_PREFIX_VER                 "+VER="
#define SV_BT_AT_PREFIX_NAME                "+NAME="
#define SV_BT_AT_PREFIX_LENAME              "+LENAME="
#define SV_BT_AT_PREFIX_ADDR                "+ADDR="
#define SV_BT_AT_PREFIX_LEADDR              "+LEADDR="
#define SV_BT_AT_PREFIX_BAUD                "+BAUD="
#define SV_BT_AT_PREFIX_PROFILE             "+PROFILE="
#define SV_BT_AT_PREFIX_DEVSTAT             "+DEVSTAT="
#define SV_BT_AT_PREFIX_PLIST               "+PLIST="
#define SV_BT_AT_PREFIX_PIN                 "+PIN="
#define SV_BT_AT_PREFIX_SSP                 "+SSP="
#define SV_BT_AT_PREFIX_RSSI                "+RSSI="
#define SV_BT_AT_PREFIX_SEP                 "+SEP="
#define SV_BT_AT_PREFIX_AVRCPCFG            "+AVRCPCFG="
#define SV_BT_AT_PREFIX_MICGAIN             "+MICGAIN="

/** @brief 字段缓冲区长度 (与 sever_common_bluetooth.h 中结构体字段长度对齐) */
#define SV_BT_AT_FIELD_MAC_LEN              ((sv_uint32_t)COMMON_BT_MAC_STR_LEN)
#define SV_BT_AT_FIELD_NAME_LEN             ((sv_uint32_t)COMMON_BT_NAME_MAX_LEN)
#define SV_BT_AT_FIELD_COD_LEN              8U
#define SV_BT_AT_FIELD_PBAP_LEN             ((sv_uint32_t)SV_BT_PBAP_FIELD_MAX_LEN)
#define SV_BT_AT_FIELD_TIME_LEN             ((sv_uint32_t)SV_BT_PBAP_FIELD_MAX_LEN)

/** @brief CoD 主设备类字段 (用于从 +SCAN 第6参数推断设备角色) */
#define SV_BT_AT_COD_MAJOR_MASK             0x1FU
#define SV_BT_AT_COD_MAJOR_SHIFT            16U
#define SV_BT_AT_COD_MAJOR_PHONE            0x02U
#define SV_BT_AT_COD_MAJOR_AUDIO            0x04U

/** @brief +SCAN 地址类型中属于 LE 的取值 (LE 设备无 CoD 主设备类) */
#define SV_BT_AT_ADDR_TYPE_LE_MIN           1U
#define SV_BT_AT_ADDR_TYPE_LE_MAX           3U

/** @brief 连接状态阈值: >=3 视为已连接 (0 Unsupported /1 Standby /2 Connecting /3 Connected ...) */
#define SV_BT_AT_STATE_CONNECTED_MIN        3U

/** @brief PBAP 状态取值: 3-Connected, 4-Downloading */
#define SV_BT_AT_PB_STATE_CONNECTED         3U
#define SV_BT_AT_PB_STATE_DOWNLOADING       4U

/** @brief +PBDATA 类型范围: 0~1 电话本, 2~5 通话记录 */
#define SV_BT_AT_PB_TYPE_PHONEBOOK_MAX      1U
#define SV_BT_AT_PB_TYPE_CALLLOG_MIN        2U
#define SV_BT_AT_PB_TYPE_CALLLOG_MAX        5U

/** @brief 秒 -> 毫秒 转换系数 (+TRACKSTAT 上报单位为秒) */
#define SV_BT_AT_SEC_TO_MS                  1000U

/** @brief 无效命令标记 (表示当前无等待命令) */
#define SV_BT_AT_PENDING_NONE              ((sv_uint32_t)SV_BT_CMD_MAX)

/* ======================================================================
 * 内部类型定义 (Internal Types)
 * ====================================================================== */

/** @brief LYRICS 子类型: 由 arg 字段区分 +TRACKINFO(歌曲信息) / +TRACKSTAT(播放进度) */
#define SV_BT_AT_LYRICS_ARG_TRACKINFO       0U
#define SV_BT_AT_LYRICS_ARG_TRACKSTAT       1U

/** @brief MEDIA_STATUS 的 arg 哨兵值: 表示该表项需解析负载取播放状态(+PLAYSTAT) */
#define SV_BT_AT_MEDIA_ARG_PARSE            0xFFFFFFFFU

/**
 * @brief 设备槽位 (用于 +HFPSTAT 三路状态上报)
 */
typedef enum {
    SV_BT_AT_SLOT_PHONE = 0,    /* 手机          */
    SV_BT_AT_SLOT_EAR1,         /* 第一路耳机    */
    SV_BT_AT_SLOT_EAR2,         /* 第二路耳机    */
    SV_BT_AT_SLOT_MAX
} sv_bt_at_slot_t;

/**
 * @brief AT 关键字表项 (关键字表的一行)
 */
typedef struct {
    /**
     * prefix: 关键字前缀, 即模组上行帧中 '=' 及之前的部分
     *         - 必须含首字符('+')和结尾的 '='(无参事件如 +CTPLAY 则无 '=')
     *         - 例: "+PWRSTAT=" / "+SCAN=" / "+CTPLAY"
     *         - 匹配时从第2个字符开始比较, 故 '-'/'~' 前缀(第二/三路耳机)共用同一表项
     *         - 负载起始偏移 = strlen(prefix), 在 at_parse_match_key() 中计算, 无需另配长度
     */
    const char      *prefix;

    /**
     * event: 该关键字对应的蓝牙事件类型 (直接用 sv_bluetooth_event_type_t)
     *        - SV_BT_EVENT_NONE:        已识别但无对应事件, 仅打印日志
     *        - SV_BT_EVENT_CMD_DONE:    查询类响应, 上报 CMD_DONE + resp_data
     *        - SV_BT_EVENT_SCAN_RESULT: +SCAN       -> 扫描结果
     *        - SV_BT_EVENT_DATA_RECEIVED: 透传数据   -> 接收数据
     *        - SV_BT_EVENT_CONNECT_PHONE: +HFPSTAT  -> 手机连接状态
     *                                    (内部再按槽位分别上报 手机/耳机1/耳机2)
     *        - SV_BT_EVENT_PBAP_STAT:   +PBSTAT     -> PBAP 通道状态
     *        - SV_BT_EVENT_PBAP_PHONEBOOK: +PBDATA  -> 电话本 / 通话记录
     *                                    (内部按负载第1参数 type 二选一)
     *        - SV_BT_EVENT_QUERY_PAIR:  +PLIST      -> 配对记录
     *        - SV_BT_EVENT_LYRICS:      +TRACKINFO / +TRACKSTAT (由 arg 区分子类型)
     *        - SV_BT_EVENT_MEDIA_STATUS: +PLAYSTAT / +CTPAUSE / +CTPLAY / +CTSTOP
     *                                    (由 arg 区分: 哨兵值=解析负载, 其余=固定状态值)
     *        - SV_BT_EVENT_MEDIA_PREV:  +CTBACK     -> 上一曲
     *        - SV_BT_EVENT_MEDIA_NEXT:  +CTFWD      -> 下一曲
     */
    sv_bluetooth_event_type_t event;

    /**
     * arg: event 的附加参数, 仅对"同一事件需区分来源"或"参数固定"的表项有效
     *      - event = SV_BT_EVENT_LYRICS:        子类型
     *        SV_BT_AT_LYRICS_ARG_TRACKINFO(0) = +TRACKINFO 歌曲信息
     *        SV_BT_AT_LYRICS_ARG_TRACKSTAT(1) = +TRACKSTAT 播放进度
     *      - event = SV_BT_EVENT_MEDIA_STATUS:  播放状态 (0=停止 1=播放 2=暂停)
     *        SV_BT_AT_MEDIA_ARG_PARSE = 需解析负载取状态 (+PLAYSTAT)
     *        固定值例: +CTPAUSE -> 2, +CTPLAY -> 1, +CTSTOP -> 0
     *      - 其余 event: 负载需按参数个数解析, arg 无意义, 固定填 0U
     */
    sv_uint32_t               arg;
} sv_bt_at_key_item_t;

/**
 * @brief +SCAN 解析字段 (索引,RSSI,地址类型,MAC,名称,设备类型)
 */
typedef struct {
    sv_uint32_t index;
    sv_int32_t  rssi;
    sv_uint32_t addr_type;
    char        mac[SV_BT_AT_FIELD_MAC_LEN];
    char        name[SV_BT_AT_FIELD_NAME_LEN];
    char        cod[SV_BT_AT_FIELD_COD_LEN];
} sv_bt_at_scan_field_t;

/**
 * @brief +HFPSTAT 解析字段 (手机, 耳机1, 耳机2)
 */
typedef struct {
    sv_uint32_t phone;
    sv_uint32_t ear1;
    sv_uint32_t ear2;
} sv_bt_at_tri_state_t;

/**
 * @brief +PLIST 解析字段 (序号,Profile位字段,MAC,名称)
 */
typedef struct {
    sv_uint32_t index;
    sv_uint32_t profile;
    char        mac[SV_BT_AT_FIELD_MAC_LEN];
    char        name[SV_BT_AT_FIELD_NAME_LEN];
} sv_bt_at_plist_field_t;

/**
 * @brief +PBDATA 解析字段 (类型,名称,号码,时间)
 */
typedef struct {
    sv_uint32_t type;
    char        name[SV_BT_AT_FIELD_PBAP_LEN];
    char        number[SV_BT_AT_FIELD_PBAP_LEN];
    char        time[SV_BT_AT_FIELD_TIME_LEN];
} sv_bt_at_pbdata_field_t;

/**
 * @brief +TRACKSTAT 解析字段 (状态,当前秒,总秒)
 */
typedef struct {
    sv_uint32_t state;
    sv_uint32_t cur_sec;
    sv_uint32_t total_sec;
} sv_bt_at_track_stat_field_t;

/**
 * @brief +TRACKINFO 拆分结果 (标题/艺术家, 均为指向行缓冲区的指针)
 */
typedef struct {
    const char *song;
    sv_uint32_t song_len;
    const char *singer;
    sv_uint32_t singer_len;
} sv_bt_at_track_field_t;

/* ======================================================================
 * 内部静态上下文 (Internal Static Context)
 * ====================================================================== */

/**
 * @brief 内部解析上下文（单例）
 */
typedef struct {
    sv_bluetooth_event_callback_t callback;                             /**< 事件回调函数 */
    sv_uint32_t                   pending_cmd;                          /**< 当前等待响应的命令类型 */
    sv_uint32_t                   timeout_ms;                           /**< 超时时间(毫秒) */
    sv_uint32_t                   start_tick;                           /**< 命令开始时的 tick */
    sv_uint8_t                    rx_buf[SV_BT_AT_PARSE_BUF_SIZE];      /**< 接收缓冲区 */
    sv_uint32_t                   rx_len;                               /**< 缓冲区有效数据长度 */
} sv_bt_at_parse_ctx_t;

static sv_bt_at_parse_ctx_t s_ctx = {
    .callback    = SV_NULL,
    .pending_cmd = SV_BT_AT_PENDING_NONE,
    .timeout_ms  = 0U,
    .start_tick  = 0U,
    .rx_len      = 0U,
};

/* ======================================================================
 * AT 关键字表 (AT Keyword Table)
 * ====================================================================== */

/**
 * @brief AT 关键字表 (BT936D/E)
 * @note  匹配时从第2个字符开始比较, 因此 '+'/'-'/'~' 三种前缀共用同一表项
 *        (如 -HFPDEV 表示第一路耳机, ~HFPDEV 表示第二路耳机)
 */
static const sv_bt_at_key_item_t s_at_key_table[] = {
    /* ---- 通用指示 ---- */
    {
        .prefix = SV_BT_AT_PREFIX_PWRSTAT,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_SCAN,
        .event  = SV_BT_EVENT_SCAN_RESULT,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_ADV,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_PAIRREQ,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_PAIRED,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_SPKVOL,
        .event  = SV_BT_EVENT_CMD_DONE,
        .arg    = 0U,
    },

    /* ---- HFP 指示 ---- */
    {
        .prefix = SV_BT_AT_PREFIX_HFPSTAT,
        .event  = SV_BT_EVENT_CONNECT_PHONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_HFPCID,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_HFPCIE,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_HFPDEV,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_HFPAUDIO,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_HFPSIG,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_HFPROAM,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_HFPBATT,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_HFPNET,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_HFPMANU,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_HFPNUM,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_HFPIBR,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_HFPRING,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_HFPVR,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_HFPCFG,
        .event  = SV_BT_EVENT_CMD_DONE,
        .arg    = 0U,
    },

    /* ---- A2DP / AVRCP 指示 ---- */
    {
        .prefix = SV_BT_AT_PREFIX_A2DPSTAT,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_A2DPDEV,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_AVRCPSTAT,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_PLAYSTAT,
        .event  = SV_BT_EVENT_MEDIA_STATUS,
        .arg    = SV_BT_AT_MEDIA_ARG_PARSE,
    },
    {
        .prefix = SV_BT_AT_PREFIX_TRACKSTAT,
        .event  = SV_BT_EVENT_LYRICS,
        .arg    = SV_BT_AT_LYRICS_ARG_TRACKSTAT,
    },
    {
        .prefix = SV_BT_AT_PREFIX_TRACKINFO,
        .event  = SV_BT_EVENT_LYRICS,
        .arg    = SV_BT_AT_LYRICS_ARG_TRACKINFO,
    },
    {
        .prefix = SV_BT_AT_PREFIX_CTPAUSE,
        .event  = SV_BT_EVENT_MEDIA_STATUS,
        .arg    = (sv_uint32_t)SV_BT_MEDIA_PAUSED,
    },
    {
        .prefix = SV_BT_AT_PREFIX_CTPLAY,
        .event  = SV_BT_EVENT_MEDIA_STATUS,
        .arg    = (sv_uint32_t)SV_BT_MEDIA_PLAYING,
    },
    {
        .prefix = SV_BT_AT_PREFIX_CTSTOP,
        .event  = SV_BT_EVENT_MEDIA_STATUS,
        .arg    = (sv_uint32_t)SV_BT_MEDIA_STOPPED,
    },
    {
        .prefix = SV_BT_AT_PREFIX_CTBACK,
        .event  = SV_BT_EVENT_MEDIA_PREV,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_CTFWD,
        .event  = SV_BT_EVENT_MEDIA_NEXT,
        .arg    = 0U,
    },

    /* ---- PBAP 指示 ---- */
    {
        .prefix = SV_BT_AT_PREFIX_PBSTAT,
        .event  = SV_BT_EVENT_PBAP_STAT,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_PBCNT,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_PBDATA,
        .event  = SV_BT_EVENT_PBAP_PHONEBOOK,
        .arg    = 0U,
    },

    /* ---- SPP / GATT / iAP2 / AAP 指示 ---- */
    {
        .prefix = SV_BT_AT_PREFIX_SPPSTAT,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_SPPDATA,
        .event  = SV_BT_EVENT_DATA_RECEIVED,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_GATTSTAT,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_GATTDATA,
        .event  = SV_BT_EVENT_DATA_RECEIVED,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_IAPSTAT,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_IAPDATA,
        .event  = SV_BT_EVENT_DATA_RECEIVED,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_AAPSTAT,
        .event  = SV_BT_AT_EVENT_NONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_AAPDATA,
        .event  = SV_BT_EVENT_DATA_RECEIVED,
        .arg    = 0U,
    },

    /* ---- 查询类响应 ---- */
    {
        .prefix = SV_BT_AT_PREFIX_VER,
        .event  = SV_BT_EVENT_CMD_DONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_NAME,
        .event  = SV_BT_EVENT_CMD_DONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_LENAME,
        .event  = SV_BT_EVENT_CMD_DONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_ADDR,
        .event  = SV_BT_EVENT_CMD_DONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_LEADDR,
        .event  = SV_BT_EVENT_CMD_DONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_BAUD,
        .event  = SV_BT_EVENT_CMD_DONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_PROFILE,
        .event  = SV_BT_EVENT_CMD_DONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_DEVSTAT,
        .event  = SV_BT_EVENT_CMD_DONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_PLIST,
        .event  = SV_BT_EVENT_QUERY_PAIR,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_PIN,
        .event  = SV_BT_EVENT_CMD_DONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_SSP,
        .event  = SV_BT_EVENT_CMD_DONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_RSSI,
        .event  = SV_BT_EVENT_CMD_DONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_SEP,
        .event  = SV_BT_EVENT_CMD_DONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_AVRCPCFG,
        .event  = SV_BT_EVENT_CMD_DONE,
        .arg    = 0U,
    },
    {
        .prefix = SV_BT_AT_PREFIX_MICGAIN,
        .event  = SV_BT_EVENT_CMD_DONE,
        .arg    = 0U,
    },
};

/* ======================================================================
 * 内部辅助函数 (Internal Helper Functions)
 * ====================================================================== */

/**
 * @brief 重置接收缓冲区
 */
static void at_parse_rx_reset(void)
{
    s_ctx.rx_len = 0U;
    (void)memset(s_ctx.rx_buf, 0, sizeof(s_ctx.rx_buf));
}

/**
 * @brief 清除当前命令等待状态
 */
static void at_parse_pending_clear(void)
{
    s_ctx.pending_cmd = SV_BT_AT_PENDING_NONE;
    s_ctx.timeout_ms  = 0U;
    s_ctx.start_tick  = 0U;
}

/**
 * @brief 在缓冲区中查找 CRLF 行结束标记
 * @param[in] buf 缓冲区指针
 * @param[in] len 有效数据长度
 * @return LF 所在位置索引, -1 表示未找到
 */
static sv_int32_t at_parse_find_crlf(const sv_uint8_t *buf, sv_uint32_t len)
{
    sv_uint32_t i;

    if (buf == SV_NULL || len < 2U) {
        return -1;
    }

    for (i = 0U; i < len - 1U; i++) {
        if ((buf[i] == (sv_uint8_t)SV_BT_AT_CR) &&
            (buf[i + 1U] == (sv_uint8_t)SV_BT_AT_LF)) {
            return (sv_int32_t)(i + 1U);
        }
    }

    return -1;
}

/**
 * @brief 从缓冲区移除已解析行, 前移剩余数据
 * @param[in] crlf_pos CRLF 中 LF 的索引
 */
static void at_parse_remove_line(sv_int32_t crlf_pos)
{
    sv_uint32_t consumed;
    sv_uint32_t remaining;

    consumed  = (sv_uint32_t)crlf_pos + 1U;
    remaining = s_ctx.rx_len - consumed;

    if (remaining > 0U) {
        (void)memmove(s_ctx.rx_buf, &s_ctx.rx_buf[consumed], (size_t)remaining);
    }

    s_ctx.rx_len = remaining;
}

/**
 * @brief 上报命令执行完成事件 (CMD_DONE, 无响应数据)
 * @param[in] rtn_code 返回码 (0=成功, 负=错误)
 */
static void at_parse_report_cmd_done(sv_int8_t rtn_code)
{
    sv_bluetooth_event_data_t event;

    (void)memset(&event, 0, sizeof(event));
    event.event                   = SV_BT_EVENT_CMD_DONE;
    event.data.cmd_done.cmd_type  = (sv_bluetooth_cmd_type_t)s_ctx.pending_cmd;
    event.data.cmd_done.rtn_code  = rtn_code;
    event.data.cmd_done.resp_data = SV_NULL;
    event.data.cmd_done.resp_len  = 0U;

    at_parse_pending_clear();

    if (s_ctx.callback != SV_NULL) {
        s_ctx.callback(&event);
    }
}

/**
 * @brief 上报查询类响应 (CMD_DONE + resp_data)
 * @param[in] payload     响应数据指针 (指向行缓冲区)
 * @param[in] payload_len 响应数据长度
 * @note 无等待命令时(非请求型响应)仅记录日志, 不构造 CMD_DONE
 */
static void at_parse_report_resp(const char *payload, sv_uint32_t payload_len)
{
    sv_bluetooth_event_data_t event;

    if (s_ctx.pending_cmd >= (sv_uint32_t)SV_BT_CMD_MAX) {
        SV_LOG_INFO("[AT_PARSE] resp without pending: \"%s\"\r\n", payload);
        return;
    }

    (void)memset(&event, 0, sizeof(event));
    event.event                   = SV_BT_EVENT_CMD_DONE;
    event.data.cmd_done.cmd_type  = (sv_bluetooth_cmd_type_t)s_ctx.pending_cmd;
    event.data.cmd_done.rtn_code  = 0;
    event.data.cmd_done.resp_data = (sv_uint8_t *)payload;
    event.data.cmd_done.resp_len  = payload_len;

    at_parse_pending_clear();
    s_ctx.callback(&event);
}

/**
 * @brief 上报无数据载荷的事件 (如 MEDIA_PREV / MEDIA_NEXT)
 * @param[in] event_type 事件类型
 */
static void at_parse_report_simple_event(sv_bluetooth_event_type_t event_type)
{
    sv_bluetooth_event_data_t event;

    (void)memset(&event, 0, sizeof(event));
    event.event = event_type;

    SV_LOG_INFO("[AT_PARSE] event=%d\r\n", (int)event_type);
    s_ctx.callback(&event);
}

/**
 * @brief 上报媒体播放状态事件
 * @param[in] status 播放状态 (sv_bt_media_status_t)
 */
static void at_parse_report_media_status(sv_bt_media_status_t status)
{
    sv_bluetooth_event_data_t event;

    (void)memset(&event, 0, sizeof(event));
    event.event                     = SV_BT_EVENT_MEDIA_STATUS;
    event.data.media_status.status  = status;

    SV_LOG_INFO("[AT_PARSE] media status=%lu\r\n", (unsigned long int)status);
    s_ctx.callback(&event);
}

/**
 * @brief 上报单个设备槽位的连接/断开状态
 * @param[in] slot  设备槽位 (手机/耳机1/耳机2)
 * @param[in] state 模组上报的状态值 (>=3 视为已连接)
 */
static void at_parse_report_conn_stat(sv_bt_at_slot_t slot, sv_uint32_t state)
{
    sv_bluetooth_event_data_t event;
    sv_uint8_t                connected;

    connected = (state >= SV_BT_AT_STATE_CONNECTED_MIN) ? 1U : 0U;

    {
        sv_bt_event_conn_stat_t conn = {
            .status   = connected,
            .is_valid = 1U,
        };

        (void)memset(&event, 0, sizeof(event));

        switch (slot) {
        case SV_BT_AT_SLOT_PHONE:
            event.event           = connected ? SV_BT_EVENT_CONNECT_PHONE
                                              : SV_BT_EVENT_DISCONN_PHONE;
            event.data.phone_conn = conn;
            break;

        case SV_BT_AT_SLOT_EAR1:
            event.event          = connected ? SV_BT_EVENT_CONNECT_EAR1
                                             : SV_BT_EVENT_DISCONN_EAR1;
            event.data.ear1_conn = conn;
            break;

        case SV_BT_AT_SLOT_EAR2:
        default:
            event.event          = connected ? SV_BT_EVENT_CONNECT_EAR2
                                             : SV_BT_EVENT_DISCONN_EAR2;
            event.data.ear2_conn = conn;
            break;
        }
    }

    SV_LOG_INFO("[AT_PARSE] conn stat: slot=%d state=%lu connected=%u\r\n",
                (int)slot,
                (unsigned long int)state,
                (unsigned int)connected);
    s_ctx.callback(&event);
}

/**
 * @brief 从 CoD (设备类型, 6字节ASCII十六进制) 推断设备角色
 * @param[in] cod       设备类型字符串
 * @param[in] addr_type +SCAN 第3参数(地址类型)
 * @return 设备角色 (手机/耳机/未知)
 */
static sv_bt_dev_role_t at_parse_cod_to_role(const char *cod, sv_uint32_t addr_type)
{
    sv_uint32_t cod_val;
    sv_uint32_t major;

    /* LE 设备广播数据不含 CoD 主设备类 */
    if ((addr_type >= SV_BT_AT_ADDR_TYPE_LE_MIN) &&
        (addr_type <= SV_BT_AT_ADDR_TYPE_LE_MAX)) {
        return SV_BT_DEV_ROLE_UNKNOWN;
    }

    cod_val = (sv_uint32_t)strtoul(cod, SV_NULL, 16);
    major   = (cod_val >> SV_BT_AT_COD_MAJOR_SHIFT) & SV_BT_AT_COD_MAJOR_MASK;

    if (major == SV_BT_AT_COD_MAJOR_PHONE) {
        return SV_BT_DEV_ROLE_PHONE;
    }

    if (major == SV_BT_AT_COD_MAJOR_AUDIO) {
        return SV_BT_DEV_ROLE_EARPHONE;
    }

    return SV_BT_DEV_ROLE_UNKNOWN;
}

/**
 * @brief 判断负载是否为列表结束标记 "E"
 * @param[in] payload     负载指针
 * @param[in] payload_len 负载长度
 * @return SV_TRUE:是结束标记, SV_FALSE:否
 */
static sv_bool_t at_parse_is_list_end(const char *payload, sv_uint32_t payload_len)
{
    if (payload == SV_NULL) {
        return SV_FALSE;
    }

    if (payload_len != SV_BT_AT_LIST_END_LEN) {
        return SV_FALSE;
    }

    return (payload[0] == SV_BT_AT_LIST_END_CHAR) ? SV_TRUE : SV_FALSE;
}

/**
 * @brief 按关键字表匹配行前缀
 * @param[in]  line       行字符串
 * @param[in]  line_len   行长度
 * @param[out] data_start 负载起始偏移 (输出)
 * @return 匹配到的表项指针, SV_NULL 表示未匹配
 * @note 前缀长度由 strlen 计算; 首字符允许 '+' / '-' / '~'
 */
static const sv_bt_at_key_item_t *at_parse_match_key(const char *line,
                                                     sv_uint32_t line_len,
                                                     sv_uint32_t *data_start)
{
    sv_uint32_t i;
    sv_uint32_t prefix_len;

    if ((line[0] != SV_BT_AT_PFX_CHAR_PLUS) &&
        (line[0] != SV_BT_AT_PFX_CHAR_MINUS) &&
        (line[0] != SV_BT_AT_PFX_CHAR_TILDE)) {
        return SV_NULL;
    }

    for (i = 0U; i < (sv_uint32_t)(sizeof(s_at_key_table) / sizeof(s_at_key_table[0])); i++) {
        prefix_len = (sv_uint32_t)strlen(s_at_key_table[i].prefix);

        if (line_len < prefix_len) {
            continue;
        }

        /* 从第2个字符开始比较, 兼容 '-'/'~' 前缀 */
        if (strncmp(&line[1], &s_at_key_table[i].prefix[1], (size_t)(prefix_len - 1U)) == 0) {
            *data_start = prefix_len;
            return &s_at_key_table[i];
        }
    }

    return SV_NULL;
}

/**
 * @brief 解析 "+SCAN=<idx>,<rssi>,<type>,<mac>,<name>,<cod>"
 * @param[in] payload     负载指针
 * @param[in] payload_len 负载长度
 * @note "+SCAN=E" 为扫描结束标记, 仅记录日志
 */
static void at_parse_handle_scan(const char *payload, sv_uint32_t payload_len)
{
    sv_bt_at_scan_field_t     field;
    sv_bluetooth_event_data_t event;

    if (at_parse_is_list_end(payload, payload_len) == SV_TRUE) {
        SV_LOG_INFO("[AT_PARSE] scan end\r\n");
        return;
    }

    (void)memset(&field, 0, sizeof(field));
    (void)memset(&event, 0, sizeof(event));

    if (sscanf(payload, "%u,%d,%u,%17[^,],%31[^,],%7s",
               &field.index,
               &field.rssi,
               &field.addr_type,
               field.mac,
               field.name,
               field.cod) < 4) {
        SV_LOG_INFO("[AT_PARSE] scan parse failed: \"%s\"\r\n", payload);
        return;
    }

    (void)snprintf((char *)event.data.scan.mac,
                   sizeof(event.data.scan.mac),
                   "%s",
                   field.mac);
    (void)snprintf((char *)event.data.scan.name,
                   sizeof(event.data.scan.name),
                   "%s",
                   field.name);
    event.data.scan.rssi     = (sv_int8_t)field.rssi;
    event.data.scan.dev_role = at_parse_cod_to_role(field.cod, field.addr_type);
    event.data.scan.is_valid = 1U;
    event.event              = SV_BT_EVENT_SCAN_RESULT;

    SV_LOG_INFO("[AT_PARSE] scan: idx=%lu rssi=%d type=%lu mac=%s name=%s role=%d\r\n",
                (unsigned long int)field.index,
                (int)field.rssi,
                (unsigned long int)field.addr_type,
                (const char *)event.data.scan.mac,
                (const char *)event.data.scan.name,
                (int)event.data.scan.dev_role);
    s_ctx.callback(&event);
}

/**
 * @brief 解析透传数据 "+SPPDATA=<len>,<payload>" / "+GATTDATA=..."
 * @param[in] payload     负载指针
 * @param[in] payload_len 负载长度
 * @note 第1参数为长度, 第2参数为数据; 按第一个 ',' 切分, 数据内可含分隔符
 */
static void at_parse_handle_data(const char *payload, sv_uint32_t payload_len)
{
    sv_bluetooth_event_data_t event;
    const char *sep;
    sv_uint32_t decl_len;

    sep = strchr(payload, ',');
    if (sep != SV_NULL) {
        decl_len    = (sv_uint32_t)strtoul(payload, SV_NULL, 10);
        payload_len = payload_len - (sv_uint32_t)(sep - payload) - 1U;
        payload     = sep + 1U;

        if ((decl_len > 0U) && (decl_len < payload_len)) {
            payload_len = decl_len;
        }
    }

    (void)memset(&event, 0, sizeof(event));
    event.event          = SV_BT_EVENT_DATA_RECEIVED;
    event.data.data.data = (sv_uint8_t *)payload;
    event.data.data.len  = payload_len;

    SV_LOG_INFO("[AT_PARSE] data len=%lu\r\n", (unsigned long int)payload_len);
    s_ctx.callback(&event);
}

/**
 * @brief 解析 "+HFPSTAT=<phone>,<ear1>,<ear2>"
 * @param[in] payload     负载指针
 * @param[in] payload_len 负载长度
 * @note 三个槽位状态分别上报 CONNECT/DISCONN 事件
 */
static void at_parse_handle_hfpstat(const char *payload, sv_uint32_t payload_len)
{
    sv_bt_at_tri_state_t state;
    sv_int32_t           count;

    (void)payload_len;
    (void)memset(&state, 0, sizeof(state));

    count = sscanf(payload, "%u,%u,%u", &state.phone, &state.ear1, &state.ear2);
    if (count < 1) {
        SV_LOG_INFO("[AT_PARSE] hfpstat parse failed: \"%s\"\r\n", payload);
        return;
    }

    at_parse_report_conn_stat(SV_BT_AT_SLOT_PHONE, state.phone);

    if (count >= 2) {
        at_parse_report_conn_stat(SV_BT_AT_SLOT_EAR1, state.ear1);
    }

    if (count >= 3) {
        at_parse_report_conn_stat(SV_BT_AT_SLOT_EAR2, state.ear2);
    }
}

/**
 * @brief 解析 "+PBSTAT=<state>"
 * @param[in] payload     负载指针
 * @param[in] payload_len 负载长度
 */
static void at_parse_handle_pbstat(const char *payload, sv_uint32_t payload_len)
{
    sv_bluetooth_event_data_t event;
    sv_uint32_t               state;

    (void)payload_len;
    (void)memset(&event, 0, sizeof(event));

    if (sscanf(payload, "%u", &state) < 1) {
        SV_LOG_INFO("[AT_PARSE] pbstat parse failed: \"%s\"\r\n", payload);
        return;
    }

    event.event                    = SV_BT_EVENT_PBAP_STAT;
    event.data.pbap_stat.connected = ((state == SV_BT_AT_PB_STATE_CONNECTED) ||
                                      (state == SV_BT_AT_PB_STATE_DOWNLOADING)) ? 1U : 0U;
    event.data.pbap_stat.is_valid  = 1U;

    SV_LOG_INFO("[AT_PARSE] pbstat state=%lu connected=%u\r\n",
                (unsigned long int)state,
                (unsigned int)event.data.pbap_stat.connected);
    s_ctx.callback(&event);
}

/**
 * @brief 解析 "+PBDATA=<type>,<name>,<number>{,<time>}"
 * @param[in] payload     负载指针
 * @param[in] payload_len 负载长度
 * @note type 0~1 上报电话本事件, 2~5 上报通话记录事件; "+PBDATA=E" 为结束标记
 */
static void at_parse_handle_pbdata(const char *payload, sv_uint32_t payload_len)
{
    sv_bt_at_pbdata_field_t   field;
    sv_bluetooth_event_data_t event;

    if (at_parse_is_list_end(payload, payload_len) == SV_TRUE) {
        SV_LOG_INFO("[AT_PARSE] pbdata end\r\n");
        return;
    }

    (void)memset(&field, 0, sizeof(field));
    (void)memset(&event, 0, sizeof(event));

    if (sscanf(payload, "%u,%20[^,],%20[^,],%20s",
               &field.type,
               field.name,
               field.number,
               field.time) < 3) {
        SV_LOG_INFO("[AT_PARSE] pbdata parse failed: \"%s\"\r\n", payload);
        return;
    }

    if (field.type <= SV_BT_AT_PB_TYPE_PHONEBOOK_MAX) {
        event.event = SV_BT_EVENT_PBAP_PHONEBOOK;
        (void)snprintf((char *)event.data.call_book.name,
                       sizeof(event.data.call_book.name),
                       "%s",
                       field.name);
        (void)snprintf((char *)event.data.call_book.number,
                       sizeof(event.data.call_book.number),
                       "%s",
                       field.number);
        event.data.call_book.is_invalid = 0;
    } else if ((field.type >= SV_BT_AT_PB_TYPE_CALLLOG_MIN) &&
               (field.type <= SV_BT_AT_PB_TYPE_CALLLOG_MAX)) {
        event.event = SV_BT_EVENT_PBAP_CALLLOG;
        (void)snprintf((char *)event.data.call_record.name,
                       sizeof(event.data.call_record.name),
                       "%s",
                       field.name);
        (void)snprintf((char *)event.data.call_record.number,
                       sizeof(event.data.call_record.number),
                       "%s",
                       field.number);
        (void)snprintf((char *)event.data.call_record.time,
                       sizeof(event.data.call_record.time),
                       "%s",
                       field.time);
        event.data.call_record.is_invalid = 0;
    } else {
        SV_LOG_INFO("[AT_PARSE] pbdata unsupported type=%lu\r\n",
                    (unsigned long int)field.type);
        return;
    }

    SV_LOG_INFO("[AT_PARSE] pbdata type=%lu name=%s number=%s\r\n",
                (unsigned long int)field.type,
                field.name,
                field.number);
    s_ctx.callback(&event);
}

/**
 * @brief 解析 "+PLIST=<idx>,<profile>,<mac>,<name>"
 * @param[in] payload     负载指针
 * @param[in] payload_len 负载长度
 * @note "+PLIST=E" 为配对记录查询结束标记
 */
static void at_parse_handle_plist(const char *payload, sv_uint32_t payload_len)
{
    sv_bt_at_plist_field_t    field;
    sv_bluetooth_event_data_t event;

    if (at_parse_is_list_end(payload, payload_len) == SV_TRUE) {
        SV_LOG_INFO("[AT_PARSE] plist end\r\n");
        return;
    }

    (void)memset(&field, 0, sizeof(field));
    (void)memset(&event, 0, sizeof(event));

    if (sscanf(payload, "%u,%u,%17[^,],%31s",
               &field.index,
               &field.profile,
               field.mac,
               field.name) < 3) {
        SV_LOG_INFO("[AT_PARSE] plist parse failed: \"%s\"\r\n", payload);
        return;
    }

    event.event = SV_BT_EVENT_QUERY_PAIR;
    (void)snprintf((char *)event.data.pair_list.mac,
                   sizeof(event.data.pair_list.mac),
                   "%s",
                   field.mac);
    (void)snprintf((char *)event.data.pair_list.name,
                   sizeof(event.data.pair_list.name),
                   "%s",
                   field.name);

    SV_LOG_INFO("[AT_PARSE] plist idx=%lu profile=%lu mac=%s name=%s\r\n",
                (unsigned long int)field.index,
                (unsigned long int)field.profile,
                field.mac,
                field.name);
    s_ctx.callback(&event);
}

/**
 * @brief 解析 "+PLAYSTAT=<state>"
 * @param[in] payload     负载指针
 * @param[in] payload_len 负载长度
 */
static void at_parse_handle_playstat(const char *payload, sv_uint32_t payload_len)
{
    sv_uint32_t           state;
    sv_bt_media_status_t  status;

    (void)payload_len;

    if (sscanf(payload, "%u", &state) < 1) {
        SV_LOG_INFO("[AT_PARSE] playstat parse failed: \"%s\"\r\n", payload);
        return;
    }

    if (state == (sv_uint32_t)SV_BT_MEDIA_STOPPED) {
        status = SV_BT_MEDIA_STOPPED;
    } else if (state == (sv_uint32_t)SV_BT_MEDIA_PAUSED) {
        status = SV_BT_MEDIA_PAUSED;
    } else {
        /* 1-Playing / 3-FastForwarding / 4-FastRewinding 均按播放处理 */
        status = SV_BT_MEDIA_PLAYING;
    }

    SV_LOG_INFO("[AT_PARSE] playstat state=%lu status=%u\r\n",
                (unsigned long int)state,
                (unsigned int)status);
    at_parse_report_media_status(status);
}

/**
 * @brief 拆分 "+TRACKINFO=<title>,<artist>,<album>" 的前两个字段
 * @param[in]  payload     负载指针
 * @param[in]  payload_len 负载长度
 * @param[out] field       拆分结果 (指针指向行缓冲区)
 */
static void at_parse_split_track(const char             *payload,
                                 sv_uint32_t             payload_len,
                                 sv_bt_at_track_field_t *field)
{
    const char *sep1;
    const char *sep2;

    field->song_len   = payload_len;
    field->song       = payload;
    field->singer     = SV_NULL;
    field->singer_len = 0U;

    sep1 = strchr(payload, ',');
    if (sep1 == SV_NULL) {
        return;
    }

    field->song_len = (sv_uint32_t)(sep1 - payload);
    field->singer   = sep1 + 1U;

    sep2 = strchr(field->singer, ',');
    field->singer_len = (sep2 != SV_NULL)
                      ? (sv_uint32_t)(sep2 - field->singer)
                      : (payload_len - (sv_uint32_t)(field->singer - payload));
}

/**
 * @brief 解析 "+TRACKINFO=<title>,<artist>,<album>"
 * @param[in] payload     负载指针
 * @param[in] payload_len 负载长度
 */
static void at_parse_handle_trackinfo(const char *payload, sv_uint32_t payload_len)
{
    sv_bt_at_track_field_t    field;
    sv_bluetooth_event_data_t event;

    (void)memset(&field, 0, sizeof(field));
    (void)memset(&event, 0, sizeof(event));

    at_parse_split_track(payload, payload_len, &field);

    event.event                     = SV_BT_EVENT_LYRICS;

    /* 歌名/歌手: 拷贝到定长静态数组, 超出上限则截断 (event 已清零, 未写入部分为 '\0') */
    if (field.song_len > 0U) {
        sv_uint32_t copy_len = (field.song_len < (SV_BT_LYRICS_TEXT_MAX_LEN - 1U))
                             ? field.song_len : (SV_BT_LYRICS_TEXT_MAX_LEN - 1U);
        (void)memcpy(event.data.lyrics.song_name, field.song, copy_len);
        event.data.lyrics.song_name[copy_len] = '\0';
        event.data.lyrics.song_len = copy_len;
    }
    if (field.singer_len > 0U) {
        sv_uint32_t copy_len = (field.singer_len < (SV_BT_LYRICS_TEXT_MAX_LEN - 1U))
                             ? field.singer_len : (SV_BT_LYRICS_TEXT_MAX_LEN - 1U);
        (void)memcpy(event.data.lyrics.singer_name, field.singer, copy_len);
        event.data.lyrics.singer_name[copy_len] = '\0';
        event.data.lyrics.singer_len = copy_len;
    }

    event.data.lyrics.total_time    = 0U;
    event.data.lyrics.cur_time      = 0U;

    SV_LOG_INFO("[AT_PARSE] trackinfo song_len=%lu singer_len=%lu\r\n",
                (unsigned long int)field.song_len,
                (unsigned long int)field.singer_len);
    s_ctx.callback(&event);
}

/**
 * @brief 解析 "+TRACKSTAT=<state>,<cur_sec>,<total_sec>"
 * @param[in] payload     负载指针
 * @param[in] payload_len 负载长度
 */
static void at_parse_handle_trackstat(const char *payload, sv_uint32_t payload_len)
{
    sv_bt_at_track_stat_field_t field;
    sv_bluetooth_event_data_t   event;

    (void)payload_len;
    (void)memset(&field, 0, sizeof(field));
    (void)memset(&event, 0, sizeof(event));

    if (sscanf(payload, "%u,%u,%u", &field.state, &field.cur_sec, &field.total_sec) < 1) {
        SV_LOG_INFO("[AT_PARSE] trackstat parse failed: \"%s\"\r\n", payload);
        return;
    }

    event.event                      = SV_BT_EVENT_LYRICS;
    event.data.lyrics.song_name[0]   = '\0';
    event.data.lyrics.song_len       = 0U;
    event.data.lyrics.singer_name[0] = '\0';
    event.data.lyrics.singer_len     = 0U;
    event.data.lyrics.cur_time       = field.cur_sec * SV_BT_AT_SEC_TO_MS;
    event.data.lyrics.total_time     = field.total_sec * SV_BT_AT_SEC_TO_MS;

    SV_LOG_INFO("[AT_PARSE] trackstat state=%lu cur=%lums total=%lums\r\n",
                (unsigned long int)field.state,
                (unsigned long int)event.data.lyrics.cur_time,
                (unsigned long int)event.data.lyrics.total_time);
    s_ctx.callback(&event);
}

/**
 * @brief 检查超时, 超时则通过回调上报并清除 pending
 * @note 在 feed 开始时调用
 */
static void at_parse_check_timeout(void)
{
    sv_uint32_t elapsed;

    if (s_ctx.pending_cmd >= (sv_uint32_t)SV_BT_CMD_MAX) {
        return;
    }

    if (s_ctx.timeout_ms == 0U) {
        return;
    }

    elapsed = sv_os_get_tickdiff((unsigned long int)sv_os_get_tick(),
                                 (unsigned long int)s_ctx.start_tick);

    if (elapsed < s_ctx.timeout_ms) {
        return;
    }

    /* 超时: 构造 CMD_DONE 事件并回调 */
    SV_LOG_INFO("[AT_PARSE] timeout: cmd=%lu, elapsed=%lums\r\n",
                (unsigned long int)s_ctx.pending_cmd,
                (unsigned long int)elapsed);

    at_parse_rx_reset();
    at_parse_report_cmd_done((sv_int8_t)SV_BT_ERROR_TIMEOUT);
}

/**
 * @brief 解析单行 AT 响应字符串, 分发到回调
 * @param[in] line     以 '\0' 结尾的行字符串
 * @param[in] line_len 行长度(不含结束符)
 * @note 匹配顺序: OK -> ERROR -> ERR<code> -> 关键字表
 */
static void at_parse_line_dispatch(const char *line, sv_uint32_t line_len)
{
    const sv_bt_at_key_item_t *item;
    sv_uint32_t                data_start;
    sv_uint32_t                err_code;

    if (line == SV_NULL || line_len == 0U || s_ctx.callback == SV_NULL) {
        return;
    }

    data_start = 0U;

    /* ================================================================ */
    /* 匹配 "OK"                                                        */
    /* ================================================================ */
    if ((line_len >= SV_BT_AT_OK_LEN) &&
        (strncmp(line, "OK", SV_BT_AT_OK_LEN) == 0)) {
        SV_LOG_INFO("[AT_PARSE] line: OK\r\n");
        at_parse_report_cmd_done(0);
        return;
    }

    /* ================================================================ */
    /* 匹配 "ERROR" (兼容旧固件)                                        */
    /* ================================================================ */
    if ((line_len >= SV_BT_AT_ERROR_LEN) &&
        (strncmp(line, "ERROR", SV_BT_AT_ERROR_LEN) == 0)) {
        SV_LOG_INFO("[AT_PARSE] line: ERROR\r\n");
        at_parse_report_cmd_done(-1);
        return;
    }

    /* ================================================================ */
    /* 匹配 "ERR<code>" (手册定义: 001~008)                             */
    /* ================================================================ */
    if ((line_len >= SV_BT_AT_ERR_LEN) &&
        (strncmp(line, "ERR", SV_BT_AT_ERR_LEN) == 0)) {
        err_code = 0U;
        if (line_len > SV_BT_AT_ERR_LEN) {
            err_code = (sv_uint32_t)strtoul(&line[SV_BT_AT_ERR_LEN], SV_NULL, 10);
        }

        SV_LOG_INFO("[AT_PARSE] line: ERR code=%lu\r\n", (unsigned long int)err_code);
        at_parse_report_cmd_done((err_code > 0U)
                                 ? (sv_int8_t)(0 - (sv_int32_t)err_code)
                                 : (sv_int8_t)-1);
        return;
    }

    /* ================================================================ */
    /* 关键字表匹配 (首字符: '+' / '-' / '~')                           */
    /* ================================================================ */
    item = at_parse_match_key(line, line_len, &data_start);
    if (item == SV_NULL) {
        SV_LOG_INFO("[AT_PARSE] unknown line: \"%s\"\r\n", line);
        return;
    }

    switch (item->event) {
    /* ---- 查询类响应: 上报 CMD_DONE + resp_data ---- */
    case SV_BT_EVENT_CMD_DONE:
        at_parse_report_resp(&line[data_start], line_len - data_start);
        break;

    /* ---- 扫描结果 ---- */
    case SV_BT_EVENT_SCAN_RESULT:
        at_parse_handle_scan(&line[data_start], line_len - data_start);
        break;

    /* ---- 透传数据 ---- */
    case SV_BT_EVENT_DATA_RECEIVED:
        at_parse_handle_data(&line[data_start], line_len - data_start);
        break;

    /* ---- +HFPSTAT: 内部按槽位分别上报 手机/耳机1/耳机2 的连接状态 ---- */
    case SV_BT_EVENT_CONNECT_PHONE:
        at_parse_handle_hfpstat(&line[data_start], line_len - data_start);
        break;

    /* ---- PBAP 通道状态 ---- */
    case SV_BT_EVENT_PBAP_STAT:
        at_parse_handle_pbstat(&line[data_start], line_len - data_start);
        break;

    /* ---- +PBDATA: 内部按负载 type 二选一 (电话本 / 通话记录) ---- */
    case SV_BT_EVENT_PBAP_PHONEBOOK:
    case SV_BT_EVENT_PBAP_CALLLOG:
        at_parse_handle_pbdata(&line[data_start], line_len - data_start);
        break;

    /* ---- 配对记录 ---- */
    case SV_BT_EVENT_QUERY_PAIR:
        at_parse_handle_plist(&line[data_start], line_len - data_start);
        break;

    /* ---- 歌曲信息 / 播放进度: 由 arg 区分子类型 ---- */
    case SV_BT_EVENT_LYRICS:
        if (item->arg == SV_BT_AT_LYRICS_ARG_TRACKSTAT) {
            at_parse_handle_trackstat(&line[data_start], line_len - data_start);
        } else {
            at_parse_handle_trackinfo(&line[data_start], line_len - data_start);
        }
        break;

    /* ---- 媒体播放状态: arg 为哨兵值则解析负载, 否则取固定值 ---- */
    case SV_BT_EVENT_MEDIA_STATUS:
        if (item->arg == SV_BT_AT_MEDIA_ARG_PARSE) {
            at_parse_handle_playstat(&line[data_start], line_len - data_start);
        } else {
            at_parse_report_media_status((sv_bt_media_status_t)item->arg);
        }
        break;

    /* ---- 上一曲 / 下一曲 (无数据载荷) ---- */
    case SV_BT_EVENT_MEDIA_PREV:
    case SV_BT_EVENT_MEDIA_NEXT:
        at_parse_report_simple_event(item->event);
        break;

    case SV_BT_AT_EVENT_NONE:
    default:
        /* 已识别但无对应事件: 仅记录日志 */
        SV_LOG_INFO("[AT_PARSE] %s\"%s\"\r\n", item->prefix, line);
        break;
    }
}

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

void sv_bt_at_parse_init(const sv_bt_at_parse_init_cfg_t *cfg)
{
    if (cfg == SV_NULL) {
        SV_LOG_INFO("[AT_PARSE] init failed: cfg is NULL\r\n");
        return;
    }

    if (cfg->callback == SV_NULL) {
        SV_LOG_INFO("[AT_PARSE] init failed: callback is NULL\r\n");
        return;
    }

    s_ctx.callback = cfg->callback;
    at_parse_pending_clear();
    at_parse_rx_reset();

    SV_LOG_INFO("[AT_PARSE] init OK\r\n");
}

void sv_bt_add_at_parse_event(const sv_bt_at_parse_event_cfg_t *event_cfg)
{
    if (event_cfg == SV_NULL) {
        SV_LOG_INFO("[AT_PARSE] add event failed: cfg is NULL\r\n");
        return;
    }

    if (event_cfg->cmd_type >= SV_BT_CMD_MAX) {
        SV_LOG_INFO("[AT_PARSE] add event failed: invalid cmd_type=%d\r\n",
                    (int)event_cfg->cmd_type);
        return;
    }

    /* 覆盖前一个期望: 如果前一个正在等待, 上报超时 */
    if (s_ctx.pending_cmd < (sv_uint32_t)SV_BT_CMD_MAX) {
        SV_LOG_INFO("[AT_PARSE] overwrite pending cmd=%lu\r\n",
                    (unsigned long int)s_ctx.pending_cmd);
        at_parse_report_cmd_done((sv_int8_t)SV_BT_ERROR_TIMEOUT);
    }

    /* 设置新的期望 */
    s_ctx.pending_cmd = (sv_uint32_t)event_cfg->cmd_type;
    s_ctx.timeout_ms  = event_cfg->timeout_ms;
    s_ctx.start_tick  = (sv_uint32_t)sv_os_get_tick();
    at_parse_rx_reset();

    SV_LOG_INFO("[AT_PARSE] add event: cmd=%d, timeout=%lums\r\n",
                (int)event_cfg->cmd_type,
                (unsigned long int)event_cfg->timeout_ms);
}

void sv_bt_at_parse_feed(const sv_uint8_t *data, sv_uint32_t len)
{
    sv_int32_t crlf_pos;
    sv_uint32_t line_len;
    char        line_buf[SV_BT_AT_PARSE_BUF_SIZE];

    /* ---- 步骤0: 检查参数合法性 ---- */
    if (len > SV_BT_AT_PARSE_BUF_SIZE) {
        SV_LOG_INFO("[AT_PARSE] feed failed: len=%lu > buf size=%u\r\n",
                    (unsigned long int)len,
                    (unsigned int)SV_BT_AT_PARSE_BUF_SIZE);
        return;
    }

    /* ---- 步骤1: 检查超时 ---- */
    at_parse_check_timeout();

    if (s_ctx.callback == SV_NULL) {
        return;
    }

    /* ---- 步骤2: 追加新数据到缓冲区 ---- */
    if (data != SV_NULL && len > 0U) {
        if ((s_ctx.rx_len + len) >= SV_BT_AT_PARSE_BUF_SIZE) {
            SV_LOG_INFO("[AT_PARSE] buffer overflow: cur=%lu + new=%lu >= %u\r\n",
                        (unsigned long int)s_ctx.rx_len,
                        (unsigned long int)len,
                        (unsigned int)SV_BT_AT_PARSE_BUF_SIZE);
            at_parse_rx_reset();
            return;
        }

        (void)memcpy(&s_ctx.rx_buf[s_ctx.rx_len], data, (size_t)len);
        s_ctx.rx_len += len;
    }

    /* ---- 步骤3: 循环提取并解析所有完整行 ---- */
    for (;;) {
        crlf_pos = at_parse_find_crlf(s_ctx.rx_buf, s_ctx.rx_len);
        if (crlf_pos < 0) {
            break;
        }

        /* 提取行内容 (CR 之前的部分) */
        line_len = (sv_uint32_t)crlf_pos - 1U;
        if (line_len >= sizeof(line_buf)) {
            line_len = sizeof(line_buf) - 1U;
        }

        (void)memcpy(line_buf, s_ctx.rx_buf, (size_t)line_len);
        line_buf[line_len] = '\0';

        /* 从缓冲区移除已解析行 */
        at_parse_remove_line(crlf_pos);

        /* 解析行并分发事件 */
        at_parse_line_dispatch(line_buf, line_len);
    }
}
