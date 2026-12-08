/**
 * @file sv_server.h
 * @brief 服务层总接口定义
 * @date 2026-01-14
 */

#ifndef SV_SERVER_H
#define SV_SERVER_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "sv_os.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */

#define EXTERN_SV_SERVER extern

/** @brief 服务层管理线程栈大小 (字节) */
#define SV_SERVER_TASK_STACK_SIZE    4048U

/** @brief 服务层管理线程优先级 */
#define SV_SERVER_TASK_PRIORITY      10U

/** @brief 统一调度线程基准节拍 (ms); 须为所有外设周期的最大公约数,
 *         取 1ms 以兼容 pulse_in 的 2ms (uart/adc/io_in 分别为 5/10/20ms) */
#define SV_SERVER_TASK_PERIOD_MS     1U

/** @brief 注册任务表最大容量 (避免动态分配) */
#define SV_SERVER_MAX_TASKS          8U

/** @brief 调度周期档: 推荐周期宏下放到各自模块头文件, 供用户注册任务时取用
 *         (sv_server_uart/adc/io_in.h 中的 SV_SERVER_*_PERIOD_MS);
 *         pulse_in 周期直接复用 sv_server_pulse_in.h 中的 SV_SERVER_PULSE_IN_POLL_INTERVAL_MS */

/* ======================================================================
 * 外部变量声明 (External Variable Declarations)
 * ====================================================================== */

/** @brief 应用层配置完成信号量 */
EXTERN_SV_SERVER sv_sem_t xConfigCompleteSemaphore;

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief 服务层周期任务枚举 (用户视角的外设任务)
 * @note 仅包含由统一调度器 (管理线程) 驱动的周期任务;
 *       CAN / LCD / NVM / SLEEP / BLUETOOTH / WIFI 使用各自独立线程, 不在本枚举内
 */
typedef enum {
    SV_SERVER_TASK_ADC = 0,       /* ADC 采样任务            */
    SV_SERVER_TASK_UART,          /* UART 收发任务           */
    SV_SERVER_TASK_IO_IN,         /* IO 输入采样任务         */
    SV_SERVER_TASK_PULSE_IN,      /* 脉冲输入采样任务        */
    SV_SERVER_TASK_FREE,          /* 空闲占位任务 1 (空实现) */
    SV_SERVER_TASK_FREE1,         /* 空闲占位任务 2 (空实现) */
    SV_SERVER_TASK_FREE2,         /* 空闲占位任务 3 (空实现) */
    SV_SERVER_TASK_FREE3,         /* 空闲占位任务 4 (空实现) */
    SV_SERVER_TASK_MAX            /* 任务枚举总数 (8, 与 SV_SERVER_MAX_TASKS 对齐) */
} sv_server_task_id_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化服务层
 * @return SV_OK: 成功, 其他: 失败
 * @note 依次初始化各子模块服务层并创建后台任务, 当前为 TODO 骨架
 */
EXTERN_SV_SERVER sv_err_t sv_server_init(void);

/**
 * @brief 反初始化服务层
 * @return SV_OK: 成功
 * @note 释放资源、停止后台任务, 当前为 TODO 骨架
 */
EXTERN_SV_SERVER sv_err_t sv_server_deinit(void);

/**
 * @brief 注册一个外设周期任务到统一调度器 (用户接口)
 * @param[in] task      外设任务枚举 (sv_server_task_id_t)
 * @param[in] period_ms 调度周期 (ms), 须为基准节拍 SV_SERVER_TASK_PERIOD_MS(1ms) 的整数倍
 * @param[in] delay_ms  首次相位偏移 (ms), 须为基准节拍整数倍, 用于错峰
 * @return SV_OK: 注册成功; 其他: 枚举非法 / 参数非法 / 注册表满
 * @note 调用方只需给出"任务 + 周期 + 偏差", 无需关心任务函数指针
 *       (内部按枚举查表得到实际回调);
 *       建议在 sv_server_init() 之后、系统启动阶段一次性注册;
 *       参考周期/偏差: ADC(10ms, 3ms) / UART(5ms, 0ms) /
 *                      IO_IN(20ms, 5ms) / PULSE_IN(2ms, 7ms)
 */
EXTERN_SV_SERVER sv_err_t sv_server_task_add(sv_server_task_id_t task,
                                            sv_uint32_t period_ms,
                                            sv_uint32_t delay_ms);

#ifdef __cplusplus
}
#endif

#endif /* SV_SERVER_H */