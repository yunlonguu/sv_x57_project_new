/**
 * @file app_uart.c
 * @brief UART(串口)应用层实现
 * @date 2026-07-02
 *
 * @note 调用链: App → Server → BSP → HAL
 *       App 层仅通过 Server 层接口操作 UART，包含：
 *       - 服务初始化 (sv_server_uart_init，内部创建自治轮询线程)
 *       - 通道初始化 (sv_server_uart_channel_init)
 *       - 通道启停  (sv_server_uart_start / sv_server_uart_stop)
 *       - 数据收发  (sv_server_uart_read_msg / sv_server_uart_write_msg)
 *       UART 轮询线程由 Server 层 sv_server_uart_init() 内部创建并自运行。
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "app_uart.h"
#include "sv_bsp_common_cfg.h"  /* 提供 SV_BSP_SOC_SF32LB58X/57X 判断 */
#include <stdio.h>
#include "sv_os.h"
#include "common_log.h"
#include <rtthread.h>
#include <rtdevice.h>
#include "bf0_hal.h"
#include "bf0_hal_rcc.h"
#include "bf0_pin_const.h"

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief UART收发处理线程栈大小(字节) */
#define APP_UART_TASK_STACK_SIZE       2048U

/** @brief UART收发处理线程优先级 */
#define APP_UART_TASK_PRIORITY         10U

/** @brief 接收轮询周期(ms) */
#define APP_UART_RX_POLL_INTERVAL_MS   100U

/** @brief 周期发送间隔(ms) */
#define APP_UART_TX_INTERVAL_MS        1000U

/** @brief 单次接收最大缓冲字节数 */
#define APP_UART_RX_BUF_SIZE           4096U

/** @brief 周期发送数据内容 */
#define APP_UART_TX_STR                "Hello UART6\r\n"

/* UART6 (PB00/PB01, USART6) 为 58x 专有; 57x 无该外设, 编译期关掉 */
#if defined(SV_BSP_SOC_SF32LB58X)
#define SV_UART6_SUPPORT   1
#else
#define SV_UART6_SUPPORT   0
#endif

#if SV_UART6_SUPPORT
/** @brief UART6发送线程栈大小(字节)
 * @note 线程内调用 rt_device_write (RT-Thread 设备框架) 及 SV_LOG_INFO(printf),
 *       栈消耗较大, 512B 不足, 需 >= 2048B 防止栈溢出死机
 */
#define APP_UART6_TASK_STACK_SIZE      2048U

/** @brief UART6发送线程优先级 */
#define APP_UART6_TASK_PRIORITY        10U

/** @brief UART6周期发送间隔(ms) */
#define APP_UART6_TX_INTERVAL_MS       2000U

/** @brief UART6周期发送数据内容 */
#define APP_UART6_TX_STR               "UART6 periodic send\r\n"

/** @brief UART6单次接收最大缓冲字节数 */
#define APP_UART6_RX_BUF_SIZE          256U

/** @brief UART6 RT-Thread 设备名 */
#define APP_UART6_DEVICE_NAME          "uart6"

/** @brief UART6 波特率 */
#define APP_UART6_BAUD_RATE            115200U

/** @brief UART6 TX 引脚 (PB01) */
#define APP_UART6_TX_PAD               PAD_PB01

/** @brief UART6 TX 复用功能 */
#define APP_UART6_TX_FUNC              USART6_TXD

/** @brief UART6 RX 引脚 (PB00) */
#define APP_UART6_RX_PAD               PAD_PB00

/** @brief UART6 RX 复用功能 */
#define APP_UART6_RX_FUNC              USART6_RXD
#endif /* SV_UART6_SUPPORT */

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief 应用层UART通道映射表
 * @note 定义应用层通道ID到BSP层通道索引的映射关系，实现应用层与BSP层解耦
 *       应用层使用自己的枚举ID，内部映射到对应的BSP层通道索引
 */
static const sv_uint8_t s_app_uart_channel_map[APP_UART_CH_MAX] = {
    0,   /* APP_UART_CH_DEBUG - 调试串口，映射到BSP通道索引0 */
};

