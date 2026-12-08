/**
 * @file app_hmi.c
 * @brief HMI显示应用层示例
 * @date 2026-09-02
 *
 * @note 调用链: App → Server → BSP → HAL
 *       本文件为调用 Server 层 LCD 接口的示例, App 层不直接访问 BSP / HAL
 *
 * @note 完整初始化链路 (由 sv_server_lcd_init 一步触发):
 *       Server → sv_bsp_lcd_config
 *                  ① hal_gpio_init        LCD / 视频管脚
 *                  ② hal_lcd_init         文件系统挂载 + LVGL + 矢量字库
 *                  ③ sv_tp2860_lib_init   视频解码器
 *       Server → sv_thread_create(lvgl)
 *                  线程内 hmi_user_init() 构建 UI, 随后周期性 lv_task_handler()
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "app_hmi.h"
#include "common_log.h"
#include "common_typedefs.h"

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 全局函数声明 (Global Function Declarations)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化HMI显示模块
 */
void app_hmi_init(void)
{
    sv_lcd_err_t ret;

    /* ① 获取 LCD 默认配置 (来自 BSP 层配置表) */
    const sv_server_lcd_default_cfg_t *def_cfg = sv_server_lcd_get_default_cfg();
    if (def_cfg == SV_NULL) {
        SV_LOG_INFO("[HMI] get_default_cfg failed");
        return;
    }

    /* ② 服务层初始化 (BSP硬件 + LVGL + 字体 + 刷新线程 + UI) */
    ret = sv_server_lcd_init(def_cfg);
    if (ret != SV_LCD_OK) {
        SV_LOG_INFO("[HMI] server lcd init failed, ret=%d", (int)ret);
        return;
    }

    SV_LOG_INFO("[HMI] init OK");
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */
/* 无 */
