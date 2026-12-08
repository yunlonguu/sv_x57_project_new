/**
 * @file app_wifi_uart_bt.h
 * @brief WiFi/BT 模组 UART 指令验证模块 (UART6, SDK 原厂接口)
 *
 * 职责:
 *   通过 UART6 (PB47=BT_UART_RXD / PB48=BT_UART_TXD) 向 WiFi/BT 模组发送
 *   HCI Reset 命令 (01 03 0C 00) 并接收/打印 HCI Event, 验证模组
 *   BT UART/HCI 通道是否正常。所有验证逻辑均在模块内部完成,
 *   对外只暴露一个初始化函数。
 *
 * 分层:
 *   直接用 SDK 原厂 RT-Thread 设备接口 (rt_device_find/open/control/read/write
 *   + rt_device_set_rx_indicate), 不经过 Server/BSP/HAL 层。
 *
 * @note 引脚 PB47/PB48 与 I2C5 (SDA/SCL) 复用, 本模块初始化时重配为 USART6;
 *       UART6 是 LCPU 外设, 需手动开 RCC 时钟 (cpu_ch=0)。
 */

#ifndef __APP_WIFI_UART_BT_H__
#define __APP_WIFI_UART_BT_H__

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 初始化 WiFi/BT 模组 UART 验证模块 (幂等, 内部完成全部收发验证) */
void app_wifi_uart_bt_init(void);

#ifdef __cplusplus
}
#endif

#endif /* __APP_WIFI_UART_BT_H__ */
