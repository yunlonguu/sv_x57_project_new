/**
  ******************************************************************************
  * @file   sv_user_app.c
  * @brief  HCPU App 应用线程实现 (基于 sv_os 协作式调度器)
  *
  * 工作原理：
  *   1. sv_app_init() 创建一个 RT-Thread 线程
  *   2. 线程入口调用 sv_os_init() 初始化调度器, 然后注册周期性任务
  *   3. 调用 sv_os_run() 进入 1ms 周期调度主循环, 自动执行就绪任务
  *
  * Usage:
  *   在 main.c 中调用 sv_app_init() 即可启动线程
  ******************************************************************************
*/
#include "sv_user_app.h"
#include "sv_os.h"

/* BLE 投屏与 WiFi 投屏共用 sv_cast_screen 单例, 不允许同时启用 */
#if (SV_MODULE_BLE_ENABLE && SV_MODULE_WIFI_ENABLE)
#error "SV_MODULE_BLE_ENABLE and SV_MODULE_WIFI_ENABLE are mutually exclusive"
#endif

/* BLE 投屏依赖经典 BT Server 初始化 */
#if (SV_MODULE_BLE_ENABLE && !SV_MODULE_BT_ENABLE)
#error "SV_MODULE_BLE_ENABLE requires SV_MODULE_BT_ENABLE"
#endif
#include "app_io_in.h"    /* IO 输入应用 (io_in 服务 + 通道0) */
#include "app_io_out.h"   /* 电源/LCD 控制脚初始化 (不依赖 SV_MODULE_GPIO_ENABLE) */
#if SV_MODULE_PWM_ENABLE
#include "app_pwm.h"
#endif
#if SV_MODULE_PULSE_IN_ENABLE
#include "app_pulse_in.h"
#endif
#if SV_MODULE_ADC_ENABLE
#include "app_adc.h"
#endif
#if SV_MODULE_CAN_ENABLE
#include "app_can.h"
#endif
#if SV_MODULE_UART_ENABLE
#include "app_uart.h"
#endif
#if SV_MODULE_IPC_ENABLE
#include "app_ipc.h"
#endif
#if SV_MODULE_BT_ENABLE
#include "app_bt.h"
#endif
#if SV_MODULE_BLE_ENABLE
#include "app_ble.h"
#elif SV_MODULE_WIFI_ENABLE
#include "app_wifi_nv.h"
#endif
#if SV_MODULE_WIFI_AP_ENABLE
#include "app_wifi_ap.h"
#include "sv_bsp_common_cfg.h"  /* 板级常量宏 SSID/密码, 非 BSP 函数接口 */
#endif
#if SV_MODULE_WIFI_P2P_AP_ENABLE
#include "app_wifi_p2p_ap.h"
#endif
#if SV_MODULE_WIFI_UART_BT_ENABLE
#include "app_wifi_uart_bt.h"
#endif
#if SV_MODULE_FS_ENABLE
#include "app_fs.h"
#endif
#if SV_MODULE_SLEEP_ENABLE
#include "app_sleep.h"
#endif
#if SV_MODULE_RTC_ENABLE
#include "app_rtc.h"
#endif
#if SV_MODULE_HMI_ENABLE
#include "app_hmi.h"
#endif
#if SV_MODULE_KEY_ENABLE
#include "app_key.h"
#endif


/* ========== 线程控制块 ========== */
static sv_thread_t s_app_thread = { SV_OS_NULL };



/* ========================================================================
 * 弱函数: 周期任务回调 (用户可在其他文件中重写)
 *   由 sv_os 调度器在 sv_os_run() 线程中周期性回调
 * ======================================================================== */
