/**
  ******************************************************************************
  * @file   sv_user_app.c
  * @brief  LCPU App 应用线程实现
  *
  * 工作原理：
  *   1. sv_app_init() 创建一个 RT-Thread 线程
  *   2. 线程入口调用 app_task_init() 初始化各模块 (IPC 等)
  *   3. 模块初始化后各自拥有独立线程，app 线程退出
  *
  * Usage:
  *   在 main.c 中调用 sv_app_init() 即可启动线程
  ******************************************************************************
*/
#include "sv_user_app.h"
#include "app_ipc.h"

/* ========== 静态变量 ========== */
static rt_thread_t s_app_thread = RT_NULL;

/* ========================================================================
 * app_task_init: 初始化所有模块
 * ======================================================================== */
void app_task_init(void)
{
#if SV_MODULE_IPC_ENABLE
    app_ipc_init();
#endif

    SV_LOG_INFO("All modules initialized");
}

/* ========================================================================
 * 线程入口函数
 * ======================================================================== */
static void sv_app_thread_entry(void *parameter)
{
    (void)parameter;

    SV_LOG_INFO("LCPU app thread started");

    /* 初始化所有模块 */
    app_task_init();

    SV_LOG_INFO("LCPU app thread entering main loop");

    /* 防止线程退出 */
    while (1)
    {
        rt_thread_mdelay(1000);
    }
}


/* ========================================================================
 * sv_app_init: 创建并启动 App 线程
 * ======================================================================== */
void sv_app_init(void)
{
    if (s_app_thread != RT_NULL)
    {
        SV_LOG_INFO("App thread already created");
        return;
    }

    s_app_thread = rt_thread_create(
        "sv_lcpu_app",                     /* 线程名 */
        sv_app_thread_entry,               /* 入口函数 */
        RT_NULL,                           /* 参数 */
        SV_APP_THREAD_STACK_SIZE,          /* 栈大小 */
        SV_APP_THREAD_PRIORITY,            /* 优先级 */
        20                                 /* 时间片 */
    );

    if (s_app_thread == RT_NULL)
    {
        SV_LOG_INFO("Failed to create app thread");
        RT_ASSERT(0);
        return;
    }

    rt_thread_startup(s_app_thread);
    SV_LOG_INFO("App thread created and started");
}
