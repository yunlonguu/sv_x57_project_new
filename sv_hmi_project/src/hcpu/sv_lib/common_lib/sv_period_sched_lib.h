/**
 * @file sv_period_sched_lib.h
 * @brief 通用周期发送调度库 — 注册周期事件, 周期到自动触发回调
 * @date 2026-09-09
 *
 * @note 句柄模型: 业务不分配任何内存, 由库内部静态池管理调度器实例。
 *       相位偏移、冲突避让、优先级仲裁、预算顺延全部由库内部决定。
 *
 * -------------------------------------------------------------------
 * 一、解决什么问题
 * -------------------------------------------------------------------
 * 多路周期报文 (如 CAN 的 5ms/10ms/15ms/50ms/100ms) 在同一时刻到期时,
 * 会造成发送突发与总线尖峰。LCM(5,10,15,50,100)=300ms, 在 t=0/300/600…
 * 各组必然同时到期, 必须错开发送。
 *
 * -------------------------------------------------------------------
 * 二、业务怎么用 (只有 3 个函数)
 * -------------------------------------------------------------------
 * @code
 *   // 1. 定义回调: 周期到了就发一帧
 *   static void can_msg_emit(void *arg)
 *   {
 *       const sv_can_message_t *frame = (const sv_can_message_t *)arg;
 *       (void)sv_server_can_write_msg(APP_CAN_CH1, frame);
 *   }
 *
 *   static sv_period_sched_t *s_can_sched;   // 句柄指针, 由库分配
 *
 *   void app_can_period_init(void)
 *   {
 *       sv_period_sched_cfg_t cfg = {
 *           .name     = "can_tx",
 *           .tick_ms  = 1U,
 *           .budget   = 3U
 *           // stack_size / priority 填 0 → 用库默认值 2048 / 8 (高优先级)
 *       };
 *       sv_psched_item_cfg_t item = {
 *           .name          = "msg_100ms",
 *           .period_ms     = 100U,
 *           .offset_max_ms = 0U,      // 0 = 允许库在 [0,100) 内自选相位
 *           .prio          = 4U,
 *           .emit          = can_msg_emit,
 *           .arg           = &s_frame_100ms
 *       };
 *
 *       // 2. 创建句柄 (库内部建高优先级线程, 空间由库管理)
 *       s_can_sched = sv_period_sched_create(&cfg);
 *       if (s_can_sched == SV_NULL) { return; }
 *
 *       // 3. 注册周期事件 (可注册多个)
 *       (void)sv_period_sched_register(s_can_sched, &item);
 *
 *       // 不再使用时摧毁 (回收线程与句柄)
 *       // (void)sv_period_sched_destroy(s_can_sched);
 *   }
 * @endcode
 *
 * -------------------------------------------------------------------
 * 三、offset_max_ms 语义 (业务唯一需要决策的"偏移"参数)
 * -------------------------------------------------------------------
 *   0     : 不限制, 库在 [0, period_ms) 内自动挑最优相位 (推荐)
 *   N > 0 : 库只能在 [0, N) 窗口内挑相位 (想控制相位抖动上限时使用)
 *
 * -------------------------------------------------------------------
 * 四、重要约定
 * -------------------------------------------------------------------
 *   1. 先注册者优先挑相位, 建议业务按优先级从高到低顺序注册
 *   2. emit 回调在库内部线程上下文执行, 禁止阻塞 / 禁止耗时 / 禁止打日志
 *   3. 建议在系统启动阶段完成注册; 运行期注册由库内部临界区保证安全
 *   4. 禁止在 emit 回调内调用 sv_period_sched_destroy() (自删除, 未定义行为)
 *   5. 本库依赖 RTOS (内部自建线程), 裸机后端不可用
 *   6. 句柄空间由库内部静态池分配, 业务不得自行 free 或访问句柄成员
 */

#ifndef _SV_PERIOD_SCHED_LIB_H_
#define _SV_PERIOD_SCHED_LIB_H_

#include "common_typedefs.h"
#include "sv_os.h"
#include "sv_period_sched_lib_cfg.h"

