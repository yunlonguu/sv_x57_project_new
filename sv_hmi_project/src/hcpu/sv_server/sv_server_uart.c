/**
 * @file sv_server_uart.c
 * @brief UART服务层实现
 * @date 2026-04-20
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include <string.h>

#include "sv_os.h"
#include "common_log.h"

#include "sever_common_uart.h"
#include "sv_bsp_uart.h"
#include "sv_bsp_uart_cfg.h"
#include "sv_server_uart.h"

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief UART通道状态结构体
 */
typedef struct {
    sv_bool_t                 initialized;      /* 通道是否已初始化 */
    sv_bool_t                 enabled;          /* 通道是否启用     */
    sv_mutex_t                rx_mutex;         /* 接收FIFO互斥锁   */
    sv_mutex_t                tx_mutex;         /* 发送FIFO互斥锁   */
    sv_server_uart_rx_fifo_t     rx_fifo;          /* 接收FIFO        */
    sv_server_uart_tx_fifo_t     tx_fifo;          /* 发送FIFO        */
    sv_server_uart_default_cfg_t bsp_cfg;          /* Server层配置    */
} sv_server_uart_channel_state_t;

/**
 * @brief UART服务层全局变量集合 (统一收纳本文件所有文件级变量, 便于管理查看)
 */
typedef struct {
    sv_server_uart_channel_state_t s_uart_channel_state[SV_BSP_UART_CHANNEL_MAX]; /* UART通道状态数组 */
    sv_thread_t                    s_uart_task_handle;                            /* UART轮询任务句柄 */
    sv_uint8_t                     s_uart_rx_tmp_buf[SV_BSP_UART_RX_BUFFER_SIZE]; /* UART接收临时缓冲区 */
    sv_uint8_t                     s_uart_tx_tmp_buf[SV_BSP_UART_TX_BUFFER_SIZE]; /* UART发送临时缓冲区 */
} s_uart_var_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief UART服务层全局变量 */
static s_uart_var_t s_uart_var;

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/**
 * @brief 处理接收数据
 * @param channel UART通道号 (输入)
 * @note 此函数仅供本文件内部使用
 */
static void sv_server_uart_rx_process(sv_uint8_t channel);

/**
 * @brief 处理发送数据
 * @param channel UART通道号 (输入)
 * @note 此函数仅供本文件内部使用
 */
static void sv_server_uart_tx_process(sv_uint8_t channel);

/**
 * @brief 向Server接收FIFO写入数据
 * @param channel UART通道号 (输入)
 * @param data 数据指针 (输入)
 * @param len 数据长度 (输入)
 * @return 实际写入的字节数
 * @note 此函数仅供本文件内部使用
 */
static sv_uint32_t sv_server_rx_fifo_write(sv_uint8_t channel, const sv_uint8_t *data, sv_uint32_t len);

/**
 * @brief 从Server接收FIFO读取数据
 * @param channel UART通道号 (输入)
 * @param data 数据缓冲区 (输出)
 * @param maxLen 最大读取长度 (输入)
 * @return 实际读取的字节数
 * @note 此函数仅供本文件内部使用
 */
static sv_uint32_t sv_server_rx_fifo_read(sv_uint8_t channel, sv_uint8_t *data, sv_uint32_t maxLen);

/**
 * @brief 向Server发送FIFO写入数据
 * @param channel UART通道号 (输入)
 * @param data 数据指针 (输入)
 * @param len 数据长度 (输入)
 * @return 实际写入的字节数
 * @note 此函数仅供本文件内部使用
 */
static sv_uint32_t sv_server_tx_fifo_write(sv_uint8_t channel, const sv_uint8_t *data, sv_uint32_t len);

/**
 * @brief 从Server发送FIFO读取数据
 * @param channel UART通道号 (输入)
 * @param data 数据缓冲区 (输出)
 * @param maxLen 最大读取长度 (输入)
 * @return 实际读取的字节数
 * @note 此函数仅供本文件内部使用
 */
static sv_uint32_t sv_server_tx_fifo_read(sv_uint8_t channel, sv_uint8_t *data, sv_uint32_t maxLen);

/**
 * @brief UART轮询任务入口函数
 * @param argument 任务参数(未使用)
 * @note 由统一调度线程周期性调用，将BSP数据转发到Server FIFO，同时将TX FIFO下发给BSP。
 *       由各通道的 enabled 标志控制该通道是否参与轮询。
 */
void sv_server_uart_task(sv_uint32_t period);

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化UART服务层（创建轮询线程）
 * @return SV_UART_OK:成功，其他:失败
 * @note 应在任何 sv_server_uart_channel_init() 之前调用，仅需调用一次。
 *       内部创建自治线程，循环执行 BSP→Server FIFO 转发。
 */