/** @brief UART收发处理线程句柄 */
static sv_thread_t s_app_uart_task_handle;

#if SV_UART6_SUPPORT
/** @brief UART6发送线程句柄 */
static sv_thread_t s_app_uart6_task_handle;

/** @brief UART6 RT-Thread 设备句柄 */
static rt_device_t s_app_uart6_device = RT_NULL;
#endif

/** @brief 应用层UART接收缓冲区（全局，避免占用任务栈） */
static sv_uint8_t s_app_uart_rx_buf[APP_UART_RX_BUF_SIZE];

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/**
 * @brief UART收发处理线程入口函数
 * @param argument 任务参数(未使用)
 * @note 内部自循环：
 *       - 每 100ms 从 Server 接收 FIFO 读取数据并打印
 *       - 每 1000ms 向 Server 发送 FIFO 写入一段周期数据
 */
static void app_uart_task(void *argument);

#if SV_UART6_SUPPORT
/**
 * @brief UART6周期发送线程入口函数
 * @param argument 任务参数(未使用)
 * @note 内部自循环：每 2s 向 Server 发送 FIFO 写入一段周期数据
 */
static void app_uart6_task(void *argument);
#endif

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化UART模块
 * @details 调用 sv_server_uart_init() 创建内部轮询线程,
 *          再逐个通道获取默认配置 → 初始化 → 启动
 */
void app_uart_init(void)
{
    sv_uint8_t ch;
    sv_uart_err_t rtn;

    /* 首先初始化 Server 层（内部创建轮询线程） */
    rtn = sv_server_uart_init();
    if (rtn != SV_UART_OK) {
        printf("[APP] [UART] Server init failed: %d\r\n", (int)rtn);
        return;
    }

    for (ch = 0; ch < APP_UART_CH_MAX; ch++) {
        sv_uint8_t bsp_ch = s_app_uart_channel_map[ch];
        const sv_server_uart_default_cfg_t *def_cfg;

        /* 获取板载默认配置 */
        def_cfg = sv_server_uart_get_default_cfg(bsp_ch);
        if (def_cfg == SV_NULL) {
            printf("[APP] [UART] Channel %u: no default config, skipping\r\n",
                   (unsigned int)bsp_ch);
            continue;
        }

        /* 调用 Server 层初始化（def_cfg 已含 channel） */
        rtn = sv_server_uart_channel_init(def_cfg);
        if (rtn != SV_UART_OK) {
            printf("[APP] [UART] Channel %u init failed: %d\r\n",
                   (unsigned int)bsp_ch, (int)rtn);
            continue;
        }

        printf("[APP] [UART] Channel %u initialized (baudrate=%u)\r\n",
               (unsigned int)bsp_ch, (unsigned int)def_cfg->parm.baudrate);
    }

    /* 统一启动所有已初始化的 UART 通道 */
    rtn = sv_server_uart_start();
    if (rtn != SV_UART_OK) {
        printf("[APP] [UART] Start all channels failed: %d\r\n", (int)rtn);
    }

    /* 创建 UART 收发处理线程（打印接收数据 + 周期发送数据） */
    {
        sv_thread_cfg_t task_cfg = {
            .name       = "uart_task",
            .entry      = app_uart_task,
            .arg        = SV_NULL,
            .stack_size = APP_UART_TASK_STACK_SIZE,
            .priority   = APP_UART_TASK_PRIORITY,
        };
        s_app_uart_task_handle = sv_thread_create(&task_cfg);
    }
    if (s_app_uart_task_handle.handle == SV_NULL) {
        printf("[APP] [UART] Task create failed\r\n");
        return;
    }
    sv_thread_startup(s_app_uart_task_handle);
}

