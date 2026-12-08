/**
 * @file sever_common_rtc.h
 * @brief RTC Server 层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-02
 * @note 原无前缀公共类型与宏已按命名规范迁至通用层 common_rtc.h,
 *       本文件保留 Server 层专属 (sv_server_*) 类型
 */

#ifndef SEVER_COMMON_RTC_H
#define SEVER_COMMON_RTC_H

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
#define EXTERN_SV_SEVER_COMMON_RTC extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief RTC服务层默认配置结构体
 * @note 仅包含业务层关注的参数; 板级参数(I2C通道/芯片型号/管脚等)由 BSP 配置表提供,
 *       服务层 init 时会以 BSP 默认配置表为基础, 再用本结构体的字段覆盖
 */
typedef struct {
    sv_rtc_source_t         source;          /* 数据来源 (内置/外置)     */
} sv_server_rtc_default_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* SEVER_COMMON_RTC_H */
