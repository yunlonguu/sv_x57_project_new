/*
 * SPDX-FileCopyrightText: 2019-2022 SiFli Technologies(Nanjing) Co., Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef __ACPU_CTRL_PRIVATE_H__
#define __ACPU_CTRL_PRIVATE_H__

#ifdef __cplusplus
extern "C" {
#endif

/** IPC 消息结构体：HCPU 与 ACPU 之间通过 IPC 队列传递 */
typedef struct
{
    uint32_t is_rsp: 1;        /**< 响应标记 */
    uint32_t task_id: 31;      /**< 任务 ID */
    uint32_t task_param_size;  /**< 参数大小 */
    void *task_param;          /**< 参数指针 */

    void *sema;                /**< 任务调用者阻塞信号量 */

    uint32_t ret_error_code;   /**< 返回错误码 */
    uint32_t ret_value;        /**< 返回值 */
} acpu_ctrl_ipc_msg_t;

#ifdef __cplusplus
}
#endif
#endif /* __ACPU_CTRL_PRIVATE_H__ */