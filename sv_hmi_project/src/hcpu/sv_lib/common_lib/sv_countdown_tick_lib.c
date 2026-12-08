/**
 * @file sv_countdown_tick_lib.c
 * @brief 通用倒计时库实现 — 一个线程一张时间表, 注册时间 + 心跳 + 轮询查到期
 * @date 2026-09-09
 *
 * 实现要点:
 *   1. 库无全局运行状态: 实例从静态池分配, 业务持有不透明句柄 sv_cd_t *
 *   2. 事件为表内静态数组 [槽位], 无动态内存, 无队列
 *   3. 到期判定使用有符号差值 (sv_int32_t)(now - deadline) >= 0, 32 位回绕安全
 *   4. 到期仅置标志, 由业务线程调用 sv_countdown_is_expired() 取走
 *   5. 所有日志在锁外打印, 临界区内不做任何 IO
 */

#define _SV_COUNTDOWN_TICK_LIB_C_

#include "sv_countdown_tick_lib.h"
#include "common_typedefs.h"
#include "common_log.h"
#include "sv_os.h"
#include <string.h>

/* ======================================================================
 * 内部宏 (Internal Macros)
 * ====================================================================== */

/*
 * 锁被拆分为两把, 因为两类数据的共享性质完全不同:
 *
 *   1. 表内数据 (events / last_tick / in_tick):
 *      由"一表一线程"约定保证无跨线程写者 -> 默认无锁 (SV_CD_CFG_INST_LOCK_EN=0)
 *   2. 实例池与全局代次 (s_pool[].used / s_gen):
 *      create / destroy 的唯一共享数据 -> 默认加锁 (SV_CD_CFG_POOL_LOCK_EN=1)
 *
 * 注意: sv_os_enter_critical() 在 RT-Thread 下是 rt_enter_critical(),
 *       关的是**调度器**而非中断, 持有期间高优先级线程无法抢占。
 *       高频 tick (如 1ms) 若持锁, 会引入额外的抢占延迟抖动。
 */
#if ((SV_BOARD_OS_TYPE != SV_OS_BACKEND_BAREMETAL) && (SV_CD_CFG_INST_LOCK_EN == 1U))
    #define SV_CD_INST_LOCK_EN      1U
#else
    #define SV_CD_INST_LOCK_EN      0U
#endif

#if ((SV_BOARD_OS_TYPE != SV_OS_BACKEND_BAREMETAL) && (SV_CD_CFG_POOL_LOCK_EN == 1U))
    #define SV_CD_POOL_LOCK_EN      1U
#else
    #define SV_CD_POOL_LOCK_EN      0U
#endif

#if (SV_CD_INST_LOCK_EN == 1U)
    #define SV_CD_LOCK()            sv_os_enter_critical()
    #define SV_CD_UNLOCK()          sv_os_exit_critical()
#else
    #define SV_CD_LOCK()
    #define SV_CD_UNLOCK()
#endif

#if (SV_CD_POOL_LOCK_EN == 1U)
    #define SV_CD_POOL_LOCK()       sv_os_enter_critical()
    #define SV_CD_POOL_UNLOCK()     sv_os_exit_critical()
#else
    #define SV_CD_POOL_LOCK()
    #define SV_CD_POOL_UNLOCK()
#endif

#if (SV_CD_CFG_LOG_ENABLE == 1U)
    #define SV_CD_LOG(fmt, ...)     SV_LOG_INFO("[CD] " fmt, ##__VA_ARGS__)
#else
    #define SV_CD_LOG(fmt, ...)
#endif

/** @brief 表魔数 (ASCII "CDtb"), 用于句柄合法性校验 */
#define SV_CD_MAGIC                 0x43647462UL

/** @brief 代次初值 (0 保留, 避免使用全零 eid) */
#define SV_CD_GEN_INIT              1U

/** @brief 无效槽位 (内部查找用) */
#define SV_CD_SLOT_NONE             ((sv_uint8_t)0xFFU)

