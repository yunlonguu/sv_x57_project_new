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

sv_err_t sv_queue_send(sv_queue_t queue, const void *msg, sv_uint32_t msg_size)
{
#if defined(SV_OS_BACKEND_BAREMETAL)
    (void)queue; (void)msg; (void)msg_size;
    return SV_OS_ENOSYS;
#else
    return sv_queue_send_wait(queue, msg, msg_size, SV_OS_NO_WAIT);
#endif
}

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

sv_err_t sv_queue_recv(sv_queue_t queue, void *buf, sv_uint32_t buf_size)
{
#if defined(SV_OS_BACKEND_BAREMETAL)
    (void)queue; (void)buf; (void)buf_size;
    return SV_OS_ENOSYS;
#else
    return sv_queue_recv_wait(queue, buf, buf_size, SV_OS_NO_WAIT);
#endif
}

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

sv_err_t sv_mutex_take(sv_mutex_t mutex)
{
#if defined(SV_OS_BACKEND_BAREMETAL)
    (void)mutex;
    return SV_OS_ENOSYS;
#else
    return sv_mutex_take_timeout(mutex, SV_OS_WAIT_FOREVER);
#endif
}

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

sv_sem_t sv_sem_create_binary(const char *name)
{
    sv_sem_cfg_t cfg = {
        .name          = name,
        .initial_count = 0,
    };
    return sv_sem_create(&cfg);
}

sv_err_t sv_sem_take(sv_sem_t sem)
{
#if defined(SV_OS_BACKEND_BAREMETAL)
    (void)sem;
    return SV_OS_ENOSYS;
#else
    return sv_sem_take_timeout(sem, SV_OS_WAIT_FOREVER);
#endif
}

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

static void sv_os_task_null(void)
{
}

/* -------------------------------------------------------------------------
 * 协程框架初始化
 * ------------------------------------------------------------------------- */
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
unsigned long int sv_os_task_get_tasknum(void)
{
    return (unsigned long int)ucTotalTaskID;
}

/* -------------------------------------------------------------------------
 * Tick 相关
 * ------------------------------------------------------------------------- */
unsigned long int sv_os_get_tick(void)
{
    return ulTaskWorkTime;
}

void sv_os_clear_tick(void)
{
    ulTaskWorkTime = 0;
}

unsigned long int sv_os_get_tickdiff(unsigned long int new_tick,
                                     unsigned long int old_tick)
{
    unsigned long int ulDiff = 0;

    if (new_tick > old_tick) {
        ulDiff = new_tick - old_tick;
    } else {
        ulDiff = 0xFFFFFFFFu - old_tick;
        ulDiff += new_tick;
    }
    return ulDiff;
}

/* -------------------------------------------------------------------------
 * 冻结 / 解冻
 * ------------------------------------------------------------------------- */
void sv_os_freeze(void)
{
    unsigned char i = 0;
    for (i = 0; i < TASK_MAX; i++) {
        if (appTaskList[i].TaskRunEn == TASK_ENABLE) {
            appTaskList[i].TaskRunEn = TASK_FREEZE;
        }
    }
}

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
