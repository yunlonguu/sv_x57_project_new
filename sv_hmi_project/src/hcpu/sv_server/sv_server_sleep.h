/**
 * @file sv_server_sleep.h
 * @brief 休眠/唤醒服务层接口定义
 * @date 2026-08-11
 *
 * @note 架构:
 *       App 层传入两个回调 → Server 层管理线程循环判断
 *       - condition_fn: 休眠条件判断 (App 层实现, 例如"无操作30秒")
 *       - action_fn:    执行休眠动作 (App 层实现, 例如"关外设→低功耗")
 *
 *       Server 层线程: while(1) { if (condition_fn()) { action_fn(); } }
 */

#ifndef SV_SERVER_SLEEP_H
#define SV_SERVER_SLEEP_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "sever_common_sleep.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_SERVER_SLEEP             extern

/** @brief 休眠管理线程栈大小 (字节) */
#define SV_SERVER_SLEEP_TASK_STACK_SIZE    2048U

/** @brief 休眠管理线程优先级 */
#define SV_SERVER_SLEEP_TASK_PRIORITY      5U

/** @brief 休眠条件检查间隔 (ms) */
#define SV_SERVER_SLEEP_CHECK_INTERVAL_MS  500U

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: Server 层类型 (sv_server_sleep_default_cfg_t) 已下移至 sever_common_sleep.h,
 *     本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化指定休眠唤醒通道
 * @param cfg 休眠配置参数 (输入, 含 channel 字段)
 * @return SV_SLEEP_OK:成功，其他:失败
 * @note TODO: 校验并下传配置到 BSP 层
 */
EXTERN_SV_SERVER_SLEEP sv_sleep_err_t sv_server_sleep_channel_init(
    const sv_server_sleep_default_cfg_t *cfg);

/**
 * @brief 获取休眠板载默认配置
 * @param channel 休眠唤醒逻辑通道号
 * @return 默认配置指针，NULL表示通道号无效
 * @note TODO: 从 BSP 层读取默认值并赋值到 Server 层结构体, 类型完全解耦
 */
EXTERN_SV_SERVER_SLEEP const sv_server_sleep_default_cfg_t *sv_server_sleep_get_default_cfg(
    sv_uint8_t channel);

/**
 * @brief 初始化休眠服务层
 * @return SV_SLEEP_OK: 成功, 其他: 失败
 * @note  创建休眠管理线程
 */
EXTERN_SV_SERVER_SLEEP sv_sleep_err_t sv_server_sleep_init(void);

/**
 * @brief 反初始化休眠服务层
 * @return SV_SLEEP_OK: 成功
 * @note  删除休眠管理线程
 */
EXTERN_SV_SERVER_SLEEP sv_sleep_err_t sv_server_sleep_deinit(void);

/**
 * @brief 开始休眠 (启动休眠管理/使能休眠)
 * @return SV_SLEEP_OK: 成功, 其他: 失败
 * @note TODO: 使能休眠管理逻辑, 开始监听休眠条件
 */
EXTERN_SV_SERVER_SLEEP sv_sleep_err_t sv_server_sleep_start(void);

/**
 * @brief 停止休眠 (停止休眠管理/阻止休眠)
 * @return SV_SLEEP_OK: 成功, 其他: 失败
 * @note TODO: 禁用休眠管理逻辑, 阻止系统进入休眠
 */
EXTERN_SV_SERVER_SLEEP sv_sleep_err_t sv_server_sleep_stop(void);

/**
 * @brief 进入低功耗 (通知各模块并进入休眠)
 * @return SV_SLEEP_OK: 成功, 其他: 失败
 * @note TODO: 调用 BSP 层进入休眠流程
 */
EXTERN_SV_SERVER_SLEEP sv_sleep_err_t sv_server_sleep_enter(void);

/**
 * @brief 退出低功耗 (从休眠/关机中唤醒恢复)
 * @return SV_SLEEP_OK: 成功, 其他: 失败
 * @note TODO: 调用 BSP 层退出低功耗流程
 */
EXTERN_SV_SERVER_SLEEP sv_sleep_err_t sv_server_sleep_exit(void);

#ifdef __cplusplus
}
#endif

#endif /* SV_SERVER_SLEEP_H */
