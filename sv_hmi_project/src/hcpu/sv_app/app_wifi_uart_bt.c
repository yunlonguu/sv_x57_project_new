/**
 * @file app_wifi_uart_bt.c
 * @brief WiFi/BT 模组 UART HCI 验证模块实现 (UART6, SDK 原厂接口)
 *
 * 参考: sv_sdk-2.5/example/rt_device/uart/src/main.c
 *   rt_device_find → RT_DEVICE_CTRL_CONFIG → rt_device_open(DMA_RX/INT_RX)
 *   → rt_device_set_rx_indicate → 收线程 rt_sem_take + rt_device_read
 *
 * 验证方式: 模组 BT 走标准 HCI (非 AT), 传输层为 H4 (1字节 Packet Type + HCI包):
 *   发 HCI Reset:       01 03 0C 00
 *   期望 Command Complete: 04 0E 04 <Num> 03 0C 00
 *
 * 引脚 (依据 SVLB586-7.0TFT 管脚定义, 图中 127/128):
 *   BT UART RXD = PB47 (127) → USART6_RXD
 *   BT UART TXD = PB48 (128) → USART6_TXD
 *   BT UART CTS = PB38 (126) / RTS = PB39 (125) — 模组侧流控默认关闭, 本模块未启用
 *
 * @note UART6 属 LCPU 外设: HAL_PIN_Set 第 4 参数 cpu_ch=0, 且需手动开时钟。
 *       PB47/PB48 默认被板级 bsp_pinmux.c 配成 I2C5, 本模块初始化时重配覆盖。
 */

/* 57x 移植阶段不启用 WiFi/BT 模组 HCI (UART6/PB47/PB48 为 58x 专有) */
#include "sv_bsp_common_cfg.h"  /* 提供 SV_BSP_SOC_SF32LB57X 判断 */
#if defined(SV_BSP_SOC_SF32LB58X) || !defined(SV_BSP_SOC_SF32LB57X)

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "app_wifi_uart_bt.h"
#include "common_log.h"
#include <rtthread.h>
#include <rtdevice.h>
#include <string.h>
#include "bf0_hal.h"
#include "bf0_hal_rcc.h"
#include "bf0_pin_const.h"

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief UART6 RT-Thread 设备名 */
#define APP_WBT_DEVICE_NAME          "uart6"

/** @brief 波特率 (SDK aic8800 BT UART 默认 921600, userconfig.c 配置) */
#define APP_WBT_BAUD_RATE            921600U

/** @brief RX/TX 引脚 (图中 BT UART RXD=127/PB47, TXD=128/PB48) */
#define APP_WBT_RX_PAD               PAD_PB47
#define APP_WBT_RX_FUNC              USART6_RXD
#define APP_WBT_TX_PAD               PAD_PB48
#define APP_WBT_TX_FUNC              USART6_TXD

/** @brief 单次读取缓冲大小 */
#define APP_WBT_RX_BUF_SIZE          256U

/** @brief 收线程栈/优先级 */
#define APP_WBT_RX_STACK_SIZE        2048U
#define APP_WBT_RX_PRIORITY          12U

/** @brief HCI Reset 命令 (H4: 01=Command, opcode 0x0C03 小端, 参数长度 0) */
static const sv_uint8_t s_wbt_hci_reset[] = { 0x01U, 0x03U, 0x0CU, 0x00U };

/** @brief HCI Reset 期望应答关键字节 (04 0E ... 03 0C 00) */
#define APP_WBT_H4_EVT              0x04U   /* H4 Event */
#define APP_WBT_EVT_CMD_COMPLETE    0x0EU   /* Command Complete */
#define APP_WBT_OPCODE_RESET_L      0x03U
#define APP_WBT_OPCODE_RESET_H      0x0CU

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */
static rt_device_t   s_wbt_dev = RT_NULL;
static struct rt_semaphore s_wbt_rx_sem;
static rt_thread_t   s_wbt_rx_thread = RT_NULL;
static sv_uint8_t    s_wbt_inited = 0U;

