/**
 * @file common_pwm.h
 * @brief PWM(脉宽调制) 通用层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 * @note 本文件只定义与芯片无关的 PWM 公共类型(极性 / 对齐 / 工作模式 / 空闲状态 /
 *       通用配置 / 错误码), 各层 (HAL/BSP/Server) 统一复用
 */

#ifndef COMMON_PWM_H
#define COMMON_PWM_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_COMMON_PWM extern

/**
 * @brief 计算统一PWM物理通道号: (timer - 1) * 4 + (comp - 1)
 * @param timer 定时器编号 (1~7, GPTMR1~5 + ATMR1~2)
 * @param comp  PWM比较通道号 (1~4, COMP_1~4)
 * @return 物理通道号 (0~27)
 * @note 7个定时器 × 4个COMP通道 = 28个物理通道, 资源表O(1)直接索引
 * @note 思澈平台 GPIO AF 复用无 COMP_0, 定时器/通道编号均从 1 开始
 */
#define SV_PWM_PHYSICAL_CH(timer, comp)  ((sv_uint8_t)(((timer) - 1) * 4 + ((comp) - 1)))

/** @brief 最大PWM物理通道数 (7个定时器 × 4个COMP通道) */
#define SV_PWM_PHYSICAL_CH_MAX                  28

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief PWM极性配置
 */
typedef enum {
    SV_PWM_POLARITY_NORMAL = 0,     /* 正常极性(高电平有效) */
    SV_PWM_POLARITY_INVERTED        /* 反转极性(低电平有效) */
} sv_pwm_polarity_t;

/**
 * @brief PWM对齐模式
 */
typedef enum {
    SV_PWM_ALIGN_EDGE = 0,          /* 边沿对齐模式 */
    SV_PWM_ALIGN_CENTER             /* 中心对齐模式 */
} sv_pwm_align_t;

/**
 * @brief PWM工作模式
 */
typedef enum {
    SV_PWM_MODE_INDEPENDENT = 0,    /* 独立模式 */
    SV_PWM_MODE_COMPLEMENTARY       /* 互补模式(带死区) */
} sv_pwm_mode_t;

/**
 * @brief PWM通用配置参数 (跨层共享)
 * @note BSP层板级默认值(sv_bsp_pwm_out_default_cfg_t.parm)与Server层默认配置
 *       (sv_server_pwm_out_default_cfg_t.parm)均引用本类型
 */
typedef struct {
    sv_uint8_t             channel;        /* PWM通道号 */
    sv_uint32_t            frequency_hz;   /* PWM频率(Hz) */
    sv_uint16_t            duty_cycle;     /* 占空比(0-100, 表示0%-100%) */
    sv_pwm_polarity_t      polarity;       /* 输出极性 */
    sv_pwm_align_t         align_mode;     /* 对齐模式 */
    sv_pwm_mode_t          work_mode;      /* 工作模式 */
} sv_pwm_cfg_t;

/**
 * @brief PWM状态码
 */
typedef enum {
    SV_PWM_OK = 0,                  /* 操作成功 */
    SV_PWM_ERROR = -100,            /* 通用错误 */
    SV_PWM_ERROR_TIMEOUT = -101,    /* 超时错误 */
    SV_PWM_ERROR_PARAM = -102,      /* 参数错误 */
    SV_PWM_ERROR_NOT_SUPPORTED = -103,/* 不支持的操作 */
    SV_PWM_ERROR_BUSY = -104,       /* 设备忙 */
    SV_PWM_ERROR_FREQUENCY = -105   /* 频率超出范围 */
} sv_pwm_err_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* COMMON_PWM_H */
