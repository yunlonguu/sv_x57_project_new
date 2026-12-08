/**
 * @file sv_bsp_bluetooth_cfg.c
 * @brief 蓝牙板级配置实现，提供控制引脚映射表
 * @date 2026-06-12
 */

#include "sv_bsp_bluetooth_cfg.h"

/**
 * @brief 蓝牙模组引脚项数组
 * @note  引脚编号(pin)根据硬件原理图修改
 */
static const sv_bsp_bt_pin_item_t s_bt_pins[] = {
    /* UART TX (PI06, UART1_TXD) */
    { .pin = SV_BT_UART_TX_PIN_CFG, .gpio_mode = SV_GPIO_MODE_ALTERNATE, .alt_func = SV_BT_UART_TX_FUNC_CFG, .pull = SV_BT_UART_TX_PULL_CFG },
    /* UART RX (PI07, UART1_RXD) */
    { .pin = SV_BT_UART_RX_PIN_CFG, .gpio_mode = SV_GPIO_MODE_ALTERNATE, .alt_func = SV_BT_UART_RX_FUNC_CFG, .pull = SV_BT_UART_RX_PULL_CFG },
};

/**
 * @brief 蓝牙模组引脚映射包装表
 * @note  pin_count通过sizeof自动计算, 增删引脚时无需手工修改
 */
static const sv_bsp_bt_pin_map_t s_bt_pin_map = {
    .pin_count = sizeof(s_bt_pins) / sizeof(s_bt_pins[0]),
    .pins      = s_bt_pins,
};

/**
 * @brief 获取蓝牙模组控制引脚映射包装表
 * @return 引脚映射包装表指针 (只读, pin_count自动计算)
 */
const sv_bsp_bt_pin_map_t* sv_bsp_bluetooth_cfg_get_pin_map(void)
{
    return &s_bt_pin_map;
}
