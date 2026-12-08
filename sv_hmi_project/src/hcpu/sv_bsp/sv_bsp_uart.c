/**
 * @file sv_bsp_uart.c
 * @brief UART板级支持包实现
 * @date 2026-04-20
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_imp.h"
#include <string.h>
#include "common_uart.h"
#include "common_log.h"
#include "sv_bsp_uart_cfg.h"
#include "sv_bsp_common_cfg.h"   /* 引入 SV_UART_CHx_*_CFG 板级配置宏 */
#include "sv_bsp_uart.h"
#include "hal_gpio.h"
#include "hal_uart.h"
/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP层UART配置信息结构体
 */
typedef struct {
    sv_uint8_t  is_used;           /* 通道是否使用 */
    sv_uint8_t  logical_channel;   /* 逻辑通道号 */
    sv_uint8_t  physical_channel;  /* 物理通道号 */
    sv_uint32_t tx_pin;            /* TX引脚 */
    sv_uint32_t rx_pin;            /* RX引脚 */
} sv_bsp_uart_config_info_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief UART配置信息数组 */
static sv_bsp_uart_config_info_t s_uart_config_info[SV_BSP_UART_CHANNEL_MAX];

/**
 * @brief BSP层UART板载默认配置（每通道独立）
 * @note 每个通道可拥有独立的默认波特率、数据位等参数，供上层获取默认值
 */
static sv_bsp_uart_default_cfg_t s_bsp_uart_default_cfg[] = {
    {                                                        /* UART 通道0: 调试串口 */
        .parm = {
            .channel        = SV_BSP_UART_CHANNEL0,              /* UART 逻辑通道: 通道0 */
            .baudrate       = SV_UART_CH0_BAUDRATE_CFG,          /* 波特率: 115200 */
            .data_bits      = SV_UART_CH0_DATA_BITS_CFG,         /* 数据位: 8 位 */
            .stop_bits      = SV_UART_CH0_STOP_BITS_CFG,         /* 停止位: 1 位 */
            .parity         = SV_UART_CH0_PARITY_CFG,            /* 校验位: 无校验 */
            .flow_control   = SV_UART_CH0_FLOW_CONTROL_CFG,      /* 流控: 无流控 */
        },
    },
    {                                                        /* UART 通道1: 扩展串口1 */
        .parm = {
            .channel        = SV_BSP_UART_CHANNEL1,              /* UART 逻辑通道: 通道1 */
            .baudrate       = SV_UART_CH1_BAUDRATE_CFG,          /* 波特率: 115200 */
            .data_bits      = SV_UART_CH1_DATA_BITS_CFG,         /* 数据位: 8 位 */
            .stop_bits      = SV_UART_CH1_STOP_BITS_CFG,         /* 停止位: 1 位 */
            .parity         = SV_UART_CH1_PARITY_CFG,            /* 校验位: 无校验 */
            .flow_control   = SV_UART_CH1_FLOW_CONTROL_CFG,      /* 流控: 无流控 */
        },
    },
    {                                                        /* UART 通道2: 扩展串口2 */
        .parm = {
            .channel        = SV_BSP_UART_CHANNEL2,              /* UART 逻辑通道: 通道2 */
            .baudrate       = SV_UART_CH2_BAUDRATE_CFG,          /* 波特率: 115200 */
            .data_bits      = SV_UART_CH2_DATA_BITS_CFG,         /* 数据位: 8 位 */
            .stop_bits      = SV_UART_CH2_STOP_BITS_CFG,         /* 停止位: 1 位 */
            .parity         = SV_UART_CH2_PARITY_CFG,            /* 校验位: 无校验 */
            .flow_control   = SV_UART_CH2_FLOW_CONTROL_CFG,      /* 流控: 无流控 */
        },
    },
};

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 配置UART串口
 * @param config UART配置参数 (输入)
 * @return SV_UART_OK:成功，其他:失败
 */
