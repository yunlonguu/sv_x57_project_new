/**
 * @file app_io_in.h
 * @brief IO 输入应用层 — 接口声明
 * @date 2026-11-19
 *
 * @note 调用链: App → Server → BSP → HAL, App 层禁止直接调用 BSP 层
 */

#ifndef APP_IO_IN_H
#define APP_IO_IN_H

#include "common_typedefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EXTERN_APP_IO_IN extern

/* ======================================================================
 * IO输入 (io_in)
 * ====================================================================== */

/**
 * @brief IO输入应用初始化
 * @return 0:成功, <0:失败
 *
 * @details 初始化 Server 层并配置示例通道 0 (PB_29, 上拉输入, 带滤波, 自动上报);
 *          其它通道 (如按键 4~7) 由各自 App 模块追加配置。
 */
EXTERN_APP_IO_IN sv_int8_t app_io_in_init(void);

/**
 * @brief IO输入应用轮询函数
 *
 * @details 非阻塞读取 Server 层上报的状态变化消息。
 * @note  需要时由应用层周期调用。
 */
EXTERN_APP_IO_IN void app_io_in_task(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_IO_IN_H */
