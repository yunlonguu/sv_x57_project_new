/**
 * @file hal_common_lcd.h
 * @brief LCD HAL层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef HAL_COMMON_LCD_H
#define HAL_COMMON_LCD_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_lcd.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_COMMON_LCD extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief HAL层LCD配置结构体（全量配置）
 * @note 包含LCD屏参、UI通道表、视频通道表
 */
typedef struct {
    sv_lcd_table_t          lcd_table;      /* LCD通道配置表          */
    sv_lcd_ui_table_t       ui_table;       /* UI通道配置表           */
    sv_lcd_video_table_t    video_table;    /* 视频通道配置表         */
} sv_hal_lcd_config_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* HAL_COMMON_LCD_H */
