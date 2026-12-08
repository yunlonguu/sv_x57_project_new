/**
 * @file sv_server_lcd.h
 * @brief LCD服务层接口声明
 * @date 2026-07-08
 */

#ifndef SV_SERVER_LCD_H
#define SV_SERVER_LCD_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "sever_common_lcd.h"

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: Server 层类型 (sv_server_lcd_default_cfg_t) 已下移至 sever_common_lcd.h,
 *     本文件不再重复定义。 */

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_SERVER_LCD            extern

/** @brief LVGL handler 线程栈大小(字节) */
#define SV_SERVER_LCD_LVGL_STACK_SIZE       (8U * 1024U)

/** @brief LVGL handler 线程优先级 */
#define SV_SERVER_LCD_LVGL_PRIORITY         20U

/**
 * @brief LVGL 刷新周期(毫秒), 固定周期刷新
 * @note 可通过编译宏覆盖, 例如: -DSV_SERVER_LCD_REFRESH_PERIOD_MS=10
 * @note 默认 25ms (约 40FPS); 设为 0 表示由 lv_task_handler() 返回值动态调度(原有行为)
 */
#ifndef SV_SERVER_LCD_REFRESH_PERIOD_MS
#define SV_SERVER_LCD_REFRESH_PERIOD_MS     25U
#endif

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 获取LCD模块默认配置
 * @return 默认配置指针, NULL表示获取失败
 * @note 从BSP层读取默认值并赋值到Server层结构体, 类型完全解耦
 */
EXTERN_SV_SERVER_LCD const sv_server_lcd_default_cfg_t *
    sv_server_lcd_get_default_cfg(void);

/**
 * @brief 服务层LCD模块初始化
 * @param cfg LCD配置指针 (输入, 可由get_default_cfg获取)
 * @retval SV_LCD_OK 成功
 * @retval SV_LCD_ERROR_PARAM 参数为空
 */
EXTERN_SV_SERVER_LCD sv_lcd_err_t sv_server_lcd_init(
    const sv_server_lcd_default_cfg_t *cfg);

/**
 * @brief 服务层LCD模块反初始化
 * @retval SV_LCD_OK 成功
 */
EXTERN_SV_SERVER_LCD sv_lcd_err_t sv_server_lcd_deinit(void);

/**
 * @brief 打开LCD显示
 * @param[in] lcd_ch LCD通道选择 (输入)
 * @retval SV_LCD_OK 成功
 * @retval SV_LCD_ERROR_NOT_INITIALIZED 未初始化
 * @retval SV_LCD_ERROR_PARAM 通道参数无效
 */
EXTERN_SV_SERVER_LCD sv_lcd_err_t sv_server_lcd_open(sv_uint8_t lcd_ch);

/**
 * @brief 关闭LCD显示
 * @param[in] lcd_ch LCD通道选择 (输入)
 * @retval SV_LCD_OK 成功
 * @retval SV_LCD_ERROR_NOT_INITIALIZED 未初始化
 * @retval SV_LCD_ERROR_PARAM 通道参数无效
 */
EXTERN_SV_SERVER_LCD sv_lcd_err_t sv_server_lcd_close(sv_uint8_t lcd_ch);

/**
 * @brief 打开UI
 * @param[in] ui_ch UI通道选择 (输入)
 * @retval SV_LCD_OK 成功
 * @retval SV_LCD_ERROR_NOT_INITIALIZED 未初始化
 * @retval SV_LCD_ERROR_PARAM 通道参数无效
 */
EXTERN_SV_SERVER_LCD sv_lcd_err_t sv_server_lcd_ui_open(sv_lcd_ui_ch_t ui_ch);

/**
 * @brief 关闭UI
 * @param[in] ui_ch UI通道选择 (输入)
 * @retval SV_LCD_OK 成功
 * @retval SV_LCD_ERROR_NOT_INITIALIZED 未初始化
 * @retval SV_LCD_ERROR_PARAM 通道参数无效
 */
EXTERN_SV_SERVER_LCD sv_lcd_err_t sv_server_lcd_ui_close(sv_lcd_ui_ch_t ui_ch);

/**
 * @brief 打开视频
 * @param[in] video_ch 视频通道选择 (输入)
 * @retval SV_LCD_OK 成功
 * @retval SV_LCD_ERROR_NOT_INITIALIZED 未初始化
 * @retval SV_LCD_ERROR_PARAM 通道参数无效
 */
EXTERN_SV_SERVER_LCD sv_lcd_err_t sv_server_lcd_video_open(sv_lcd_video_ch_t video_ch);

/**
 * @brief 关闭视频
 * @param[in] video_ch 视频通道选择 (输入)
 * @retval SV_LCD_OK 成功
 * @retval SV_LCD_ERROR_NOT_INITIALIZED 未初始化
 * @retval SV_LCD_ERROR_PARAM 通道参数无效
 */
EXTERN_SV_SERVER_LCD sv_lcd_err_t sv_server_lcd_video_close(sv_lcd_video_ch_t video_ch);

#ifdef __cplusplus
}
#endif

#endif /* SV_SERVER_LCD_H */
