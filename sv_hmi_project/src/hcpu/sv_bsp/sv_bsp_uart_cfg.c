/**
 * @file sv_bsp_uart_cfg.c
 * @brief UART板级配置实现
 * @date 2026-04-09
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bsp_uart_cfg.h"
#include "sv_bsp_common_cfg.h"   /* 引入 SV_UART_CH0_*_CFG 板级配置宏 */

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief UART通道映射配置表
 * @note 定义板载所有UART通道的硬件映射和默认参数
 */
static const sv_bsp_uart_channel_map_t s_uart_channel_map_table[SV_BSP_UART_CHANNEL_MAX] = {

    /* UART_CHANNEL0 - UART6 (PB00=RX, PB01=TX) */
    {
        .logical_channel = SV_BSP_UART_CHANNEL0,       /* 逻辑通道0 */
        .physical_channel = SV_UART_CH0_PHYSICAL_CH_CFG,      /* 物理通道6 (UART6) */
        .tx_pin = SV_UART_CH0_TX_PIN_CFG,                       /* TX引脚：PB01 */
        .tx_func = SV_UART_CH0_TX_FUNC_CFG,                      /* TX复用功能 */
        .rx_pin = SV_UART_CH0_RX_PIN_CFG,                       /* RX引脚：PB00 */
        .rx_func = SV_UART_CH0_RX_FUNC_CFG,                      /* RX复用功能 */
    },    
};

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 根据BSP层通道ID获取UART通道映射信息
 * @param channel BSP层通道ID (输入)
 * @return 映射信息指针，NULL表示未找到
 * @note 此函数供BSP层内部使用
 */
const sv_bsp_uart_channel_map_t* sv_bsp_uart_cfg_get_channel_map(sv_uint8_t channel)
{
    if (channel >= SV_BSP_UART_CHANNEL_MAX) {
        return SV_NULL;
    }
    
    return &s_uart_channel_map_table[channel];
}