/** @brief 句柄地址转打印值 (经 uintptr_t 过渡, 避免指针宽度告警) */
#define SV_CD_PTR_VAL(p)            ((unsigned int)(uintptr_t)(void *)(p))

/* ======================================================================
 * 内部类型 (Internal Types)
 * ====================================================================== */

/**
 * @brief 事件运行态 (内部; 与头文件中的 sv_cd_event_t 枚举区分, 故命名为 node)
 */
typedef struct {
    const char  *name;          /**< 事件名                       */
    sv_cd_cb_t   cb;            /**< 到期回调 (SV_NULL=轮询方式)  */
    void        *cb_arg;        /**< 回调用户上下文               */
    sv_uint32_t  period_ms;     /**< 周期/超时时长                */
    sv_uint32_t  deadline;      /**< 绝对到期时刻                 */
    sv_uint32_t  rounds;        /**< 已触发次数                   */
    sv_uint32_t  repeat;        /**< 触发次数, 0=无限             */
    sv_uint8_t   used;          /**< 槽位占用标志                 */
    sv_uint8_t   state;         /**< sv_cd_state_t                */
    sv_uint8_t   mode;          /**< sv_cd_mode_t                 */
    sv_uint8_t   gen;           /**< 代次 (8bit, 与 eid 编码一致) */
    sv_uint8_t   expired_flag;  /**< 到期标志 (读即清, 仅轮询方式)*/
} sv_cd_node_t;

/**
 * @brief 时间表对象 (句柄实体; 定义在本文件, 对业务不透明)
 */
struct sv_cd_obj {
    sv_uint32_t  magic;                                     /**< 魔数 (合法句柄标志)      */
    const char  *name;                                      /**< 表名 (日志用)            */
    sv_uint32_t  last_tick;                                 /**< 上次心跳时刻 (0=尚未心跳)*/
    sv_uint16_t  used_cnt;                                  /**< 已用槽位数 (内部诊断)    */
    sv_uint8_t   stall_cnt;                                 /**< 停滞次数   (内部诊断)    */
    sv_uint8_t   in_tick;                                   /**< 心跳重入保护标志         */
    sv_uint8_t   used;                                      /**< 本表占用标志             */
    sv_cd_node_t events[SV_CD_CFG_EVENTS_PER_INST];         /**< 事件池                   */
};

/**
 * @brief 到期上报快照 (局部变量聚合, 供锁外回调使用)
 */
typedef struct {
    sv_cd_t      *hdl;          /**< 表句柄 (回调入参)            */
    sv_cd_eid_t   eid;          /**< 事件 ID (回调入参)           */
    sv_cd_cb_t    cb;           /**< 回调快照                     */
    void         *cb_arg;       /**< 回调上下文快照               */
    sv_cd_event_t event;        /**< 回调事件类型                 */
} sv_cd_due_t;

/**
 * @brief 心跳上下文 (局部变量聚合)
 */
typedef struct {
    struct sv_cd_obj *obj;      /**< 表对象                       */
    sv_cd_node_t     *evt;      /**< 当前遍历的事件节点           */
    sv_cd_due_t       due;      /**< 到期上报快照                 */
    sv_uint32_t       now;      /**< 本次心跳时刻                 */
    sv_uint8_t        slot;     /**< 当前槽位                     */
    sv_uint8_t        stall;    /**< 本次是否触发停滞保护         */
} sv_cd_tick_ctx_t;

/* ======================================================================
 * 内部静态数据 (Internal Static Data)
 * ====================================================================== */

/** @brief 时间表池 (全静态, 无动态内存; 清零态即"未占用", 无需模块级 init) */
static struct sv_cd_obj s_pool[SV_CD_CFG_MAX_INST];

/** @brief 全局代次分配器: 每次分配槽位递增, 保证旧 eid 失效 (防 ABA / 防跨表误用) */
static sv_uint8_t       s_gen = SV_CD_GEN_INIT;

