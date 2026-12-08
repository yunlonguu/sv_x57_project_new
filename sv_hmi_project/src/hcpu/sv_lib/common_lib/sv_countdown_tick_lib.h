/**
 * @file sv_countdown_tick_lib.h
 * @brief 通用倒计时库 — 一个线程一张时间表, 注册时间 + 心跳 + 轮询查到期
 * @date 2026-09-09
 *
 * -------------------------------------------------------------------
 * 一、模型: 一个线程 = 一张时间表 = 一个句柄
 * -------------------------------------------------------------------
 *   线程 A ── sv_cd_t*(表A) ── 100ms / 500ms / 1s
 *   线程 B ── sv_cd_t*(表B) ── 200ms / 2s
 *
 *   - 句柄 sv_cd_t* 由 sv_countdown_create() 从库静态池分配, 业务保存
 *   - 句柄为**不透明指针**: 禁止解引用 / sizeof / 拷贝结构体
 *   - 每张表拥有独立的事件池、独立心跳、独立停滞保护, 表间零共享
 *
 * -------------------------------------------------------------------
 * 二、只有 5 个函数 (全部业务操作由它们完成)
 * -------------------------------------------------------------------
 *   ① sv_countdown_create(name)              创建时间表, 返回句柄 (失败 SV_NULL)
 *   ② sv_countdown_register(hdl, cfg)        注册一个时间, 返回 eid (失败 SV_CD_EID_INVALID)
 *   ③ sv_countdown_tick(hdl)                 本表心跳 (本线程周期任务内调用)
 *   ④ sv_countdown_is_expired(hdl, eid)      查该时间是否到期 (读即清)
 *   ⑤ sv_countdown_stop(hdl, eid)            停止某时间的计时
 *
 *   (可选) sv_countdown_destroy(hdl)         销毁整张表 —— 非常驻场景才需要
 *
 * -------------------------------------------------------------------
 * 三、典型用法
 * -------------------------------------------------------------------
 * @code
 *   static sv_cd_t     *s_cd = SV_NULL;
 *   static sv_cd_eid_t  s_eid_500ms = SV_CD_EID_INVALID;
 *
 *   // 1) 本线程创建自己的时间表 (初始化阶段)
 *   void app_xxx_init(void)
 *   {
 *       s_cd = sv_countdown_create("xxx");
 *       if (s_cd == SV_NULL) {
 *           SV_LOG_INFO("[CD] create failed\r\n");
 *           return;
 *       }
 *
 *       // 2) 注册一个 500ms 周期时间
 *       sv_cd_cfg_t cfg = {
 *           .name      = "tick500",
 *           .mode      = SV_CD_MODE_PERIODIC,
 *           .period_ms = 500U,
 *           .repeat    = 0U,          // 0 = 无限
 *           .cb        = SV_NULL,     // 轮询方式
 *           .cb_arg    = SV_NULL
 *       };
 *       s_eid_500ms = sv_countdown_register(s_cd, &cfg);
 *       if (s_eid_500ms == SV_CD_EID_INVALID) {
 *           SV_LOG_INFO("[CD] register failed\r\n");
 *       }
 *   }
 *
 *   // 3) 本线程周期任务: 心跳 + 查到期
 *   void app_xxx_task1ms(void)
 *   {
 *       sv_countdown_tick(s_cd);                       // ③
 *
 *       if (sv_countdown_is_expired(s_cd, s_eid_500ms) == SV_TRUE) {   // ④
 *           // 到期动作 (本线程上下文, 可耗时 / 可刷 UI)
 *       }
 *   }
 * @endcode
 *
 * -------------------------------------------------------------------
 * 四、使用约束 (务必遵守)
 * -------------------------------------------------------------------
 *   1. 【禁止 ISR】全部接口非 ISR 安全, ISR 中请发信号量由任务侧调用。
 *   2. 【一表一线程】一张表应且只应由**一个线程** tick / register / 查询。
 *      @par  满足该约定时库默认**不加实例锁** (SV_CD_CFG_INST_LOCK_EN = 0),
 *            既省开销又消除临界区带来的抢占延迟抖动。
 *      @par  违反后果: 数据竞争; 且 is_expired 为"读即清", 多线程争抢会互相取走到期。
 *   3. 【句柄不透明】只保存 create 返回的指针, 不得解引用。
 *   4. 【轮询 vs 回调】cfg.cb = SV_NULL 走轮询 (用 ④ 查询);
 *      cfg.cb 非 NULL 则到期在 tick 上下文直接回调, **不置标志**, ④ 对其恒返回 SV_FALSE。
 *      回调内禁止阻塞 / 耗时 / 跨线程操作 UI。
 *   5. 【周期粒度】实际分辨率为 tick 调用周期, 单次到期判定延迟 0~1 个 tick。
 *      建议 tick 周期 <= 期望精度的 1/10; 周期重载策略见 SV_CD_CFG_CATCHUP_ALIGN。
 *   6. 【读即清】④ 返回 SV_TRUE 的同时清除标志, 语义为"取走本次到期"。
 *      周期事件每到期一次产生一次 TRUE; 查询周期长于事件周期会**合并丢失**。
 *   7. 【stop 后槽位保留】本库无单事件删除接口: stop 后该 eid 槽位仍被占用。
 *      需要"重新计时"请再次 register (会占用新槽位), 或调大 SV_CD_CFG_EVENTS_PER_INST。
 */

