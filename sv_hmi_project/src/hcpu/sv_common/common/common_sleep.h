/**
 * @file common_sleep.h
 * @brief 休眠/唤醒 通用层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 *
 * @note 本文件定义休眠模块的通用错误码、休眠/唤醒枚举与回调函数类型,
 *       HAL层/BSP层/Server层/App层共用
 */

#ifndef COMMON_SLEEP_H
#define COMMON_SLEEP_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_COMMON_SLEEP extern

/** @brief PB 引脚域起始号 (SF32LB58X: PB 组 = 96 + 引脚号) */
#define SV_SLEEP_PB_PIN_BASE        (96U)

/** @brief PB 组唤醒脚起始组内引脚号 (PIN0=PB54=54) */
#define SV_SLEEP_PB_WAKEUP_PIN_BASE (54U)

/** @brief PA 组唤醒脚起始组内引脚号 (PIN6=PA64=64) */
#define SV_SLEEP_PA_WAKEUP_PIN_BASE (64U)

/** @brief PA 组唤醒脚对应的物理通道起始号 (PIN6 → 通道6) */
#define SV_SLEEP_PA_WAKEUP_CH_BASE  (6U)

/**
 * @brief 根据组内引脚号计算物理通道号 (对应 s_sleep_resource 数组下标)
 * @param pin 组内引脚号 (如 PB59 → 59)
 * @return 物理通道号 (s_sleep_resource 下标)
 * @note s_sleep_resource 按 AON 唤醒源 PIN0~PIN11 顺序排列:
 *       PIN0~5  (PB54~PB59, 组内引脚号 54~59) → 通道 0~5
 *       PIN6~11 (PA64~PA69, 组内引脚号 64~69) → 通道 6~11
 */
#define SV_SLEEP_GET_PHYSICAL_CH(pin) \
    (((pin) >= SV_SLEEP_PA_WAKEUP_PIN_BASE) \
        ? ((pin) - SV_SLEEP_PA_WAKEUP_PIN_BASE + SV_SLEEP_PA_WAKEUP_CH_BASE) \
        : ((pin) - SV_SLEEP_PB_WAKEUP_PIN_BASE))

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief 休眠模块错误码
 * @note 错误码范围: -100 ~ -199 (sleep 模块通用)
 */
typedef enum {
    SV_SLEEP_OK                  = 0,    /* 操作成功                    */
    SV_SLEEP_ERROR               = -100, /* 通用错误                    */
    SV_SLEEP_ERROR_NOT_DEFINE    = -101, /* 设备不存在                  */
    SV_SLEEP_ERROR_NOT_INIT      = -102, /* 未初始化                    */
    SV_SLEEP_ERROR_PARAM         = -103, /* 参数错误                    */
    SV_SLEEP_ERROR_BUSY          = -104, /* 设备忙/休眠中               */
    SV_SLEEP_ERROR_TIMEOUT       = -105, /* 超时错误                    */
} sv_sleep_err_t;

/**
 * @brief 通用休眠方式枚举
 */
typedef enum {
    SV_SLEEP_MODE_SHUTDOWN = 0, /* 关机 (Shutdown) */
    SV_SLEEP_MODE_STANDBY,      /* 待机 (Standby) */
    SV_SLEEP_MODE_STOP,         /* 停止 (Stop) */
    SV_SLEEP_MODE_MAX           /* 休眠方式个数 */
} sv_sleep_mode_t;

/**
 * @brief 通用唤醒触发模式枚举
 */
typedef enum {
    SV_SLEEP_WAKEUP_MODE_HIGH = 0,      /* 高电平唤醒 */
    SV_SLEEP_WAKEUP_MODE_LOW,           /* 低电平唤醒 */
    SV_SLEEP_WAKEUP_MODE_POS_EDGE,      /* 上升沿唤醒 */
    SV_SLEEP_WAKEUP_MODE_NEG_EDGE,      /* 下降沿唤醒 */
    SV_SLEEP_WAKEUP_MODE_DOUBLE_EDGE,   /* 双沿唤醒 */
    SV_SLEEP_WAKEUP_MODE_MAX            /* 唤醒模式个数 */
} sv_sleep_wakeup_mode_t;

/**
 * @brief 通用唤醒源类型枚举
 * @note 仅支持 IO / 定时器 / UART 三类唤醒源
 */
typedef enum {
    SV_SLEEP_WAKEUP_SRC_IO = 0,     /* IO 唤醒 */
    SV_SLEEP_WAKEUP_SRC_TIMER,      /* 定时器唤醒 */
    SV_SLEEP_WAKEUP_SRC_UART,       /* 串口 (UART) 唤醒 */
    SV_SLEEP_WAKEUP_SRC_MAX         /* 唤醒源类型个数 */
} sv_sleep_wakeup_src_t;

/**
 * @brief 休眠条件判断回调函数类型
 * @return SV_TRUE:  满足休眠条件, 可以进入休眠
 *         SV_FALSE: 不满足休眠条件, 继续等待
 * @note  由 App 层实现, 休眠管理线程定期调用此回调判断是否该休眠
 *        回调应快速返回 (禁止阻塞/延时), 仅做条件判断
 */
typedef sv_bool_t (*sv_sleep_condition_fn_t)(void);

/**
 * @brief 执行休眠回调函数类型
 * @note  由 App 层实现, 休眠条件满足后由休眠管理线程调用,
 *        执行实际的休眠流程 (关闭外设、进入低功耗等)
 */
typedef void (*sv_sleep_action_fn_t)(void);

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* COMMON_SLEEP_H */
