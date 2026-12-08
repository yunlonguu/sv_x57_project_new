/**
 * @file hal_uart.c
 * @brief UART硬件抽象层实现 (基于RT-Thread UART设备驱动)
 * @date 2026-04-20
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "hal_uart.h"
#include "sv_os.h"
#include "common_log.h"
#include "bf0_hal.h"
#include "bf0_hal_rcc.h"
#include <string.h>
#include <stdio.h>
#include <rtthread.h>
#include <rtdevice.h>

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief UART通道资源结构体 (含硬件资源和运行状态)
 */
typedef struct {
    sv_hal_uart_channel_t       physical_channel;  /* 物理通道号 */
    const char                  *device_name;       /* RT-Thread设备名称 */
    RCC_MODULE_TYPE             clock_id;          /* UART时钟模块 (RCC_MOD_USARTx) */
    rt_device_t                 device;            /* 缓存的RT-Thread设备句柄 */
    sv_bool_t                   initialized;       /* 初始化标记 */
    sv_hal_uart_ring_buf_t      ring_buf;          /* 环形缓冲区 (预留) */
} sv_hal_uart_resource_t;

/* ======================================================================
 * 静态变量 (Static Variables)
 * ====================================================================== */

/** @brief UART通道硬件资源映射表 (含运行状态), init 时填充 device/initialized */
static sv_hal_uart_resource_t s_uart_resource[SV_HAL_UART_CHANNEL_MAX] = {
    { .physical_channel = 0, .device_name = "uart0", .clock_id = 0 },
#if defined(SV_BSP_SOC_SF32LB58X)
    { .physical_channel = 1, .device_name = "uart1", .clock_id = RCC_MOD_USART1 },
#else
    { .physical_channel = 1, .device_name = "uart1", .clock_id = RCC_MOD_INVALID }, /* 57x 无 USART1 */
#endif
    { .physical_channel = 2, .device_name = "uart2", .clock_id = RCC_MOD_USART2 },
    { .physical_channel = 3, .device_name = "uart3", .clock_id = RCC_MOD_USART3 },
    { .physical_channel = 4, .device_name = "uart4", .clock_id = RCC_MOD_USART4 },
    { .physical_channel = 5, .device_name = "uart5", .clock_id = RCC_MOD_USART5 },
#if defined(SV_BSP_SOC_SF32LB58X)
    { .physical_channel = 6, .device_name = "uart6", .clock_id = RCC_MOD_USART6 },
#else
    { .physical_channel = 6, .device_name = "uart6", .clock_id = RCC_MOD_INVALID }, /* 57x 无 USART6 */
#endif
    { .physical_channel = 7, .device_name = "uart7", .clock_id = 0 },
};

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化UART模块
 * @retval SV_UART_OK 成功
 * @details 复位模块内部软件状态(各通道设备句柄与初始化标记),
 *          应在通道初始化前调用一次;
 *          UART 时钟与设备配置由 hal_uart_channel_init 按通道完成
 */
sv_uart_err_t hal_uart_init(void)
{
    sv_uint8_t ch;

    /* 复位资源表软状态 (设备句柄按需在通道初始化时打开);
     * 环形缓冲区指针保留, 避免重复调用时泄漏已分配内存 */
    for (ch = 0U; ch < (sv_uint8_t)SV_HAL_UART_CHANNEL_MAX; ch++) {
        s_uart_resource[ch].device      = RT_NULL;
        s_uart_resource[ch].initialized = SV_FALSE;
    }

    SV_LOG_INFO("[HAL UART] module init OK, channel_max=%d", (int)SV_HAL_UART_CHANNEL_MAX);
    return SV_UART_OK;
}

/**
 * @brief 配置并使能单个UART通道（思澈平台）
 * @param[in] cfg UART通道配置参数
 * @return SV_UART_OK:成功，其他:失败
 */
sv_uart_err_t hal_uart_channel_init(const sv_hal_uart_config_t *cfg)
{
    rt_err_t ret = RT_EOK;
    struct serial_configure serial_cfg = RT_SERIAL_CONFIG_DEFAULT;

    if (cfg == RT_NULL) {
        SV_LOG_INFO("[HAL UART] init fail: cfg is NULL");
        return SV_UART_ERROR;
    }

    if (cfg->physical_channel >= SV_HAL_UART_CHANNEL_MAX) {
        SV_LOG_INFO("[HAL UART] init fail: ch=%d out of range", (int)cfg->physical_channel);
        return SV_UART_ERROR;
    }

    /* 如果已经初始化，先反初始化 */
    if (s_uart_resource[cfg->physical_channel].initialized) {
        SV_LOG_INFO("[HAL UART] ch=%d already init, deinit first", (int)cfg->physical_channel);
        hal_uart_deinit(cfg->physical_channel);
    }

    /* 分配 TX 环形缓冲区 */
    if (s_uart_resource[cfg->physical_channel].ring_buf.tx_buffer == RT_NULL) {
        sv_uint8_t *tx_buf = (sv_uint8_t *)sv_malloc(SV_HAL_UART_RING_BUF_SIZE);
        if (tx_buf == SV_NULL) {
            SV_LOG_INFO("[HAL UART] ch=%d init fail: tx buffer alloc fail", (int)cfg->physical_channel);
            SV_ASSERT(0);
            return SV_UART_ERROR;
        }
        s_uart_resource[cfg->physical_channel].ring_buf.tx_buffer      = tx_buf;
        s_uart_resource[cfg->physical_channel].ring_buf.tx_buffer_size  = SV_HAL_UART_RING_BUF_SIZE;
    }

    /* 分配 RX 环形缓冲区 */
    if (s_uart_resource[cfg->physical_channel].ring_buf.rx_buffer == RT_NULL) {
        sv_uint8_t *rx_buf = (sv_uint8_t *)sv_malloc(SV_HAL_UART_RING_BUF_SIZE);
        if (rx_buf == SV_NULL) {
            SV_LOG_INFO("[HAL UART] ch=%d init fail: rx buffer alloc fail", (int)cfg->physical_channel);
            SV_ASSERT(0);
            return SV_UART_ERROR;
        }
        s_uart_resource[cfg->physical_channel].ring_buf.rx_buffer      = rx_buf;
        s_uart_resource[cfg->physical_channel].ring_buf.rx_buffer_size  = SV_HAL_UART_RING_BUF_SIZE;
    }

    /* 检查 UART 时钟是否已使能, 若未使能则重新使能 (采用 RCC_GetModuleMask 判断) */
    if (!HAL_RCC_IsModuleEnabled(s_uart_resource[cfg->physical_channel].clock_id)) {
        HAL_RCC_EnableModule(s_uart_resource[cfg->physical_channel].clock_id);
        SV_LOG_INFO("[HAL UART] ch=%d clock was OFF, re-enabled", (int)cfg->physical_channel);
    }

    /* 查找RT-Thread设备 */
    s_uart_resource[cfg->physical_channel].device =
        rt_device_find(s_uart_resource[cfg->physical_channel].device_name);
    if (s_uart_resource[cfg->physical_channel].device == RT_NULL) {
        SV_LOG_INFO("[HAL UART] ch=%d init fail: device '%s' not found",
                    (int)cfg->physical_channel, s_uart_resource[cfg->physical_channel].device_name);
        return SV_UART_ERROR;
    }

    /* 配置UART参数 */
    serial_cfg.baud_rate = cfg->baudrate;
    serial_cfg.data_bits = (rt_uint32_t)cfg->data_bits;
    serial_cfg.stop_bits = (rt_uint32_t)cfg->stop_bits;
    serial_cfg.parity    = (rt_uint32_t)cfg->parity;
    ret = rt_device_control(s_uart_resource[cfg->physical_channel].device, RT_DEVICE_CTRL_CONFIG, &serial_cfg);
    if (ret != RT_EOK) {
        SV_LOG_INFO("[HAL UART] ch=%d init fail: config device ret=%d", (int)cfg->physical_channel, (int)ret);
        return SV_UART_ERROR;
    }

    /* 标记已初始化 */
    s_uart_resource[cfg->physical_channel].initialized = SV_TRUE;

    SV_LOG_INFO("[HAL UART] ch=%d init OK, device='%s', baud=%u, data_bits=%u, stop_bits=%u, parity=%u",
                (int)cfg->physical_channel, s_uart_resource[cfg->physical_channel].device_name,
                (unsigned int)cfg->baudrate, (unsigned int)cfg->data_bits,
                (unsigned int)cfg->stop_bits, (unsigned int)cfg->parity);

    return SV_UART_OK;
}

sv_uart_err_t hal_uart_deinit(sv_hal_uart_channel_t physical_channel)
{
    if (physical_channel >= SV_HAL_UART_CHANNEL_MAX) {
        SV_LOG_INFO("[HAL UART] deinit fail: ch=%d out of range", (int)physical_channel);
        return SV_UART_ERROR;
    }

    if (!s_uart_resource[physical_channel].initialized) {
        return SV_UART_OK;
    }

    SV_LOG_INFO("[HAL UART] ch=%d deinit, device='%s'", (int)physical_channel,
                s_uart_resource[physical_channel].device_name);

    /* 关闭设备 */
    if (s_uart_resource[physical_channel].device != RT_NULL) {
        rt_device_close(s_uart_resource[physical_channel].device);
        s_uart_resource[physical_channel].device = RT_NULL;
    }

    /* 释放 TX 缓冲区 */
    if (s_uart_resource[physical_channel].ring_buf.tx_buffer != SV_NULL) {
        sv_free(s_uart_resource[physical_channel].ring_buf.tx_buffer);
        s_uart_resource[physical_channel].ring_buf.tx_buffer      = SV_NULL;
        s_uart_resource[physical_channel].ring_buf.tx_buffer_size  = 0;
    }

    /* 释放 RX 缓冲区 */
    if (s_uart_resource[physical_channel].ring_buf.rx_buffer != SV_NULL) {
        sv_free(s_uart_resource[physical_channel].ring_buf.rx_buffer);
        s_uart_resource[physical_channel].ring_buf.rx_buffer      = SV_NULL;
        s_uart_resource[physical_channel].ring_buf.rx_buffer_size  = 0;
    }

    /* 清除状态 */
    s_uart_resource[physical_channel].initialized = SV_FALSE;

    return SV_UART_OK;
}

sv_uart_err_t hal_uart_start(sv_hal_uart_channel_t physical_channel)
{
    rt_err_t ret = RT_EOK;

    if (physical_channel >= SV_HAL_UART_CHANNEL_MAX) {
        SV_LOG_INFO("[HAL UART] start fail: ch=%d out of range", (int)physical_channel);
        return SV_UART_ERROR;
    }

    if (!s_uart_resource[physical_channel].initialized) {
        SV_LOG_INFO("[HAL UART] start fail: ch=%d not initialized", (int)physical_channel);
        return SV_UART_ERROR;
    }

    /* 打开设备 (仅使用DMA接收模式，不支持降级) */
    ret = rt_device_open(s_uart_resource[physical_channel].device, RT_DEVICE_OFLAG_RDWR | RT_DEVICE_FLAG_DMA_RX);
    if (ret != RT_EOK) {
        /* DMA方式打开失败，直接返回错误 */
        SV_LOG_INFO("[HAL UART] ch=%d start fail: open device ret=%d", (int)physical_channel, (int)ret);
        return SV_UART_ERROR;
    }

    SV_LOG_INFO("[HAL UART] ch=%d start OK, device='%s'", (int)physical_channel,
                s_uart_resource[physical_channel].device_name);

    return SV_UART_OK;
}

sv_uart_err_t hal_uart_stop(sv_hal_uart_channel_t physical_channel)
{
    if (physical_channel >= SV_HAL_UART_CHANNEL_MAX) {
        SV_LOG_INFO("[HAL UART] stop fail: ch=%d out of range", (int)physical_channel);
        return SV_UART_ERROR;
    }

    if (!s_uart_resource[physical_channel].initialized) {
        SV_LOG_INFO("[HAL UART] stop fail: ch=%d not initialized", (int)physical_channel);
        return SV_UART_ERROR;
    }

    /* 关闭设备 */
    rt_device_close(s_uart_resource[physical_channel].device);

    SV_LOG_INFO("[HAL UART] ch=%d stop OK, device='%s'", (int)physical_channel,
                s_uart_resource[physical_channel].device_name);

    return SV_UART_OK;
}

sv_int32_t hal_uart_write(sv_hal_uart_channel_t physical_channel, sv_uint8_t *data, sv_uint32_t len)
{
    rt_size_t write_len = 0;

    if (physical_channel >= SV_HAL_UART_CHANNEL_MAX) {
        return -SV_UART_ERROR;
    }

    if (!s_uart_resource[physical_channel].initialized || data == RT_NULL || len == 0) {
        SV_LOG_INFO("[HAL UART] write fail: ch=%d initialized=%d data=%p len=%u",
                    (int)physical_channel, (int)s_uart_resource[physical_channel].initialized,
                    (void *)data, (unsigned int)len);
        return -SV_UART_ERROR;
    }

    /* 使用RT-Thread设备驱动发送数据 */
    write_len = rt_device_write(s_uart_resource[physical_channel].device, 0, data, len);
    if (write_len < 0) {
        SV_LOG_INFO("[HAL UART] ch=%d write fail: ret=%d", (int)physical_channel, (int)write_len);
        return -SV_UART_ERROR;
    }

    /* [调试] 数据级打印已屏蔽，避免高频读写时栈溢出 */
    (void)data;

    return (sv_int32_t)write_len;
}

sv_int32_t hal_uart_read(sv_hal_uart_channel_t physical_channel, sv_uint8_t *data, sv_uint32_t len)
{
    rt_size_t read_len = 0;

    if (physical_channel >= SV_HAL_UART_CHANNEL_MAX) {
        return -SV_UART_ERROR;
    }

    if (!s_uart_resource[physical_channel].initialized || data == RT_NULL || len == 0) {
        SV_LOG_INFO("[HAL UART] read fail: ch=%d initialized=%d data=%p len=%u",
                    (int)physical_channel, (int)s_uart_resource[physical_channel].initialized,
                    (void *)data, (unsigned int)len);
        return -SV_UART_ERROR;
    }

    /* 使用RT-Thread设备驱动读取数据 */
    read_len = rt_device_read(s_uart_resource[physical_channel].device, 0, data, len);
    if (read_len < 0) {
        SV_LOG_INFO("[HAL UART] ch=%d read fail: ret=%d", (int)physical_channel, (int)read_len);
        return -SV_UART_ERROR;
    }

    /* [调试] 数据级打印已屏蔽，避免高频读写时栈溢出 */
    (void)physical_channel;
    (void)data;

    return (sv_int32_t)read_len;
}