#if SV_UART6_SUPPORT
/**
 * @brief 初始化UART6模块并创建周期发送线程
 * @details 参考 SDK example/rt_device/uart 直接使用 RT-Thread 设备接口,
 *          不经过 Server/BSP/HAL 层：
 *          1. HAL_PIN_Set 配置 PB00(RX)/PB01(TX) 引脚复用为 UART6
 *          2. rt_device_find 查找 uart6 设备
 *          3. rt_device_control 配置波特率
 *          4. rt_device_open 打开设备
 *          5. 创建线程, 每 2s 周期发送一段数据
 */
void app_uart6_init(void)
{
    rt_err_t ret;

    SV_LOG_INFO("[UART6] step1: pinmux start");
    /* 1. 引脚复用: PB00 → USART6_RXD, PB01 → USART6_TXD (UART6 属 LCPU, hcpu=0) */
    HAL_PIN_Set(APP_UART6_RX_PAD, APP_UART6_RX_FUNC, PIN_PULLUP, 0);
    HAL_PIN_Set(APP_UART6_TX_PAD, APP_UART6_TX_FUNC, PIN_PULLUP, 0);
    SV_LOG_INFO("[UART6] step1: pinmux done");

    /* 2. 显式使能 LCPU 侧 USART6 时钟。
     *    USART6 属 LCPU 外设, 其时钟被 bf0_ap_hal_msp_sf32lb58x.c 默认关闭
     *    (HAL_RCC_DisableModule(RCC_MOD_USART6)), RT-Thread 驱动不会自动开启,
     *    必须手动使能, 否则 UART6 无法收发。 */
    HAL_RCC_EnableModule(RCC_MOD_USART6);
    SV_LOG_INFO("[UART6] step2: clock enabled");

    SV_LOG_INFO("[UART6] step3: find device");
    /* 3. 查找 uart6 设备 */
    s_app_uart6_device = rt_device_find(APP_UART6_DEVICE_NAME);
    if (s_app_uart6_device == RT_NULL) {
        SV_LOG_INFO("[UART6] step3: find device '%s' failed", APP_UART6_DEVICE_NAME);
        return;
    }
    SV_LOG_INFO("[UART6] step3: find device ok");

    SV_LOG_INFO("[UART6] step4: config baud");
    /* 4. 配置波特率 */
    {
        struct serial_configure config = RT_SERIAL_CONFIG_DEFAULT;
        config.baud_rate = APP_UART6_BAUD_RATE;
        ret = rt_device_control(s_app_uart6_device, RT_DEVICE_CTRL_CONFIG, &config);
        if (ret != RT_EOK) {
            SV_LOG_INFO("[UART6] step4: config device failed ret=%d", (int)ret);
            return;
        }
    }
    SV_LOG_INFO("[UART6] step4: config baud done");

    SV_LOG_INFO("[UART6] step5: open device");
    /* 5. 打开设备 (优先 DMA 接收, 不支持则中断接收) */
    ret = rt_device_open(s_app_uart6_device, RT_DEVICE_OFLAG_RDWR | RT_DEVICE_FLAG_DMA_RX);
    if (ret == -RT_EIO) {
        SV_LOG_INFO("[UART6] step5: DMA open ret=%d, fallback INT", (int)ret);
        ret = rt_device_open(s_app_uart6_device, RT_DEVICE_OFLAG_RDWR | RT_DEVICE_FLAG_INT_RX);
    }
    if (ret != RT_EOK) {
        SV_LOG_INFO("[UART6] step5: open device failed ret=%d", (int)ret);
        return;
    }
    SV_LOG_INFO("[UART6] step5: open device ok");

    SV_LOG_INFO("[UART6] step6: create thread");
    /* 6. 创建 UART6 周期发送线程（每 2s 发送一次） */
    {
        sv_thread_cfg_t task_cfg = {
            .name       = "uart6_task",
            .entry      = app_uart6_task,
            .arg        = SV_NULL,
            .stack_size = APP_UART6_TASK_STACK_SIZE,
            .priority   = APP_UART6_TASK_PRIORITY,
        };
        s_app_uart6_task_handle = sv_thread_create(&task_cfg);
    }
    if (s_app_uart6_task_handle.handle == SV_NULL) {
        SV_LOG_INFO("[UART6] step6: task create failed");
        return;
    }
    sv_thread_startup(s_app_uart6_task_handle);
    SV_LOG_INFO("[UART6] step6: thread created and started");
}
#endif /* SV_UART6_SUPPORT */

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief UART收发处理线程入口函数
 * @param argument 任务参数(未使用)
 * @note 内部自循环：
 *       - 每 100ms 从 Server 接收 FIFO 读取数据并打印
 *       - 每 1000ms 向 Server 发送 FIFO 写入一段周期数据
 */