sv_uart_err_t sv_server_uart_init(void)
{
    /* 清空通道状态 */
    (void)memset(s_uart_var.s_uart_channel_state, 0, sizeof(s_uart_var.s_uart_channel_state));

    SV_LOG_INFO("[INFO] [UART] sv_server_uart_init: UART service initialized");
    return SV_UART_OK;
}

/**
 * @brief 初始化指定UART通道
 * @param cfg UART配置参数 (输入, 含channel字段)
 * @return SV_UART_OK:成功，其他:失败
 */
sv_uart_err_t sv_server_uart_channel_init(const sv_server_uart_default_cfg_t *cfg)
{
    sv_uart_err_t ret;
    sv_uint8_t channel;

    /* 参数检查 */
    if (cfg == SV_NULL) {
        SV_LOG_INFO("[ERROR] [UART] channel_init: cfg is NULL");
        return SV_UART_ERROR_PARAM;
    }
    channel = cfg->parm.channel;
    if (channel >= SV_BSP_UART_CHANNEL_MAX) {
        SV_LOG_INFO("[ERROR] [UART] channel_init: invalid channel=%d (max: %d)",
                    (int)channel, (int)SV_BSP_UART_CHANNEL_MAX);
        return SV_UART_NOT_DEFINE;
    }

    /* 检查是否已初始化 */
    if (s_uart_var.s_uart_channel_state[channel].initialized) {
        SV_LOG_INFO("[WARN] [UART] channel_init: ch=%d already initialized, skip", (int)channel);
        return SV_UART_OK;
    }

    /* 构建 BSP 层配置并调用 */
    {
        sv_bsp_uart_default_cfg_t bsp_cfg = {
            .parm = {
                .channel      = cfg->parm.channel,
                .baudrate     = cfg->parm.baudrate,
                .data_bits    = cfg->parm.data_bits,
                .stop_bits    = cfg->parm.stop_bits,
                .parity       = cfg->parm.parity,
                .flow_control = cfg->parm.flow_control
            }
        };
        ret = sv_bsp_uart_channel_init(&bsp_cfg);
    }
    if (ret != SV_UART_OK) {
        SV_LOG_INFO("[ERROR] [UART] channel_init: ch=%d BSP init failed (err: %d)", (int)channel, (int)ret);
        return ret;
    }

    /* 创建接收FIFO互斥锁，保护 rx_fifo_read/rx_fifo_write 并发访问 */
    {
        sv_mutex_cfg_t rx_mutex_cfg = {
            .name = "uart_rx_fifo"
        };
        s_uart_var.s_uart_channel_state[channel].rx_mutex = sv_mutex_create(&rx_mutex_cfg);
    }
    if (s_uart_var.s_uart_channel_state[channel].rx_mutex.handle == SV_OS_NULL) {
        SV_LOG_INFO("[ERROR] [UART] channel_init: ch=%d rx_mutex create failed, rollback BSP init",
                    (int)channel);
        if (sv_bsp_uart_deinit(channel) != SV_UART_OK) {
            SV_LOG_INFO("[ERROR] [UART] channel_init: ch=%d rollback BSP deinit failed", (int)channel);
        }
        return SV_UART_ERROR;
    }

    /* 初始化接收FIFO(清零读写指针和数据区) */
    s_uart_var.s_uart_channel_state[channel].rx_fifo.write_index = 0U;
    s_uart_var.s_uart_channel_state[channel].rx_fifo.read_index = 0U;
    (void)memset(s_uart_var.s_uart_channel_state[channel].rx_fifo.buffer, 0, SV_SERVER_UART_RX_FIFO_SIZE);

    /* 创建发送FIFO互斥锁，保护 tx_fifo_read/tx_fifo_write 并发访问 */
    {
        sv_mutex_cfg_t tx_mutex_cfg = {
            .name = "uart_tx_fifo"
        };
        s_uart_var.s_uart_channel_state[channel].tx_mutex = sv_mutex_create(&tx_mutex_cfg);
    }
    if (s_uart_var.s_uart_channel_state[channel].tx_mutex.handle == SV_OS_NULL) {
        SV_LOG_INFO("[ERROR] [UART] channel_init: ch=%d tx_mutex create failed, rollback BSP init",
                    (int)channel);
        /* 回滚已创建的资源: 接收锁 + BSP初始化 */
        (void)sv_mutex_delete(s_uart_var.s_uart_channel_state[channel].rx_mutex);
        s_uart_var.s_uart_channel_state[channel].rx_mutex.handle = SV_OS_NULL;
        if (sv_bsp_uart_deinit(channel) != SV_UART_OK) {
            SV_LOG_INFO("[ERROR] [UART] channel_init: ch=%d rollback BSP deinit failed", (int)channel);
        }
        return SV_UART_ERROR;
    }

    /* 初始化发送FIFO(清零读写指针和数据区) */
    s_uart_var.s_uart_channel_state[channel].tx_fifo.write_index = 0U;
    s_uart_var.s_uart_channel_state[channel].tx_fifo.read_index = 0U;
    (void)memset(s_uart_var.s_uart_channel_state[channel].tx_fifo.buffer, 0, SV_SERVER_UART_TX_FIFO_SIZE);

    /* 保存配置并标记状态 */
    (void)memcpy(&s_uart_var.s_uart_channel_state[channel].bsp_cfg, cfg, sizeof(sv_server_uart_default_cfg_t));
    s_uart_var.s_uart_channel_state[channel].initialized = SV_TRUE;
    s_uart_var.s_uart_channel_state[channel].enabled = SV_FALSE;

    SV_LOG_INFO("[INFO] [UART] channel_init OK: ch=%d baudrate=%u data_bits=%u stop_bits=%u parity=%u flow=%u",
                (int)channel, (unsigned int)cfg->parm.baudrate, (unsigned int)cfg->parm.data_bits,
                (unsigned int)cfg->parm.stop_bits, (unsigned int)cfg->parm.parity,
                (unsigned int)cfg->parm.flow_control);

    return SV_UART_OK;
}

