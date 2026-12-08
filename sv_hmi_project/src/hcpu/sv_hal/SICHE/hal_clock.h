/**
 * @file hal_clock.h
 * @brief 时钟硬件抽象层接口定义 (SICHE/SF32LB58X)
 * @date 2026-09-23
 * @note 职责: 统一封装外设时钟的使能/关闭/频率/复位/时钟源操作, 屏蔽 SDK 差异
 * @note 底层依赖 SDK: HAL_RCC_EnableModule / HAL_RCC_DisableModule /
 *       HAL_RCC_IsModuleEnabled / HAL_RCC_ResetModule + RCC_MOD_*
 * @note 上层 (BSP/Server) 仅使用 sv_clock_periph_t, 不感知 RCC_MOD_*
 */

#ifndef HAL_CLOCK_H
#define HAL_CLOCK_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_clock.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_CLOCK                extern

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化时钟硬件抽象层
 * @return SV_CLOCK_OK:成功, 其他:失败
 * @note  仅初始化本模块内部状态 (如映射表校验/句柄), 不使能任何外设时钟;
 *        外设时钟由各模块按需调用 hal_clock_enable 打开
 */
EXTERN_SV_HAL_CLOCK sv_clock_err_t hal_clock_init(void);

/**
 * @brief 反初始化时钟硬件抽象层
 * @return SV_CLOCK_OK:成功
 * @note  仅清理本模块内部状态, 不关闭已使能的外设时钟 (由各模块自行负责)
 */
EXTERN_SV_HAL_CLOCK sv_clock_err_t hal_clock_deinit(void);

/**
 * @brief 使能指定外设的时钟
 * @param[in] periph 外设枚举 (不可为 SV_CLOCK_PERIPH_NONE)
 * @return SV_CLOCK_OK:成功
 * @return SV_CLOCK_ERROR_PARAM:外设号无效
 * @return SV_CLOCK_ERROR_NO_MODULE:该外设无时钟模块
 * @return SV_CLOCK_ERROR_NOT_INIT:模块未初始化
 * @return SV_CLOCK_ERROR_HARDWARE:SDK 操作失败
 */
EXTERN_SV_HAL_CLOCK sv_clock_err_t hal_clock_enable(sv_clock_periph_t periph);

/**
 * @brief 关闭指定外设的时钟
 * @param[in] periph 外设枚举 (不可为 SV_CLOCK_PERIPH_NONE)
 * @return SV_CLOCK_OK:成功
 * @return SV_CLOCK_ERROR_PARAM:外设号无效
 * @return SV_CLOCK_ERROR_NO_MODULE:该外设无时钟模块
 * @return SV_CLOCK_ERROR_NOT_INIT:模块未初始化
 * @return SV_CLOCK_ERROR_HARDWARE:SDK 操作失败
 */
EXTERN_SV_HAL_CLOCK sv_clock_err_t hal_clock_disable(sv_clock_periph_t periph);

/**
 * @brief 查询指定外设时钟是否已使能
 * @param[in]  periph     外设枚举
 * @param[out] is_enabled 使能状态输出 (不可为 NULL): SV_TRUE=已使能, SV_FALSE=未使能
 * @return SV_CLOCK_OK:成功
 * @return SV_CLOCK_ERROR_PARAM:参数无效
 * @return SV_CLOCK_ERROR_NO_MODULE:该外设无时钟模块
 * @return SV_CLOCK_ERROR_NOT_INIT:模块未初始化
 */
EXTERN_SV_HAL_CLOCK sv_clock_err_t hal_clock_is_enabled(sv_clock_periph_t periph,
                                                     sv_bool_t *is_enabled);