SV_WEAK void app_task1ms(void)   { }
SV_WEAK void app_task2ms(void)   { }
SV_WEAK void app_task5ms(void)   { }
void app_task10ms(void)
{
    /* ADC 已移入独立线程 adc_thread，此处不再调用 */
#if SV_MODULE_KEY_ENABLE
    app_key_task();     /* 按键状态变化消费 (10ms 周期) */
#endif
}
SV_WEAK void app_task20ms(void)  { }
void app_task50ms(void)
{
}
SV_WEAK void app_task125ms(void) { }
SV_WEAK void app_task200ms(void) { }
SV_WEAK void app_task500ms(void) { }
/* 每 1 秒: (PWM 已移入独立线程; GPIO 无周期任务) */
void app_task1000ms(void)
{
    /* GPIO 控制脚已在 app_task_init 中一次性初始化, 无周期任务 */
    /* PWM 已移入独立线程 pwm_thread */
}
void app_task100ms(void) { 

}
void app_task2000ms(void)
{ 
    //_LOG_INFO("hcpu app_task2000ms heartbeat\n"); 
}


/* ---- app_task_init: 通过 sv_os 注册全部周期性任务 ---- */
void app_task_init(void)
{

/* 电源与 LCD 控制脚必须最先初始化:
 * 1) 系统电源(PWR_CTR/VCC_3V3_EN/VCC_1V2_EN/USB_PWR_EN)需在其他外设之前使能;
 * 2) LCD 的 STBYB/BL_EN 必须在 LCD 复位与初始化命令之前拉高,
 *    否则面板处于待机状态会漏掉初始化命令, 表现为背光亮但无画面 */
#if SV_MODULE_GPIO_ENABLE
    /* IO 输出: 系统电源与 LCD 控制脚 (上电即输出工作电平) */
    (void)app_io_out_init();
    /* IO 输入: io_in 服务初始化 (通道0 + 服务启动, 供按键等模块追加通道) */
    (void)app_io_in_init();
#endif
#if SV_MODULE_KEY_ENABLE
    /* 按键: 依赖上面的 io_in 服务已初始化, 配置通道 4~7 (SK_UP/DOWN/OK/RID) */
    app_key_init();
#endif
#if SV_MODULE_HMI_ENABLE
    /* HMI 显示示例: Server 层 LCD 初始化 (管脚+LVGL+字体+刷新线程+UI) */
    app_hmi_init();
#endif
#if SV_MODULE_PWM_ENABLE
    app_pwm_init();
    /* 直接调用原厂 HAL 控制 PB_00 (GPTIM3_CH1) 输出 1kHz/50% PWM */
    //app_pwm_pb00_raw_output();
#endif
#if SV_MODULE_ADC_ENABLE
    app_adc_init();
#endif
#if SV_MODULE_CAN_ENABLE
    /* 原厂 HAL 初始化 CAN2 (指定管脚) */
    //app_can1_pa00_tx_pa03_rx_init();
    //app_can2_pa02_rx_pa11_tx_init();
    app_can_init();
    /* 周期发送调度 (独立函数: 内部创建高优先级线程, 注册 5/10/15/20/50/100ms 六路帧) */
    //app_can_period_tx_init_demo();
    /* 倒计时演示 (独立函数: 内部创建线程, 注册 100ms/500ms/1s 三路事件, 到期打印) */
    //app_can_countdown_demo_init();
#endif
#if SV_MODULE_UART_ENABLE
    app_uart_init();
        //app_uart6_init();
#endif
#if SV_MODULE_IPC_ENABLE
    app_ipc_init();
#endif
/* WiFi 投屏先初始化: 让 AIC8800 SoftAP/TCP 链路先稳定, 再启动经典 BT,
   用于规避 BT 打开后 Wi-Fi firmware command / SDIO 超时问题 */
#if SV_MODULE_WIFI_ENABLE
    /* WiFi 投屏 (独立模块): 内部自建 SoftAP + TCP :2025 收流 + LVGL 上屏 */
    app_wifi_nv_init();
#endif

#if SV_MODULE_BT_ENABLE
    app_bt_init();              /* 经典 BT Server 初始化 */
#endif

/* BLE 投屏依赖 BT Server, 因此必须在 app_bt_init() 之后 */
#if SV_MODULE_BLE_ENABLE
    app_ble_init();             /* BLE 投屏初始化 (依赖 app_bt_init) */
#endif
#if SV_MODULE_WIFI_AP_ENABLE
    /* 独立 SoftAP 模块: 仅起热点 + msh 控制; 与 app_wifi_nv 互斥, 二者不可同时启用 */
    if (app_wifi_ap_start(SV_WIFI_SSID_CFG, SV_WIFI_PASSWORD_CFG) != 0) {
        SV_LOG_INFO("[APP] wifi softap start failed");
    }
#endif
#if SV_MODULE_WIFI_P2P_AP_ENABLE
    /* P2P GO 验证: 启热点 + TCP echo server (:8888) */
    app_wifi_p2p_ap_init();
#endif
#if SV_MODULE_WIFI_UART_BT_ENABLE
    /* WiFi/BT 模组 UART 指令验证 (UART6 PB47/PB48) */
    app_wifi_uart_bt_init();
#endif
#if SV_MODULE_PULSE_IN_ENABLE
    /* 初始化脉冲输入模块 (server 层: BSP 配置表已分配 PB_01 / GPTIM3_CH2) */
    app_pulse_in_init();
#endif
#if SV_MODULE_SLEEP_ENABLE
    app_sleep_init();
    //app_demo_sleep_init();
#endif

#if SV_MODULE_RTC_ENABLE
    /* 初始化RTC模块 (Server 层: 内置/外置由 BSP 配置表决定, 内部创建 rtc_thread) */
    app_rtc_init();
#endif
    
    /* ---- 注册周期性任务 ---- */
    sv_os_task_add(0,    1,    0, app_task1ms);
    sv_os_task_add(1,    2,    1, app_task2ms);
    sv_os_task_add(2,    5,    3, app_task5ms);
    sv_os_task_add(3,   10,    5, app_task10ms);
    sv_os_task_add(4,   20,    7, app_task20ms);
    sv_os_task_add(5,   50,   11, app_task50ms);
    sv_os_task_add(6,  125,   13, app_task125ms);
    sv_os_task_add(7,  200,   17, app_task200ms);
    sv_os_task_add(8,  500,   19, app_task500ms);
    sv_os_task_add(9,  100,   33, app_task100ms);
    sv_os_task_add(10, 2000,  37, app_task2000ms);
    sv_os_task_add(11, 1000,  47, app_task1000ms);

    SV_LOG_INFO("All 12 periodic tasks registered via sv_os");
}