sv_uart_err_t sv_bsp_uart_channel_init(const sv_bsp_uart_default_cfg_t *config)
{
    const sv_bsp_uart_channel_map_t *channel_map;
    sv_hal_gpio_config_t gpio_cfg;
    sv_hal_uart_config_t hal_uart_cfg;
    sv_uart_err_t rtn_code;

    /* 参数检查 */
    if (config == SV_NULL) {
        return SV_UART_ERROR_PARAM;
    }
    if (config->parm.channel >= SV_BSP_UART_CHANNEL_MAX) {
        return SV_UART_ERROR_PARAM;
    }
    if (config->parm.baudrate == 0) {
        return SV_UART_ERROR_PARAM;
    }

    /* 获取通道映射信息 */
    channel_map = sv_bsp_uart_cfg_get_channel_map(config->parm.channel);
    if (channel_map == SV_NULL) {
        return SV_UART_ERROR;
    }

    /* 配置TX引脚 */
    gpio_cfg.gpio_pin = channel_map->tx_pin;
    gpio_cfg.gpio_mode = SV_GPIO_MODE_ALTERNATE;
    gpio_cfg.gpio_alternate_func = channel_map->tx_func;

    rtn_code = hal_gpio_init(&gpio_cfg);
    if (rtn_code != SV_IO_IN_OK) {
        return SV_UART_ERROR;
    }

    /* 配置RX引脚 */
    gpio_cfg.gpio_pin = channel_map->rx_pin;
    gpio_cfg.gpio_mode = SV_GPIO_MODE_ALTERNATE;
    gpio_cfg.gpio_alternate_func = channel_map->rx_func;

    rtn_code = hal_gpio_init(&gpio_cfg);
    if (rtn_code != SV_IO_IN_OK) {
        return SV_UART_ERROR;
    }

    /* 配置UART参数 */
    hal_uart_cfg.physical_channel = (sv_hal_uart_channel_t)channel_map->physical_channel; /* 传入物理通道号 */
    hal_uart_cfg.baudrate         = config->parm.baudrate;
    hal_uart_cfg.data_bits        = config->parm.data_bits;
    hal_uart_cfg.stop_bits        = config->parm.stop_bits;
    hal_uart_cfg.parity           = config->parm.parity;
    hal_uart_cfg.flow_control     = config->parm.flow_control;
    hal_uart_cfg.fifo_enable      = SV_UART_CH0_FIFO_EN_CFG;
    hal_uart_cfg.dma_enable       = SV_UART_CH0_DMA_EN_CFG;
    hal_uart_cfg.tx_fifo_level    = (uart_fifo_trg_lvl_t)SV_UART_CH0_TX_FIFO_LEVEL_CFG;
    hal_uart_cfg.rx_fifo_level    = (uart_fifo_trg_lvl_t)SV_UART_CH0_RX_FIFO_LEVEL_CFG;

    /* 调用HAL层单通道初始化 */
    rtn_code = hal_uart_channel_init(&hal_uart_cfg);
    if (rtn_code != SV_UART_OK) {
        return SV_UART_ERROR;
    }

    /* 保存配置信息 */
    s_uart_config_info[config->parm.channel].is_used          = 1;
    s_uart_config_info[config->parm.channel].logical_channel  = config->parm.channel;
    s_uart_config_info[config->parm.channel].physical_channel = channel_map->physical_channel;
    s_uart_config_info[config->parm.channel].tx_pin           = channel_map->tx_pin;
    s_uart_config_info[config->parm.channel].rx_pin           = channel_map->rx_pin;

    return SV_UART_OK;
}

/**
 * @brief 启动指定UART通道
 * @param channel UART通道号 (输入)
 * @return SV_UART_OK:成功，其他:失败
 */
sv_uart_err_t sv_bsp_uart_start(sv_uint8_t channel)
{
    /* 参数检查 */
    if (channel >= SV_BSP_UART_CHANNEL_MAX) {
        return SV_UART_ERROR_PARAM;
    }

    /* 检查通道是否已初始化 */
    if (s_uart_config_info[channel].is_used == 0) {
        return SV_UART_ERROR_NOT_INIT;
    }

    return hal_uart_start((sv_hal_uart_channel_t)s_uart_config_info[channel].physical_channel);
}

/**
 * @brief 停止指定UART通道
 * @param channel UART通道号 (输入)
 * @return SV_UART_OK:成功，其他:失败
 */
sv_uart_err_t sv_bsp_uart_stop(sv_uint8_t channel)
{
    /* 参数检查 */
    if (channel >= SV_BSP_UART_CHANNEL_MAX) {
        return SV_UART_ERROR_PARAM;
    }

    /* 检查通道是否已初始化 */
    if (s_uart_config_info[channel].is_used == 0) {
        return SV_UART_ERROR_NOT_INIT;
    }

    return hal_uart_stop((sv_hal_uart_channel_t)s_uart_config_info[channel].physical_channel);
}

