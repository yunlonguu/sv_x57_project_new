/**
 * @file app_hmi.h
 * @brief HMI显示应用层接口定义
 * @date 2026-09-02
 *
 * @note 调用链: App → Server → BSP → HAL
 *       App 层仅调用 Server 层接口, 不直接访问 BSP / HAL
 *       LCD 硬件初始化、HMI UI 创建、LVGL 刷新线程均由 Server 层内部完成
 */

#ifndef APP_HMI_H
#define APP_HMI_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "sv_server_lcd.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_APP_HMI extern

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化HMI显示模块
 * @details 获取默认配置 → 调用 sv_server_lcd_init() 一步完成:
 *          ① BSP: LCD管脚 + HAL(文件系统/LVGL/矢量字库) + 解码器
 *          ② Server: 创建 LVGL 刷新线程, 线程内调用 hmi_user_init() 构建 UI
 * @note 非阻塞: 返回成功仅代表各层初始化完成, UI 在刷新线程中异步构建
 * @note 幂等: Server 层内部有初始化标志, 重复调用直接返回成功
 */
EXTERN_APP_HMI void app_hmi_init(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_HMI_H */
