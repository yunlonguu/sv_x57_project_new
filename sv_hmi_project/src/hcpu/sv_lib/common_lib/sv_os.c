/**
 * @file    sv_os.c
 * @brief   操作系统抽象层 (OSAL) 实现
 *
 * 后端选择：通过 SV_BOARD_OS_TYPE 宏控制
 *   SV_OS_BACKEND_RTTHREAD     — 使用 RT-Thread
 *   SV_OS_BACKEND_FREERTOS     — 使用 FreeRTOS
 *   SV_OS_BACKEND_THREADX      — 使用 ThreadX / Azure RTOS
 *   SV_OS_BACKEND_BAREMETAL    — 裸机系统（无 RTOS）
 */

#define _SV_OS_C_
#include <string.h>
#include "sv_bsp_common_cfg.h"
#include "sv_os.h"
#include "common_log.h"

/* =========================================================================
 * 后端选择 — 编译期确定，四选一
 * ========================================================================= */

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
  #include "FreeRTOS.h"
  #include "task.h"
  #include "queue.h"
  #include "semphr.h"
  #include "timers.h"
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
  #include <rtthread.h>
  #include <rthw.h>
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
  #include "tx_api.h"
  /* ThreadX 全局字节池 — 供 sv_malloc/sv_free 使用 */
  #define SV_OS_THREADX_POOL_SIZE   (32 * 1024)
  static TX_BYTE_POOL   sv_os_byte_pool;
  static unsigned char   sv_os_byte_pool_mem[SV_OS_THREADX_POOL_SIZE];
  static volatile int    sv_os_byte_pool_initialized = 0;
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
  #include <stdlib.h>
  #include <string.h>
  /* 裸机系统 tick，由 sv_os_tick_update() 在 1ms ISR 中驱动 */
  static volatile unsigned long int sv_baremetal_tick = 0;
#endif

/* =========================================================================
 * 第一部分：RTOS 原语抽象 — 条件编译实现
 * ========================================================================= */

/* -------------------------------------------------------------------------
 * 系统基础
 * ------------------------------------------------------------------------- */

/**
 * @brief 获取系统自启动以来经过的时间(毫秒)
 * @return 系统运行时间(毫秒)
 * @note RTOS 后端由系统 tick 换算得到; 裸机后端直接返回 sv_baremetal_tick
 *       (由 sv_os_tick_update() 在 1ms 中断中自增)
 */
sv_tick_t sv_os_get_tick_ms(void)
{
#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    return (sv_tick_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    return (sv_tick_t)(rt_tick_get() * 1000 / RT_TICK_PER_SECOND);
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    return (sv_tick_t)sv_baremetal_tick;
#endif
}

/**
 * @brief 毫秒级延时, 调用期间让出 CPU
 * @param[in] ms 延时时间(毫秒)
 * @note RTOS 后端为阻塞延时(任务挂起); 裸机后端为忙等待, 期间 CPU 空转
 */
void sv_os_delay_ms(sv_tick_t ms)
{
#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    vTaskDelay(pdMS_TO_TICKS(ms));
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_thread_mdelay((rt_int32_t)ms);
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    tx_thread_sleep((ULONG)ms);
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    /* 裸机忙等待：阻塞直到 tick 前进 ms 步（tick 由 ISR 驱动） */
    unsigned long int start = sv_baremetal_tick;
    while ((sv_baremetal_tick - start) < (unsigned long int)ms) {
        /* busy-wait */
    }
#endif
}

/**
 * @brief 微秒级延时(忙等待)
 * @param[in] us 延时时间(微秒)
 * @note FreeRTOS/ThreadX/裸机后端均为 nop 空循环近似延时, 按 10 个 nop/微秒 估算,
 *       未根据 CPU 主频校准, 精度低; RT-Thread 后端走 rt_hw_us_delay(), 精度较高。
 *       建议在时序要求严格的场合改用硬件定时器。
 */
void sv_os_delay_us(sv_tick_t us)
{
#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    /* FreeRTOS 不支持微秒延时，使用忙等待 */
    volatile sv_tick_t i;
    /* 粗略估计，具体需根据 CPU 频率校准 */
    for (i = 0; i < us * 10; i++) { __asm volatile("nop"); }
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_hw_us_delay((rt_uint32_t)us);
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    /* ThreadX 微秒级忙等待 — 建议用硬件定时器替代 */
    {
        volatile unsigned long int i;
        for (i = 0; i < (unsigned long int)us * 10; i++) {
            __asm volatile("nop");
        }
    }
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    /* 裸机微秒忙等待，粗略标定 */
    volatile unsigned long int i;
    for (i = 0; i < us * 10; i++) {
        __asm volatile("nop");
    }
#endif
}

/* -------------------------------------------------------------------------
 * 线程（Thread）
 * ------------------------------------------------------------------------- */

/**
 * @brief 创建线程
 * @param[in] cfg 线程配置 (名称/入口函数/参数/栈大小/优先级/时间片等)
 * @return 线程句柄; 创建失败或参数非法时返回 { SV_OS_NULL }
 * @note ThreadX 后端会额外 malloc 线程控制块与栈; 若定义了
 *       SV_OS_CFG_THREAD_PREALLOC_STACK 则使用 cfg->stack_buf 提供的静态栈。
 *       裸机后端不支持线程, 始终返回空句柄。
 * @warning cfg->stack_size 单位为字节, FreeRTOS 后端内部会按 StackType_t 换算为字数
 */
sv_thread_t sv_thread_create(const sv_thread_cfg_t *cfg)
{
    sv_thread_t t = { SV_OS_NULL };

    if (cfg == SV_OS_NULL || cfg->name == SV_OS_NULL || cfg->entry == SV_OS_NULL) {
        return t;
    }

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    TaskHandle_t handle = NULL;
    BaseType_t ret = xTaskCreate(
        (TaskFunction_t)cfg->entry,
        cfg->name,
        (configSTACK_DEPTH_TYPE)(cfg->stack_size / sizeof(StackType_t)),
        cfg->arg,
        (UBaseType_t)cfg->priority,
        &handle);
    if (ret == pdPASS) {
        t.handle = (void *)handle;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_thread_t handle = rt_thread_create(
        cfg->name,
        (void (*)(void *))cfg->entry,
        cfg->arg,
        (rt_uint32_t)cfg->stack_size,
        (rt_uint8_t)cfg->priority,
        10);  /* 默认时间片 10 ticks */
    if (handle != RT_NULL) {
        t.handle = (void *)handle;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        TX_THREAD *th = (TX_THREAD *)sv_malloc(sizeof(TX_THREAD));
        if (th == SV_OS_NULL) return t;

#ifdef SV_OS_CFG_THREAD_PREALLOC_STACK
        void *stack = cfg->stack_buf;
#else
        void *stack = sv_malloc(cfg->stack_size);
#endif
        if (stack == SV_OS_NULL) {
            sv_free(th);
            return t;
        }

        UINT auto_start = TX_AUTO_START;
#ifdef SV_OS_CFG_THREAD_AUTO_START
        auto_start = cfg->auto_start ? TX_AUTO_START : TX_DONT_START;
#endif

#ifdef SV_OS_CFG_THREAD_TIME_SLICE
        ULONG time_slice = (ULONG)cfg->time_slice;
#else
        ULONG time_slice = TX_NO_TIME_SLICE;
#endif

        UINT ret = tx_thread_create(
            th, (CHAR *)cfg->name,
            (VOID (*)(ULONG))cfg->entry,
            (ULONG)(sv_uint32_t)cfg->arg,
            stack, (ULONG)cfg->stack_size,
            (UINT)cfg->priority, (UINT)cfg->priority,
            time_slice, auto_start);

        if (ret == TX_SUCCESS) {
            t.handle = (void *)th;
        } else {
            sv_free(th);
#ifndef SV_OS_CFG_THREAD_PREALLOC_STACK
            sv_free(stack);
#endif
        }
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)cfg;
#endif

    return t;
}

/**
 * @brief 删除线程并回收资源
 * @param[in] thread 线程句柄
 * @return SV_OS_OK 成功; SV_OS_EINVAL 句柄为空; SV_OS_ENOSYS 裸机后端不支持;
 *         SV_OS_ERROR 其它失败
 * @note ThreadX 后端在删除后会 sv_free 线程控制块 (栈不释放, 需调用方自行管理)
 * @warning 不可删除当前正在运行的线程自身以外的线程时需确保对方不再持有资源
 */
sv_err_t sv_thread_delete(sv_thread_t thread)
{
    if (thread.handle == SV_OS_NULL) return SV_OS_EINVAL;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    vTaskDelete((TaskHandle_t)thread.handle);
    return SV_OS_OK;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_err_t ret = rt_thread_delete((rt_thread_t)thread.handle);
    return (ret == RT_EOK) ? SV_OS_OK : SV_OS_ERROR;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        TX_THREAD *th = (TX_THREAD *)thread.handle;
        UINT ret = tx_thread_delete(th);
        sv_free(th);
        return (ret == TX_SUCCESS) ? SV_OS_OK : SV_OS_ERROR;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)thread;
    return SV_OS_ENOSYS;
#endif
}

/**
 * @brief 启动线程 (使其进入就绪态)
 * @param[in] thread 线程句柄
 * @return SV_OS_OK 成功; SV_OS_EINVAL 句柄为空; SV_OS_ENOSYS 裸机后端不支持
 * @note FreeRTOS 后端在 xTaskCreate 时即已启动, 本函数直接返回 SV_OS_OK;
 *       ThreadX 后端通过 tx_thread_resume 实现启动
 */
sv_err_t sv_thread_startup(sv_thread_t thread)
{
    if (thread.handle == SV_OS_NULL) return SV_OS_EINVAL;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    /* FreeRTOS 在 xTaskCreate 时已启动，无需额外调用 */
    return SV_OS_OK;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_err_t ret = rt_thread_startup((rt_thread_t)thread.handle);
    return (ret == RT_EOK) ? SV_OS_OK : SV_OS_ERROR;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        UINT ret = tx_thread_resume((TX_THREAD *)thread.handle);
        return (ret == TX_SUCCESS) ? SV_OS_OK : SV_OS_ERROR;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)thread;
    return SV_OS_ENOSYS;
#endif
}

/**
 * @brief 挂起线程 (暂停调度, 可多次调用)
 * @param[in] thread 线程句柄
 * @return SV_OS_OK 成功; SV_OS_EINVAL 句柄为空; SV_OS_ENOSYS 裸机后端不支持
 * @note 挂起后需调用 sv_thread_resume() 恢复; FreeRTOS 为计数式挂起,
 *       suspend/resume 需成对调用
 */
sv_err_t sv_thread_suspend(sv_thread_t thread)
{
    if (thread.handle == SV_OS_NULL) return SV_OS_EINVAL;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    vTaskSuspend((TaskHandle_t)thread.handle);
    return SV_OS_OK;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_err_t ret = rt_thread_suspend((rt_thread_t)thread.handle);
    return (ret == RT_EOK) ? SV_OS_OK : SV_OS_ERROR;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        UINT ret = tx_thread_suspend((TX_THREAD *)thread.handle);
        return (ret == TX_SUCCESS) ? SV_OS_OK : SV_OS_ERROR;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)thread;
    return SV_OS_ENOSYS;
#endif
}

/**
 * @brief 恢复被挂起的线程
 * @param[in] thread 线程句柄
 * @return SV_OS_OK 成功; SV_OS_EINVAL 句柄为空; SV_OS_ENOSYS 裸机后端不支持
 */
sv_err_t sv_thread_resume(sv_thread_t thread)
{
    if (thread.handle == SV_OS_NULL) return SV_OS_EINVAL;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    vTaskResume((TaskHandle_t)thread.handle);
    return SV_OS_OK;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_err_t ret = rt_thread_resume((rt_thread_t)thread.handle);
    return (ret == RT_EOK) ? SV_OS_OK : SV_OS_ERROR;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        UINT ret = tx_thread_resume((TX_THREAD *)thread.handle);
        return (ret == TX_SUCCESS) ? SV_OS_OK : SV_OS_ERROR;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)thread;
    return SV_OS_ENOSYS;
#endif
}

/**
 * @brief 获取当前线程自身的句柄
 * @return 当前线程句柄; 裸机后端或在中断中调用时返回 { SV_OS_NULL }
 */
sv_thread_t sv_thread_self(void)
{
    sv_thread_t t = { SV_OS_NULL };

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    t.handle = (void *)xTaskGetCurrentTaskHandle();
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    t.handle = (void *)rt_thread_self();
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    t.handle = (void *)tx_thread_identify();
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    /* 裸机系统无线程概念 */
#endif

    return t;
}

/* -------------------------------------------------------------------------
 * 消息队列（Message Queue）
 * ------------------------------------------------------------------------- */

/**
 * @brief 创建消息队列
 * @param[in] cfg 队列配置 (名称/最大消息数/单条消息字节数/静态缓冲区)
 * @return 队列句柄; 创建失败或参数非法时返回 { SV_OS_NULL }
 * @note ThreadX 后端会按 sizeof(ULONG) 向上对齐 msg_size, 并额外 malloc
 *       控制块与数据区; 若定义 SV_OS_CFG_QUEUE_PREALLOC_BUF 则使用 cfg->queue_buf。
 *       裸机后端不支持队列, 始终返回空句柄。
 * @warning 创建队列后若不再使用, 必须调用 sv_queue_delete() 回收, 否则内存泄漏
 */
sv_queue_t sv_queue_create(const sv_queue_cfg_t *cfg)
{
    sv_queue_t q = { SV_OS_NULL };

    if (cfg == SV_OS_NULL || cfg->name == SV_OS_NULL) return q;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    QueueHandle_t h = xQueueCreate((UBaseType_t)cfg->max_msgs, (UBaseType_t)cfg->msg_size);
    if (h != NULL) {
        q.handle = (void *)h;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_mq_t h = rt_mq_create(cfg->name,
                             (rt_size_t)cfg->msg_size,
                             (rt_size_t)cfg->max_msgs,
                             RT_IPC_FLAG_FIFO);
    if (h != RT_NULL) {
        q.handle = (void *)h;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        TX_QUEUE *qx = (TX_QUEUE *)sv_malloc(sizeof(TX_QUEUE));
        if (qx == SV_OS_NULL) return q;

#ifdef SV_OS_CFG_QUEUE_PREALLOC_BUF
        void       *buf      = cfg->queue_buf;
        sv_uint32_t buf_size = cfg->msg_size * cfg->max_msgs;
#else
        sv_uint32_t buf_size = cfg->msg_size * cfg->max_msgs;
        void       *buf      = sv_malloc(buf_size);
#endif
        if (buf == SV_OS_NULL) {
            sv_free(qx);
            return q;
        }
        /* ThreadX 要求 msg_size 是 sizeof(ULONG) 的倍数 */
        ULONG t_msg_size = (ULONG)((cfg->msg_size + sizeof(ULONG) - 1) & ~(sizeof(ULONG) - 1));

        UINT ret = tx_queue_create(qx, (CHAR *)cfg->name,
                                   (UINT)(t_msg_size / sizeof(ULONG)),
                                   buf, (ULONG)buf_size);
        if (ret == TX_SUCCESS) {
            q.handle = (void *)qx;
        } else {
            sv_free(qx);
#ifndef SV_OS_CFG_QUEUE_PREALLOC_BUF
            sv_free(buf);
#endif
        }
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)cfg;
#endif

    return q;
}

/**
 * @brief 发送消息到队列(非阻塞, 队列满立即返回)
 * @param[in] queue    队列句柄
 * @param[in] msg      待发送消息缓冲区
 * @param[in] msg_size 消息字节数
 * @return SV_OS_OK 成功; SV_OS_EFULL 队列已满; SV_OS_ENOSYS 裸机后端不支持
 * @note 等价于 sv_queue_send_wait(queue, msg, msg_size, SV_OS_NO_WAIT)
 */
sv_err_t sv_queue_send(sv_queue_t queue, const void *msg, sv_uint32_t msg_size)
{
#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)queue; (void)msg; (void)msg_size;
    return SV_OS_ENOSYS;
#else
    return sv_queue_send_wait(queue, msg, msg_size, SV_OS_NO_WAIT);
#endif
}

/**
 * @brief 发送消息到队列(可指定超时)
 * @param[in] queue    队列句柄
 * @param[in] msg      待发送消息缓冲区
 * @param[in] msg_size 消息字节数
 * @param[in] timeout  超时时间(tick/ms): SV_OS_NO_WAIT 不等待,
 *                     SV_OS_WAIT_FOREVER 一直等待, 其它为具体超时值
 * @return SV_OS_OK 成功; SV_OS_EFULL 队列满/超时; SV_OS_EINVAL 参数非法;
 *         SV_OS_ENOSYS 裸机后端不支持
 * @note RT-Thread 后端实际调用 rt_mq_send() 且忽略 timeout 参数, 即固定为不等待
 */
sv_err_t sv_queue_send_wait(sv_queue_t  queue,
                            const void *msg,
                            sv_uint32_t msg_size,
                            sv_tick_t   timeout)
{
    if (queue.handle == SV_OS_NULL || msg == SV_OS_NULL) return SV_OS_EINVAL;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    BaseType_t ret;
    if (timeout == SV_OS_NO_WAIT) {
        ret = xQueueSend((QueueHandle_t)queue.handle, msg, (TickType_t)0);
    } else {
        TickType_t ticks = (timeout == SV_OS_WAIT_FOREVER)
                           ? portMAX_DELAY
                           : (TickType_t)timeout;
        ret = xQueueSend((QueueHandle_t)queue.handle, msg, ticks);
    }
    return (ret == pdPASS) ? SV_OS_OK : SV_OS_EFULL;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_int32_t ticks;
    if (timeout == SV_OS_NO_WAIT) {
        ticks = 0;
    } else if (timeout == SV_OS_WAIT_FOREVER) {
        ticks = RT_WAITING_FOREVER;
    } else {
        ticks = (rt_int32_t)timeout;
    }
    rt_err_t ret = rt_mq_send((rt_mq_t)queue.handle, (void *)msg, (rt_size_t)msg_size);
    return (ret == RT_EOK) ? SV_OS_OK : SV_OS_EFULL;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        ULONG wait = TX_NO_WAIT;
        if (timeout == SV_OS_WAIT_FOREVER) {
            wait = TX_WAIT_FOREVER;
        } else if (timeout != SV_OS_NO_WAIT) {
            wait = (ULONG)timeout;
        }
        UINT ret = tx_queue_send((TX_QUEUE *)queue.handle, (VOID *)msg, wait);
        if (ret == TX_SUCCESS)        return SV_OS_OK;
        if (ret == TX_QUEUE_FULL)     return SV_OS_EFULL;
        return SV_OS_ERROR;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)queue; (void)msg; (void)msg_size; (void)timeout;
    return SV_OS_ENOSYS;
#endif
}

/**
 * @brief 从队列接收消息(非阻塞, 队列空立即返回)
 * @param[in]  queue    队列句柄
 * @param[out] buf      接收缓冲区
 * @param[in]  buf_size 接收缓冲区字节数
 * @return SV_OS_OK 成功; SV_OS_ETIMEOUT 队列为空; SV_OS_ENOSYS 裸机后端不支持
 * @note 等价于 sv_queue_recv_wait(queue, buf, buf_size, SV_OS_NO_WAIT)
 */
sv_err_t sv_queue_recv(sv_queue_t queue, void *buf, sv_uint32_t buf_size)
{
#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)queue; (void)buf; (void)buf_size;
    return SV_OS_ENOSYS;
#else
    return sv_queue_recv_wait(queue, buf, buf_size, SV_OS_NO_WAIT);
#endif
}

/**
 * @brief 从队列接收消息(可指定超时)
 * @param[in]  queue    队列句柄
 * @param[out] buf      接收缓冲区
 * @param[in]  buf_size 接收缓冲区字节数
 * @param[in]  timeout  超时时间(tick/ms): SV_OS_NO_WAIT 不等待,
 *                      SV_OS_WAIT_FOREVER 一直等待, 其它为具体超时值
 * @return SV_OS_OK 成功; SV_OS_ETIMEOUT 超时/队列空; SV_OS_EINVAL 参数非法;
 *         SV_OS_ENOSYS 裸机后端不支持
 * @warning buf_size 必须 >= 创建队列时的 msg_size, 否则 RT-Thread 后端会返回错误
 */
sv_err_t sv_queue_recv_wait(sv_queue_t  queue,
                            void       *buf,
                            sv_uint32_t buf_size,
                            sv_tick_t   timeout)
{
    if (queue.handle == SV_OS_NULL || buf == SV_OS_NULL) return SV_OS_EINVAL;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    BaseType_t ret;
    TickType_t ticks;
    if (timeout == SV_OS_NO_WAIT) {
        ticks = (TickType_t)0;
    } else if (timeout == SV_OS_WAIT_FOREVER) {
        ticks = portMAX_DELAY;
    } else {
        ticks = (TickType_t)timeout;
    }
    ret = xQueueReceive((QueueHandle_t)queue.handle, buf, ticks);
    return (ret == pdPASS) ? SV_OS_OK : SV_OS_ETIMEOUT;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_int32_t ticks;
    if (timeout == SV_OS_NO_WAIT) {
        ticks = 0;
    } else if (timeout == SV_OS_WAIT_FOREVER) {
        ticks = RT_WAITING_FOREVER;
    } else {
        ticks = (rt_int32_t)timeout;
    }
    #if 0
    /* [调试] 打印队列接收调用信息: 线程名 + 队列句柄, 用于定位无效句柄来源 */
    if (rt_thread_self() != RT_NULL) {
        SV_LOG_INFO("[SV_OS] queue_recv by thread '%s', handle=0x%08X",
                    rt_thread_self()->name, (unsigned int)(uintptr_t)queue.handle);
    } else {
        SV_LOG_INFO("[SV_OS] queue_recv by ISR, handle=0x%08X",
                    (unsigned int)(uintptr_t)queue.handle);
    }
    #endif
    rt_err_t ret = rt_mq_recv((rt_mq_t)queue.handle, buf, (rt_size_t)buf_size, ticks);
    if (ret == RT_EOK)      return SV_OS_OK;
    if (ret == -RT_ETIMEOUT) return SV_OS_ETIMEOUT;
    return SV_OS_ERROR;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        ULONG wait = TX_NO_WAIT;
        if (timeout == SV_OS_WAIT_FOREVER) {
            wait = TX_WAIT_FOREVER;
        } else if (timeout != SV_OS_NO_WAIT) {
            wait = (ULONG)timeout;
        }
        UINT ret = tx_queue_receive((TX_QUEUE *)queue.handle, buf, wait);
        if (ret == TX_SUCCESS)        return SV_OS_OK;
        if (ret == TX_QUEUE_EMPTY)   return SV_OS_ETIMEOUT;
        return SV_OS_ERROR;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)queue; (void)buf; (void)buf_size; (void)timeout;
    return SV_OS_ENOSYS;
#endif
}

/**
 * @brief 删除队列并回收资源
 * @param[in] queue 队列句柄
 * @return SV_OS_OK 成功; SV_OS_EINVAL 句柄为空; SV_OS_ENOSYS 裸机后端不支持
 * @warning 删除时若有任务正阻塞在该队列上, 行为由各 RTOS 决定; 需先确保无任务等待
 */
sv_err_t sv_queue_delete(sv_queue_t queue)
{
    if (queue.handle == SV_OS_NULL) return SV_OS_EINVAL;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    vQueueDelete((QueueHandle_t)queue.handle);
    return SV_OS_OK;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_err_t ret = rt_mq_delete((rt_mq_t)queue.handle);
    return (ret == RT_EOK) ? SV_OS_OK : SV_OS_ERROR;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        TX_QUEUE *qx = (TX_QUEUE *)queue.handle;
        UINT ret = tx_queue_delete(qx);
        sv_free(qx);
        return (ret == TX_SUCCESS) ? SV_OS_OK : SV_OS_ERROR;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)queue;
    return SV_OS_ENOSYS;
#endif
}

/**
 * @brief 清空队列中的所有消息
 * @param[in] queue 队列句柄
 * @return SV_OS_OK 成功; SV_OS_EINVAL 句柄为空; SV_OS_ENOSYS 裸机后端不支持
 * @note RT-Thread 无直接 API, 通过循环非阻塞取空实现, 存在被其它任务插队的可能,
 *       不保证严格清空; ThreadX 使用 tx_queue_flush()
 */
sv_err_t sv_queue_reset(sv_queue_t queue)
{
    if (queue.handle == SV_OS_NULL) return SV_OS_EINVAL;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    xQueueReset((QueueHandle_t)queue.handle);
    return SV_OS_OK;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    /* RT-Thread 无直接重置队列的 API，通过取空队列模拟 */
    {
        rt_uint8_t dummy;
        while (rt_mq_recv((rt_mq_t)queue.handle, &dummy,
                          sizeof(dummy), 0) == RT_EOK) {
            /* 清空队列 */
        }
    }
    return SV_OS_OK;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        UINT ret = tx_queue_flush((TX_QUEUE *)queue.handle);
        return (ret == TX_SUCCESS) ? SV_OS_OK : SV_OS_ERROR;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)queue;
    return SV_OS_ENOSYS;
#endif
}

/**
 * @brief 获取队列中当前待读取的消息数量
 * @param[in] queue 队列句柄
 * @return 消息数量; 句柄为空时返回 0
 * @warning RT-Thread 后端无对应查询 API, 固定返回 0, 调用方不应依赖此值做判断,
 *          应改为检查 sv_queue_recv() 的返回值
 */
sv_uint32_t sv_queue_get_count(sv_queue_t queue)
{
    if (queue.handle == SV_OS_NULL) return 0;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    return (sv_uint32_t)uxQueueMessagesWaiting((QueueHandle_t)queue.handle);

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    /* RT-Thread 消息队列没有直接查询消息数的 API，
       返回 0 表示调用方应自行通过返回值判断 */
    return 0;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        TX_QUEUE *qx = (TX_QUEUE *)queue.handle;
        return (sv_uint32_t)tx_queue_messages_waiting(qx);
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)queue;
    return 0;
#endif
}

/* -------------------------------------------------------------------------
 * 互斥锁（Mutex）
 * ------------------------------------------------------------------------- */

/**
 * @brief 创建互斥锁
 * @param[in] cfg 互斥锁配置 (名称/优先级继承标志)
 * @return 互斥锁句柄; 创建失败或参数非法时返回 { SV_OS_NULL }
 * @note RT-Thread 后端固定使用 RT_IPC_FLAG_FIFO (按 FIFO 唤醒等待线程)。
 *       ThreadX 后端会 malloc 控制块; cfg->priority_inherit 为 0 时使用 TX_NO_INHERIT。
 *       裸机后端不支持, 始终返回空句柄。
 * @warning 互斥锁不支持在中断中使用; 必须由持有者释放, 不可跨任务释放
 */
sv_mutex_t sv_mutex_create(const sv_mutex_cfg_t *cfg)
{
    sv_mutex_t m = { SV_OS_NULL };

    if (cfg == SV_OS_NULL) return m;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    SemaphoreHandle_t h = xSemaphoreCreateMutex();
    if (h != NULL) {
        m.handle = (void *)h;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_mutex_t h = rt_mutex_create(cfg->name, RT_IPC_FLAG_FIFO);
    if (h != RT_NULL) {
        m.handle = (void *)h;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        TX_MUTEX *mx = (TX_MUTEX *)sv_malloc(sizeof(TX_MUTEX));
        if (mx == SV_OS_NULL) return m;

#ifdef SV_OS_CFG_MUTEX_INHERIT
        UINT inherit = cfg->priority_inherit ? TX_INHERIT : TX_NO_INHERIT;
#else
        UINT inherit = TX_INHERIT;
#endif

        UINT ret = tx_mutex_create(mx, (CHAR *)cfg->name, inherit);
        if (ret == TX_SUCCESS) {
            m.handle = (void *)mx;
        } else {
            sv_free(mx);
        }
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)cfg;
#endif

    return m;
}

/**
 * @brief 获取互斥锁(永久等待)
 * @param[in] mutex 互斥锁句柄
 * @return SV_OS_OK 成功; SV_OS_ENOSYS 裸机后端不支持
 * @note 等价于 sv_mutex_take_timeout(mutex, SV_OS_WAIT_FOREVER)
 * @warning 不可在中断上下文中调用
 */
sv_err_t sv_mutex_take(sv_mutex_t mutex)
{
#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)mutex;
    return SV_OS_ENOSYS;
#else
    return sv_mutex_take_timeout(mutex, SV_OS_WAIT_FOREVER);
#endif
}

/**
 * @brief 获取互斥锁(可指定超时)
 * @param[in] mutex   互斥锁句柄
 * @param[in] timeout 超时时间(tick/ms): SV_OS_WAIT_FOREVER 一直等待, 其它为具体超时值
 * @return SV_OS_OK 成功; SV_OS_ETIMEOUT 超时; SV_OS_EINVAL 句柄为空;
 *         SV_OS_ENOSYS 裸机后端不支持
 */
sv_err_t sv_mutex_take_timeout(sv_mutex_t mutex, sv_tick_t timeout)
{
    if (mutex.handle == SV_OS_NULL) return SV_OS_EINVAL;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    TickType_t ticks = (timeout == SV_OS_WAIT_FOREVER)
                       ? portMAX_DELAY
                       : (TickType_t)timeout;
    BaseType_t ret = xSemaphoreTake((SemaphoreHandle_t)mutex.handle, ticks);
    return (ret == pdPASS) ? SV_OS_OK : SV_OS_ETIMEOUT;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_int32_t ticks;
    if (timeout == SV_OS_WAIT_FOREVER) {
        ticks = RT_WAITING_FOREVER;
    } else {
        ticks = (rt_int32_t)timeout;
    }
    rt_err_t ret = rt_mutex_take((rt_mutex_t)mutex.handle, ticks);
    if (ret == RT_EOK)      return SV_OS_OK;
    if (ret == -RT_ETIMEOUT) return SV_OS_ETIMEOUT;
    return SV_OS_ERROR;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        ULONG wait = TX_WAIT_FOREVER;
        if (timeout != SV_OS_WAIT_FOREVER) {
            wait = (ULONG)timeout;
        }
        UINT ret = tx_mutex_get((TX_MUTEX *)mutex.handle, wait);
        if (ret == TX_SUCCESS)          return SV_OS_OK;
        if (ret == TX_NOT_AVAILABLE)    return SV_OS_ETIMEOUT;
        return SV_OS_ERROR;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)mutex; (void)timeout;
    return SV_OS_ENOSYS;
#endif
}

/**
 * @brief 释放互斥锁
 * @param[in] mutex 互斥锁句柄
 * @return SV_OS_OK 成功; SV_OS_EINVAL 句柄为空; SV_OS_ENOSYS 裸机后端不支持
 * @warning 必须由持有该锁的线程释放, 否则行为未定义
 */
sv_err_t sv_mutex_release(sv_mutex_t mutex)
{
    if (mutex.handle == SV_OS_NULL) return SV_OS_EINVAL;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    BaseType_t ret = xSemaphoreGive((SemaphoreHandle_t)mutex.handle);
    return (ret == pdPASS) ? SV_OS_OK : SV_OS_ERROR;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_err_t ret = rt_mutex_release((rt_mutex_t)mutex.handle);
    return (ret == RT_EOK) ? SV_OS_OK : SV_OS_ERROR;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        UINT ret = tx_mutex_put((TX_MUTEX *)mutex.handle);
        return (ret == TX_SUCCESS) ? SV_OS_OK : SV_OS_ERROR;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)mutex;
    return SV_OS_ENOSYS;
#endif
}

/**
 * @brief 删除互斥锁并回收资源
 * @param[in] mutex 互斥锁句柄
 * @return SV_OS_OK 成功; SV_OS_EINVAL 句柄为空; SV_OS_ENOSYS 裸机后端不支持
 * @warning 删除时若有线程正阻塞等待该锁, 行为由各 RTOS 决定
 */
sv_err_t sv_mutex_delete(sv_mutex_t mutex)
{
    if (mutex.handle == SV_OS_NULL) return SV_OS_EINVAL;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    vSemaphoreDelete((SemaphoreHandle_t)mutex.handle);
    return SV_OS_OK;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_err_t ret = rt_mutex_delete((rt_mutex_t)mutex.handle);
    return (ret == RT_EOK) ? SV_OS_OK : SV_OS_ERROR;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        TX_MUTEX *mx = (TX_MUTEX *)mutex.handle;
        UINT ret = tx_mutex_delete(mx);
        sv_free(mx);
        return (ret == TX_SUCCESS) ? SV_OS_OK : SV_OS_ERROR;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)mutex;
    return SV_OS_ENOSYS;
#endif
}

/* -------------------------------------------------------------------------
 * 信号量（Semaphore）
 * ------------------------------------------------------------------------- */

/**
 * @brief 创建计数信号量
 * @param[in] cfg 信号量配置 (名称/初始计数值)
 * @return 信号量句柄; 创建失败或参数非法时返回 { SV_OS_NULL }
 * @note FreeRTOS 后端最大计数值固定为 0xFFFF; ThreadX 后端会 malloc 控制块。
 *       裸机后端不支持, 始终返回空句柄。
 */
sv_sem_t sv_sem_create(const sv_sem_cfg_t *cfg)
{
    sv_sem_t s = { SV_OS_NULL };

    if (cfg == SV_OS_NULL) return s;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    SemaphoreHandle_t h = xSemaphoreCreateCounting(
        (UBaseType_t)0xFFFF, (UBaseType_t)cfg->initial_count);
    if (h != NULL) {
        s.handle = (void *)h;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_sem_t h = rt_sem_create(cfg->name,
                               (rt_uint32_t)cfg->initial_count,
                               RT_IPC_FLAG_FIFO);
    if (h != RT_NULL) {
        s.handle = (void *)h;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        TX_SEMAPHORE *sx = (TX_SEMAPHORE *)sv_malloc(sizeof(TX_SEMAPHORE));
        if (sx == SV_OS_NULL) return s;

        UINT ret = tx_semaphore_create(sx, (CHAR *)cfg->name,
                                       (ULONG)cfg->initial_count);
        if (ret == TX_SUCCESS) {
            s.handle = (void *)sx;
        } else {
            sv_free(sx);
        }
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)cfg;
#endif

    return s;
}

/**
 * @brief 创建二值信号量(初始计数值为 0)
 * @param[in] name 信号量名称, 用于调试
 * @return 信号量句柄; 创建失败时返回 { SV_OS_NULL }
 * @note 内部以 initial_count = 0 调用 sv_sem_create() 实现
 */
sv_sem_t sv_sem_create_binary(const char *name)
{
    sv_sem_cfg_t cfg = {
        .name          = name,
        .initial_count = 0,
    };
    return sv_sem_create(&cfg);
}

/**
 * @brief 获取信号量(永久等待)
 * @param[in] sem 信号量句柄
 * @return SV_OS_OK 成功; SV_OS_ENOSYS 裸机后端不支持
 * @note 等价于 sv_sem_take_timeout(sem, SV_OS_WAIT_FOREVER)
 * @warning 不可在中断上下文中调用; 中断场景请使用信号量 + 任务配合的方式
 */
sv_err_t sv_sem_take(sv_sem_t sem)
{
#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)sem;
    return SV_OS_ENOSYS;
#else
    return sv_sem_take_timeout(sem, SV_OS_WAIT_FOREVER);
#endif
}

/**
 * @brief 获取信号量(可指定超时)
 * @param[in] sem     信号量句柄
 * @param[in] timeout 超时时间(tick/ms): SV_OS_WAIT_FOREVER 一直等待, 其它为具体超时值
 * @return SV_OS_OK 成功; SV_OS_ETIMEOUT 超时; SV_OS_EINVAL 句柄为空;
 *         SV_OS_ENOSYS 裸机后端不支持
 */
sv_err_t sv_sem_take_timeout(sv_sem_t sem, sv_tick_t timeout)
{
    if (sem.handle == SV_OS_NULL) return SV_OS_EINVAL;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    TickType_t ticks = (timeout == SV_OS_WAIT_FOREVER)
                       ? portMAX_DELAY
                       : (TickType_t)timeout;
    BaseType_t ret = xSemaphoreTake((SemaphoreHandle_t)sem.handle, ticks);
    return (ret == pdPASS) ? SV_OS_OK : SV_OS_ETIMEOUT;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_int32_t ticks;
    if (timeout == SV_OS_WAIT_FOREVER) {
        ticks = RT_WAITING_FOREVER;
    } else {
        ticks = (rt_int32_t)timeout;
    }
    rt_err_t ret = rt_sem_take((rt_sem_t)sem.handle, ticks);
    if (ret == RT_EOK)      return SV_OS_OK;
    if (ret == -RT_ETIMEOUT) return SV_OS_ETIMEOUT;
    return SV_OS_ERROR;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        ULONG wait = TX_WAIT_FOREVER;
        if (timeout != SV_OS_WAIT_FOREVER) {
            wait = (ULONG)timeout;
        }
        UINT ret = tx_semaphore_get((TX_SEMAPHORE *)sem.handle, wait);
        if (ret == TX_SUCCESS)          return SV_OS_OK;
        if (ret == TX_NO_INSTANCE)      return SV_OS_ETIMEOUT;
        return SV_OS_ERROR;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)sem; (void)timeout;
    return SV_OS_ENOSYS;
#endif
}