/**
 * @brief 反初始化单个UART通道
 * @param channel UART通道号 (输入)
 * @return SV_UART_OK:成功，其他:失败
 */
sv_uart_err_t sv_bsp_uart_deinit(sv_uint8_t channel)
{
    /* 参数检查 */
    if (channel >= SV_BSP_UART_CHANNEL_MAX) {
        return SV_UART_ERROR_PARAM;
    }

    /* 检查通道是否已使用 */
    if (s_uart_config_info[channel].is_used == 0) {
        return SV_UART_OK;
    }

    /* 反初始化HAL层UART */
    if (hal_uart_deinit((sv_hal_uart_channel_t)s_uart_config_info[channel].physical_channel) != SV_UART_OK) {
        SV_LOG_INFO("[WARN] [UART] ch=%d HAL deinit failed", channel);
    }

    /* 反初始化GPIO引脚 */
    if (s_uart_config_info[channel].tx_pin != 0) {
        hal_gpio_deinit_pin(s_uart_config_info[channel].tx_pin);
    }
    if (s_uart_config_info[channel].rx_pin != 0) {
        hal_gpio_deinit_pin(s_uart_config_info[channel].rx_pin);
    }

    /* 清除配置信息 */
    (void)memset(&s_uart_config_info[channel], 0, sizeof(sv_bsp_uart_config_info_t));

    return SV_UART_OK;
}

/**
 * @brief 获取UART板载默认配置
 * @param channel UART通道号
 * @return 默认配置指针，NULL表示通道号无效
 */
const sv_bsp_uart_default_cfg_t *sv_bsp_uart_get_default_cfg(sv_uint8_t channel)
{
    if (channel >= SV_BSP_UART_CHANNEL_MAX) {
        return NULL;
    }
    return &s_bsp_uart_default_cfg[channel];
}

/**
 * @brief 发送UART数据
 * @param channel UART逻辑通道号 (输入)
 * @param data 待发送数据指针 (输入)
 * @param len 待发送数据长度 (输入)
 * @return 实际发送的字节数，负数表示失败
 */
sv_int32_t sv_bsp_uart_write(sv_uint8_t channel, const sv_uint8_t *data, sv_uint32_t len)
{
    sv_int32_t write_len;

    /* 参数检查 */
    if (data == SV_NULL || len == 0) {
        return -SV_UART_ERROR_PARAM;
    }
    if (channel >= SV_BSP_UART_CHANNEL_MAX) {
        return -SV_UART_ERROR_PARAM;
    }

    /* 检查通道是否已初始化 */
    if (s_uart_config_info[channel].is_used == 0) {
        return -SV_UART_ERROR;
    }

    /* 调用HAL层发送接口，返回实际发送字节数 */
    write_len = hal_uart_write((sv_hal_uart_channel_t)s_uart_config_info[channel].physical_channel, (sv_uint8_t *)data, len);
    if (write_len < 0) {
        return -SV_UART_ERROR;
    }

    return write_len;
}

/**
 * @brief 接收UART数据
 * @param channel UART逻辑通道号 (输入)
 * @param data 接收数据缓冲区指针 (输出)
 * @param len 期望接收的数据长度 (输入)
 * @return 实际接收的字节数，0表示无数据，负数表示失败
 */
sv_int32_t sv_bsp_uart_read(sv_uint8_t channel, sv_uint8_t *data, sv_uint32_t len)
{
    sv_int32_t read_len;

    /* 参数检查 */
    if (data == SV_NULL || len == 0) {
        return -SV_UART_ERROR_PARAM;
    }
    if (channel >= SV_BSP_UART_CHANNEL_MAX) {
        return -SV_UART_ERROR_PARAM;
    }

    /* 检查通道是否已初始化 */
    if (s_uart_config_info[channel].is_used == 0) {
        return -SV_UART_ERROR;
    }

    /* 调用HAL层读取接口，返回实际读取字节数 */
    read_len = hal_uart_read((sv_hal_uart_channel_t)s_uart_config_info[channel].physical_channel, data, len);
    if (read_len < 0) {
        return -SV_UART_ERROR;
    }

    return read_len;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */






