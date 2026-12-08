#ifndef __SV_BSP_COMMON_CFG_H__
#define __SV_BSP_COMMON_CFG_H__

/* ======================================================================
 * 板载硬件平台选择（三选一）
 * ====================================================================== */
#define SV_BOARD_PLATFORM_XIANJI     1   /* 先楫 HPM6800 系列 */
#define SV_BOARD_PLATFORM_SICHE      2   /* 思澈 SF32LB 系列 */
#define SV_BOARD_PLATFORM_KAIYANG    3   /* 开阳系列 */

/* 当前板级硬件平台（默认：先楫 HPM6800） */
#define SV_BOARD_PLATFORM            SV_BOARD_PLATFORM_SICHE

/* ======================================================================
 * 平台相关的 SOC / BOARD 宏定义
 * ====================================================================== */
#if SV_BOARD_PLATFORM == SV_BOARD_PLATFORM_XIANJI
    /* 先楫平台: HPM6800 */
    #define SV_BSP_BOARD_HPM6800         1
    #define SV_BSP_SOC_HPM6800           1

#elif SV_BOARD_PLATFORM == SV_BOARD_PLATFORM_SICHE
    /* 思澈平台: SF32LB58X */
    #define SV_BSP_BOARD_58X             1
    #define SV_BSP_SOC_SF32LB58X         1

#elif SV_BOARD_PLATFORM == SV_BOARD_PLATFORM_KAIYANG
    /* 开阳平台 */
    #define SV_BSP_BOARD_KAIYANG         1
    #define SV_BSP_SOC_KAIYANG           1

#else
    #error "SV_BOARD_PLATFORM 未定义或值无效，请在 XIANJI / SICHE / KAIYANG 中选择"
#endif

/* 所有平台共有 */
#define SV_BSP_CORE_HCPU             1

/* 屏幕类型: 0=RGB, 1=LVDS, 2=MIPI */
#define SV_BOARD_LCD_TYPE           0

/* OS 后端类型 */
#define SV_OS_BACKEND_RTTHREAD      1
#define SV_OS_BACKEND_FREERTOS      2
#define SV_OS_BACKEND_BAREMETAL     3
#define SV_OS_BACKEND_THREADX       4

/* 当前板级使用的 OS 后端 */
#define SV_BOARD_OS_TYPE            SV_OS_BACKEND_RTTHREAD

/* ======================================================================
 * 触摸驱动类型（三选一）
 * ====================================================================== */
#define SV_TOUCH_TYPE_NONE          0   /* 无触摸 */
#define SV_TOUCH_TYPE_GT911         1   /* GT911 触摸芯片 */
#define SV_TOUCH_TYPE_OTHER         2   /* 其他触摸芯片 */

/* 当前使用的触摸驱动 */
#define SV_BOARD_TOUCH_TYPE         SV_TOUCH_TYPE_GT911

/* 使用自定义触摸驱动（不再依赖 SDK 库中的 gt911.c） */
#define SV_USING_TOUCH_OWN          1

#endif /* __SV_BSP_COMMON_CFG_H__ */
