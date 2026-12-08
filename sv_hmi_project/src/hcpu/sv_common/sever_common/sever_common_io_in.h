/**
 * @file sever_common_io_in.h
 * @brief GPIO/IO Server 层输入 (IN) 公共类型定义
 * @date 2026-01-13
 *
 * @note 无前缀共享类型 (含 sv_io_in_active_t) 见 common_io_in.h
 *       (GPIO引脚级类型见 common_gpio.h);
 *       BSP 层输入类型见 bsp_common_io_in.h。
 */

#ifndef SEVER_COMMON_IO_IN_H
#define SEVER_COMMON_IO_IN_H

#include "common_typedefs.h"
#include "common_gpio.h"
#include "common_io_in.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief 数字输入命令结构体
 */
typedef struct {
    sv_uint32_t               io_in_number;    /* 逻辑通道号 */
} sv_server_io_in_cmd_t;

/**
 * @brief 数字输入结果结构体
 */
typedef struct {
    sv_uint32_t               number;       /* 逻辑通道号 */
    sv_io_in_err_t            err;          /* 错误码 */
    sv_gpio_in_state_t        state;        /* 输入状态 */
    sv_bool_t                 is_updated;   /* 数据更新标志 */
} sv_server_io_in_result_t;

/**
 * @brief 数字输入默认配置结构体（对外下发用, 通道号见 parm.channel）
 * @note 同时携带两层默认值: 服务层算法参数(本结构体扁平字段) + BSP层板级默认值(parm)
 */
typedef struct {
    sv_uint16_t               valid_sample_num;   /* 有效采样次数 */
    sv_uint16_t               invalid_sample_num; /* 无效采样次数 */
    sv_uint16_t               period;             /* 采样周期(ms) */
    sv_bool_t                 auto_report;        /* 自动上报标志 */
    sv_gpio_level_t           active_level;       /* 有效电平 */
    sv_bool_t                 pull_up;            /* 上拉使能 */
    sv_bool_t                 pull_down;          /* 下拉使能 */
    sv_io_in_cfg_t            parm;               /* BSP层板级默认值(通道号 + 上下拉) */
} sv_server_io_in_default_cfg_t;

#ifdef __cplusplus
}
#endif

#endif /* SEVER_COMMON_IO_IN_H */
