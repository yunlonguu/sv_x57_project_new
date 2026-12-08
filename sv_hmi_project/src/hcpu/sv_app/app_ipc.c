/**
  ******************************************************************************
  * @file   app_ipc.c
  * @brief  HCPU ↔ LCPU IPC Queue 通信实现
  *
  * 工作原理:
  *   1. HCPU 初始化 IPC 队列 (qid=2, 与 LCPU 配对)
  *   2. LCPU 发数据 → IPC ISR 触发 queue_rx_ind → rt_mb_send → ipc_thread 读取
  *   3. HCPU 发数据 → app_ipc_send → ipc_queue_write → 触发 LCPU 中断
  *
  * 架构:
  *   ┌──────────────┐  shared memory  ┌──────────────┐
  *   │    HCPU      │◄═══════════════►│    LCPU      │
  *   │  app_ipc.c   │    IPC Queue    │   main.c     │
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
#include "sv_os.h"
#include "sv_user_app.h"
#include <string.h>
#include <rtthread.h>
#include <rtdevice.h>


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

/* ======================================================================
 * 静态变量 (Static Variables)
 * ====================================================================== */

/** IPC 队列句柄 */
static ipc_queue_handle_t s_ipc_queue;

/** IPC 接收邮箱 — 中断上下文 rt_mb_send → 线程 rt_mb_recv */
static rt_mailbox_t s_ipc_mb;

/* ======================================================================
 * 中断回调 (ISR Callback)
 * ====================================================================== */

/**
 * @brief IPC 接收中断回调 — LCPU 发来数据时由 IPC 模块在 ISR 中调用
 * @param handle  IPC 队列句柄
 * @param size    待读取数据字节数
 * @return 0 成功
 */
static int32_t queue_rx_ind(ipc_queue_handle_t handle, size_t size)
{
    if (s_ipc_mb != SV_NULL)
    {
        rt_mb_send(s_ipc_mb, (rt_uint32_t)size);
    }
    return 0;
}

/* ======================================================================
 * 线程入口 (Thread Entry)
 * ====================================================================== */

/**
 * @brief IPC 工作线程 — 等待邮箱消息后从队列读取数据
 */
static void app_ipc_thread_entry(void *parameter)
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

            /* ---- 打印接收到的 LCPU 数据 ---- */
            SV_LOG_INFO("LCPU->HCPU RX: len=%d", rd);
            if (rd > 0)
            {
                /* Hex Dump (调试保留) */
                char hex_buf[128];
                int pos = 0;
                size_t max_bytes = rd < 32 ? rd : 32;
                for (size_t i = 0; i < max_bytes && pos < (int)sizeof(hex_buf) - 4; i++)
                {
                    pos += rt_sprintf(hex_buf + pos, "%02X ", buf[i]);
                }
                if (max_bytes < rd)
                {
                    pos += rt_sprintf(hex_buf + pos, "...");
                }
                SV_LOG_INFO("[ipc_rx] %s", hex_buf);
            }
            /* ---- 打印结束 ---- */
        }
    }
}

/* ======================================================================
 * 公共接口 (Public API)
 * ====================================================================== */

/**
 * @brief 初始化 IPC 模块 (队列 + 线程，一步完成)
 */
void app_ipc_init(void)
{
    /* 1. 创建接收邮箱 */
    s_ipc_mb = rt_mb_create("ipc_mb", APP_IPC_MB_MAX_MSG, RT_IPC_FLAG_FIFO);
    SV_ASSERT(s_ipc_mb != SV_NULL);

    /* 2. 初始化 IPC 队列 (HCPU 侧地址) */
    ipc_queue_cfg_t q_cfg = {
        .qid               = IPC_TEST_QUEUE,          /* 队列 ID, 与 LCPU 配对使用 (2)          */
        .tx_buf_size       = HL_IPC_TX_BUF_SIZE,      /* 发送缓冲区大小 (256 字节)               */
        .tx_buf_addr       = HL_IPC_TX_BUF_ADDR,      /* 发送缓冲区 HCPU 物理地址                */
        .tx_buf_addr_alias = HL_IPC_TX_BUF_ADDR_ALIAS,/* 发送缓冲区 LCPU 别名地址 (共享内存映射)  */
        .rx_buf_addr       = HL_IPC_RX_BUF_ADDR,      /* 接收缓冲区地址 (即 LCPU 发送区 HCPU 侧地址)*/
        .rx_ind            = queue_rx_ind,            /* 接收中断回调: LCPU 发来数据时触发        */
        .user_data         = 0,                       /* 用户私有数据 (未使用)                    */
    };

    s_ipc_queue = ipc_queue_init(&q_cfg);
    SV_ASSERT(s_ipc_queue != IPC_QUEUE_INVALID_HANDLE);

    /* 3. 打开队列 */
    ipc_queue_open(s_ipc_queue);

    /* 4. 创建 IPC 工作线程 */
    sv_thread_t thread = sv_thread_create(&(sv_thread_cfg_t){
        .name       = "ipc_thread",
        .entry      = app_ipc_thread_entry,
        .arg        = SV_OS_NULL,
        .stack_size = SV_IPC_THREAD_STACK_SIZE,
        .priority   = SV_IPC_THREAD_PRIORITY
    });

    SV_ASSERT(thread.handle != SV_OS_NULL);
    sv_thread_startup(thread);

    SV_LOG_INFO("IPC module initialized (queue + thread ready)");
}

/**
 * @brief 向 LCPU 发送数据
 */
sv_uint32_t app_ipc_send(const sv_uint8_t *data, sv_uint32_t len)
{
    if (s_ipc_queue == IPC_QUEUE_INVALID_HANDLE || data == SV_NULL || len == 0)
    {
        return 0;
    }

    return (sv_uint32_t)ipc_queue_write(s_ipc_queue, data, (size_t)len, APP_IPC_SEND_TIMEOUT);
}