static sv_uint32_t   s_wbt_tx_bytes = 0U;
static sv_uint32_t   s_wbt_rx_bytes = 0U;
static sv_uint32_t   s_wbt_rx_frames = 0U;

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */
static sv_int32_t app_wifi_uart_bt_send(const sv_uint8_t *data, sv_uint32_t len);
static void       app_wifi_uart_bt_get_stat(sv_uint32_t *tx_bytes,
                                            sv_uint32_t *rx_bytes,
                                            sv_uint32_t *rx_frames);

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/** @brief 接收回调: 有数据到达时释放信号量 (参考 SDK example) */
static rt_err_t app_wifi_uart_bt_rx_ind(rt_device_t dev, rt_size_t size)
{
    (void)dev;
    if (size > 0U) {
        s_wbt_rx_frames++;
        rt_sem_release(&s_wbt_rx_sem);
    }
    return RT_EOK;
}

/** @brief 判定收到的 H4 包是否是 HCI Reset 的 Command Complete (成功) */
static sv_uint8_t app_wifi_uart_bt_is_reset_complete(const sv_uint8_t *buf, sv_uint32_t len)
{
    sv_uint32_t i;

    /* Command Complete: 04 0E <len> <Num> <opcode_L> <opcode_H> <status>
       即 04 0E 后面第 4/5/6 字节为 03 0C 00 */
    for (i = 0U; (i + 6U) < len; i++) {
        if ((buf[i]     == APP_WBT_H4_EVT) &&
            (buf[i + 1U] == APP_WBT_EVT_CMD_COMPLETE) &&
            (buf[i + 4U] == APP_WBT_OPCODE_RESET_L) &&
            (buf[i + 5U] == APP_WBT_OPCODE_RESET_H) &&
            (buf[i + 6U] == 0x00U)) {
            return SV_TRUE;
        }
    }
    return SV_FALSE;
}

/** @brief 把接收到的数据以 HEX + ASCII 打印 (调试用) */
static void app_wifi_uart_bt_dump(const sv_uint8_t *buf, sv_uint32_t len)
{
    sv_uint32_t i;

    SV_LOG_INFO("[WBT] RX %u bytes:", (unsigned int)len);
    for (i = 0U; i < len; i++) {
        SV_LOG_INFO(" %02X", (unsigned int)buf[i]);
    }
    SV_LOG_INFO("\r\n");

    /* ASCII 部分 (非可打印字符显示为 '.') */
    SV_LOG_INFO("[WBT] ASCII: ");
    for (i = 0U; i < len; i++) {
        sv_uint8_t c = buf[i];
        SV_LOG_INFO("%c", (c >= 0x20U && c < 0x7FU) ? (char)c : '.');
    }
    SV_LOG_INFO("\r\n");

    if (app_wifi_uart_bt_is_reset_complete(buf, len) != SV_FALSE) {
        SV_LOG_INFO("[WBT] >>> HCI Reset OK (BT UART/HCI alive) <<<\r\n");
    }
}

/** @brief 收线程: 等信号量 → 读空 FIFO → 打印 */
static void app_wifi_uart_bt_rx_entry(void *parameter)
{
    sv_uint8_t buf[APP_WBT_RX_BUF_SIZE];

    (void)parameter;
    SV_LOG_INFO("[WBT] rx thread start\r\n");

    while (1) {
        rt_size_t total = 0U;

        rt_sem_take(&s_wbt_rx_sem, RT_WAITING_FOREVER);

        /* 一次回调可能有多字节, 循环读空; 每次读满即再读 */
        while (1) {
            rt_size_t cnt = rt_device_read(s_wbt_dev, 0, buf + total,
                                           APP_WBT_RX_BUF_SIZE - total);
            if (cnt == 0U) {
                break;
            }
            total += cnt;
            if (total >= APP_WBT_RX_BUF_SIZE) {
                break;
            }
        }

        if (total > 0U) {
            s_wbt_rx_bytes += total;
            app_wifi_uart_bt_dump(buf, (sv_uint32_t)total);
        }
    }
}

/* ======================================================================
 * 公共函数 (Public Functions)
 * ====================================================================== */

