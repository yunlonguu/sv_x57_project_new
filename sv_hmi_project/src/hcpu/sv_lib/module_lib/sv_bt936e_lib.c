/**
 * @file sv_bt936e_lib.c
 * @brief BT936E蓝牙模组驱动实现 (协议层)
 * @date 2026-07-07
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bt936e_lib.h"
#include "common_typedefs.h"
#include "common_log.h"
#include <string.h>
#include <stdio.h>

/* ======================================================================
 * 内部状态 (Internal State)
 * ====================================================================== */

/**
 * @brief BT936E驱动上下文 (静态单例)
 * @note 保存 UART 读写回调与 UART 物理通道; write/read 为 NULL 表示未初始化
 */
static sv_bt936e_ctx_t s_bt936e_ctx = {
    .write            = SV_NULL,
    .read             = SV_NULL,
    .physical_channel = SV_HAL_UART_CHANNEL_0,
};

/* ======================================================================
 * 内部宏定义 (Internal Macros)
 * ====================================================================== */

/* ---- AT 命令字符串格式 (BT936E 模组, 按实际手册调整) ---- */
#define SV_BT936E_AT_SCAN_START       "AT+SCAN=1\r\n"
#define SV_BT936E_AT_SCAN_STOP        "AT+SCAN=0\r\n"
#define SV_BT936E_AT_GET_NAME         "AT+NAME?\r\n"
#define SV_BT936E_AT_SET_NAME_FMT     "AT+NAME=%s\r\n"
#define SV_BT936E_AT_QUERY_VERSION    "AT+VERSION?\r\n"
#define SV_BT936E_AT_QUERY_MAC        "AT+MAC?\r\n"
#define SV_BT936E_AT_CONNECT_FMT      "AT+CONN=%s\r\n"
#define SV_BT936E_AT_DISCONNECT       "AT+DISC\r\n"
#define SV_BT936E_AT_SOFT_RESET       "AT+RST\r\n"

/** @brief AT 命令格式化缓冲区大小 */
#define SV_BT936E_AT_BUF_SIZE         128U

/* ======================================================================
 * 内部类型定义 (Internal Types)
 * ====================================================================== */

/**
 * @brief 单条 AT 命令映射表项 (内部使用)
 */
typedef struct {
    sv_bluetooth_cmd_type_t cmd_type;        /* 命令类型                    */
    const char             *at_fixed;        /* 无参数时用的固定 AT 字符串  */
    const char             *at_fmt;          /* 有参数时用的格式化 AT 字符串 */
} sv_bt936e_at_map_item_t;

/* ======================================================================
 * AT 命令映射表 (AT Command Map Table)
 * ====================================================================== */

/**
 * @brief BT936E AT 命令映射表 (按 sv_bluetooth_cmd_type_t 顺序)
 * @note 无参数命令用 at_fixed, 带参数命令用 at_fmt
 */
static const sv_bt936e_at_map_item_t s_bt936e_at_map[] = {
    {   /* SV_BT_CMD_QUERY_VERSION = 0 */
        .cmd_type  = SV_BT_CMD_QUERY_VERSION,
        .at_fixed  = SV_BT936E_AT_QUERY_VERSION,
        .at_fmt    = SV_NULL,
    },
    {   /* SV_BT_CMD_SET_NAME = 1 */
        .cmd_type  = SV_BT_CMD_SET_NAME,
        .at_fixed  = SV_NULL,
        .at_fmt    = SV_BT936E_AT_SET_NAME_FMT,
    },
    {   /* SV_BT_CMD_START_SCAN = 3 */
        .cmd_type  = SV_BT_CMD_START_SCAN,
        .at_fixed  = SV_BT936E_AT_SCAN_START,
        .at_fmt    = SV_NULL,
    },
    {   /* SV_BT_CMD_STOP_SCAN = 4 */
        .cmd_type  = SV_BT_CMD_STOP_SCAN,
        .at_fixed  = SV_BT936E_AT_SCAN_STOP,
        .at_fmt    = SV_NULL,
    },
    {   /* SV_BT_CMD_SEND_DATA = 7 — BT936E无对应AT命令, 占位 */
        .cmd_type  = SV_BT_CMD_SEND_DATA,
        .at_fixed  = SV_NULL,
        .at_fmt    = SV_NULL,
    },
    {   /* SV_BT_CMD_SOFT_RESET = 8 */
        .cmd_type  = SV_BT_CMD_SOFT_RESET,
        .at_fixed  = SV_BT936E_AT_SOFT_RESET,
        .at_fmt    = SV_NULL,
    },
};

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

sv_int32_t sv_bt936e_lib_init(const sv_bt936e_init_cfg_t *cfg)
{
    if (cfg == SV_NULL) {
        SV_LOG_INFO("[BT936E] init failed: cfg is NULL\r\n");
        return SV_BT_ERROR_PARAM;
    }

    if (cfg->write_fn == SV_NULL || cfg->read_fn == SV_NULL) {
        SV_LOG_INFO("[BT936E] init failed: write/read callback is NULL\r\n");
        return SV_BT_ERROR_PARAM;
    }

    if ((sv_uint32_t)cfg->physical_channel >= (sv_uint32_t)SV_HAL_UART_CHANNEL_MAX) {
        SV_LOG_INFO("[BT936E] init failed: uart channel %d invalid\r\n",
                    (int)cfg->physical_channel);
        return SV_BT_ERROR_PARAM;
    }

    s_bt936e_ctx.write            = cfg->write_fn;
    s_bt936e_ctx.read             = cfg->read_fn;
    s_bt936e_ctx.physical_channel = cfg->physical_channel;

    SV_LOG_INFO("[BT936E] init OK, uart_ch=%d\r\n",
                (int)s_bt936e_ctx.physical_channel);
    return SV_BT_OK;
}

