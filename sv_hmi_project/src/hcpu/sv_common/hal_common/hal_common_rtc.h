/**
 * @file hal_common_rtc.h
 * @brief RTC HAL层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef HAL_COMMON_RTC_H
#define HAL_COMMON_RTC_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_rtc.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_COMMON_RTC extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief RTC HAL 配置结构体
 * @note 对外只暴露业务可配置项 (小时制)
 * @note 分频/校准参数 (div_a / div_b) 属于硬件内部细节, 由 HAL 层内部维护,
 *       不对外暴露到 BSP / Server / App 层, 修改需在本层 hal_rtc.c 内完成
 */
typedef struct {
    sv_rtc_hour_format_t    hour_format;     /* 小时制 (12/24)           */
} sv_hal_rtc_config_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* HAL_COMMON_RTC_H */
