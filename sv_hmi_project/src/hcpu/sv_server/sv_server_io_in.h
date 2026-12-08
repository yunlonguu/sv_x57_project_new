/**
 * @file sv_server_io_in.h
 * @brief 数字输入服务层接口定义
 * @date 2026-03-23
 */

#ifndef SV_SERVER_IO_IN_H
#define SV_SERVER_IO_IN_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */

#include "sv_os.h"
#include "common_typedefs.h"
#include "sever_common_io_in.h"
#include "sv_bsp_io_in.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */

#define EXTERN_SV_SERVER_IO_IN extern

#define SERVER_IO_IN_PIN_MAX BSP_IO_IN_PHYSICAL_MAX

/** @brief IO输入统一调度周期(ms) - 由 sv_server_task 按此周期调用 sv_server_io_in_task */
#define SV_SERVER_IO_IN_PERIOD_MS    20U

/** @brief IO输入轮询间隔(ms) - 由统一调度线程按此周期触发单轮处理 */
#define SV_SERVER_IO_IN_POLL_INTERVAL_MS   10U

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: 无前缀类型 sv_io_in_active_t 已下移至 common_gpio.h;
 *     Server 层类型 (sv_server_io_in_cmd_t / sv_server_io_in_result_t /
 *     sv_server_io_in_default_cfg_t) 已下移至 sever_common_io_in.h,
 *     本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 配置数字输入（带滤波），单引脚逐个初始化
 * @param cfg 引脚配置参数指针
 * @return SV_IO_IN_OK:成功，其他:失败
 * @note 每次配置一个引脚，内部调用BSP完成引脚初始化并累积配置
 */
EXTERN_SV_SERVER_IO_IN sv_io_in_err_t sv_server_io_in_channel_init(sv_server_io_in_default_cfg_t *cfg);

/**
 * @brief 获取数字输入默认配置
 * @param channel 逻辑通道号
 * @return 默认配置指针（const，禁止修改）
 */
EXTERN_SV_SERVER_IO_IN const sv_server_io_in_default_cfg_t *sv_server_io_in_get_default_cfg(sv_uint8_t channel);

/**
 * @brief IO输入服务层轮询处理函数（单轮）
 * @param period 调度周期(ms)，由统一调度线程传入
 * @note 由统一调度线程(sv_server_task)周期性调用，每轮执行一次采样滤波和命令处理，
 *       内部由 io_in_run_enable 控制是否执行，start()/stop() 只切换该标志。
 */
EXTERN_SV_SERVER_IO_IN void sv_server_io_in_task(sv_uint32_t period);

/**
 * @brief 初始化数字输入服务层（创建队列）
 * @return SV_IO_IN_OK: 成功, 其他: 失败
 */
EXTERN_SV_SERVER_IO_IN sv_io_in_err_t sv_server_io_in_init(void);

/**
 * @brief 启动数字输入服务
 * @return SV_IO_IN_OK:成功
 */
EXTERN_SV_SERVER_IO_IN sv_io_in_err_t sv_server_io_in_start(void);

/**
 * @brief 停止数字输入服务
 * @return SV_IO_IN_OK:成功
 */
EXTERN_SV_SERVER_IO_IN sv_io_in_err_t sv_server_io_in_stop(void);

/**
 * @brief 复位数字输入服务层
 * @return SV_IO_IN_OK: 成功
 */
EXTERN_SV_SERVER_IO_IN sv_io_in_err_t sv_server_io_in_reset(void);

/**
 * @brief 从数字输入服务读取消息
 * @param msg 结果消息指针
 * @return SV_OS_OK: 成功, SV_OS_ERROR: 队列为空
 */
EXTERN_SV_SERVER_IO_IN sv_err_t sv_server_io_in_read_msg(sv_server_io_in_result_t *msg);

/**
 * @brief 反初始化数字输入服务层（删除线程/队列）
 * @return SV_IO_IN_OK:成功
 */
EXTERN_SV_SERVER_IO_IN sv_io_in_err_t sv_server_io_in_deinit(void);

#ifdef __cplusplus
}
#endif

#endif /* SV_SERVER_IO_IN_H */
