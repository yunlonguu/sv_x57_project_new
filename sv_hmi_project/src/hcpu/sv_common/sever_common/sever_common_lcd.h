/**
 * @file sever_common_lcd.h
 * @brief LCD Server 层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-06-02
 * @note 原无前缀公共类型与宏已按命名规范迁至通用层 common_lcd.h,
 *       本文件保留 Server 层专属 (sv_server_*) 类型
 */

#ifndef SEVER_COMMON_LCD_H
#define SEVER_COMMON_LCD_H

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
#define EXTERN_SV_SEVER_COMMON_LCD extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief Server层LCD默认配置结构体 (与BSP类型解耦)
 */
typedef struct {
    sv_lcd_table_t          lcd_table;      /* LCD通道配置表          */
    sv_lcd_ui_table_t       ui_table;       /* UI通道配置表           */
    sv_lcd_video_table_t    video_table;    /* 视频通道配置表         */
} sv_server_lcd_default_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* SEVER_COMMON_LCD_H */