/* ======================================================================
 * 内部函数: 基础工具 (Internal: Utilities)
 * ====================================================================== */

/**
 * @brief 取当前时刻 (ms)
 */
static sv_uint32_t sv_cd_now(void)
{
    return (sv_uint32_t)sv_os_get_tick_ms();
}

/**
 * @brief 取下一个代次 (必须在池锁内调用)
 * @note 0 保留 (eid 全零不作有效句柄), 故回绕时跳过 0
 */
static sv_uint8_t sv_cd_gen_next(void)
{
    sv_uint8_t gen;

    if (s_gen == 0U) {
        s_gen = SV_CD_GEN_INIT;
    }
    gen   = s_gen;
    s_gen = (sv_uint8_t)(s_gen + 1U);

    return gen;
}

/**
 * @brief 句柄校验: 空指针 + 池内地址 + 魔数 + 占用标志
 * @return 表对象指针; 校验失败返回 SV_NULL
 */
static struct sv_cd_obj *sv_cd_from_handle(sv_cd_t *hdl)
{
    struct sv_cd_obj *obj;
    sv_uint8_t        i;

    if (hdl == SV_NULL) {
        return SV_NULL;
    }

    /* 仅在池内比对地址: 拒绝野指针 / 已越界句柄 */
    obj = SV_NULL;
    for (i = 0U; i < (sv_uint8_t)SV_CD_CFG_MAX_INST; i++) {
        if (hdl == (sv_cd_t *)(&s_pool[i])) {
            obj = &s_pool[i];
            break;
        }
    }
    if (obj == SV_NULL) {
        return SV_NULL;
    }

    if ((obj->used == 0U) || (obj->magic != (sv_uint32_t)SV_CD_MAGIC)) {
        return SV_NULL;
    }
    return obj;
}

/**
 * @brief 取事件节点 (含范围、占用与代次校验)
 * @return 事件指针; 校验失败返回 SV_NULL
 */
static sv_cd_node_t *sv_cd_get_node(struct sv_cd_obj *obj, sv_cd_eid_t eid)
{
    sv_cd_node_t *evt;
    sv_uint8_t    slot;

    slot = SV_CD_EID_SLOT(eid);
    if (slot >= (sv_uint8_t)SV_CD_CFG_EVENTS_PER_INST) {
        return SV_NULL;
    }

    evt = &obj->events[slot];
    if ((evt->used == 0U) || (evt->gen != SV_CD_EID_GEN(eid))) {
        return SV_NULL;
    }
    return evt;
}

/* ======================================================================
 * 内部函数: 计时动作 (Internal: Timing Actions)
 * ====================================================================== */

/**
 * @brief 装载 deadline 并开始计时
 */
static void sv_cd_arm(sv_cd_node_t *evt, sv_uint32_t now)
{
    evt->deadline     = now + evt->period_ms;
    evt->rounds       = 0U;
    evt->expired_flag = 0U;
    evt->state        = SV_CD_STATE_RUNNING;
}

/**
 * @brief 周期事件重载 deadline
 * @note ALIGN: 按周期累加保持绝对节拍, 无累积漂移 / 无恒定偏移;
 *       仅在已落后超过一个周期时丢弃积压 (最多补发一次, 不产生回调风暴)
 * @note SKIP : 从当前时刻重新计时, 简单但会把本次抖动注入下一周期
 */
static void sv_cd_reload(sv_cd_node_t *evt, sv_uint32_t now)
{
    sv_uint32_t next;

#if (SV_CD_CFG_CATCHUP_ALIGN == 1U)
    next = evt->deadline + evt->period_ms;
    if (((sv_int32_t)(now - next)) >= 0) {
        next = now + evt->period_ms;
    }
#else
    next = now + evt->period_ms;
#endif

    evt->deadline = next;
}

