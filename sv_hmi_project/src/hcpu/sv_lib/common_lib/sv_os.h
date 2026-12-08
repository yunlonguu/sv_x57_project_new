/**
 * @file    sv_os.h
 * @brief   操作系统抽象层 (OSAL) — 统一封装 RT-Thread / FreeRTOS
 *
 * 设计原则：
 *   1. 本头文件不包含任何 RTOS 原生头文件（FreeRTOS.h、rtthread.h、task.h 等）
 *   2. 所有句柄类型均以 struct { void *handle; } 包装，对外完全不透明
 *   3. 所有 API 参数和返回值使用 sv_ 前缀自定义类型
 *   4. sv_os.c 内部通过条件编译选择底层 RTOS 后端
 */

#ifndef _SV_OS_H_
#define _SV_OS_H_

#include "common_typedefs.h"
#include "sv_bsp_common_cfg.h"

/* =========================================================================
 * 编译单元标记：sv_os.c 中定义此宏，头文件中据此决定 EXTERN 语义
 * ========================================================================= */
#ifdef _SV_OS_C_
  #define EXTERN_SV_OS
#else
  #define EXTERN_SV_OS extern
#endif

/* =========================================================================
 * 第一部分：不透明句柄类型（sizeof == sizeof(void*)）
 *           裸机系统不需要 RTOS 句柄类型
 * ========================================================================= */

#if SV_BOARD_OS_TYPE != SV_OS_BACKEND_BAREMETAL

/** 线程句柄 */
typedef struct { void *handle; } sv_thread_t;

/** 消息队列句柄 */
typedef struct { void *handle; } sv_queue_t;

/** 互斥锁句柄 */
typedef struct { void *handle; } sv_mutex_t;

/** 信号量句柄（计数 / 二值） */
typedef struct { void *handle; } sv_sem_t;

/** 软件定时器句柄 */
typedef struct { void *handle; } sv_timer_t;

#endif /* !SV_OS_BACKEND_BAREMETAL */

/* =========================================================================
 * 第二部分：通用返回值与常量
 * ========================================================================= */

#define SV_OS_OK          0     /**< 操作成功 */
#define SV_OS_ERROR      (-1)   /**< 通用错误 */
#define SV_OS_ETIMEOUT   (-2)   /**< 等待超时 */
#define SV_OS_EFULL      (-3)   /**< 队列/信号量已满 */
#define SV_OS_EEMPTY     (-4)   /**< 队列/信号量已空 */
#define SV_OS_ENOMEM     (-5)   /**< 内存不足 */
#define SV_OS_EINVAL     (-6)   /**< 参数非法 */
#define SV_OS_ENOSYS     (-7)   /**< 裸机后端不支持的操作 */

#define SV_OS_NULL           ((void *)0)    /**< 空句柄值 */

/* RTOS 超时常量 — 裸机不需要 */
#if SV_BOARD_OS_TYPE != SV_OS_BACKEND_BAREMETAL
#define SV_OS_WAIT_FOREVER   0xFFFFFFFFu   /**< 永久阻塞等待 */
#define SV_OS_NO_WAIT        0             /**< 非阻塞（立即返回） */
#endif

/* =========================================================================
 * 第三部分：RTOS 原语抽象 API（裸机系统下全部屏蔽）
 * ========================================================================= */

/* -------------------------------------------------------------------------
 * 3.1  系统基础
 * ------------------------------------------------------------------------- */

/** 获取系统 tick 计数（毫秒） */
sv_tick_t sv_os_get_tick_ms(void);

/** 毫秒级延时 */
void sv_os_delay_ms(sv_tick_t ms);

/** 微秒级忙等待延时（仅用于极短时间，不引发调度） */
void sv_os_delay_us(sv_tick_t us);

#if SV_BOARD_OS_TYPE != SV_OS_BACKEND_BAREMETAL

/* ================================================================
 * OSAL 功能扩展开关（按需开启/关闭）
 * 新增功能只需在此添加宏，无需修改函数接口
 * ================================================================ */

/* --- ThreadX 后端自动开启的功能 --- */
#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_THREADX
  #define SV_OS_CFG_THREAD_PREALLOC_STACK   /**< ThreadX 要求预分配线程栈 */
  #define SV_OS_CFG_QUEUE_PREALLOC_BUF      /**< ThreadX 要求预分配队列缓冲区 */
  #define SV_OS_CFG_MUTEX_INHERIT           /**< ThreadX 支持优先级继承选择 */
#endif

/* --- 可选扩展功能（按需注释/取消注释）--- */
//#define SV_OS_CFG_THREAD_TIME_SLICE        /**< 线程时间片配置 */
//#define SV_OS_CFG_THREAD_AUTO_START        /**< 创建后自动启动 */
//#define SV_OS_CFG_THREAD_EXT_V1            /**< 预留扩展槽 V1 */
//#define SV_OS_CFG_QUEUE_EXT_V1             /**< 预留扩展槽 V1 */
//#define SV_OS_CFG_MUTEX_EXT_V1             /**< 预留扩展槽 V1 */
//#define SV_OS_CFG_SEM_EXT_V1               /**< 预留扩展槽 V1 */