/**
 * @brief 释放信号量(计数值加一), 用于任务上下文
 * @param[in] sem 信号量句柄
 * @return SV_OS_OK 成功; SV_OS_EINVAL 句柄为空; SV_OS_ENOSYS 裸机后端不支持
 * @warning 不可在中断中调用, 中断中请使用 sv_sem_release_from_isr()
 */
sv_err_t sv_sem_release(sv_sem_t sem)
{
    if (sem.handle == SV_OS_NULL) return SV_OS_EINVAL;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    BaseType_t ret = xSemaphoreGive((SemaphoreHandle_t)sem.handle);
    return (ret == pdPASS) ? SV_OS_OK : SV_OS_ERROR;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_err_t ret = rt_sem_release((rt_sem_t)sem.handle);
    return (ret == RT_EOK) ? SV_OS_OK : SV_OS_ERROR;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        UINT ret = tx_semaphore_put((TX_SEMAPHORE *)sem.handle);
        return (ret == TX_SUCCESS) ? SV_OS_OK : SV_OS_ERROR;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)sem;
    return SV_OS_ENOSYS;
#endif
}

/**
 * @brief 在中断上下文中释放信号量
 * @param[in] sem 信号量句柄
 * @return SV_OS_OK 成功; SV_OS_EINVAL 句柄为空; SV_OS_ENOSYS 裸机后端不支持
 * @note FreeRTOS 后端会处理 xHigherPriorityTaskWoken 并触发 portYIELD_FROM_ISR;
 *       RT-Thread 与 ThreadX 后端直接复用普通释放接口
 * @warning 仅可在中断服务函数中调用, 任务上下文中请使用 sv_sem_release()
 */
