/**
 * @file sv_period_sched_lib_cfg.h
 * @brief 通用周期发送调度库 — 编译期配置
 * @date 2026-09-09
 *
 * @note 风格对齐 sv_fifo_cfg.h: 纯宏定义 + 头文件保护, 不依赖任何其它头文件
 */

#ifndef _SV_PERIOD_SCHED_LIB_CFG_H_
#define _SV_PERIOD_SCHED_LIB_CFG_H_

/* ======================================================================
 * 容量配置 (Capacity Configuration)
 * ====================================================================== */

/** @brief 库内部管理的调度器句柄最大数量 (即最多同时存在几个调度线程) */
#define SV_PSCHED_CFG_MAX_HANDLE        4U

/** @brief 单个调度器句柄下最大注册条目数 (同时是单 tick 最大候选数) */
#define SV_PSCHED_CFG_MAX_ITEMS         32U

/** @brief 默认调度节拍 (ms); 未配置 tick_ms 时使用 */
#define SV_PSCHED_CFG_DEF_TICK_MS       1U

/** @brief 默认每 tick 最多触发回调次数; 未配置 budget 时使用 */
#define SV_PSCHED_CFG_DEF_BUDGET        1U

/** @brief 默认内部线程栈大小 (字节); 未配置 stack_size 时使用 */
#define SV_PSCHED_CFG_DEF_STACK_SIZE    2048U

/** @brief 默认内部线程优先级; 未配置 priority 时使用
 *  @note RT-Thread 数值越小优先级越高。8 明显高于常规 app 任务(15) 与
 *        Server 轮询线程(29), 以保证周期判定尽可能准时 */
#define SV_PSCHED_CFG_DEF_PRIORITY      8U

#endif /* _SV_PERIOD_SCHED_LIB_CFG_H_ */
