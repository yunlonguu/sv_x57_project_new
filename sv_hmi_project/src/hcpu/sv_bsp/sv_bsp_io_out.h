/**
 * @file sv_bsp_io_out.h
 * @brief IO输出板级支持包接口定义
 * @date 2026-03-20
 */

#ifndef SV_BSP_IO_OUT_H
#define SV_BSP_IO_OUT_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "sv_bsp_io_out_cfg.h"
#include "bsp_common_io_out.h"
#include "common_io_in.h"   /* sv_io_in_err_t: BSP IO 接口统一返回码 */

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_IO_OUT extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_io_out_default_cfg_t / sv_bsp_io_out_channel_t /
 *     sv_bsp_io_out_pin_map_t) 已上移至 bsp_common_io_out.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化IO输出模块
 * @retval SV_IO_IN_OK  成功
 */
EXTERN_SV_BSP_IO_OUT sv_io_in_err_t sv_bsp_io_out_init(void);

/**
 * @brief 反初始化IO输出模块
 * @retval SV_IO_IN_OK  成功
 */
EXTERN_SV_BSP_IO_OUT sv_io_in_err_t sv_bsp_io_out_deinit(void);

/**
 * @brief 获取IO输出板载默认配置
 * @param channel IO输出逻辑通道号
 * @return 默认配置指针，NULL表示该通道无默认配置
 * @note 用户可基于默认配置修改后, 再调用 sv_bsp_io_out_channel_init
 */
EXTERN_SV_BSP_IO_OUT const sv_bsp_io_out_default_cfg_t *sv_bsp_io_out_get_default_cfg(sv_uint8_t channel);

/**
 * @brief 配置IO输出引脚
 * @param cfg 通道默认配置 (parm.channel 指定逻辑通道; parm.gpio_init_level/pull_config/out_type 指定初始电平/上下拉/输出类型)
 * @retval SV_IO_IN_OK             成功
 * @retval SV_IO_IN_ERROR_PARAM    参数错误
 * @retval SV_IO_IN_ERROR_CHANNEL_INVALID 引脚ID无效
 * @retval SV_IO_IN_ERROR_HAL_FAIL HAL层初始化失败
 */
EXTERN_SV_BSP_IO_OUT sv_io_in_err_t sv_bsp_io_out_channel_init(const sv_bsp_io_out_default_cfg_t *cfg);

/**
 * @brief 设置IO输出引脚电平
 * @param pin_id 引脚ID
 * @param gpio_level 输出状态
 * @retval SV_IO_IN_OK                 成功
 * @retval SV_IO_IN_ERROR_NOT_INITIALIZED 模块未初始化
 * @retval SV_IO_IN_ERROR_CHANNEL_INVALID 引脚ID无效
 * @retval SV_IO_IN_ERR_NOT_CONFIG     引脚未配置
 * @retval SV_IO_IN_ERROR_HAL_FAIL     HAL层设置失败
 */
EXTERN_SV_BSP_IO_OUT sv_io_in_err_t sv_bsp_io_out_write_level(sv_bsp_io_out_channel_t pin_id, sv_gpio_level_t gpio_level);

/**
 * @brief 翻转IO输出引脚电平
 * @param pin_id 引脚ID
 * @retval SV_IO_IN_OK                 成功
 * @retval SV_IO_IN_ERROR_NOT_INITIALIZED 模块未初始化
 * @retval SV_IO_IN_ERROR_CHANNEL_INVALID 引脚ID无效
 * @retval SV_IO_IN_ERROR              翻转失败
 */
EXTERN_SV_BSP_IO_OUT sv_io_in_err_t sv_bsp_io_out_toggle_level(sv_bsp_io_out_channel_t pin_id);

/**
 * @brief 读取IO输出引脚电平
 * @param pin_id 引脚ID
 * @param gpio_level 输出状态
 * @retval SV_IO_IN_OK                 成功
 * @retval SV_IO_IN_ERROR_NOT_INITIALIZED 模块未初始化
 * @retval SV_IO_IN_ERROR_PARAM        参数为空
 * @retval SV_IO_IN_ERROR_CHANNEL_INVALID 引脚ID无效
 */
EXTERN_SV_BSP_IO_OUT sv_io_in_err_t sv_bsp_io_out_read_level(sv_bsp_io_out_channel_t pin_id, sv_gpio_level_t *gpio_level);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_IO_OUT_H */