/**
 * @brief 上报到期: 回调方式在**锁外**执行, 轮询方式仅置标志
 * @note 调用前必须持有实例锁; 回调执行期间释放, 返回前重新获取
 */
static void sv_cd_notify(const sv_cd_due_t *due, sv_cd_node_t *evt)
{
#if (SV_CD_CFG_CB_EN == 1U)
    if (due->cb != SV_NULL) {
        /* 锁外执行回调: 允许回调内调用本库 API (register / stop), 但 destroy 会被拒 */
        SV_CD_UNLOCK();
        due->cb(due->hdl, due->eid, due->event, due->cb_arg);
        SV_CD_LOCK();
        return;
    }
#else
    (void)due;
#endif

    /* 轮询方式 (含回调关闭时): 置标志, 由业务线程 is_expired 取走 */
    evt->expired_flag = 1U;
}

/* ======================================================================
 * 对外接口 ① 创建时间表 (Public: Create)
 * ====================================================================== */

sv_cd_t *sv_countdown_create(const char *name)
{
    struct sv_cd_obj *obj;
    sv_uint8_t        i;

    /* 实例池为全局共享数据: 必须由池锁保护, 防止并发 create 拿到同一槽位 */
    SV_CD_POOL_LOCK();

    obj = SV_NULL;
    for (i = 0U; i < (sv_uint8_t)SV_CD_CFG_MAX_INST; i++) {
        if (s_pool[i].used == 0U) {
            obj = &s_pool[i];
            break;
        }
    }
    if (obj == SV_NULL) {
        SV_CD_POOL_UNLOCK();
        SV_CD_LOG("create fail: pool full (max=%u)\r\n", (unsigned int)SV_CD_CFG_MAX_INST);
        return SV_NULL;
    }

    /* 清零必须置于锁内: 防止其它线程正处于回调中 (锁外状态) 时看到半初始化状态 */
    (void)memset(obj, 0, sizeof(*obj));
    obj->name  = name;
    obj->magic = (sv_uint32_t)SV_CD_MAGIC;
    obj->used  = 1U;

    SV_CD_POOL_UNLOCK();

    SV_CD_LOG("create ok: hdl=0x%08X name=%s\r\n",
              SV_CD_PTR_VAL(obj), (name != SV_NULL) ? name : "none");

    return (sv_cd_t *)obj;
}

/* ======================================================================
 * 对外接口 ② 注册时间 (Public: Register)
 * ====================================================================== */

sv_cd_eid_t sv_countdown_register(sv_cd_t *hdl, const sv_cd_cfg_t *cfg)
{
    struct sv_cd_obj *obj;
    sv_cd_node_t     *evt;
    sv_cd_eid_t       eid;
    sv_uint32_t       now;
    sv_uint8_t        slot;

    if (cfg == SV_NULL) {
        SV_CD_LOG("register fail: cfg null\r\n");
        return SV_CD_EID_INVALID;
    }
    if ((cfg->period_ms == 0U) ||
        ((cfg->mode != SV_CD_MODE_ONESHOT) && (cfg->mode != SV_CD_MODE_PERIODIC))) {
        SV_CD_LOG("register fail: bad cfg (period=%u mode=%d)\r\n",
                  (unsigned int)cfg->period_ms, (int)cfg->mode);
        return SV_CD_EID_INVALID;
    }

    SV_CD_LOCK();

    obj = sv_cd_from_handle(hdl);
    if (obj == SV_NULL) {
        SV_CD_UNLOCK();
        SV_CD_LOG("register fail: bad hdl\r\n");
        return SV_CD_EID_INVALID;
    }

    /* 分配空闲槽位 */
    evt  = SV_NULL;
    slot = SV_CD_SLOT_NONE;
    for (slot = 0U; slot < (sv_uint8_t)SV_CD_CFG_EVENTS_PER_INST; slot++) {
        if (obj->events[slot].used == 0U) {
            evt = &obj->events[slot];
            break;
        }
    }
    if (evt == SV_NULL) {
        SV_CD_UNLOCK();
        SV_CD_LOG("register fail: table full (max=%u)\r\n",
                  (unsigned int)SV_CD_CFG_EVENTS_PER_INST);
        return SV_CD_EID_INVALID;
    }

    now = sv_cd_now();

    (void)memset(evt, 0, sizeof(*evt));
    evt->name      = cfg->name;
    evt->cb        = cfg->cb;
    evt->cb_arg    = cfg->cb_arg;
    evt->period_ms = cfg->period_ms;
    evt->repeat    = cfg->repeat;
    evt->mode      = (sv_uint8_t)cfg->mode;
    evt->gen       = sv_cd_gen_next();
    evt->used      = 1U;
    sv_cd_arm(evt, now);

    obj->used_cnt++;

    eid = SV_CD_EID_MAKE(slot, evt->gen);

    SV_CD_UNLOCK();

    SV_CD_LOG("register ok: eid=0x%04X per=%ums rep=%u\r\n",
              (unsigned int)eid, (unsigned int)cfg->period_ms, (unsigned int)cfg->repeat);

    return eid;
}

