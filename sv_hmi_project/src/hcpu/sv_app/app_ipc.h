/**
  ******************************************************************************
  * @file   app_ipc.h
  * @brief  HCPU ↔ LCPU 核间通信 (IPC Queue) 应用层接口
  *
  * 工作原理:
  *   - 基于 IPC Queue 实现 HCPU 与 LCPU 之间的消息收发
  *   - app_ipc_init() 完成队列初始化 + 线程创建，一步到位
  *   - 发送: app_ipc_send() → ipc_queue_write() → LCPU 中断触发
  *   - 接收: LCPU 发来数据 → IPC ISR → queue_rx_ind → 邮箱通知线程
  *
  ******************************************************************************
*/
#ifndef __APP_IPC_H__
#define __APP_IPC_H__

#include "common_typedefs.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========== 类型定义 ========== */
#ifdef USING_PARTITION_TABLE
    #include "ptab.h"
#endif /* USING_PARTITION_TABLE */

#define HL_IPC_TX_BUF_SIZE         (256)
#define LH_IPC_TX_BUF_SIZE         (256)

/* ========== 公共 API ========== */

/**
 * @brief 初始化 IPC 模块 (队列初始化 + 线程创建，一步完成)
 * @note  内部自动创建 IPC 工作线程，启动后即可收发
 */
void app_ipc_init(void);

/**
 * @brief 向 LCPU 发送数据
 * @param data  数据指针
 * @param len   数据长度 (≤ 256 字节)
 * @return 实际发送字节数, 0 表示失败
 */
sv_uint32_t app_ipc_send(const sv_uint8_t *data, sv_uint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* __APP_IPC_H__ */