sv_err_t sv_sem_release_from_isr(sv_sem_t sem)
{
    if (sem.handle == SV_OS_NULL) return SV_OS_EINVAL;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        (void)xSemaphoreGiveFromISR((SemaphoreHandle_t)sem.handle, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
    return SV_OS_OK;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    {
        rt_err_t ret = rt_sem_release((rt_sem_t)sem.handle);
        return (ret == RT_EOK) ? SV_OS_OK : SV_OS_ERROR;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        UINT ret = tx_semaphore_put((TX_SEMAPHORE *)sem.handle);
        return (ret == TX_SUCCESS) ? SV_OS_OK : SV_OS_ERROR;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)sem;
    return SV_OS_ENOSYS;
#endif
}

/**
 * @brief 删除信号量并回收资源
 * @param[in] sem 信号量句柄
 * @return SV_OS_OK 成功; SV_OS_EINVAL 句柄为空; SV_OS_ENOSYS 裸机后端不支持
 * @warning 删除时若有线程正阻塞等待该信号量, 行为由各 RTOS 决定
 */
sv_err_t sv_sem_delete(sv_sem_t sem)
{
    if (sem.handle == SV_OS_NULL) return SV_OS_EINVAL;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    vSemaphoreDelete((SemaphoreHandle_t)sem.handle);
    return SV_OS_OK;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_err_t ret = rt_sem_delete((rt_sem_t)sem.handle);
    return (ret == RT_EOK) ? SV_OS_OK : SV_OS_ERROR;

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    {
        TX_SEMAPHORE *sx = (TX_SEMAPHORE *)sem.handle;
        UINT ret = tx_semaphore_delete(sx);
        sv_free(sx);
        return (ret == TX_SUCCESS) ? SV_OS_OK : SV_OS_ERROR;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    (void)sem;
    return SV_OS_ENOSYS;
#endif
}

/* -------------------------------------------------------------------------
 * 内存管理
 * ------------------------------------------------------------------------- */

/**
 * @brief 动态分配内存
 * @param[in] size 待分配字节数
 * @return 内存首地址; 分配失败返回 SV_OS_NULL
 * @note FreeRTOS 走 pvPortMalloc; RT-Thread 走 rt_malloc; 裸机走标准库 malloc。
 *       ThreadX 后端使用 32KB 全局字节池, 首次调用时懒初始化(带临界区保护)。
 * @warning 不可在中断中调用; 必须与 sv_free() 配对使用, 否则内存泄漏
 */
void *sv_malloc(sv_uint32_t size)
{
#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    return pvPortMalloc((size_t)size);

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    return rt_malloc((rt_size_t)size);

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    /* 懒初始化全局字节池 */
    if (!sv_os_byte_pool_initialized) {
        sv_os_enter_critical();
        if (!sv_os_byte_pool_initialized) {
            tx_byte_pool_create(&sv_os_byte_pool,
                                (CHAR *)"sv_os_pool",
                                sv_os_byte_pool_mem,
                                SV_OS_THREADX_POOL_SIZE);
            sv_os_byte_pool_initialized = 1;
        }
        sv_os_exit_critical();
    }
    {
        void *ptr = SV_OS_NULL;
        UINT ret = tx_byte_allocate(&sv_os_byte_pool, &ptr, (ULONG)size, TX_NO_WAIT);
        return (ret == TX_SUCCESS) ? ptr : SV_OS_NULL;
    }

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    return malloc((size_t)size);
#endif
}

/**
 * @brief 释放由 sv_malloc() / sv_calloc() 分配的内存
 * @param[in] ptr 待释放的内存首地址
 * @note 传入 SV_OS_NULL 时直接返回, 安全无副作用
 * @warning 不可重复释放; 不可释放非 sv_malloc 系列返回的指针
 */
void sv_free(void *ptr)
{
    if (ptr == SV_OS_NULL) return;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    vPortFree(ptr);

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_free(ptr);

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    tx_byte_release(ptr);

#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    free(ptr);
#endif
}

/**
 * @brief 分配元素数组并清零
 * @param[in] count 元素个数
 * @param[in] size  单个元素字节数
 * @return 内存首地址; 分配失败返回 SV_OS_NULL
 * @note 内部为 sv_malloc(count * size) + memset(0)
 * @warning count * size 可能发生 32 位整型溢出, 调用方需自行确保乘积合法
 */
void *sv_calloc(sv_uint32_t count, sv_uint32_t size)
{
    sv_uint32_t total = count * size;
    void *ptr = sv_malloc(total);
    if (ptr != SV_OS_NULL) {
        memset(ptr, 0, (size_t)total);
    }
    return ptr;
}

/* -------------------------------------------------------------------------
 * 临界区
 * ------------------------------------------------------------------------- */

/**
 * @brief 进入临界区(关闭任务调度 / 关中断)
 * @note FreeRTOS 走 taskENTER_CRITICAL; RT-Thread 走 rt_enter_critical;
 *       ThreadX 走 TX_DISABLE; 裸机为单线程, 空实现。
 *       支持嵌套调用, RT-Thread 内部有嵌套计数。
 * @warning 临界区内不可调用任何可能阻塞的 OS 接口(延时/取信号量/收发队列);
 *          临界区应尽可能短, 否则影响系统实时性
 * @warning 必须与 sv_os_exit_critical() 严格配对
 */
void sv_os_enter_critical(void)
{
#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    taskENTER_CRITICAL();
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_enter_critical();
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    TX_DISABLE
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    /* 裸机单线程，无需临界区保护 */
#endif
}

/**
 * @brief 退出临界区(恢复任务调度 / 开中断)
 * @note 必须与 sv_os_enter_critical() 配对调用, 嵌套时需按相反顺序逐层退出
 */
void sv_os_exit_critical(void)
{
#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_FREERTOS
    taskEXIT_CRITICAL();
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
    rt_exit_critical();
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
    TX_RESTORE
#elif SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    /* 裸机单线程，无需临界区保护 */
#endif
}

/* =========================================================================
 * 第二部分：协程任务框架（保留原有实现）
 * ========================================================================= */

#define TASK_MAX         128

#define OS_VERSION_H     1
#define OS_VERSION_M     0
#define OS_VERSION_L     0

#define TASK_ON          1
#define TASK_OFF         0
#define TASK_ENABLE      1
#define TASK_DISABLE     0
#define TASK_FREEZE      2

struct Os_Task
{
    unsigned char       TaskRunEn;
    unsigned char       isRun;
    unsigned long int   Timer;
    unsigned long int   Timeout;
    void              (*exec)(void);
};

static unsigned char      ucTotalTaskID = 0;
static struct Os_Task     appTaskList[TASK_MAX];
static unsigned long int  ulTaskWorkTime = 0;

/**
 * @brief 空任务函数, 作为未注册槽位的占位入口
 * @note 初始化与删除任务时填入, 避免主循环调用到野指针
 */
static void sv_os_task_null(void)
{
}

/* -------------------------------------------------------------------------
 * 协程框架初始化
 * ------------------------------------------------------------------------- */

/**
 * @brief 初始化协程任务框架
 * @note 将所有任务槽位清空为禁用状态, 入口指向 sv_os_task_null, 并复位 tick 与任务计数
 * @warning 必须在 sv_os_task_add() 之前调用, 且只能调用一次
 */
void sv_os_init(void)
{
    unsigned char i = 0;
    for (i = 0; i < TASK_MAX; i++) {
        appTaskList[i].isRun     = TASK_OFF;
        appTaskList[i].exec      = sv_os_task_null;
        appTaskList[i].TaskRunEn = TASK_DISABLE;
    }
    ucTotalTaskID = 0;
    ulTaskWorkTime = 0;
}

/* -------------------------------------------------------------------------
 * 添加协程任务
 * ------------------------------------------------------------------------- */
/**
 * @brief 注册一个协程任务
 * @param[in] ucTaskID 任务槽位 ID, 取值 [0, TASK_MAX)
 * @param[in] uiPeriod 执行周期(ms), 每次触发后重新装载该值
 * @param[in] uiDelay  首次执行的延迟(ms), 用于错开多个任务的触发时刻
 * @param[in] p        任务函数指针
 * @return 1 槽位合法(不代表注册成功); 0 槽位越界
 * @note 仅当该槽位当前为 TASK_DISABLE 时才会真正登记并递增任务计数;
 *       若槽位已被占用, 不会覆盖原任务但仍返回 1
 * @warning 任务函数内部不可阻塞, 必须尽快返回, 否则会拖慢整个协程调度
 */
unsigned char sv_os_task_add(unsigned char  ucTaskID,
                             unsigned int   uiPeriod,
                             unsigned int   uiDelay,
                             voidFunPtr     p)
{
    unsigned char ucRtn = 0;

    if (ucTaskID < TASK_MAX) {
        if (appTaskList[ucTaskID].TaskRunEn == TASK_DISABLE) {
            ucTotalTaskID++;
            appTaskList[ucTaskID].isRun     = TASK_OFF;
            appTaskList[ucTaskID].exec      = p;
            appTaskList[ucTaskID].Timer     = uiDelay;
            appTaskList[ucTaskID].Timeout   = uiPeriod;
            appTaskList[ucTaskID].TaskRunEn = TASK_ENABLE;
        }
        ucRtn = 1;
    }
    return ucRtn;
}

/* -------------------------------------------------------------------------
 * 删除协程任务
 * ------------------------------------------------------------------------- */
/**
 * @brief 删除协程任务, 释放其槽位
 * @param[in] ucTaskID 任务槽位 ID
 * @return 1 槽位合法(不代表删除成功); 0 槽位越界
 * @note 仅当该槽位为 TASK_ENABLE 时才会递减任务计数并置为禁用;
 *       若槽位本就空闲, 仍返回 1
 */
unsigned char sv_os_task_delete(unsigned char ucTaskID)
{
    unsigned char ucRtn = 0;

    if (ucTaskID < TASK_MAX) {
        if (appTaskList[ucTaskID].TaskRunEn == TASK_ENABLE) {
            ucTotalTaskID--;
            appTaskList[ucTaskID].TaskRunEn = TASK_DISABLE;
            appTaskList[ucTaskID].isRun     = TASK_OFF;
            appTaskList[ucTaskID].exec      = sv_os_task_null;
            appTaskList[ucTaskID].Timer     = appTaskList[ucTaskID].Timeout;
        }
        ucRtn = 1;
    }
    return ucRtn;
}

/* -------------------------------------------------------------------------
 * 暂停协程任务
 * ------------------------------------------------------------------------- */
/**
 * @brief 暂停协程任务(置为禁用, 不再被调度)
 * @param[in] ucTaskID 任务槽位 ID
 * @return 1 成功; 0 槽位越界
 * @note 与 sv_os_task_resume() 配合; 暂停期间任务的计时器仍在 sv_os_tick_update()
 *       中递减, 但到点不会被标记执行
 * @warning 暂停后任务计数 ucTotalTaskID 会减少, 恢复时再增加
 */
unsigned char sv_os_task_suspend(unsigned char ucTaskID)
{
    if (ucTaskID < TASK_MAX) {
        appTaskList[ucTaskID].TaskRunEn = TASK_DISABLE;
        return 1;
    }
    return 0;
}

/* -------------------------------------------------------------------------
 * 恢复协程任务
 * ------------------------------------------------------------------------- */
/**
 * @brief 恢复被暂停的协程任务
 * @param[in] ucTaskID 任务槽位 ID
 * @return 1 槽位合法(不代表恢复成功); 0 槽位越界
 * @note 仅当槽位当前为 TASK_DISABLE 时才置为 TASK_ENABLE 并递增任务计数;
 *       若任务已在运行, 不会重复计数
 */
unsigned char sv_os_task_resume(unsigned char ucTaskID)
{
    unsigned char ucRtn = 0;

    if (ucTaskID < TASK_MAX) {
        if (appTaskList[ucTaskID].TaskRunEn == TASK_DISABLE) {
            appTaskList[ucTaskID].TaskRunEn = TASK_ENABLE;
            ucTotalTaskID++;
        }
        ucRtn = 1;
    }
    return ucRtn;
}

/* -------------------------------------------------------------------------
 * 获取任务数量
 * ------------------------------------------------------------------------- */
/**
 * @brief 获取当前已注册的协程任务数量
 * @return 处于启用状态的任务个数
 */
unsigned long int sv_os_task_get_tasknum(void)
{
    return (unsigned long int)ucTotalTaskID;
}

/* -------------------------------------------------------------------------
 * Tick 相关
 * ------------------------------------------------------------------------- */
/**
 * @brief 获取协程框架的 tick 计数
 * @return 自初始化(或上次清零)以来经过的 tick 数, 1 tick = 1 ms
 * @note 该计数器与 RTOS 系统 tick 是两套, 不可与 rt_tick_get() 等混用。
 *       由 ulTaskWorkTime 维护, 在 sv_os_tick_update() 中自增
 */
unsigned long int sv_os_get_tick(void)
{
    return ulTaskWorkTime;
}

/**
 * @brief 将 tick 计数清零
 * @note 清零后所有基于 sv_os_get_tickdiff() 的超时判断都会失效,
 *       请谨慎调用; 通常与系统重启或重新计时配合使用
 */
void sv_os_clear_tick(void)
{
    ulTaskWorkTime = 0;
}

/**
 * @brief 计算两个 tick 值之间经过的时间, 支持 32 位计数器回绕
 * @param[in] new_tick 较新的 tick 值(通常为当前 sv_os_get_tick())
 * @param[in] old_tick 较早的 tick 值
 * @return 经过的 tick 数(毫秒)
 * @note ulTaskWorkTime 为 32 位无符号, 约 49.7 天从 0xFFFFFFFF 回绕到 0。
 *       new_tick >= old_tick 直接相减(相等时返回 0);
 *       仅 new_tick < old_tick 时按回绕处理, 差值 = 2^32 - old + new
 */
unsigned long int sv_os_get_tickdiff(unsigned long int new_tick,
                                     unsigned long int old_tick)
{
    unsigned long int ulDiff = 0;

    if (new_tick >= old_tick) {
        ulDiff = new_tick - old_tick;      /* 同一 tick 正确返回 0 */
    } else {
        /* 回绕: 0xFFFFFFFF -> 0, 跨度需 +1 才算真实经过的 tick 数 */
        ulDiff = (0xFFFFFFFFu - old_tick) + new_tick + 1u;
    }
    return ulDiff;
}

/* -------------------------------------------------------------------------
 * 冻结 / 解冻
 * ------------------------------------------------------------------------- */
/**
 * @brief 冻结全部协程任务(批量暂停)
 * @note 仅把状态为 TASK_ENABLE 的槽位置为 TASK_FREEZE, 保留"曾被启用"的标记,
 *       以便 sv_os_unfreeze() 精确恢复。不影响任务计数 ucTotalTaskID
 * @warning 与 sv_os_unfreeze() 配对使用
 */
void sv_os_freeze(void)
{
    unsigned char i = 0;
    for (i = 0; i < TASK_MAX; i++) {
        if (appTaskList[i].TaskRunEn == TASK_ENABLE) {
            appTaskList[i].TaskRunEn = TASK_FREEZE;
        }
    }
}

/**
 * @brief 解冻全部协程任务(恢复被 sv_os_freeze() 冻结的任务)
 * @note 仅恢复状态为 TASK_FREEZE 的槽位, 不会误启用原本就处于 TASK_DISABLE 的任务
 */
void sv_os_unfreeze(void)
{
    unsigned char i = 0;
    for (i = 0; i < TASK_MAX; i++) {
        if (appTaskList[i].TaskRunEn == TASK_FREEZE) {
            appTaskList[i].TaskRunEn = TASK_ENABLE;
        }
    }
}

/* -------------------------------------------------------------------------
 * Tick 更新（在定时器中断中调用）
 * ------------------------------------------------------------------------- */
/**
 * @brief tick 心跳更新, 驱动协程任务计时
 * @note 由 1ms 硬件定时器中断调用(裸机/RTOS 中断上下文);
 *       RTOS 无独立定时器时由 sv_os_run() 主循环每轮调用一次。
 *       内部完成两件事: 自增全局 tick; 遍历所有启用任务, 计时器到点则标记待执行
 * @warning 运行在中断上下文, 函数内部不可调用任何阻塞接口或打印日志
 */
void sv_os_tick_update(void)
{
    unsigned char i = 0;
    ulTaskWorkTime++;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    /* 裸机系统 tick 同样由 ISR 驱动 */
    sv_baremetal_tick++;
#endif

    for (i = 0; i < TASK_MAX; i++) {
        if (appTaskList[i].TaskRunEn == TASK_ENABLE) {
            if (appTaskList[i].Timer > 0u) {
                appTaskList[i].Timer--;
            }

            if (appTaskList[i].Timer == 0) {
                if (appTaskList[i].isRun == TASK_OFF) {
                    appTaskList[i].Timer = appTaskList[i].Timeout;
                    appTaskList[i].isRun = TASK_ON;
                }
            }
        }
    }
}

/* -------------------------------------------------------------------------
 * 协程框架主循环
 * ------------------------------------------------------------------------- */
/**
 * @brief 协程框架主循环(不会返回)
 * @note 裸机后端: 纯轮询, 不断扫描任务表执行到期任务, tick 由 1ms ISR 驱动。
 *       RTOS 后端: 每轮先调用 sv_os_tick_update() 推进 tick, 再执行到期任务,
 *       最后 sv_os_delay_ms(1) 延时让出 CPU, 因此本循环周期为 1ms。
 *       两种后端下任务执行时机均由 isRun 标志触发一次后立即清零
 * @warning 本函数为死循环, 永不返回; 调用点之后的代码不会被执行
 * @warning 任务函数内不可阻塞, 否则会导致整个协程调度停摆
 */
void sv_os_run(void)
{
    unsigned char i = 0;

#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL
    /*
     * 裸机版本：纯轮询循环
     * tick 由硬件 1ms ISR 中的 sv_os_tick_update() 驱动，
     * 本循环只负责调度协程任务，不更新 tick，不调用 delay。
     */
    while (1) {
        for (i = 0; i < TASK_MAX; i++) {
            if (appTaskList[i].TaskRunEn == TASK_ENABLE) {
                if (TASK_ON == appTaskList[i].isRun) {
                    appTaskList[i].exec();
                    appTaskList[i].isRun = TASK_OFF;
                }
            }
        }
    }
#else
    /* RTOS 版本：tick 更新 + 任务调度 + 延时让出 CPU */
    while (1) {
        sv_os_tick_update();

        for (i = 0; i < TASK_MAX; i++) {
            if (appTaskList[i].TaskRunEn == TASK_ENABLE) {
                if (TASK_ON == appTaskList[i].isRun) {
                    appTaskList[i].exec();
                    appTaskList[i].isRun = TASK_OFF;
                }
            }
        }

        sv_os_delay_ms(1);   /* 原 rt_thread_mdelay(1) 替换为抽象层 */
    }
#endif
}

/* -------------------------------------------------------------------------
 * 版本号
 * ------------------------------------------------------------------------- */
/**
 * @brief 获取 OSAL 组件版本号
 * @return 版本号, 高字节为 OS_VERSION_H, 中间为 OS_VERSION_M, 低字节为 OS_VERSION_L
 *         例如 1.0.0 返回 0x010000
 */
unsigned long int sv_os_version(void)
{
    unsigned long int ul = 0;
    ul  = OS_VERSION_L;
    ul <<= 8;
    ul  += OS_VERSION_M;
    ul <<= 8;
    ul  += OS_VERSION_H;
    return ul;
}