/* ======================================================================
 * 对外接口 ③ 心跳 (Public: Tick)
 * ====================================================================== */

void sv_countdown_tick(sv_cd_t *hdl)
{
    sv_cd_tick_ctx_t ctx;

    ctx.obj   = SV_NULL;
    ctx.evt   = SV_NULL;
    ctx.now   = 0U;
    ctx.slot  = 0U;
    ctx.stall = 0U;
    (void)memset(&ctx.due, 0, sizeof(ctx.due));

    SV_CD_LOCK();

    ctx.obj = sv_cd_from_handle(hdl);
    if (ctx.obj == SV_NULL) {
        SV_CD_UNLOCK();
        return;
    }

    /* 重入保护: 回调在锁外执行期间 in_tick 保持置位, 故回调内调 tick 会被忽略 */
    if (ctx.obj->in_tick != 0U) {
        SV_CD_UNLOCK();
        return;
    }
    ctx.obj->in_tick = 1U;

    ctx.now = sv_cd_now();

    /* 停滞保护: 长时间未心跳后全部重新对齐, 防止集中补发 (回调风暴) */
    ctx.stall = 0U;
    if ((ctx.obj->last_tick != 0U) &&
        ((sv_uint32_t)(ctx.now - ctx.obj->last_tick) > (sv_uint32_t)SV_CD_CFG_STALL_MS)) {
        ctx.stall = 1U;
        ctx.obj->stall_cnt++;
    }
    ctx.obj->last_tick = ctx.now;

    for (ctx.slot = 0U; ctx.slot < (sv_uint8_t)SV_CD_CFG_EVENTS_PER_INST; ctx.slot++) {
        ctx.evt = &ctx.obj->events[ctx.slot];

        if ((ctx.evt->used == 0U) || (ctx.evt->state != SV_CD_STATE_RUNNING)) {
            continue;
        }

        if (ctx.stall != 0U) {
            ctx.evt->deadline = ctx.now + ctx.evt->period_ms;
            continue;
        }

        if (((sv_int32_t)(ctx.now - ctx.evt->deadline)) < 0) {
            continue;
        }

        /* ---- 到期: 计次 + 终态判定 + 自动重载 ---- */
        ctx.evt->rounds++;

        if ((ctx.evt->mode == SV_CD_MODE_ONESHOT) ||
            ((ctx.evt->repeat != 0U) && (ctx.evt->rounds >= ctx.evt->repeat))) {
            ctx.due.event  = SV_CD_EVT_TIMEOUT;
            ctx.evt->state = SV_CD_STATE_EXPIRED;
        } else {
            ctx.due.event = SV_CD_EVT_PERIOD;
            sv_cd_reload(ctx.evt, ctx.now);
        }

        /* ---- 上报: 回调 (锁外) 或 置标志 (二选一) ---- */
        ctx.due.hdl    = hdl;
        ctx.due.cb     = ctx.evt->cb;
        ctx.due.cb_arg = ctx.evt->cb_arg;
        ctx.due.eid    = SV_CD_EID_MAKE(ctx.slot, ctx.evt->gen);

        sv_cd_notify(&ctx.due, ctx.evt);
    }

    ctx.obj->in_tick = 0U;
    SV_CD_UNLOCK();

    if (ctx.stall != 0U) {
        SV_CD_LOG("tick stall: hdl=0x%08X now=%u, realigned\r\n",
                  SV_CD_PTR_VAL(hdl), (unsigned int)ctx.now);
    }
}