#ifndef _SV_COUNTDOWN_TICK_LIB_H_
#define _SV_COUNTDOWN_TICK_LIB_H_

#include "common_typedefs.h"
#include "sv_countdown_tick_lib_cfg.h"

#ifdef _SV_COUNTDOWN_TICK_LIB_C_
    #define EXTERN_SV_COUNTDOWN
#else
    #define EXTERN_SV_COUNTDOWN extern
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 句柄与 ID (Handle & ID)
 * ====================================================================== */

/**
 * @brief 时间表句柄 (不透明)
 * @note 由 sv_countdown_create() 分配; 业务只保存指针, 禁止解引用 / sizeof / 拷贝
 */
typedef struct sv_cd_obj sv_cd_t;

/** @brief 事件 ID: [15:8]=代次 gen, [7:0]=槽位 slot */
typedef sv_uint16_t sv_cd_eid_t;

/** @brief 无效 eid (注册失败返回值) */
#define SV_CD_EID_INVALID       ((sv_cd_eid_t)0xFFFFU)

/** @brief 合成 eid (内部用) */
#define SV_CD_EID_MAKE(slot, gen)  \
    ((sv_cd_eid_t)((((sv_uint16_t)(gen)  & 0x00FFU) << 8) | \
                   ( (sv_uint16_t)(slot) & 0x00FFU)))

/** @brief 取 eid 中的槽位 (内部用) */
#define SV_CD_EID_SLOT(eid)     ((sv_uint8_t)((eid) & 0x00FFU))
/** @brief 取 eid 中的代次 (内部用) */
#define SV_CD_EID_GEN(eid)      ((sv_uint8_t)(((eid) >> 8) & 0x00FFU))

/* ======================================================================
 * 枚举 (Enums)
 * ====================================================================== */

/**
 * @brief 错误码
 * @note 仅 sv_countdown_stop() / sv_countdown_destroy() 返回;
 *       create / register 直接返回句柄 / eid, 失败原因由 SV_CD_LOG 日志区分
 *       (见 SV_CD_CFG_LOG_ENABLE), 故不占用本枚举
 */
typedef enum {
    SV_CD_OK           = 0,     /**< 成功                        */
    SV_CD_ERR_HANDLE   = -1,    /**< 句柄非法 / eid 失效         */
    SV_CD_ERR_BUSY     = -2     /**< 表正在 tick (回调中) 禁止销毁 */
} sv_countdown_err_t;

/**
 * @brief 工作模式
 */
typedef enum {
    SV_CD_MODE_ONESHOT  = 0U,   /**< 单次: 到期一次后停止计时    */
    SV_CD_MODE_PERIODIC = 1U    /**< 周期: 到期自动重载          */
} sv_cd_mode_t;

/**
 * @brief 事件状态 (内部诊断用)
 */
typedef enum {
    SV_CD_STATE_UNUSED  = 0U,   /**< 槽位空闲                    */
    SV_CD_STATE_STOPPED = 1U,   /**< 已停止                      */
    SV_CD_STATE_RUNNING = 2U,   /**< 计时中                      */
    SV_CD_STATE_EXPIRED = 3U    /**< 单次到期 / 周期次数用尽     */
} sv_cd_state_t;

/**
 * @brief 回调事件类型 (仅回调方式使用)
 */
typedef enum {
    SV_CD_EVT_PERIOD  = 0U,     /**< 周期到点 (仍在继续计时)     */
    SV_CD_EVT_TIMEOUT = 1U      /**< 最终结束 (单次到期 / 次数用尽) */
} sv_cd_event_t;

/* ======================================================================
 * 类型 (Types)
 * ====================================================================== */

/**
 * @brief 到期回调 (可选; cfg.cb 非 NULL 时生效, 需 SV_CD_CFG_CB_EN = 1)
 * @warning 在 sv_countdown_tick() 上下文执行:
 *          禁止阻塞 / 长循环 / 跨线程操作 UI; 耗时动作请改用轮询方式
 */
typedef void (*sv_cd_cb_t)(sv_cd_t *hdl, sv_cd_eid_t eid, sv_cd_event_t event, void *arg);

/**
 * @brief 时间注册配置
 */
typedef struct {
    const char   *name;         /**< 事件名 (日志用, 可为 SV_NULL) */
    sv_cd_mode_t  mode;         /**< 工作模式                      */
    sv_uint32_t   period_ms;    /**< 周期/超时时长 (ms), 必须 > 0  */
    sv_uint32_t   repeat;       /**< 触发次数, 0 = 无限 (仅周期模式有效) */
    sv_cd_cb_t    cb;           /**< 到期回调; SV_NULL = 轮询方式  */
    void         *cb_arg;       /**< 回调用户上下文 (轮询方式忽略) */
} sv_cd_cfg_t;