/**
 * @brief 设置指定外设的时钟频率
 * @param[in] periph  外设枚举 (不可为 SV_CLOCK_PERIPH_NONE)
 * @param[in] freq_hz 目标频率 (单位: Hz, 不可为 0)
 * @return SV_CLOCK_OK:成功
 * @return SV_CLOCK_ERROR_PARAM:参数无效
 * @return SV_CLOCK_ERROR_NO_MODULE:该外设无时钟模块
 * @return SV_CLOCK_ERROR_NOT_SUPPORTED:该外设不支持独立设频
 * @return SV_CLOCK_ERROR_NOT_INIT:模块未初始化
 * @return SV_CLOCK_ERROR_HARDWARE:SDK 操作失败
 * @note  部分外设频率由父时钟/分频链决定, 需连同时钟源一并配置
 */
EXTERN_SV_HAL_CLOCK sv_clock_err_t hal_clock_set_frequency(sv_clock_periph_t periph,
                                                        sv_clock_freq_t freq_hz);

/**
 * @brief 读取指定外设的当前时钟频率
 * @param[in]  periph  外设枚举
 * @param[out] freq_hz 频率输出 (单位: Hz, 不可为 NULL)
 * @return SV_CLOCK_OK:成功
 * @return SV_CLOCK_ERROR_PARAM:参数无效
 * @return SV_CLOCK_ERROR_NO_MODULE:该外设无时钟模块
 * @return SV_CLOCK_ERROR_NOT_INIT:模块未初始化
 */
EXTERN_SV_HAL_CLOCK sv_clock_err_t hal_clock_get_frequency(sv_clock_periph_t periph,
                                                        sv_clock_freq_t *freq_hz);

/**
 * @brief 复位指定外设 (时钟域软复位)
 * @param[in] periph 外设枚举 (不可为 SV_CLOCK_PERIPH_NONE)
 * @return SV_CLOCK_OK:成功
 * @return SV_CLOCK_ERROR_PARAM:外设号无效
 * @return SV_CLOCK_ERROR_NO_MODULE:该外设无时钟模块
 * @return SV_CLOCK_ERROR_NOT_INIT:模块未初始化
 * @return SV_CLOCK_ERROR_HARDWARE:SDK 操作失败
 * @note  复位仅作用于外设本身, 不关闭其时钟
 */
EXTERN_SV_HAL_CLOCK sv_clock_err_t hal_clock_reset(sv_clock_periph_t periph);

/**
 * @brief 设置指定外设的时钟源
 * @param[in] periph 外设枚举 (不可为 SV_CLOCK_PERIPH_NONE)
 * @param[in] source 目标时钟源 (sv_clock_source_t)
 * @return SV_CLOCK_OK:成功
 * @return SV_CLOCK_ERROR_PARAM:参数无效
 * @return SV_CLOCK_ERROR_NO_MODULE:该外设无时钟模块
 * @return SV_CLOCK_ERROR_NOT_SUPPORTED:该外设不支持切换时钟源
 * @return SV_CLOCK_ERROR_NOT_INIT:模块未初始化
 * @return SV_CLOCK_ERROR_HARDWARE:SDK 操作失败
 */
EXTERN_SV_HAL_CLOCK sv_clock_err_t hal_clock_set_source(sv_clock_periph_t periph,
                                                     sv_clock_source_t source);

/**
 * @brief 读取指定外设的当前时钟源
 * @param[in]  periph 外设枚举
 * @param[out] source 时钟源输出 (不可为 NULL)
 * @return SV_CLOCK_OK:成功
 * @return SV_CLOCK_ERROR_PARAM:参数无效
 * @return SV_CLOCK_ERROR_NO_MODULE:该外设无时钟模块
 * @return SV_CLOCK_ERROR_NOT_SUPPORTED:该外设不支持读取时钟源
 * @return SV_CLOCK_ERROR_NOT_INIT:模块未初始化
 */
EXTERN_SV_HAL_CLOCK sv_clock_err_t hal_clock_get_source(sv_clock_periph_t periph,
                                                     sv_clock_source_t *source);

#ifdef __cplusplus
}
#endif

#endif /* HAL_CLOCK_H */