/*
 * 本库内部自建心跳线程, 裸机后端下 sv_thread_t 等类型不成立。
 * 此处提前报错, 避免用户看到难以定位的 "unknown type name" 编译错误。
 */
#if (SV_BOARD_OS_TYPE == SV_OS_BACKEND_BAREMETAL)
#error "sv_period_sched_lib requires an RTOS backend (internal thread), bare metal unsupported"
#endif

#ifdef _SV_PERIOD_SCHED_LIB_C_
    #define EXTERN_SV_PSCHED
#else
    #define EXTERN_SV_PSCHED extern
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief 周期到触发的回调
 * @param arg 注册时传入的用户上下文
 * @note 在库内部调度线程上下文执行, 禁止阻塞 / 耗时 / 打日志
 */
typedef void (*sv_psched_emit_cb_t)(void *arg);

/**
 * @brief 事件条目触发后的发送模式
 * @note 仅对 is_event=1 的条目生效; 由 sv_period_sched_trigger() 激活后按此模式发送
 */
typedef enum {
    SV_PSCHED_EVENT_SINGLE = 0,  /**< 触发后发 1 帧即回待触发态            */
    SV_PSCHED_EVENT_BURST,      /**< 触发后连发 event_count 帧, 间隔 event_period_ms */
    SV_PSCHED_EVENT_HOLD        /**< 按 event_period_ms 持续周期发送, 直到 stop */
} sv_psched_event_mode_t;

/**
 * @brief 调度器句柄 (库内部管理, 业务仅作不透明指针传递)
 * @note 句柄指向库内部的静态实例池元素, 业务禁止解引用或访问成员
 */
typedef struct sv_period_sched_obj sv_period_sched_t;

/**
 * @brief 调度器创建配置
 * @note 未配置的字段 (填 0) 由库使用 sv_period_sched_lib_cfg.h 中的默认值
 */
typedef struct {
    const char  *name;          /**< 调度器名称 (日志 + 线程名), 最长受 RT_NAME_MAX=8 限制 */
    sv_uint16_t  tick_ms;       /**< 调度节拍 (ms); 0 = 用默认值 1ms                      */
    sv_uint8_t   budget;        /**< 每 tick 最多触发几次回调; 0 = 用默认值 1             */
    sv_uint32_t  stack_size;    /**< 内部线程栈大小 (字节); 0 = 用默认值 2048             */
    sv_uint8_t   priority;      /**< 内部线程优先级; 0 = 用默认值 8 (高优先级)            */
} sv_period_sched_cfg_t;

/**
 * @brief 单条周期事件配置
 */
typedef struct {
    const char         *name;           /**< 事件名 (日志用)                            */
    sv_uint16_t         period_ms;      /**< 周期 (ms), 周期条目必须 > 0; 事件条目可填 0 */
    sv_uint16_t         offset_max_ms;  /**< 允许偏移窗口 (ms), 0 = 库在 [0,period) 自选 */
    sv_uint8_t          prio;           /**< 优先级, 0 最高                             */
    sv_psched_emit_cb_t emit;           /**< 周期到触发的回调 (必填)                    */
    void               *arg;            /**< 回调用户上下文                             */
    sv_bool_t           is_event;       /**< 1 = 事件条目 (由 trigger 激活, 非周期驱动) */
    sv_psched_event_mode_t event_mode;  /**< 事件发送模式: SINGLE/BURST/HOLD           */
    sv_uint16_t         event_count;    /**< BURST: 突发帧数; SINGLE 忽略; HOLD 忽略    */
    sv_uint16_t         event_period_ms;/**< BURST 帧间隔 / HOLD 周期 (ms)              */
} sv_psched_item_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 创建调度器句柄 (库内部自动创建并启动高优先级心跳线程)
 * @param cfg 创建配置指针 (输入); 传 SV_NULL 时使用全默认配置
 * @return 非 NULL: 调度器句柄; NULL: 创建失败 (句柄池满 / 线程创建失败)
 *
 * @note 开辟的空间由库内部静态池管理, 业务无需也不得自行分配或释放;
 *       库最大同时支持 SV_PSCHED_CFG_MAX_HANDLE 个句柄
 * @note 库内部线程优先级默认 8 (RT-Thread 数值越小越高), 明显高于常规
 *       app 任务(15) 与 Server 轮询线程(29), 以最大程度保证发送时机准时
 * @note 未配置的字段由库使用默认值: tick=1ms / budget=1 / stack=2048 / prio=8
 */
