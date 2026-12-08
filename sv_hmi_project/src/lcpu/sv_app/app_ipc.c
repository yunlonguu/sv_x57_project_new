/**
  ******************************************************************************
  * @file   app_ipc.c
  * @brief  LCPU <-> HCPU IPC Queue 通信实现
  *
  * 工作原理:
  *   1. LCPU 初始化 IPC 队列 (qid=2, 与 HCPU 配对)
  *   2. HCPU 发数据 -> IPC ISR 触发 queue_rx_ind -> rt_mb_send -> ipc_rx_thread 读取
  *   3. LCPU 发数据 -> app_ipc_send -> ipc_queue_write -> 触发 HCPU 中断
  *
  * 架构:
  *   ┌──────────────┐  shared memory  ┌──────────────┐
  *   │    HCPU      │<===============>│    LCPU      │
  *   │  app_ipc.c   │    IPC Queue    │  app_ipc.c   │
  *   └──────────────┘                 └──────────────┘
  *
  ******************************************************************************
*/

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "app_ipc.h"
#include "ipc_queue.h"
#include <board.h>
#include <string.h>
#include <rtthread.h>
#include <rtdevice.h>
#include "sv_common_log.h"
/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** IPC 队列 ID，HCPU/LCPU 配对使用 */
#define IPC_TEST_QUEUE       (2)

/** HCPU → LCPU 发送缓冲区地址 (app_ipc.h 中定义 HL_IPC_TX_BUF_SIZE=256) */
#define HL_IPC_TX_BUF_ADDR         (HPSYS_MBOX_BUF_ADDR - HL_IPC_TX_BUF_SIZE)
#define HL_IPC_TX_BUF_ADDR_ALIAS   (HCPU_ADDR_2_LCPU_ADDR(HL_IPC_TX_BUF_ADDR))
#define HL_IPC_RX_BUF_ADDR         LH_IPC_TX_BUF_ADDR_ALIAS

/** LCPU → HCPU 发送缓冲区地址 */
#define LH_IPC_TX_BUF_ADDR         (LPSYS_RAM_END - LPSYS_MBOX_BUF_SIZE - LH_IPC_TX_BUF_SIZE + 1)
#define LH_IPC_TX_BUF_ADDR_ALIAS   (LCPU_ADDR_2_HCPU_ADDR(LH_IPC_TX_BUF_ADDR))
#define LH_IPC_RX_BUF_ADDR         HL_IPC_TX_BUF_ADDR_ALIAS

/** IPC 接收邮箱最大消息数 */
#define APP_IPC_MB_MAX_MSG      16

/** IPC 发送超时 (ms) */
#define APP_IPC_SEND_TIMEOUT    1000

/** IPC RX 线程栈大小 (字节) */
#define APP_IPC_RX_THREAD_STACK_SIZE    (2 * 1024)

/** IPC RX 线程优先级 */
#define APP_IPC_RX_THREAD_PRIORITY      20

/** IPC 定时发送线程栈大小 (字节) */
#define APP_IPC_TX_THREAD_STACK_SIZE    (1024)

/** IPC 定时发送线程优先级 */
#define APP_IPC_TX_THREAD_PRIORITY      10

/* ======================================================================
 * 静态变量 (Static Variables)
 * ====================================================================== */

/** IPC 队列句柄 */
static ipc_queue_handle_t s_ipc_queue;

/** IPC 接收邮箱 — 中断上下文 rt_mb_send -> 线程 rt_mb_recv */
static rt_mailbox_t s_ipc_mb;

/* ======================================================================
 * 中断回调 (ISR Callback)
 * ====================================================================== */

/**
 * @brief IPC 接收中断回调 — HCPU 发来数据时由 IPC 模块在 ISR 中调用
 * @param handle  IPC 队列句柄
 * @param size    待读取数据字节数
 * @return 0 成功
 */
static int32_t queue_rx_ind(ipc_queue_handle_t handle, size_t size)
{
    (void)handle;

    if (s_ipc_mb != RT_NULL)
    {
        rt_mb_send(s_ipc_mb, (rt_uint32_t)size);
    }
    return 0;
}

/* ======================================================================
 * 线程入口 (Thread Entry)
 * ====================================================================== */

/**
 * @brief IPC RX 工作线程 — 等待邮箱消息后从队列读取数据
 */
static void app_ipc_rx_thread_entry(void *parameter)
{
    (void)parameter;

    while (1)
    {
        rt_uint32_t size;
        rt_err_t ret = rt_mb_recv(s_ipc_mb, &size, RT_WAITING_FOREVER);

        if (ret == RT_EOK && size > 0)
        {
            sv_uint8_t buf[256];
            size_t rd = ipc_queue_read(s_ipc_queue, buf, size);

            /* ---- 打印接收到的 HCPU 数据 ---- */
            SV_LOG_INFO("HCPU->LCPU RX: len=%d", rd);
            if (rd > 0)
            {
                /* Hex Dump (调试保留) */
                rt_kprintf("[lcpu_ipc_rx] ");
                for (size_t i = 0; i < rd; i++)
                {
                    rt_kprintf("%02X ", buf[i]);
                    if ((i + 1) % 16 == 0 && i + 1 < rd)
                    {
                        rt_kprintf("\r\n[lcpu_ipc_rx] ");
                    }
                }
                rt_kprintf("\r\n");
            }
            /* ---- 打印结束 ---- */
        }
    }
}

/* ======================================================================
 * 定时发送线程 (Periodic Send to HCPU every 2s)
 * ====================================================================== */

static volatile uint32_t s_send_counter = 0;

static void app_ipc_periodic_send_thread_entry(void *parameter)
{
    (void)parameter;

    while (1)
    {
        rt_thread_mdelay(2000);

        char msg[32];
        int len = rt_snprintf(msg, sizeof(msg), "LCPU periodic: %u",
                               (unsigned int)s_send_counter);
        s_send_counter++;

        sv_uint32_t wr = app_ipc_send((sv_uint8_t *)msg, (sv_uint32_t)(len + 1));
        if (wr == (sv_uint32_t)(len + 1))
        {
            SV_LOG_INFO("Sent to HCPU: %s", msg);
        }
        else
        {
            SV_LOG_INFO("Send failed, wr=%u", (unsigned int)wr);
        }
    }
}

/* ======================================================================
 * 公共接口 (Public API)
 * ====================================================================== */

/**
 * @brief 初始化 IPC 模块 (队列 + RX 线程 + 定时发送线程，一步完成)
 */
void app_ipc_init(void)
{
    SV_LOG_INFO("IPC init: step 1 - creating mailbox...");

    /* 1. 创建接收邮箱 */
    s_ipc_mb = rt_mb_create("ipc_mb", APP_IPC_MB_MAX_MSG, RT_IPC_FLAG_FIFO);
    if (s_ipc_mb == RT_NULL)
    {
        SV_LOG_INFO("IPC init FAILED: rt_mb_create returned NULL");
    }
    RT_ASSERT(s_ipc_mb != RT_NULL);

    SV_LOG_INFO("IPC init: step 2 - init ipc_queue (qid=%u, tx_buf=0x%08X, rx_buf=0x%08X)...",
          (unsigned int)IPC_TEST_QUEUE,
          (unsigned int)LH_IPC_TX_BUF_ADDR,
          (unsigned int)LH_IPC_RX_BUF_ADDR);

    /* 2. 初始化 IPC 队列 (LCPU 侧地址) */
    ipc_queue_cfg_t q_cfg = {
        .qid               = IPC_TEST_QUEUE,          /* 队列 ID, 与 HCPU 配对使用 (2)          */
        .tx_buf_size       = LH_IPC_TX_BUF_SIZE,      /* 发送缓冲区大小 (256 字节)               */
        .tx_buf_addr       = LH_IPC_TX_BUF_ADDR,      /* 发送缓冲区 LCPU 物理地址                */
        .tx_buf_addr_alias = LH_IPC_TX_BUF_ADDR_ALIAS,/* 发送缓冲区 HCPU 别名地址 (共享内存映射)  */
        .rx_buf_addr       = LH_IPC_RX_BUF_ADDR,      /* 接收缓冲区地址 (即 HCPU 发送区 LCPU 侧地址)*/
        .rx_ind            = queue_rx_ind,            /* 接收中断回调: HCPU 发来数据时触发        */
        .user_data         = 0,                       /* 用户私有数据 (未使用)                    */
    };

    s_ipc_queue = ipc_queue_init(&q_cfg);
    if (s_ipc_queue == IPC_QUEUE_INVALID_HANDLE)
    {
        SV_LOG_INFO("IPC init FAILED: ipc_queue_init returned INVALID_HANDLE");
    }
    RT_ASSERT(s_ipc_queue != IPC_QUEUE_INVALID_HANDLE);

    SV_LOG_INFO("IPC init: step 3 - opening ipc_queue...");

    /* 3. 打开队列 */
    rt_err_t result = ipc_queue_open(s_ipc_queue);
    if (result != 0)
    {
        SV_LOG_INFO("IPC init FAILED: ipc_queue_open returned %d", (int)result);
    }
    RT_ASSERT(0 == result);

    SV_LOG_INFO("IPC init: step 4 - creating rx thread...");

    /* 4. 创建 IPC RX 工作线程 */
    {
        rt_thread_t tid = rt_thread_create(
            "lcpu_ipc_rx",                     /* 线程名 */
            app_ipc_rx_thread_entry,           /* 入口函数 */
            RT_NULL,                           /* 参数 */
            APP_IPC_RX_THREAD_STACK_SIZE,      /* 栈大小 */
            APP_IPC_RX_THREAD_PRIORITY,        /* 优先级 */
            20                                 /* 时间片 */
        );
        if (tid == RT_NULL)
        {
            SV_LOG_INFO("IPC init FAILED: rx thread create returned NULL");
        }
        RT_ASSERT(tid != RT_NULL);
        rt_thread_startup(tid);
        SV_LOG_INFO("IPC init: rx thread created ok");
    }

    SV_LOG_INFO("IPC init: step 5 - creating tx thread...");

    /* 5. 创建 IPC 定时发送线程 (测试用, 每 2s 向 HCPU 发送数据) */
    {
        rt_thread_t tid = rt_thread_create(
            "lcpu_ipc_tx",                               /* 线程名 */
            app_ipc_periodic_send_thread_entry,          /* 入口函数 */
            RT_NULL,                                     /* 参数 */
            APP_IPC_TX_THREAD_STACK_SIZE,                /* 栈大小 */
            APP_IPC_TX_THREAD_PRIORITY,                  /* 优先级 */
            20                                           /* 时间片 */
        );
        if (tid == RT_NULL)
        {
            SV_LOG_INFO("IPC init FAILED: tx thread create returned NULL");
        }
        RT_ASSERT(tid != RT_NULL);
        rt_thread_startup(tid);
        SV_LOG_INFO("IPC init: tx thread created ok");
    }

    SV_LOG_INFO("IPC module initialized (queue + rx thread + tx thread ready)");
}

/**
 * @brief 向 HCPU 发送数据
 */
sv_uint32_t app_ipc_send(const sv_uint8_t *data, sv_uint32_t len)
{
    if (s_ipc_queue == IPC_QUEUE_INVALID_HANDLE || data == SV_NULL || len == 0)
    {
        return 0;
    }

    return (sv_uint32_t)ipc_queue_write(s_ipc_queue, data, (size_t)len, APP_IPC_SEND_TIMEOUT);
}