/**
 * @brief 从Server接收FIFO读取数据
 * @param channel UART通道号 (输入)
 * @param data 数据缓冲区 (输出)
 * @param len 实际读取长度的输出指针 (输出)
 * @return 本次从队列中读取到的字节数 (0=FIFO空)
 */
sv_uint32_t sv_server_uart_read_msg(sv_uint8_t channel, sv_uint8_t *data, sv_uint32_t *len)
{
    sv_uint32_t read_len;

    /* 参数检查 */
    if (channel >= SV_BSP_UART_CHANNEL_MAX || data == SV_NULL || len == SV_NULL) {
        SV_LOG_INFO("[ERROR] [UART] read_msg: invalid param (ch=%d max=%d, data:%s, len:%s)",
                    (int)channel, (int)SV_BSP_UART_CHANNEL_MAX,
                    (data == SV_NULL) ? "null" : "ok",
                    (len == SV_NULL) ? "null" : "ok");
        if (len != SV_NULL) {
            *len = 0U;
        }
        return 0U;
    }

    /* 检查通道是否已初始化 */
    if (!s_uart_var.s_uart_channel_state[channel].initialized) {
        SV_LOG_INFO("[ERROR] [UART] read_msg: ch=%d not initialized, drop read", (int)channel);
        *len = 0U;
        return 0U;
    }

    /* 从接收FIFO读取数据 */
    read_len = sv_server_rx_fifo_read(channel, data, SV_SERVER_UART_RX_FIFO_SIZE);
    *len = read_len;

    return read_len;
}

/**
 * @brief 向Server发送FIFO写入数据
 * @param channel UART通道号 (输入)
 * @param data 数据指针 (输入)
 * @param len 数据长度 (输入)
 * @return 实际写入的字节数
 */
sv_uint32_t sv_server_uart_write_msg(sv_uint8_t channel, const sv_uint8_t *data, sv_uint32_t len)
{
    sv_uint32_t written;    /* 实际写入发送FIFO的字节数 */

    /* 参数检查 */
    if (channel >= SV_BSP_UART_CHANNEL_MAX || data == SV_NULL || len == 0U) {
        SV_LOG_INFO("[ERROR] [UART] write_msg: invalid param (ch=%d max=%d, data:%s, len=%u)",
                    (int)channel, (int)SV_BSP_UART_CHANNEL_MAX,
                    (data == SV_NULL) ? "null" : "ok", (unsigned int)len);
        return 0U;
    }

    /* 检查通道是否已初始化 */
    if (!s_uart_var.s_uart_channel_state[channel].initialized) {
        SV_LOG_INFO("[ERROR] [UART] write_msg: ch=%d not initialized, drop %u bytes",
                    (int)channel, (unsigned int)len);
        return 0U;
    }

    /* 写入发送FIFO */
    written = sv_server_tx_fifo_write(channel, data, len);
    if (written != len) {
        /* 发送FIFO空间不足, 未写入部分的用户数据被丢弃 */
        SV_LOG_INFO("[WARN] [UART] write_msg: ch=%d tx_fifo full, %u/%u written, %u dropped",
                    (int)channel, (unsigned int)written, (unsigned int)len,
                    (unsigned int)(len - written));
    }

    return written;
}

/**
 * @brief 反初始化指定UART通道
 * @param channel UART通道号 (输入)
 * @return SV_UART_OK:成功，其他:失败
 */
