/**
 * @file sv_server_adc.h
 * @brief ADC服务层接口定义
 * @date 2026-01-14
 */

#ifndef SV_SERVER_ADC_H
#define SV_SERVER_ADC_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */

#include "common_typedefs.h"
#include "sever_common_adc.h"
#include "sv_bsp_adc.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */

#define EXTERN_SV_SERVER_ADC extern

/** @brief ADC统一调度周期(ms) - 由 sv_server_task 按此周期调用 sv_server_adc_task */
#define SV_SERVER_ADC_PERIOD_MS      10U

/** @brief ADC滤波器数据缓冲区大小 (即 sample_num 允许的最大值) */
#define SV_ADC_FILTER_DATA_SIZE      24

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: ADC 结果与配置结构体 (sv_server_adc_result_t / sv_server_adc_default_cfg_t)
 *     已下移至公共层 sever_common_adc.h, 本文件不再重复定义。 */

/**
 * @brief ADC通用配置参数
 * @note 类型 sv_adc_cfg_t 定义在公共层 sever_common_adc.h (BSP/Server 共用), 本文件不重复定义
 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化ADC服务层（创建队列、初始化内存数据结构）
 * @return SV_ADC_OK:成功，其他:失败
 * @note 应在 sv_server_adc_channel_init() 之前调用，仅需调用一次
 */
EXTERN_SV_SERVER_ADC sv_adc_err_t sv_server_adc_init(void);

/**
 * @brief 配置ADC服务层（单通道逐个配置）
 * @param cfg ADC单通道默认配置指针 (输入)
 * @return SV_ADC_OK:成功，其他:失败
 * @note 每次配置一个通道，内部调用BSP完成硬件初始化并累积配置
 */
EXTERN_SV_SERVER_ADC sv_adc_err_t sv_server_adc_channel_init(sv_server_adc_default_cfg_t *cfg);

/**
 * @brief 启动ADC服务
 * @return SV_ADC_OK:成功，其他:失败
 */
EXTERN_SV_SERVER_ADC sv_adc_err_t sv_server_adc_start(void);

/**
 * @brief 停止ADC服务
 * @return SV_ADC_OK:成功，其他:失败
 */
EXTERN_SV_SERVER_ADC sv_adc_err_t sv_server_adc_stop(void);

/**
 * @brief 复位ADC服务层
 * @return SV_ADC_OK:成功，其他:失败
 */
EXTERN_SV_SERVER_ADC sv_adc_err_t sv_server_adc_reset(void);

/**
 * @brief 反初始化ADC服务层
 * @param channel ADC通道号（预留参数，当前未使用）
 * @return SV_ADC_OK:成功，其他:失败
 */
EXTERN_SV_SERVER_ADC sv_adc_err_t sv_server_adc_deinit(sv_uint8_t channel);

/**
 * @brief 从ADC服务读取消息
 * @param msg 结果消息指针
 * @return SV_OS_OK: 成功, SV_OS_ERROR: 队列为空
 * @note 结果为全局混合队列，读取后需通过 msg->channel 判断数据来源通道
 */
EXTERN_SV_SERVER_ADC sv_err_t sv_server_adc_read_msg(sv_server_adc_result_t *msg);

/**
 * @brief ADC服务层轮询处理函数（单轮）
 * @param period 调度周期(ms)，由统一调度线程传入
 * @note 由统一调度线程(sv_server_task)周期性调用，每轮执行一次采样+命令处理，
 *       内部由 adc_run_enable 控制是否工作，start()/stop() 只切换该标志。
 */
EXTERN_SV_SERVER_ADC void sv_server_adc_task(sv_uint32_t period);

/**
 * @brief 获取ADC板载默认配置
 * @param channel ADC通道号
 * @return 默认配置指针（server层参数 + BSP层精度），NULL表示通道号无效
 */
EXTERN_SV_SERVER_ADC const sv_server_adc_default_cfg_t *sv_server_adc_get_default_cfg(sv_uint8_t channel);

#ifdef __cplusplus
}
#endif

#endif /* SV_SERVER_ADC_H */