/* ======================================================================
 * 对外接口 ④ 查到期 (Public: Is Expired)
 * ====================================================================== */

sv_bool_t sv_countdown_is_expired(sv_cd_t *hdl, sv_cd_eid_t eid)
{
    struct sv_cd_obj *obj;
    sv_cd_node_t     *evt;
    sv_bool_t         res;

    SV_CD_LOCK();

    obj = sv_cd_from_handle(hdl);
    if (obj == SV_NULL) {
        SV_CD_UNLOCK();
        return SV_FALSE;
    }
    evt = sv_cd_get_node(obj, eid);
    if (evt == SV_NULL) {
        SV_CD_UNLOCK();
        return SV_FALSE;
    }

    /* 读即清 (边沿触发) */
    res = SV_FALSE;
    if (evt->expired_flag != 0U) {
        evt->expired_flag = 0U;
        res = SV_TRUE;
    }
    SV_CD_UNLOCK();

    return res;
}

/* ======================================================================
 * 对外接口 ⑤ 停止 (Public: Stop)
 * ====================================================================== */

sv_countdown_err_t sv_countdown_stop(sv_cd_t *hdl, sv_cd_eid_t eid)
{
    struct sv_cd_obj *obj;
    sv_cd_node_t     *evt;

    SV_CD_LOCK();

    obj = sv_cd_from_handle(hdl);
    if (obj == SV_NULL) {
        SV_CD_UNLOCK();
        return SV_CD_ERR_HANDLE;
    }
    evt = sv_cd_get_node(obj, eid);
    if (evt == SV_NULL) {
        SV_CD_UNLOCK();
        return SV_CD_ERR_HANDLE;
    }

    evt->state        = SV_CD_STATE_STOPPED;
    evt->expired_flag = 0U;
    SV_CD_UNLOCK();

    return SV_CD_OK;
}

/* ======================================================================
 * 可选接口: 销毁时间表 (Optional: Destroy)
 * ====================================================================== */

sv_countdown_err_t sv_countdown_destroy(sv_cd_t *hdl)
{
    struct sv_cd_obj *obj;

    /* 回收实例: 同时写 s_pool[].used, 故用池锁 (表内数据由宿主线程独占) */
    SV_CD_POOL_LOCK();

    obj = sv_cd_from_handle(hdl);
    if (obj == SV_NULL) {
        SV_CD_POOL_UNLOCK();
        SV_CD_LOG("destroy fail: bad hdl\r\n");
        return SV_CD_ERR_HANDLE;
    }

    /* 回调在锁外执行期间 in_tick 保持置位: 此时销毁会导致 tick 访问已回收的表 */
    if (obj->in_tick != 0U) {
        SV_CD_POOL_UNLOCK();
        SV_CD_LOG("destroy fail: busy (in tick)\r\n");
        return SV_CD_ERR_BUSY;
    }

    (void)memset(obj, 0, sizeof(*obj));
    SV_CD_POOL_UNLOCK();

    SV_CD_LOG("destroy ok: hdl=0x%08X\r\n", SV_CD_PTR_VAL(hdl));
    return SV_CD_OK;
}