sv_uart_err_t sv_server_uart_deinit(sv_uint8_t channel)
{
    sv_uart_err_t bsp_ret;    /* BSP反初始化返回值 */

    /* 参数检查 */
    if (channel >= SV_BSP_UART_CHANNEL_MAX) {
        SV_LOG_INFO("[ERROR] [UART] deinit: invalid channel=%d (max: %d)",
                    (int)channel, (int)SV_BSP_UART_CHANNEL_MAX);
        return SV_UART_ERROR_PARAM;
    }

    /* 检查是否已初始化 */
    if (!s_uart_var.s_uart_channel_state[channel].initialized) {
        SV_LOG_INFO("[WARN] [UART] deinit: ch=%d not initialized, skip", (int)channel);
        return SV_UART_OK;
    }

    /* 禁用通道 */
    s_uart_var.s_uart_channel_state[channel].enabled = SV_FALSE;

    /* 调用BSP层反初始化 */
    bsp_ret = sv_bsp_uart_deinit(channel);
    if (bsp_ret != SV_UART_OK) {
        SV_LOG_INFO("[WARN] [UART] deinit: ch=%d BSP deinit failed (err: %d)", (int)channel, (int)bsp_ret);
    }

    /* 删除接收FIFO互斥锁 */
    if (s_uart_var.s_uart_channel_state[channel].rx_mutex.handle != SV_OS_NULL) {
        (void)sv_mutex_delete(s_uart_var.s_uart_channel_state[channel].rx_mutex);
    }

    /* 删除发送FIFO互斥锁 */
    if (s_uart_var.s_uart_channel_state[channel].tx_mutex.handle != SV_OS_NULL) {
        (void)sv_mutex_delete(s_uart_var.s_uart_channel_state[channel].tx_mutex);
    }

    /* 清除状态 */
    (void)memset(&s_uart_var.s_uart_channel_state[channel], 0, sizeof(sv_server_uart_channel_state_t));

    SV_LOG_INFO("[INFO] [UART] deinit OK: ch=%d", (int)channel);

    return SV_UART_OK;
}

/**
 * @brief 反初始化UART服务层（删除线程 + 反初始化所有通道）
 * @return SV_UART_OK:成功，其他:失败
 */
sv_uart_err_t sv_server_uart_deinit_all(void)
{
    sv_uart_err_t first_error = SV_UART_OK;
    sv_uint8_t ch;

    /* 删除轮询任务 */
    if (s_uart_var.s_uart_task_handle.handle != SV_OS_NULL) {
        sv_thread_delete(s_uart_var.s_uart_task_handle);
        s_uart_var.s_uart_task_handle.handle = SV_OS_NULL;
    }

    /* 反初始化所有通道 */
    for (ch = 0; ch < SV_BSP_UART_CHANNEL_MAX; ch++) {
        sv_uart_err_t ret = sv_server_uart_deinit(ch);
        if (ret != SV_UART_OK) {
            SV_LOG_INFO("[ERROR] [UART] deinit_all: ch=%d deinit failed (err: %d)", (int)ch, (int)ret);
            if (first_error == SV_UART_OK) {
                first_error = ret;
            }
        }
    }

    if (first_error != SV_UART_OK) {
        SV_LOG_INFO("[ERROR] [UART] deinit_all FAILED: first_error=%d", (int)first_error);
    } else {
        SV_LOG_INFO("[INFO] [UART] deinit_all OK");
    }

    return first_error;
}

/**
 * @brief UART轮询任务入口函数
 * @param period 调度周期(ms)，由统一调度线程传入
 *
 * @details 由统一调度线程周期性调用，每轮遍历所有已启用的通道:
 *          - rx_process: 从BSP读取数据 → 写入Server接收FIFO
 *          - tx_process: 从Server发送FIFO读取数据 → 写入BSP
 */
void sv_server_uart_task(sv_uint32_t period)
{
    sv_uint8_t ch;

    (void)period;
    for (ch = 0; ch < SV_BSP_UART_CHANNEL_MAX; ch++) {
        if (s_uart_var.s_uart_channel_state[ch].enabled) {
            /* 处理接收数据: BSP → Server FIFO */
            sv_server_uart_rx_process(ch);

            /* 处理发送数据: Server TX FIFO → BSP */
            sv_server_uart_tx_process(ch);
        }
    }
}

/**
 * @brief 启动所有UART通道
 * @return SV_UART_OK:成功，其他:失败
 */