static void app_uart_task(void *argument)
{
    (void)argument;

    sv_uint8_t *rx_buf = s_app_uart_rx_buf;
    sv_uint32_t rx_len = 0U;
    sv_uint32_t read_ret;
    sv_uint32_t tx_tick_count = 0U;

    while (1)
    {
        sv_os_delay_ms(APP_UART_RX_POLL_INTERVAL_MS);
#if 1
        /* 非阻塞读取接收 FIFO，有数据则打印 */
        read_ret = sv_server_uart_read_msg(APP_UART_CH_DEBUG, rx_buf, &rx_len);
        if ((read_ret > 0U) && (rx_len > 0U)) {
            rx_buf[rx_len] = '\0';
            SV_LOG_INFO("[UART] recv %u bytes: %s", (unsigned int)rx_len, (char *)rx_buf);
        }
#endif
        /* 每 1s 周期发送一次数据 */
        tx_tick_count += APP_UART_RX_POLL_INTERVAL_MS;
        if (tx_tick_count >= APP_UART_TX_INTERVAL_MS) {
            tx_tick_count = 0U;
            (void)sv_server_uart_write_msg(APP_UART_CH_DEBUG,
                                            (const sv_uint8_t *)APP_UART_TX_STR,
                                            (sv_uint32_t)sizeof(APP_UART_TX_STR) - 1U);
            SV_LOG_INFO("[UART] send: %s", APP_UART_TX_STR);
        }
    }
}

#if SV_UART6_SUPPORT
/**
 * @brief UART6周期发送线程入口函数
 * @param argument 任务参数(未使用)
 * @note 内部自循环：每 2s 直接通过 rt_device_write 发送一段周期数据
 */
static void app_uart6_task(void *argument)
{
    (void)argument;

    /* 周期发送的数据数组 */
    static const sv_uint8_t tx_data[] = { 'U', 'A', 'R', 'T', '6', '\r', '\n' };
    const rt_size_t tx_len = (rt_size_t)sizeof(tx_data);

    /* 接收数据缓冲区 (+1 预留字符串结束符, 避免 rx_len 满时越界写) */
    sv_uint8_t rx_buf[APP_UART6_RX_BUF_SIZE + 1];
    rt_int32_t rx_len;
    rt_int32_t i;

    SV_LOG_INFO("[UART6] task enter");

    while (1)
    {
        uint32_t clk_en;
        sv_os_delay_ms(APP_UART6_TX_INTERVAL_MS);
        if (s_app_uart6_device == RT_NULL) {
            SV_LOG_INFO("[UART6] device null, skip");
            continue;
        }
        /* 非阻塞读取接收数据 */
        rx_len = rt_device_read(s_app_uart6_device, 0, (void *)rx_buf,
                                (rt_size_t)APP_UART6_RX_BUF_SIZE);
        if (rx_len > 0) {
            /* 以十六进制打印原始数据, 便于查看实际接收字节 (可能是不可打印字符) */
            SV_LOG_INFO("[UART6] recv %d bytes:", (int)rx_len);
            for (i = 0; i < rx_len; i++) {
                SV_LOG_INFO("[UART6]  [%d] = 0x%02X", (int)i, (unsigned int)rx_buf[i]);
            }
        }

        (void)rt_device_write(s_app_uart6_device, 0, (const void *)tx_data, tx_len);
        SV_LOG_INFO("[UART6] after write, send %u bytes", (unsigned int)tx_len);
    }
}
#endif /* SV_UART6_SUPPORT */
