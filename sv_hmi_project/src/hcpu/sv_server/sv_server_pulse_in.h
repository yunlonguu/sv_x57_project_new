/**
 * @file sv_server_pulse_in.h
 * @brief 脉冲输入服务层接口定义（优化版）
 * @date 2026-04-01
 */

#ifndef SV_SERVER_PULSE_IN_H
#define SV_SERVER_PULSE_IN_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */

#include "sv_os.h"
#include "common_typedefs.h"
#include "sever_common_pulse_in.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */

#define EXTERN_SV_SERVER_PULSE_IN extern

/** @brief 脉冲输入调度周期(ms), 由统一调度框架 sv_server_task 按此周期调用 sv_server_pulse_in_task */
#define SV_SERVER_PULSE_IN_POLL_INTERVAL_MS   2U

/** @brief 服务层默认采样周期(ms) */
#define SV_SERVER_PULSE_IN_DEFAULT_PERIOD_MS     50U

/** @brief 服务层默认滤波采样次数 */
#define SV_SERVER_PULSE_IN_DEFAULT_SAMPLE_NUM    8U

/** @brief 服务层默认滤波器类型 (去极值滤波) */
#define SV_SERVER_PULSE_IN_DEFAULT_FILTER_TYPE   SV_PULSE_IN_FILTER_TYPE2

/** @brief 服务层默认值类型 (滤波后的值) */
#define SV_SERVER_PULSE_IN_DEFAULT_VALUE_TYPE    SV_PULSE_IN_VALUE_FILTER

/**
 * @brief 无信号检测阈值（连续多少个采样周期无脉冲则判定为无信号）
 */
#define PULSE_IN_NO_SIGNAL_THRESHOLD    5

/** @brief BSP层定时器计数频率: 1MHz (每个tick = 1us) */
#define SV_PULSE_IN_BSP_CLOCK_HZ        (1000000u)

/**
 * @brief 单个采样周期内最多读取的样本数上限
 * @note HAL 层 read 接口为"单次读一个样本", Server 需循环调用至读空。
 *       本上限防止高频输入时单次采样占用过长时间, 阻塞同任务内其他通道。
 * @note 取值与 HAL 层环形缓冲容量 (64) 对齐, 保证一个周期内可将缓冲读空。
 */
#define SV_SERVER_PULSE_IN_MAX_READ_PER_CYCLE    (64u)

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: 无前缀类型 (sv_pulse_in_filter_type_t / sv_pulse_in_value_type_t)
 *     已下移至 common_pulse_in.h;
 *     Server 层类型 (sv_server_pulse_in_result_t / sv_server_pulse_in_callback_t /
 *     sv_server_pulse_in_default_cfg_t)
 *     已下移至 sever_common_pulse_in.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 配置脉冲输入服务层
 * @param cfg 脉冲输入配置参数指针
 * @return SV_PULSE_IN_OK: 成功, 其他: 失败
 */
EXTERN_SV_SERVER_PULSE_IN sv_pulse_in_err_t sv_server_pulse_in_channel_init(sv_server_pulse_in_default_cfg_t *cfg);

/**
 * @brief 初始化脉冲输入服务层 (BSP 全局 init + 数据结构初始化)
 * @return SV_PULSE_IN_OK: 成功, 其他: 失败
 * @note 不再创建独立线程; 周期采样由统一调度框架 sv_server_task 调用 sv_server_pulse_in_task
 */
EXTERN_SV_SERVER_PULSE_IN sv_pulse_in_err_t sv_server_pulse_in_init(void);

/**
 * @brief 脉冲输入单轮处理函数 (由统一调度框架 sv_server_task 周期调用)
 * @param period 调度周期 (ms)
 * @note 每被调用一次执行一轮采样/滤波/回调, 内部不再自循环
 */
EXTERN_SV_SERVER_PULSE_IN void sv_server_pulse_in_task(sv_uint32_t period);

/**
 * @brief 注册脉冲输入回调函数
 * @param channel 通道号
 * @param callback 回调函数指针（NULL表示注销）
 * @return SV_TRUE: 成功, SV_FALSE: 失败
 * 
 * @details 当通道有新数据时，会调用注册的回调函数
 * @note 回调函数会在Service层的任务上下文中调用，可安全访问FreeRTOS API
 */
EXTERN_SV_SERVER_PULSE_IN sv_bool_t sv_server_pulse_in_register_callback(
    sv_uint8_t channel,
    sv_server_pulse_in_callback_t callback);

/**
 * @brief 启动所有通道的脉冲输入服务
 * @return SV_PULSE_IN_OK: 成功, 其他: 失败
 * @note 内部设置使能标志 + 调用 BSP 层启动硬件输入捕获
 */
EXTERN_SV_SERVER_PULSE_IN sv_pulse_in_err_t sv_server_pulse_in_start(void);

/**
 * @brief 停止所有通道的脉冲输入服务
 * @return SV_PULSE_IN_OK: 成功
 * @note 内部清除使能标志 + 调用 BSP 层停止硬件输入捕获
 */
EXTERN_SV_SERVER_PULSE_IN sv_pulse_in_err_t sv_server_pulse_in_stop(void);

/**
 * @brief 反初始化脉冲输入服务（停止所有通道，线程由 sv_server.c 统一管理）
 * @return SV_PULSE_IN_OK: 成功
 */
EXTERN_SV_SERVER_PULSE_IN sv_pulse_in_err_t sv_server_pulse_in_deinit_all(void);

/**
 * @brief 获取指定通道的默认配置（采集参数取自BSP板级默认值）
 * @param channel 通道号
 * @retval 非NULL 成功, 返回默认配置指针
 * @retval NULL    通道号无效
 * @note 返回指向内部static缓冲区的指针, 非线程安全; 调用者应在下次调用前完成拷贝
 */
EXTERN_SV_SERVER_PULSE_IN const sv_server_pulse_in_default_cfg_t *
    sv_server_pulse_in_get_default_cfg(sv_uint8_t channel);

#ifdef __cplusplus
}
#endif

#endif /* SV_SERVER_PULSE_IN_H */