sv_uart_err_t sv_server_uart_start(void)
{
    sv_uint8_t channel;               /* 通道遍历下标 */
    sv_uint8_t started_cnt = 0U;      /* 成功启动的通道数 */
    sv_uart_err_t bspRet;             /* BSP启动返回值 */

    for (channel = 0; channel < SV_BSP_UART_CHANNEL_MAX; channel++) {
        /* 检查是否已初始化 */
        if (!s_uart_var.s_uart_channel_state[channel].initialized) {
            SV_LOG_INFO("[WARN] [UART] start: ch=%d not initialized, skip (channel_init missing?)",
                        (int)channel);
            continue;
        }

        /* 调用BSP层启动硬件 */
        bspRet = sv_bsp_uart_start(channel);
        if (bspRet != SV_UART_OK) {
            SV_LOG_INFO("[ERROR] [UART] start: ch=%d BSP start failed (err: %d)", (int)channel, (int)bspRet);
            return bspRet;
        }

        /* 启用通道 */
        s_uart_var.s_uart_channel_state[channel].enabled = SV_TRUE;
        started_cnt++;
    }

    if (started_cnt == 0U) {
        SV_LOG_INFO("[WARN] [UART] start: no initialized channel started, uart task will be idle");
    } else {
        SV_LOG_INFO("[INFO] [UART] start OK: %u channel(s) started", (unsigned int)started_cnt);
    }

    return SV_UART_OK;
}

/**
 * @brief 停止所有UART通道
 * @return SV_UART_OK:成功，其他:失败
 */
sv_uart_err_t sv_server_uart_stop(void)
{
    sv_uint8_t channel;              /* 通道遍历下标 */
    sv_uint8_t stopped_cnt = 0U;     /* 成功停止的通道数 */
    sv_uart_err_t bspRet;            /* BSP停止返回值 */

    for (channel = 0; channel < SV_BSP_UART_CHANNEL_MAX; channel++) {
        /* 检查是否已初始化 (未初始化的通道无需停止, 静默跳过) */
        if (!s_uart_var.s_uart_channel_state[channel].initialized) {
            continue;
        }

        /* 禁用通道 */
        s_uart_var.s_uart_channel_state[channel].enabled = SV_FALSE;

        /* 调用BSP层停止硬件 */
        bspRet = sv_bsp_uart_stop(channel);
        if (bspRet != SV_UART_OK) {
            SV_LOG_INFO("[ERROR] [UART] stop: ch=%d BSP stop failed (err: %d)", (int)channel, (int)bspRet);
            continue;
        }
        stopped_cnt++;
    }

    SV_LOG_INFO("[INFO] [UART] stop: %u channel(s) stopped", (unsigned int)stopped_cnt);

    return SV_UART_OK;
}

/**
 * @brief 清空指定通道的FIFO
 * @param channel UART通道号 (输入)
 * @return SV_UART_OK:成功，其他:失败
 */
sv_uart_err_t sv_server_uart_clear_queue(sv_uint8_t channel)
{
    /* 参数检查 */
    if (channel >= SV_BSP_UART_CHANNEL_MAX) {
        SV_LOG_INFO("[ERROR] [UART] clear_queue: invalid channel=%d (max: %d)",
                    (int)channel, (int)SV_BSP_UART_CHANNEL_MAX);
        return SV_UART_ERROR_PARAM;
    }

    /* 检查是否已初始化 */
    if (!s_uart_var.s_uart_channel_state[channel].initialized) {
        SV_LOG_INFO("[ERROR] [UART] clear_queue: ch=%d not initialized", (int)channel);
        return SV_UART_ERROR_NOT_INIT;
    }

    /* 获取接收FIFO互斥锁，防止与 rx_fifo_read/rx_fifo_write 并发访问 (非阻塞，拿不到锁立即返回) */
    if (sv_mutex_take_timeout(s_uart_var.s_uart_channel_state[channel].rx_mutex, SV_OS_NO_WAIT) != SV_OS_OK) {
        SV_LOG_INFO("[ERROR] [UART] clear_queue: ch=%d take rx_mutex failed, rx_fifo not cleared",
                    (int)channel);
        return SV_UART_ERROR;
    }

    /* 清空接收FIFO */
    s_uart_var.s_uart_channel_state[channel].rx_fifo.write_index = 0U;
    s_uart_var.s_uart_channel_state[channel].rx_fifo.read_index = 0U;

    /* 释放接收FIFO互斥锁 */
    (void)sv_mutex_release(s_uart_var.s_uart_channel_state[channel].rx_mutex);

    /* 获取发送FIFO互斥锁，防止与 tx_fifo_read/tx_fifo_write 并发访问 (非阻塞，拿不到锁立即返回) */
    if (sv_mutex_take_timeout(s_uart_var.s_uart_channel_state[channel].tx_mutex, SV_OS_NO_WAIT) != SV_OS_OK) {
        /* 注意: 此时接收FIFO已清空, 发送FIFO未清空, 处于半清状态 */
        SV_LOG_INFO("[ERROR] [UART] clear_queue: ch=%d take tx_mutex failed, tx_fifo not cleared (rx_fifo already cleared)",
                    (int)channel);
        return SV_UART_ERROR;
    }

    /* 清空发送FIFO */
    s_uart_var.s_uart_channel_state[channel].tx_fifo.write_index = 0U;
    s_uart_var.s_uart_channel_state[channel].tx_fifo.read_index = 0U;

    /* 释放发送FIFO互斥锁 */
    (void)sv_mutex_release(s_uart_var.s_uart_channel_state[channel].tx_mutex);

    SV_LOG_INFO("[INFO] [UART] clear_queue OK: ch=%d", (int)channel);

    return SV_UART_OK;
}

/**
 * @brief 获取UART板载默认配置
 * @param channel UART通道号
 * @return 默认配置指针，NULL表示通道号无效
 * @note 从BSP层读取默认值并赋值到Server层结构体，类型完全解耦
 */
const sv_server_uart_default_cfg_t *sv_server_uart_get_default_cfg(sv_uint8_t channel)
{
    static sv_server_uart_default_cfg_t s_cfg;
    const sv_bsp_uart_default_cfg_t *bsp_cfg = sv_bsp_uart_get_default_cfg(channel);

    if (bsp_cfg == SV_NULL) {
        SV_LOG_INFO("[ERROR] [UART] get_default_cfg: invalid channel=%d (max: %d), bsp cfg not found",
                    (int)channel, (int)SV_BSP_UART_CHANNEL_MAX);
        return SV_NULL;
    }

    s_cfg.parm.channel      = channel;
    s_cfg.parm.baudrate     = bsp_cfg->parm.baudrate;
    s_cfg.parm.data_bits    = bsp_cfg->parm.data_bits;
    s_cfg.parm.stop_bits    = bsp_cfg->parm.stop_bits;
    s_cfg.parm.parity       = bsp_cfg->parm.parity;
    s_cfg.parm.flow_control = bsp_cfg->parm.flow_control;

    return &s_cfg;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief 处理接收数据 - 一次性读完BSP FIFO全部数据并转发到Server FIFO
 * @param channel UART通道号 (输入)
 * @note 此函数仅供本文件内部使用
 */
static void sv_server_uart_rx_process(sv_uint8_t channel)
{
    sv_int32_t rx_count;        /* BSP读取返回的字节数(<=0表示无数据或错误) */
    sv_uint32_t fifo_written;   /* 实际写入Server接收FIFO的字节数 */

    /* 检查通道状态 */
    if (!s_uart_var.s_uart_channel_state[channel].enabled) {
        return;
    }

    /* 从BSP层一次性读取全部可用数据 (缓冲区为文件内静态变量, 不占用调度线程栈) */
    rx_count = sv_bsp_uart_read(channel, s_uart_var.s_uart_rx_tmp_buf, sizeof(s_uart_var.s_uart_rx_tmp_buf));
    if (rx_count < 0) {
        /* BSP读错误, 区别于"无数据(0)"单独打印, 避免错误被静默吞掉 */
        SV_LOG_INFO("[ERROR] [UART] ch=%d BSP read failed (err: %ld)", (int)channel, (long)rx_count);
        return;
    }
    if (rx_count == 0) {
        /* 无数据, 正常情况不打印 */
        return;
    }

    /* 将数据整体写入Server接收FIFO */
    fifo_written = sv_server_rx_fifo_write(channel, s_uart_var.s_uart_rx_tmp_buf, (sv_uint32_t)rx_count);
    if (fifo_written != (sv_uint32_t)rx_count) {
        SV_LOG_INFO("[WARN] [UART] ch=%d rx_fifo overflow, %lu/%lu written, %lu dropped",
                    (int)channel, (unsigned long)fifo_written, (unsigned long)rx_count,
                    (unsigned long)((sv_uint32_t)rx_count - fifo_written));
    }
}

/**
 * @brief 处理发送数据 - 从Server TX FIFO取出数据写入BSP层
 * @param channel UART通道号 (输入)
 * @note 此函数仅供本文件内部使用
 */
static void sv_server_uart_tx_process(sv_uint8_t channel)
{
    sv_uint32_t tx_count;    /* 本次从发送FIFO取出的字节数 */
    sv_int32_t written;      /* BSP写入返回的字节数(负数表示失败) */

    /* 检查通道状态 */
    if (!s_uart_var.s_uart_channel_state[channel].enabled) {
        return;
    }

    /* 从Server发送FIFO读取数据 (缓冲区为文件内静态变量, 不占用调度线程栈) */
    tx_count = sv_server_tx_fifo_read(channel, s_uart_var.s_uart_tx_tmp_buf, sizeof(s_uart_var.s_uart_tx_tmp_buf));
    if (tx_count == 0U) {
        /* 无待发送数据, 正常情况不打印 */
        return;
    }

    /* 写入BSP层 */
    written = sv_bsp_uart_write(channel, s_uart_var.s_uart_tx_tmp_buf, tx_count);
    if (written < 0) {
        /* 写入失败: 已从FIFO取出的数据全部丢失 */
        SV_LOG_INFO("[ERROR] [UART] ch=%d tx failed (err: %ld), %lu bytes dropped",
                    (int)channel, (long)written, (unsigned long)tx_count);
    } else if ((sv_uint32_t)written != tx_count) {
        /* 部分写入: 已出队但未发出去的部分同样丢失 */
        SV_LOG_INFO("[WARN] [UART] ch=%d tx partial, %ld/%lu sent, %lu dropped",
                    (int)channel, (long)written, (unsigned long)tx_count,
                    (unsigned long)(tx_count - (sv_uint32_t)written));
    }
}

/**
 * @brief 向Server接收FIFO写入数据
 * @param channel UART通道号 (输入)
 * @param data 数据指针 (输入)
 * @param len 数据长度 (输入)
 * @return 实际写入的字节数
 * @note 此函数仅供本文件内部使用, 满则丢弃后续数据
 */
static sv_uint32_t sv_server_rx_fifo_write(sv_uint8_t channel, const sv_uint8_t *data, sv_uint32_t len)
{
    sv_server_uart_rx_fifo_t *fifo;
    sv_uint32_t written = 0U;
    sv_uint16_t next_write;
    sv_uint32_t i;

    fifo = &s_uart_var.s_uart_channel_state[channel].rx_fifo;

    /* 获取接收FIFO互斥锁，防止与 rx_fifo_read 并发访问 (非阻塞，拿不到锁立即返回) */
    if (sv_mutex_take_timeout(s_uart_var.s_uart_channel_state[channel].rx_mutex, SV_OS_NO_WAIT) != SV_OS_OK) {
        /* 拿锁失败: 返回0会被上层视为"FIFO已满", 此处不打印以免高频刷屏 */
        return 0U;
    }

    /* 逐字节写入 */
    for (i = 0U; i < len; i++) {
        next_write = (fifo->write_index + 1U) & SV_SERVER_UART_RX_FIFO_MASK;

        /* 检查FIFO是否已满 */
        if (next_write == fifo->read_index) {
            break;
        }

        /* 写入数据 */
        fifo->buffer[fifo->write_index] = data[i];
        fifo->write_index = next_write;
        written++;
    }

    /* 释放接收FIFO互斥锁 */
    (void)sv_mutex_release(s_uart_var.s_uart_channel_state[channel].rx_mutex);

    return written;
}

/**
 * @brief 从Server接收FIFO读取数据
 * @param channel UART通道号 (输入)
 * @param data 数据缓冲区 (输出)
 * @param maxLen 最大读取长度 (输入)
 * @return 实际读取的字节数
 * @note 此函数仅供本文件内部使用, 支持跨回绕点分段拷贝
 */
static sv_uint32_t sv_server_rx_fifo_read(sv_uint8_t channel, sv_uint8_t *data, sv_uint32_t maxLen)
{
    sv_server_uart_rx_fifo_t *fifo;
    sv_uint16_t w;
    sv_uint16_t r;
    sv_uint32_t count;
    sv_uint32_t first_part;

    fifo = &s_uart_var.s_uart_channel_state[channel].rx_fifo;

    /* 获取接收FIFO互斥锁，防止与 rx_fifo_write 并发访问 (非阻塞，拿不到锁立即返回) */
    if (sv_mutex_take_timeout(s_uart_var.s_uart_channel_state[channel].rx_mutex, SV_OS_NO_WAIT) != SV_OS_OK) {
        /* 拿锁失败: 返回0会被上层视为"FIFO为空", 此处不打印以免高频刷屏 */
        return 0U;
    }

    /* 读写指针快照 */
    w = fifo->write_index;
    r = fifo->read_index;

    /* 计算可读数据量 */
    if (w >= r) {
        count = (sv_uint32_t)(w - r);
    } else {
        count = SV_SERVER_UART_RX_FIFO_SIZE - (sv_uint32_t)r + (sv_uint32_t)w;
    }

    /* 限制读取长度 */
    if (count > maxLen) {
        count = maxLen;
    }

    /* 无数据可读 */
    if (count == 0U) {
        (void)sv_mutex_release(s_uart_var.s_uart_channel_state[channel].rx_mutex);
        return 0U;
    }

    /* 复制数据(处理环形回绕) */
    if ((sv_uint32_t)r + count <= SV_SERVER_UART_RX_FIFO_SIZE) {
        (void)memcpy(data, &fifo->buffer[r], count);
    } else {
        first_part = SV_SERVER_UART_RX_FIFO_SIZE - (sv_uint32_t)r;
        (void)memcpy(data, &fifo->buffer[r], first_part);
        (void)memcpy(&data[first_part], &fifo->buffer[0], count - first_part);
    }

    /* 更新读指针 */
    fifo->read_index = (r + (sv_uint16_t)count) & SV_SERVER_UART_RX_FIFO_MASK;

    /* 释放接收FIFO互斥锁 */
    (void)sv_mutex_release(s_uart_var.s_uart_channel_state[channel].rx_mutex);

    return count;
}

/**
 * @brief 向Server发送FIFO写入数据
 * @param channel UART通道号 (输入)
 * @param data 数据指针 (输入)
 * @param len 数据长度 (输入)
 * @return 实际写入的字节数
 * @note 此函数仅供本文件内部使用, 满则丢弃后续数据
 */
static sv_uint32_t sv_server_tx_fifo_write(sv_uint8_t channel, const sv_uint8_t *data, sv_uint32_t len)
{
    sv_server_uart_tx_fifo_t *fifo;
    sv_uint32_t written = 0U;
    sv_uint16_t next_write;
    sv_uint32_t i;

    fifo = &s_uart_var.s_uart_channel_state[channel].tx_fifo;

    /* 获取发送FIFO互斥锁，防止与 tx_fifo_read 并发访问 (非阻塞，拿不到锁立即返回) */
    if (sv_mutex_take_timeout(s_uart_var.s_uart_channel_state[channel].tx_mutex, SV_OS_NO_WAIT) != SV_OS_OK) {
        /* 拿锁失败: 返回0会被上层视为"FIFO已满", 此处不打印以免高频刷屏 */
        return 0U;
    }

    /* 逐字节写入 */
    for (i = 0U; i < len; i++) {
        next_write = (fifo->write_index + 1U) & SV_SERVER_UART_TX_FIFO_MASK;

        /* 检查FIFO是否已满 */
        if (next_write == fifo->read_index) {
            break;
        }

        /* 写入数据 */
        fifo->buffer[fifo->write_index] = data[i];
        fifo->write_index = next_write;
        written++;
    }

    /* 释放发送FIFO互斥锁 */
    (void)sv_mutex_release(s_uart_var.s_uart_channel_state[channel].tx_mutex);

    return written;
}

/**
 * @brief 从Server发送FIFO读取数据
 * @param channel UART通道号 (输入)
 * @param data 数据缓冲区 (输出)
 * @param maxLen 最大读取长度 (输入)
 * @return 实际读取的字节数
 * @note 此函数仅供本文件内部使用, 支持跨回绕点分段拷贝
 */
static sv_uint32_t sv_server_tx_fifo_read(sv_uint8_t channel, sv_uint8_t *data, sv_uint32_t maxLen)
{
    sv_server_uart_tx_fifo_t *fifo;
    sv_uint16_t w;
    sv_uint16_t r;
    sv_uint32_t count;
    sv_uint32_t first_part;

    fifo = &s_uart_var.s_uart_channel_state[channel].tx_fifo;

    /* 获取发送FIFO互斥锁，防止与 tx_fifo_write 并发访问 (非阻塞，拿不到锁立即返回) */
    if (sv_mutex_take_timeout(s_uart_var.s_uart_channel_state[channel].tx_mutex, SV_OS_NO_WAIT) != SV_OS_OK) {
        /* 拿锁失败: 返回0会被上层视为"FIFO为空", 此处不打印以免高频刷屏 */
        return 0U;
    }

    /* 读写指针快照 */
    w = fifo->write_index;
    r = fifo->read_index;

    /* 计算可读数据量 */
    if (w >= r) {
        count = (sv_uint32_t)(w - r);
    } else {
        count = SV_SERVER_UART_TX_FIFO_SIZE - (sv_uint32_t)r + (sv_uint32_t)w;
    }

    /* 限制读取长度 */
    if (count > maxLen) {
        count = maxLen;
    }

    /* 无数据可读 */
    if (count == 0U) {
        (void)sv_mutex_release(s_uart_var.s_uart_channel_state[channel].tx_mutex);
        return 0U;
    }

    /* 复制数据(处理环形回绕) */
    if ((sv_uint32_t)r + count <= SV_SERVER_UART_TX_FIFO_SIZE) {
        (void)memcpy(data, &fifo->buffer[r], count);
    } else {
        first_part = SV_SERVER_UART_TX_FIFO_SIZE - (sv_uint32_t)r;
        (void)memcpy(data, &fifo->buffer[r], first_part);
        (void)memcpy(&data[first_part], &fifo->buffer[0], count - first_part);
    }

    /* 更新读指针 */
    fifo->read_index = (r + (sv_uint16_t)count) & SV_SERVER_UART_TX_FIFO_MASK;

    /* 释放发送FIFO互斥锁 */
    (void)sv_mutex_release(s_uart_var.s_uart_channel_state[channel].tx_mutex);

    return count;
}
