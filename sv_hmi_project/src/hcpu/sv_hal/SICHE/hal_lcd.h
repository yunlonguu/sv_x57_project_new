/**
 * @file hal_lcd.h
 * @brief LCD硬件抽象层接口定义 (SICHE/SF32LB58X)
 * @date 2026-07-08
 * @note 职责: LCD 硬件与 LVGL 运行环境初始化
 *       - 文件系统挂载 (供字体与图片从文件系统加载)
 *       - LVGL 初始化 + 扩展内存池 + 矢量字库加载
 * @note 不包含 HMI UI 创建与 LVGL 刷新线程, 二者由 Server 层负责
 */

#ifndef HAL_LCD_H
#define HAL_LCD_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "hal_common_lcd.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_LCD extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: HAL 层类型 (sv_hal_lcd_config_t) 已上移至 hal_common_lcd.h,
 *     本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化LCD硬件抽象层
 * @param[in] cfg LCD全量配置指针 (输入)
 * @retval SV_LCD_OK             成功
 * @retval SV_LCD_ERROR_HARDWARE 文件系统挂载 / LVGL 初始化 / 字体加载失败
 * @note 流程: 挂载文件系统 → LVGL 初始化 → 扩展内存池 → 加载矢量字库
 * @note 幂等: 已初始化重复调用直接返回 SV_LCD_OK
 * @note cfg 中的屏参当前由 BSP 层硬件配置流程使用, LVGL 初始化不读取
 */
EXTERN_SV_HAL_LCD sv_lcd_err_t hal_lcd_init(const sv_hal_lcd_config_t *cfg);

/**
 * @brief 反初始化LCD硬件抽象层
 * @retval SV_LCD_OK  成功
 * @note 幂等: 未初始化直接返回 SV_LCD_OK
 * @note 仅清除本层标志; LVGL 与文件系统的反初始化由 Server 层协调 (需先停线程)
 */
EXTERN_SV_HAL_LCD sv_lcd_err_t hal_lcd_deinit(void);

/**
 * @brief 打开LCD显示
 * @param[in] lcd_ch LCD通道选择 (输入)
 * @retval SV_LCD_OK  成功
 * @note LCD 在 hal_lcd_init 中完成初始化后即处于工作状态
 */
EXTERN_SV_HAL_LCD sv_lcd_err_t hal_lcd_open(sv_uint8_t lcd_ch);

/**
 * @brief 关闭LCD显示
 * @param[in] lcd_ch LCD通道选择 (输入)
 * @retval SV_LCD_OK  成功
 */
EXTERN_SV_HAL_LCD sv_lcd_err_t hal_lcd_close(sv_uint8_t lcd_ch);

/**
 * @brief 打开指定UI通道
 * @param[in] ui_ch UI通道选择 (输入)
 * @retval SV_LCD_OK  成功
 */
EXTERN_SV_HAL_LCD sv_lcd_err_t hal_lcd_ui_open(sv_lcd_ui_ch_t ui_ch);

/**
 * @brief 关闭指定UI通道
 * @param[in] ui_ch UI通道选择 (输入)
 * @retval SV_LCD_OK  成功
 */
EXTERN_SV_HAL_LCD sv_lcd_err_t hal_lcd_ui_close(sv_lcd_ui_ch_t ui_ch);

/**
 * @brief 打开指定视频通道
 * @param[in] video_ch 视频通道选择 (输入)
 * @retval SV_LCD_OK  成功
 */
EXTERN_SV_HAL_LCD sv_lcd_err_t hal_lcd_video_open(sv_lcd_video_ch_t video_ch);

/**
 * @brief 关闭指定视频通道
 * @param[in] video_ch 视频通道选择 (输入)
 * @retval SV_LCD_OK  成功
 */
EXTERN_SV_HAL_LCD sv_lcd_err_t hal_lcd_video_close(sv_lcd_video_ch_t video_ch);

#ifdef __cplusplus
}
#endif

#endif /* HAL_LCD_H */