/* ========== 线程入口函数 ========== */
static void sv_app_thread_entry(void *parameter)
{
    (void)parameter;

    /* ---- 1. 初始化 sv_os 调度器 ---- */
    sv_os_init();

    /* ---- 2. 注册周期性任务 ---- */
    SV_LOG_INFO("Registering periodic tasks...");
    app_task_init();

    SV_LOG_INFO("App thread started, entering sv_os scheduler (1ms tick)...");

    /* ---- 3. 进入 sv_os 调度主循环 ---- */
    sv_os_run();
}

/* ========================================================================
 * Public: 创建并启动 App 线程
 * ======================================================================== */
void sv_app_init(void)
{
    if (s_app_thread.handle != SV_OS_NULL)
    {
        SV_LOG_INFO("App thread already created");
        return;
    }

    s_app_thread = sv_thread_create(&(sv_thread_cfg_t){
        .name       = "sv_app",
        .entry      = sv_app_thread_entry,
        .arg        = SV_OS_NULL,
        .stack_size = SV_APP_THREAD_STACK_SIZE,
        .priority   = SV_APP_THREAD_PRIORITY
    });

    if (s_app_thread.handle == SV_OS_NULL)
    {
        SV_LOG_INFO("Failed to create app thread");
        SV_ASSERT(0);
        return;
    }

    sv_thread_startup(s_app_thread);
    SV_LOG_INFO("App thread created and started");
}