/* ======================================================================
 * 对外接口 (Public APIs)
 * ====================================================================== */

/**
 * @brief ① 创建一张时间表, 返回句柄
 * @param name 表名 (日志用, 可为 SV_NULL)
 * @return 时间表句柄; **失败返回 SV_NULL** (实例池满, 见 SV_CD_CFG_MAX_INST)
 *
 * @note 一个线程 / 业务域创建一张表; 表内初始无任何事件
 * @note 库无模块级 init: 首次 create 之前无需任何全局初始化
 * @warning 禁止在 ISR 中调用
 * @warning 必须保存返回句柄; 句柄不透明, 丢失将无法操作该表
 */
EXTERN_SV_COUNTDOWN sv_cd_t *sv_countdown_create(const char *name);

/**
 * @brief ② 在指定表内注册一个时间, 返回 eid
 * @param hdl 时间表句柄 (输入)
 * @param cfg 时间配置指针 (输入)
 * @return 事件 ID; **失败返回 SV_CD_EID_INVALID**
 *         (句柄非法 / cfg 为空 / period_ms 为 0 / mode 非法 / 本表事件池满)
 *
 * @note 注册后**立即开始计时**
 * @note cfg->cb = SV_NULL 走轮询 (配 ④ 使用); 非 NULL 走回调 (④ 对其无效)
 * @warning 禁止在 ISR 中调用; 建议全部注册在初始化阶段完成
 * @warning 本库无单事件删除: 槽位一经分配即在表生命周期内保留
 */
EXTERN_SV_COUNTDOWN sv_cd_eid_t sv_countdown_register(sv_cd_t *hdl, const sv_cd_cfg_t *cfg);

/**
 * @brief ③ 本表心跳 — 由该表所属线程的周期任务调用
 * @param hdl 时间表句柄 (输入)
 *
 * @note 非阻塞; 内部完成到期判定、周期自动重载、停滞保护
 * @note 调用周期决定计时精度: 单次判定延迟 0~1 个 tick
 * @warning 禁止在 ISR 中调用
 * @warning 不可重入: 回调内再次调用本函数, 该次调用被忽略
 */
EXTERN_SV_COUNTDOWN void sv_countdown_tick(sv_cd_t *hdl);

/**
 * @brief ④ 查询指定时间是否到期 (读即清, 边沿触发)
 * @param hdl 时间表句柄 (输入)
 * @param eid 事件 ID (输入)
 * @return SV_TRUE 自上次查询以来曾到期; SV_FALSE 未到期 / 句柄或 eid 无效
 *
 * @note 返回 SV_TRUE 的同时清除标志, 语义为"取走本次到期"
 * @note 周期事件每到期一次产生一次 SV_TRUE; **查询周期长于事件周期会合并丢失**
 * @warning 仅对**轮询方式** (cfg.cb == SV_NULL) 有效;
 *          回调方式的事件不置标志, 本函数对其恒返回 SV_FALSE
 * @warning 禁止在 ISR 中调用; 每个轮询事件只应由一个线程查询
 */
EXTERN_SV_COUNTDOWN sv_bool_t sv_countdown_is_expired(sv_cd_t *hdl, sv_cd_eid_t eid);

/**
 * @brief ⑤ 停止指定时间的计时
 * @param hdl 时间表句柄 (输入)
 * @param eid 事件 ID (输入)
 * @return SV_CD_OK 成功; SV_CD_ERR_HANDLE 句柄非法 / eid 失效
 *
 * @note 停止后不再参与到期判定, 并清除已置的到期标志
 * @note 槽位仍被占用 (本库无单事件删除); 需重新计时请再次 register
 * @warning 禁止在 ISR 中调用
 */
EXTERN_SV_COUNTDOWN sv_countdown_err_t sv_countdown_stop(sv_cd_t *hdl, sv_cd_eid_t eid);

/**
 * @brief (可选) 销毁整张时间表, 回收句柄与全部事件槽位
 * @param hdl 时间表句柄 (输入)
 * @return SV_CD_OK 成功
 *         SV_CD_ERR_HANDLE 句柄非法 (含已销毁)
 *         SV_CD_ERR_BUSY 表正在 tick (即正处于回调中), 禁止销毁
 *
 * @note 常驻场景无需调用: 表创建后可一直使用到掉电
 * @note 销毁后该表全部 eid 立即失效
 * @warning 禁止在 ISR 中调用; 禁止在本表回调中调用 (返回 SV_CD_ERR_BUSY)
 */
EXTERN_SV_COUNTDOWN sv_countdown_err_t sv_countdown_destroy(sv_cd_t *hdl);

#ifdef __cplusplus
}
#endif

#endif /* _SV_COUNTDOWN_TICK_LIB_H_ */
