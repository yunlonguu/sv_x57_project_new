/**
 * @file hal_pulse_in.h
 * @brief 脉冲输入硬件抽象层接口定义
 * @date 2026-07-20
 *
 * 7 个对外接口:
 *   1. init(void)               全局初始化（无参）
 *   2. channel_init(cfg)        逐通道初始化（GPIO pinmux + 定时器 IC 通道）
 *   3. channel_deinit(ch)       反初始化
 *   4. channel_start(ch)        启动输入捕获（中断模式）
 *   5. channel_stop(ch)         停止输入捕获
 *   6. read(ch, &data)          读取累计数据 + 清零（计数信号量等待 + 无锁 SPSC 读）
 *
 * 内部函数（不对外暴露）:
 *   7. isr_handler(ch, width)   ISR 入口，static，处理脉宽累加统计
 *
 * 数据管理职责:
 *   HAL 层负责所有运行时数据管理（inited/started 标志、脉宽累加统计、min/max 等）
 *   BSP 层仅做参数校验和调用转发，不持有任何运行时数据
 */

#ifndef HAL_PULSE_IN_H
#define HAL_PULSE_IN_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_gpio.h"
#include "hal_common_pulse_in.h"

/* SF32LB58X 平台：使用不透明类型 */
typedef void        GPTMR_Type;
typedef sv_uint32_t clock_name_t;

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */

/** @brief HAL层脉冲输入函数导出声明 */
#define EXTERN_SV_HAL_PULSE_IN extern

/** @brief 定时器计数频率: 1 MHz (每个 tick = 1 us) */
#define HAL_PULSE_TIMER_CLK_HZ          (1000000U)

/** @brief 脉冲输入通道最大数 */
#define HAL_PULSE_IN_CHANNEL_MAX        4U

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: HAL 层类型 (sv_hal_pulse_in_config_t) 已上移至 hal_common_pulse_in.h;
 *     读取数据载体 sv_pulse_in_capture_t 定义在公共层 common_pulse_in.h
 *     (HAL/BSP/Server 共用), 本文件不再重复定义。 */
/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化脉冲输入模块（全局，无参）
 * @note  1MHz 计数频率. 实际使用的定时器在资源表中确定:
 *        board.conf 已占用 GPTIM1~4 (RT hwtimer), 本模块只接管
 *        GPTIM5 / ATIM1 / ATIM2 三个自由定时器, 各自在首次 channel_init 时
 *        懒初始化 (开时钟/分频/模式/NVIC). ISR 在 HAL 内部自包含派发,
 *        不依赖 HAL_GPT_IC_CaptureCallback, 避免与 drv_button.c 冲突.
 * @retval SV_PULSE_IN_OK       成功
 * @retval SV_PULSE_IN_ERROR    已初始化/配置失败
 */
EXTERN_SV_HAL_PULSE_IN sv_pulse_in_err_t hal_pulse_in_init(void);

/**
 * @brief 初始化指定脉冲输入通道（GPIO pinmux + 定时器 IC 通道配置）
 * @param cfg  通道配置结构体指针
 * @retval SV_PULSE_IN_OK             成功
 * @retval SV_PULSE_IN_ERROR_PARAM    参数错误/通道号无效
 * @retval SV_PULSE_IN_ERROR          配置失败
 */
EXTERN_SV_HAL_PULSE_IN sv_pulse_in_err_t hal_pulse_in_channel_init(const sv_hal_pulse_in_config_t *cfg);

/**
 * @brief 反初始化指定脉冲输入通道
 * @param physical_ch  物理通道号 (0~27)
 * @retval SV_PULSE_IN_OK             成功
 * @retval SV_PULSE_IN_ERROR_PARAM    参数错误
 * @retval SV_PULSE_IN_ERROR          通道未初始化
 */
EXTERN_SV_HAL_PULSE_IN sv_pulse_in_err_t hal_pulse_in_channel_deinit(sv_uint8_t physical_ch);

/**
 * @brief 启动指定通道的输入捕获（中断模式）
 * @param physical_ch  物理通道号 (0~27)
 * @retval SV_PULSE_IN_OK             成功
 * @retval SV_PULSE_IN_ERROR_PARAM    参数错误
 * @retval SV_PULSE_IN_ERROR          通道未初始化
 */
EXTERN_SV_HAL_PULSE_IN sv_pulse_in_err_t hal_pulse_in_channel_start(sv_uint8_t physical_ch);

/**
 * @brief 停止指定通道的输入捕获
 * @param physical_ch  物理通道号 (0~27)
 * @retval SV_PULSE_IN_OK             成功
 * @retval SV_PULSE_IN_ERROR_PARAM    参数错误
 */
EXTERN_SV_HAL_PULSE_IN sv_pulse_in_err_t hal_pulse_in_channel_stop(sv_uint8_t physical_ch);

/**
 * @brief 读取指定通道的累计脉冲数据（计数信号量等待 + 无锁 SPSC 读，读取后内部统计自动清零）
 * @note  每个逻辑通道仅允许单一消费者调用本接口（无锁 SPSC 约束）。
 * @param physical_ch  物理通道号 (0~27)
 * @param data         输出数据指针
 * @retval SV_TRUE  读取成功, 本周期有脉冲数据
 * @retval SV_FALSE 无数据/通道无效/参数错误
 */
EXTERN_SV_HAL_PULSE_IN sv_bool_t hal_pulse_in_read(sv_uint8_t physical_ch, sv_pulse_in_capture_t *data);

#ifdef __cplusplus
}
#endif

#endif /* HAL_PULSE_IN_H */
