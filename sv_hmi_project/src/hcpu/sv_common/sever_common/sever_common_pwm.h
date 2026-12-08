/**
 * @file sever_common_pwm.h
 * @brief PWM Server 层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-01-14
 * @note 原无前缀公共类型与宏已按命名规范迁至通用层 common_pwm.h,
 *       本文件保留 Server 层专属 (sv_server_*) 类型
 */

#ifndef SEVER_COMMON_PWM_H
#define SEVER_COMMON_PWM_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_pwm.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_SEVER_COMMON_PWM extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief Server层PWM默认配置结构体 (统一复用通用配置 sv_pwm_cfg_t)
 * @note 与BSP层共用公共层 sv_pwm_cfg_t, 不再各自展开同一组字段
 */
typedef struct {
    sv_pwm_cfg_t parm;          /* PWM通用配置参数 */
} sv_server_pwm_out_default_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* SEVER_COMMON_PWM_H */
