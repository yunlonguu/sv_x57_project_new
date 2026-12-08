/**
 * @file common_imp.h
 * @brief 平台通用优化宏开关 & 跨平台属性定义
 * @date 2026-07-02
 */

#ifndef COMMON_IMP_H
#define COMMON_IMP_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bsp_common_cfg.h"

/* ======================================================================
 * 平台相关：非缓存区属性 (Non-Cacheable Memory Attribute)
 * 
 * 用途：DMA 缓冲区需放置在 CPU 缓存不可达的内存区域，
 *       避免缓存一致性问题。
 * ====================================================================== */
#if SV_BSP_SOC_HPM6800
    /* 先楫 HPM6800：使用原生 SDK 属性 */
    #include "hpm_common.h"
    #define SV_ATTR_NONCACHEABLE                ATTR_PLACE_AT_NONCACHEABLE
    #define SV_ATTR_NONCACHEABLE_ALIGN(n)       ATTR_PLACE_AT_NONCACHEABLE_WITH_ALIGNMENT(n)

#elif SV_BSP_SOC_SF32LB58X
    /* 思澈 SF32LB58X：DMA 未实现，暂用空宏 */
    #define SV_ATTR_NONCACHEABLE
    #define SV_ATTR_NONCACHEABLE_ALIGN(n)

#else
    /* 未识别平台：空宏（编译可通过，但 DMA 需适配） */
    #define SV_ATTR_NONCACHEABLE
    #define SV_ATTR_NONCACHEABLE_ALIGN(n)
#endif

/* ======================================================================
 * 其他通用优化宏开关（后续按需扩展）
 * ====================================================================== */
/* TODO: 添加更多平台差异化的优化/特性开关 */

#ifdef __cplusplus
}
#endif

#endif /* COMMON_IMP_H */