sv_int32_t sv_bt936e_lib_deinit(void)
{
    s_bt936e_ctx.write            = SV_NULL;
    s_bt936e_ctx.read             = SV_NULL;
    s_bt936e_ctx.physical_channel = SV_HAL_UART_CHANNEL_0;

    SV_LOG_INFO("[BT936E] deinit OK\r\n");
    return SV_BT_OK;
}

const sv_bt936e_ctx_t *sv_bt936e_lib_get_ctx(void)
{
    return &s_bt936e_ctx;
}

sv_int32_t sv_bt936e_lib_write(const sv_uint8_t *data, sv_uint32_t len)
{
    const sv_bt936e_at_map_item_t *item = SV_NULL;
    sv_bluetooth_cmd_type_t        cmd_type;
    const char                    *params;
    sv_uint32_t                    params_len;
    sv_uint32_t                    i;
    sv_uint8_t                     at_buf[SV_BT936E_AT_BUF_SIZE];
    sv_int32_t                     fmt_ret   = 0;
    sv_int32_t                     send_len;

    /* --- 参数校验 --- */
    if (data == SV_NULL || len < 1U) {
        SV_LOG_INFO("[BT936E] write failed: data is NULL or len=0\r\n");
        return (sv_int32_t)SV_BT_ERROR_PARAM;
    }

    if (s_bt936e_ctx.write == SV_NULL) {
        SV_LOG_INFO("[BT936E] write failed: not inited (write callback NULL)\r\n");
        return (sv_int32_t)SV_BT_ERROR_NOT_INIT;
    }

    /* --- 解帧: [cmd_type(1B)] [params] --- */
    cmd_type    = (sv_bluetooth_cmd_type_t)data[0];
    params      = (const char *)&data[1];
    params_len  = len - 1U;

    /* --- 查表: 根据 cmd_type 找到映射项 (按表实际长度遍历, 避免越界读) --- */
    for (i = 0U; i < (sv_uint32_t)(sizeof(s_bt936e_at_map) / sizeof(s_bt936e_at_map[0])); i++) {
        if (s_bt936e_at_map[i].cmd_type == cmd_type) {
            item = &s_bt936e_at_map[i];
            break;
        }
    }

    if (item == SV_NULL) {
        SV_LOG_INFO("[BT936E] write failed: unknown cmd_type=%d\r\n", (int)cmd_type);
        return (sv_int32_t)SV_BT_ERROR_PARAM;
    }

    /* --- 生成 AT 命令字符串 (统一拷入可写缓冲, 供 UART 写回调使用) --- */
    if (item->at_fmt != SV_NULL) {
        /* 带参数的命令: 用 snprintf 格式化 */
        fmt_ret = snprintf((char *)at_buf, sizeof(at_buf),
                           item->at_fmt,
                           params_len > 0U ? params : "");
    } else if (item->at_fixed != SV_NULL) {
        /* 无参数的命令: 固定字符串拷入缓冲 */
        fmt_ret = snprintf((char *)at_buf, sizeof(at_buf), "%s", item->at_fixed);
    } else {
        SV_LOG_INFO("[BT936E] write failed: no AT string for cmd_type=%d\r\n", (int)cmd_type);
        return (sv_int32_t)SV_BT_ERROR_PARAM;
    }

    if (fmt_ret < 0 || (sv_uint32_t)fmt_ret >= sizeof(at_buf)) {
        SV_LOG_INFO("[BT936E] write failed: format overflow\r\n");
        return (sv_int32_t)SV_BT_ERROR_PARAM;
    }

    /* --- 通过 s_bt936e_ctx.write 经 UART 发送 AT 命令 --- */
    send_len = s_bt936e_ctx.write(s_bt936e_ctx.physical_channel,
                                  at_buf, (sv_uint32_t)fmt_ret);
    if (send_len < 0) {
        SV_LOG_INFO("[BT936E] write failed: ctx.write ret=%d\r\n", (int)send_len);
        return send_len;
    }

    SV_LOG_INFO("[BT936E] write OK: cmd=%d, sent=%d bytes\r\n",
                (int)cmd_type, (int)send_len);
    return send_len;
}

sv_int32_t sv_bt936e_lib_read(sv_uint8_t *data, sv_uint32_t len)
{
    if (data == SV_NULL || len == 0U) {
        return (sv_int32_t)SV_BT_ERROR_PARAM;
    }

    if (s_bt936e_ctx.read == SV_NULL) {
        return (sv_int32_t)SV_BT_ERROR_NOT_INIT;
    }

    return s_bt936e_ctx.read(s_bt936e_ctx.physical_channel, data, len);
}