EXTERN_SV_PSCHED sv_period_sched_t *sv_period_sched_create(const sv_period_sched_cfg_t *cfg);

/**
 * @brief 注册一条周期事件到指定调度器 (相位偏移由库自动分配)
 * @param sched sv_period_sched_create() 返回的句柄 (输入)
 * @param item  事件配置指针 (输入)
 * @return >=0: 槽位号, <0: 失败 (负的 sv_err_t, 如 -SV_ERROR_PARAM / -SV_ERROR_NO_MEMORY)
 *
 * @note 库按 gcd 数论判据, 在 item->offset_max_ms 允许窗口内自动挑选
 *       与已注册条目冲突最小的相位, 业务无需关心具体 offset
 * @note 新条目主动避让所有已注册条目, 因此建议按优先级从高到低顺序注册
 * @note 注册后立即参与调度
 */
EXTERN_SV_PSCHED sv_int32_t sv_period_sched_register(sv_period_sched_t          *sched,
                                                     const sv_psched_item_cfg_t *item);

/**
 * @brief 激活一条事件条目 (值变化时才调用的外部接口)
 * @param sched sv_period_sched_create() 返回的句柄 (输入)
 * @param slot  sv_period_sched_register() 返回的槽位号 (输入)
 * @return SV_OK 成功, SV_ERROR_PARAM 参数非法 / 该槽非事件条目 / 已失效
 *
 * @note 调用方在"业务数据发生变化"处调用本函数, 库按注册时的 event_mode 完成发送:
 *       SINGLE -> 发 1 帧后回待触发; BURST -> 连发 event_count 帧(间隔 event_period_ms);
 *       HOLD   -> 按 event_period_ms 持续周期发送, 直到 sv_period_sched_stop()
 * @note 重复 trigger 会重置发送序列 (值持续变化则持续重发), 1ms 内多次触发仅合并为一次激活
 * @note 时间复杂度 O(1), 临界区内仅写 next_tick/remain, 不影响周期调度实时性
 */
EXTERN_SV_PSCHED sv_err_t sv_period_sched_trigger(sv_period_sched_t *sched, sv_int32_t slot);

/**
 * @brief 停止一条 HOLD 模式事件条目 (仅对 HOLD 有意义, 其余模式忽略)
 * @param sched sv_period_sched_create() 返回的句柄 (输入)
 * @param slot  sv_period_sched_register() 返回的槽位号 (输入)
 * @return SV_OK 成功, SV_ERROR_PARAM 参数非法 / 该槽非事件条目 / 已失效
 *
 * @note 调用后该事件条目回到待触发态, 不再周期发送, 直到下次 trigger 重新激活
 * @note SINGLE/BURST 模式发送完自动回待触发, 无需调用本函数
 */
EXTERN_SV_PSCHED sv_err_t sv_period_sched_stop(sv_period_sched_t *sched, sv_int32_t slot);

/**
 * @brief 摧毁调度器句柄 (停止内部线程 + 打印统计 + 归还句柄到池中)
 * @param sched sv_period_sched_create() 返回的句柄 (输入)
 * @return SV_OK 成功, SV_ERROR_PARAM 参数非法
 *
 * @note 内部先置停止标志, 等待线程确认退出后再回收, 不会杀在回调中途;
 *       通过 SV_LOG_INFO 打印各条目 周期/相位/触发/顺延/丢弃 汇总
 * @warning 禁止在本调度器的 emit 回调内调用本函数 (自删除, 未定义行为)
 */
EXTERN_SV_PSCHED sv_err_t sv_period_sched_destroy(sv_period_sched_t *sched);

#ifdef __cplusplus
}
#endif

#endif /* _SV_PERIOD_SCHED_LIB_H_ */
