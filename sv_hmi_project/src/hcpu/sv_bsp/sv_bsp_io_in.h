/**
 * @file sv_bsp_io_in.h
 * @brief IO输入板级支持包接口定义
 * @date 2026-03-23
 */

#ifndef SV_BSP_IO_IN_H
#define SV_BSP_IO_IN_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "sv_bsp_io_in_cfg.h"
#include "bsp_common_io_in.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_IO_IN extern

/* 物理IO资源池大小（板上所有可用IO输入） */
#define BSP_IO_IN_PHYSICAL_MAX       20

/* 兼容旧定义，映射到逻辑通道最大值 */
#define BSP_IO_IN_PIN_MAX BSP_IO_IN_LOGICAL_MAX

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_io_in_default_cfg_t / sv_bsp_io_in_channel_t /
 *     sv_bsp_io_in_map_t) 已上移至 bsp_common_io_in.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */
/**
 * @brief 初始化IO输入模块
 * @retval SV_IO_IN_OK             成功
 * @retval SV_IO_IN_ERROR          其他错误
 */
EXTERN_SV_BSP_IO_IN sv_io_in_err_t sv_bsp_io_in_init(void);

/**
 * @brief 反初始化IO输入模块
 * @retval SV_IO_IN_OK             成功
 */
EXTERN_SV_BSP_IO_IN sv_io_in_err_t sv_bsp_io_in_deinit(void);

/**
 * @brief 获取IO输入板载默认配置
 * @param channel IO输入逻辑通道号
 * @return 默认配置指针，NULL表示该通道无默认配置
 * @note 用户可基于默认配置修改后, 再调用 sv_bsp_io_in_channel_init
 */
EXTERN_SV_BSP_IO_IN const sv_bsp_io_in_default_cfg_t *sv_bsp_io_in_get_default_cfg(sv_uint8_t channel);

/**
 * @brief 配置IO输入引脚
 * @param cfg 通道默认配置 (channel 指定逻辑通道, pull_config 指定上下拉)
 * @retval SV_IO_IN_OK             成功
 * @retval SV_IO_IN_ERROR_PARAM    参数为空
 * @retval SV_IO_IN_ERROR_NOT_FOUND 未找到映射信息
 * @retval SV_IO_IN_ERROR_HAL_FAIL HAL层操作失败
 */
EXTERN_SV_BSP_IO_IN sv_io_in_err_t sv_bsp_io_in_channel_init(const sv_bsp_io_in_default_cfg_t *cfg);

/**
 * @brief 读取IO输入引脚电平状态
 * @param logical_ch 逻辑通道号
 * @param gpio_level 输出状态
 * @retval SV_IO_IN_OK             成功
 * @retval SV_IO_IN_ERROR_PARAM    参数为空
 * @retval SV_IO_IN_ERROR_CHANNEL_INVALID 通道号无效
 * @retval SV_IO_IN_ERR_NOT_CONFIG 通道未配置
 * @retval SV_IO_IN_ERROR_HAL_FAIL HAL层读取失败
 */
EXTERN_SV_BSP_IO_IN sv_io_in_err_t sv_bsp_io_in_read_level(sv_uint32_t logical_ch, sv_gpio_level_t *gpio_level);

/**
 * @brief 读取所有IO输入引脚电平状态
 * @param gpio_level 输出状态数组
 * @param count 数组大小
 * @retval SV_IO_IN_OK             成功
 * @retval SV_IO_IN_ERROR_PARAM    参数无效
 * @retval SV_IO_IN_ERR_OVER_NUM   数组大小不足
 * @retval SV_IO_IN_ERROR_HAL_FAIL HAL层读取失败
 */
EXTERN_SV_BSP_IO_IN sv_io_in_err_t sv_bsp_io_in_read_all_states(sv_gpio_level_t *gpio_level, sv_uint32_t count);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_IO_IN_H */