void app_wifi_uart_bt_init(void)
{
    rt_err_t ret;
    struct serial_configure config = RT_SERIAL_CONFIG_DEFAULT;

    if (s_wbt_inited != 0U) {
        return;                                 /* 幂等 */
    }

    /* 1) 引脚复用: PB47→USART6_RXD, PB48→USART6_TXD (LCPU, cpu_ch=0) */
    HAL_PIN_Set(APP_WBT_RX_PAD, APP_WBT_RX_FUNC, PIN_PULLUP, 0);
    HAL_PIN_Set(APP_WBT_TX_PAD, APP_WBT_TX_FUNC, PIN_PULLUP, 0);
    SV_LOG_INFO("[WBT] pinmux done (PB47 RX / PB48 TX)\r\n");

    /* 2) 使能 USART6 时钟 (LCPU 外设, RT-Thread 驱动不自动开) */
    HAL_RCC_EnableModule(RCC_MOD_USART6);
    SV_LOG_INFO("[WBT] clock enabled\r\n");

    /* 3) 查找 uart6 设备 */
    s_wbt_dev = rt_device_find(APP_WBT_DEVICE_NAME);
    if (s_wbt_dev == RT_NULL) {
        SV_LOG_INFO("[WBT] find '%s' failed\r\n", APP_WBT_DEVICE_NAME);
        return;
    }

    /* 4) 配置波特率 */
    config.baud_rate = APP_WBT_BAUD_RATE;
    ret = rt_device_control(s_wbt_dev, RT_DEVICE_CTRL_CONFIG, &config);
    if (ret != RT_EOK) {
        SV_LOG_INFO("[WBT] config baud failed (%d)\r\n", (int)ret);
        s_wbt_dev = RT_NULL;
        return;
    }

    /* 5) 打开设备: 优先 DMA_RX, 不支持则降级 INT_RX (参考 SDK example) */
    ret = rt_device_open(s_wbt_dev, RT_DEVICE_OFLAG_RDWR | RT_DEVICE_FLAG_DMA_RX);
    if (ret == -RT_EIO) {
        ret = rt_device_open(s_wbt_dev, RT_DEVICE_OFLAG_RDWR | RT_DEVICE_FLAG_INT_RX);
    }
    if (ret != RT_EOK) {
        SV_LOG_INFO("[WBT] open device failed (%d)\r\n", (int)ret);
        s_wbt_dev = RT_NULL;
        return;
    }

    /* 6) 注册接收回调 */
    rt_sem_init(&s_wbt_rx_sem, "wbt_rx_sem", 0, RT_IPC_FLAG_FIFO);
    rt_device_set_rx_indicate(s_wbt_dev, app_wifi_uart_bt_rx_ind);

    /* 7) 创建收线程 */
    s_wbt_rx_thread = rt_thread_create("wifi_uart_bt", app_wifi_uart_bt_rx_entry,
                                       RT_NULL, APP_WBT_RX_STACK_SIZE,
                                       APP_WBT_RX_PRIORITY, 10U);
    if (s_wbt_rx_thread == RT_NULL) {
        SV_LOG_INFO("[WBT] rx thread create failed\r\n");
        rt_device_close(s_wbt_dev);
        s_wbt_dev = RT_NULL;
        return;
    }
    rt_thread_startup(s_wbt_rx_thread);

    s_wbt_inited = 1U;
    SV_LOG_INFO("[WBT] init OK (uart6 @ %u baud, PB47/PB48)\r\n",
                (unsigned int)APP_WBT_BAUD_RATE);

    /* 8) 发 HCI Reset 验证链路: 01 03 0C 00, 成功则应收到 04 0E ... 03 0C 00 */
    app_wifi_uart_bt_send(s_wbt_hci_reset, sizeof(s_wbt_hci_reset));
    SV_LOG_INFO("[WBT] HCI Reset sent (01 03 0C 00), waiting event...\r\n");
}

static sv_int32_t app_wifi_uart_bt_send(const sv_uint8_t *data, sv_uint32_t len)
{
    rt_size_t written;

    if ((s_wbt_dev == RT_NULL) || (data == SV_NULL) || (len == 0U)) {
        return -1;
    }

    written = rt_device_write(s_wbt_dev, 0, data, len);
    if ((rt_size_t)written > 0U) {
        s_wbt_tx_bytes += (sv_uint32_t)written;
    }
    return (sv_int32_t)written;
}

static void app_wifi_uart_bt_get_stat(sv_uint32_t *tx_bytes, sv_uint32_t *rx_bytes,
                                      sv_uint32_t *rx_frames)
{
    if (tx_bytes  != SV_NULL) { *tx_bytes  = s_wbt_tx_bytes; }
    if (rx_bytes  != SV_NULL) { *rx_bytes  = s_wbt_rx_bytes; }
    if (rx_frames != SV_NULL) { *rx_frames = s_wbt_rx_frames; }
}

#else  /* SV_BSP_SOC_SF32LB57X: WiFi/BT HCI 未启用 */

#include "app_wifi_uart_bt.h"
void app_wifi_uart_bt_init(void) { }

#endif