/* =========================================================================
 * 3.1.5  可扩展配置结构体
 *
 * 设计原则：
 *   1. 每个 create 函数接受 const sv_xxx_cfg_t *cfg 单一参数
 *   2. 公共成员始终存在，保证跨后端兼容
 *   3. 扩展成员由 #ifdef 控制，可动态开启/屏蔽
 *   4. 新增功能仅需：① 定义 SV_OS_CFG_xxx 宏 ② 在 #ifdef 块添加成员
 *   5. 函数签名永不改变
 * ========================================================================= */

/** 线程入口函数类型 */
typedef void (*sv_thread_entry_t)(void *arg);

/** 线程配置结构体 */
typedef struct {
    const char          *name;           /**< 线程名称 */
    sv_thread_entry_t    entry;          /**< 线程入口函数 */
    void                *arg;            /**< 入口参数 */
    sv_uint32_t          stack_size;     /**< 栈大小（字节） */
    sv_uint8_t           priority;       /**< 优先级 */
    sv_uint8_t           _pad[3];        /**< 对齐填充 */

#ifdef SV_OS_CFG_THREAD_PREALLOC_STACK
    void                *stack_buf;      /**< 预分配栈内存地址 */
    sv_uint32_t          stack_align;    /**< 栈对齐要求 */
#endif

#ifdef SV_OS_CFG_THREAD_TIME_SLICE
    sv_uint32_t          time_slice;     /**< 时间片（tick 数） */
#endif

#ifdef SV_OS_CFG_THREAD_AUTO_START
    sv_bool_t            auto_start;     /**< 创建后自动启动 */
#endif

#ifdef SV_OS_CFG_THREAD_EXT_V1
    void                *ext_v1_ptr;
    sv_uint32_t          ext_v1_data[4];
#endif
} sv_thread_cfg_t;

/** 消息队列配置结构体 */
typedef struct {
    const char          *name;           /**< 队列名称 */
    sv_uint32_t          msg_size;       /**< 每条消息字节数 */
    sv_uint32_t          max_msgs;       /**< 最大消息条数 */

#ifdef SV_OS_CFG_QUEUE_PREALLOC_BUF
    void                *queue_buf;      /**< 预分配队列缓冲区 */
#endif

#ifdef SV_OS_CFG_QUEUE_EXT_V1
    void                *ext_v1_ptr;
    sv_uint32_t          ext_v1_data[4];
#endif
} sv_queue_cfg_t;

/** 互斥锁配置结构体 */
typedef struct {
    const char          *name;           /**< 互斥锁名称 */

#ifdef SV_OS_CFG_MUTEX_INHERIT
    sv_bool_t            priority_inherit; /**< 是否启用优先级继承 */
#endif

#ifdef SV_OS_CFG_MUTEX_EXT_V1
    void                *ext_v1_ptr;
    sv_uint32_t          ext_v1_data[4];
#endif
} sv_mutex_cfg_t;

/** 信号量配置结构体 */
typedef struct {
    const char          *name;           /**< 信号量名称 */
    sv_uint32_t          initial_count;  /**< 初始计数值 */

#ifdef SV_OS_CFG_SEM_EXT_V1
    void                *ext_v1_ptr;
    sv_uint32_t          ext_v1_data[4];
#endif
} sv_sem_cfg_t;

/* -------------------------------------------------------------------------
 * 3.2  线程（Thread）
 * ------------------------------------------------------------------------- */

/** 创建线程（传入配置结构体指针，支持动态扩展） */
sv_thread_t sv_thread_create(const sv_thread_cfg_t *cfg);

/** 删除线程 */
sv_err_t sv_thread_delete(sv_thread_t thread);

/** 启动线程（RT-Thread 需要显式 startup，FreeRTOS 可在创建时启动） */
sv_err_t sv_thread_startup(sv_thread_t thread);

/** 挂起线程 */
sv_err_t sv_thread_suspend(sv_thread_t thread);

/** 恢复线程 */
sv_err_t sv_thread_resume(sv_thread_t thread);

/** 获取当前线程句柄 */
sv_thread_t sv_thread_self(void);

/* -------------------------------------------------------------------------
 * 3.3  消息队列（Message Queue）
 * ------------------------------------------------------------------------- */

/** 创建消息队列（传入配置结构体指针，支持动态扩展） */
sv_queue_t sv_queue_create(const sv_queue_cfg_t *cfg);

/** 发送消息（非阻塞） */
sv_err_t sv_queue_send(sv_queue_t queue, const void *msg, sv_uint32_t msg_size);

/** 发送消息（带超时） */
sv_err_t sv_queue_send_wait(sv_queue_t  queue,
                            const void *msg,
                            sv_uint32_t msg_size,
                            sv_tick_t   timeout);

/** 接收消息（非阻塞） */
sv_err_t sv_queue_recv(sv_queue_t queue, void *buf, sv_uint32_t buf_size);

/** 接收消息（带超时） */
sv_err_t sv_queue_recv_wait(sv_queue_t  queue,
                            void       *buf,
                            sv_uint32_t buf_size,
                            sv_tick_t   timeout);

/** 删除队列 */
sv_err_t sv_queue_delete(sv_queue_t queue);

/** 重置队列（清空所有待处理消息） */
sv_err_t sv_queue_reset(sv_queue_t queue);

/** 获取队列中当前消息数量 */
sv_uint32_t sv_queue_get_count(sv_queue_t queue);

/* -------------------------------------------------------------------------
 * 3.4  互斥锁（Mutex）
 * ------------------------------------------------------------------------- */

/** 创建互斥锁（传入配置结构体指针，支持动态扩展） */
sv_mutex_t sv_mutex_create(const sv_mutex_cfg_t *cfg);

/** 获取互斥锁（永久等待） */
sv_err_t sv_mutex_take(sv_mutex_t mutex);

/** 获取互斥锁（带超时） */
sv_err_t sv_mutex_take_timeout(sv_mutex_t mutex, sv_tick_t timeout);

/** 释放互斥锁 */
sv_err_t sv_mutex_release(sv_mutex_t mutex);

/** 删除互斥锁 */
sv_err_t sv_mutex_delete(sv_mutex_t mutex);

/* -------------------------------------------------------------------------
 * 3.5  信号量（Semaphore）
 * ------------------------------------------------------------------------- */

/** 创建计数信号量（传入配置结构体指针，支持动态扩展） */
sv_sem_t sv_sem_create(const sv_sem_cfg_t *cfg);

/** 创建二值信号量（初始值为 0） */
sv_sem_t sv_sem_create_binary(const char *name);

/** 获取信号量（永久等待） */
sv_err_t sv_sem_take(sv_sem_t sem);

/** 获取信号量（带超时） */
sv_err_t sv_sem_take_timeout(sv_sem_t sem, sv_tick_t timeout);

/** 释放信号量 */
sv_err_t sv_sem_release(sv_sem_t sem);

/** 释放信号量（ISR 安全版本，供中断服务程序调用）
 *  @note 实现内部按后端分支调用对应的 FromISR 接口：
 *        - FreeRTOS: xSemaphoreGiveFromISR + portYIELD_FROM_ISR
 *        - RT-Thread: rt_sem_release（中断上下文安全）
 *        - ThreadX:   tx_semaphore_put
 *  禁止在非 ISR 上下文中使用本接口（应使用 sv_sem_release）。
 */
sv_err_t sv_sem_release_from_isr(sv_sem_t sem);

/** 删除信号量 */
sv_err_t sv_sem_delete(sv_sem_t sem);

/* -------------------------------------------------------------------------
 * 3.7  临界区 / 中断保护
 * ------------------------------------------------------------------------- */

/** 进入临界区（关中断 / 挂起调度器） */
void sv_os_enter_critical(void);

/** 退出临界区（开中断 / 恢复调度器） */
void sv_os_exit_critical(void);

#endif /* !SV_OS_BACKEND_BAREMETAL */

/* -------------------------------------------------------------------------
 * 3.6  内存管理（裸机同样可用，转调 malloc/free）
 * ------------------------------------------------------------------------- */

/** 分配内存 */
void *sv_malloc(sv_uint32_t size);

/** 释放内存 */
void sv_free(void *ptr);

/** 分配并清零 */
void *sv_calloc(sv_uint32_t count, sv_uint32_t size);

/* =========================================================================
 * 第四部分：协程任务框架（兼容既有代码，保持不变）
 * ========================================================================= */

typedef void (*voidFunPtr)(void);

EXTERN_SV_OS void         sv_os_init(void);
EXTERN_SV_OS void         sv_os_run(void);
EXTERN_SV_OS void         sv_os_tick_update(void);
EXTERN_SV_OS unsigned char sv_os_task_add(unsigned char  ucTaskID,
                                          unsigned int   uiPeriod,
                                          unsigned int   uiDelay,
                                          voidFunPtr     p);
EXTERN_SV_OS unsigned char sv_os_task_delete(unsigned char ucTaskID);
EXTERN_SV_OS unsigned char sv_os_task_suspend(unsigned char ucTaskID);
EXTERN_SV_OS unsigned char sv_os_task_resume(unsigned char ucTaskID);
EXTERN_SV_OS void         sv_os_freeze(void);
EXTERN_SV_OS void         sv_os_unfreeze(void);
EXTERN_SV_OS unsigned long int sv_os_version(void);
EXTERN_SV_OS unsigned long int sv_os_get_tick(void);
EXTERN_SV_OS void             sv_os_clear_tick(void);
EXTERN_SV_OS unsigned long int sv_os_get_tickdiff(unsigned long int new_tick,
                                                  unsigned long int old_tick);
EXTERN_SV_OS unsigned long int sv_os_task_get_tasknum(void);

#endif /* _SV_OS_H_ */
