/**
 * @file sv_period_sched_lib.c
 * @brief 通用周期发送调度库实现 — 自动相位偏移 + 优先级仲裁 + 预算顺延
 * @date 2026-09-09
 *
 * @note 对外仅 3 个函数: init / register / deinit。
 *       相位分配、冲突避让、优先级仲裁、预算顺延、防追赶风暴均为库内部机制。
 *
 * 内部机制说明:
 *   1. 相位偏移: 注册时按 gcd 判据, 在业务允许窗口内挑冲突最小的相位
 *      判据: offset_i ≡ offset_j (mod gcd(T_i,T_j)) 则两条周期性碰撞
 *      代价: 1 + 65536/lcm(T_i,T_j), lcm 越小 (碰撞越频繁) 代价越大
 *   2. 优先级仲裁: 同时到期按 prio 升序 → defer_cur 降序 (老化防饿死) → 槽位升序
 *   3. 预算顺延: 每 tick 最多触发 budget 次回调, 装不下的整条顺延到下 tick
 *   4. 防追赶风暴: 挂起后跳相位而非补发, 避免单 tick 突发大量回调
 *
 * 并发约定:
 *   - 内部线程: 读写 items[] 运行期字段, 读 count / running
 *   - register: 临界区内完成"槽位预留"与"条目发布", 相位计算在临界区外
 *   - deinit  : 置 running=0 后等待 thread_exited, 确认退出后再回收
 *               线程自退出后由 RTOS 自动回收, 禁止再次 delete (防二次释放)
 */

#define _SV_PERIOD_SCHED_LIB_C_

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_log.h"
#include "sv_os.h"
#include "sv_period_sched_lib.h"
#include "string.h"

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief 碰撞代价的频率加权基准 (65536/lcm, lcm 越小代价越大) */
#define SV_PSCHED_COST_WEIGHT       65536U

/** @brief 碰撞代价初始值 (取 32 位最大值, 保证首个候选必被采纳) */
#define SV_PSCHED_COST_INFINITE     0xFFFFFFFFU

/** @brief 最大顺延时间分母: period/10 */
#define SV_PSCHED_DEFER_DIVISOR     10U

/** @brief 最大顺延时间的最小保证: 2 个节拍 (避免短周期帧抖动容忍度过低) */
#define SV_PSCHED_DEFER_MIN_TICKS   2U

/** @brief deinit 等待线程退出的最大节拍数 (超时才强制删除) */
#define SV_PSCHED_EXIT_WAIT_TICKS   20U

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief 条目运行期状态 (内部)
 */
typedef struct {
    sv_psched_item_cfg_t cfg;        /* 配置副本              */
    sv_uint32_t          next_tick;  /* 下次到期绝对时刻 (ms) */
    sv_uint32_t          emit_cnt;   /* 已触发次数            */
    sv_uint32_t          defer_cnt;  /* 累计顺延次数          */
    sv_uint32_t          drop_cnt;   /* 累计丢弃次数          */
    sv_uint16_t          offset_ms;  /* 库自动分配的相位 (ms) */
    sv_uint16_t          defer_cur;  /* 本次已顺延时间 (ms)   */
    sv_uint16_t          remain;     /* 事件条目剩余待发帧数; 0xFFFF=HOLD 持续 */
    sv_uint8_t           armed;      /* 事件条目激活标志: 1=已激活待发, 0=待触发静默 */
    sv_uint8_t           used;       /* 槽位占用标志 (最后写) */
} sv_psched_item_t;

/**
 * @brief 调度器对象实体 (对应对外的不透明句柄 sv_period_sched_t)
 * @note 定义于 .c 中以实现信息隐藏; 库通过静态池分配, 业务仅持指针
 */
struct sv_period_sched_obj {
    sv_period_sched_cfg_t cfg;                              /* 实例配置        */
    sv_psched_item_t      items[SV_PSCHED_CFG_MAX_ITEMS];   /* 条目数组        */
    sv_uint8_t            cand[SV_PSCHED_CFG_MAX_ITEMS];    /* 到期候选索引    */
    volatile sv_uint8_t   count;                            /* 已注册条目数    */
    volatile sv_uint8_t   running;                          /* 运行标志        */
    volatile sv_uint8_t   in_use;                           /* 池槽位占用标志  */
    volatile sv_uint8_t   thread_exited;                    /* 线程已退出标志  */
    sv_thread_t           thread;                           /* 内部线程句柄    */
    sv_uint32_t           base_tick;                        /* 相位基准时刻    */
};

/** @brief 自动相位分配上下文 (局部变量超过3个, 统一结构体管理) */
typedef struct {
    const sv_period_sched_t *sched;     /* 调度器实例指针       */
    sv_uint16_t              period;    /* 待注册条目周期       */
    sv_uint16_t              win;       /* 允许偏移窗口上限     */
    sv_uint16_t              off;       /* 候选相位             */
    sv_uint16_t              best;      /* 最优相位             */
    sv_uint32_t              cost;      /* 当前代价             */
    sv_uint32_t              best_cost; /* 最优代价             */
    sv_uint8_t               m;         /* 已注册条目索引       */
} sv_psched_phase_ctx_t;

/** @brief 单 tick 调度上下文 (局部变量超过3个, 统一结构体管理) */
typedef struct {
    sv_period_sched_t *sched;       /* 调度器实例指针   */
    sv_uint32_t        now;         /* 当前时刻 (ms)    */
    sv_uint16_t        budget;      /* 本 tick 剩余预算 */
    sv_uint8_t         cnt;         /* 到期候选数量     */
    sv_uint8_t         i;           /* 遍历索引         */
} sv_psched_tick_ctx_t;

/** @brief 候选排序上下文 (局部变量超过3个, 统一结构体管理) */
typedef struct {
    sv_period_sched_t *sched;       /* 调度器实例指针   */
    sv_uint8_t         i;           /* 外层索引         */
    sv_uint8_t         j;           /* 内层索引         */
    sv_uint8_t         key;         /* 插入排序暂存     */
} sv_psched_sort_ctx_t;

/** @brief 事件激活/停止上下文 (局部变量超过3个, 统一结构体管理) */
typedef struct {
    sv_period_sched_t *sched;       /* 调度器实例指针   */
    sv_int32_t         slot;        /* 目标槽位号       */
    sv_psched_item_t  *item;        /* 目标条目指针     */
    sv_uint32_t        now;         /* 当前时刻 (ms)    */
} sv_psched_evt_ctx_t;

/** @brief 单条候选派发上下文 (局部变量超过3个, 统一结构体管理) */
typedef struct {
    sv_period_sched_t *sched;       /* 调度器实例指针   */
    sv_psched_item_t  *item;        /* 目标条目指针     */
    sv_uint32_t        now;         /* 当前时刻 (ms)    */
    sv_uint16_t       *budget;      /* 剩余预算指针     */
} sv_psched_dsp_ctx_t;

/** @brief deinit 等待线程退出上下文 (局部变量超过3个, 统一结构体管理) */
typedef struct {
    sv_period_sched_t *sched;       /* 调度器实例指针   */
    sv_uint16_t        wait;        /* 已等待节拍数     */
    sv_uint16_t        max_wait;    /* 最大等待节拍数   */
} sv_psched_exit_ctx_t;

/** @brief 句柄查找上下文 (局部变量超过3个, 统一结构体管理) */
typedef struct {
    sv_period_sched_t *found;       /* 找到的空闲/目标句柄 */
    sv_uint8_t         i;           /* 遍历索引           */
    sv_uint8_t         idx;         /* 命中的池下标       */
} sv_psched_pool_ctx_t;

/** @brief 配置归一化上下文 (局部变量超过3个, 统一结构体管理) */
typedef struct {
    const sv_period_sched_cfg_t *in;    /* 业务传入配置 */
    sv_period_sched_cfg_t       *out;   /* 归一化输出   */
} sv_psched_norm_ctx_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief 调度器对象静态池 (库内部管理, 业务不直接访问) */
static struct sv_period_sched_obj s_psched_pool[SV_PSCHED_CFG_MAX_HANDLE];

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/**
 * @brief 从静态池中申请一个空闲对象
 * @return 非 NULL: 已占用的对象指针; NULL: 池满
 * @note 内部使用临界区保证多调用者并发申请安全
 */
static sv_period_sched_t *sv_psched_pool_alloc(void);

/**
 * @brief 校验句柄是否为本库已分配的有效对象
 * @param sched 待校验句柄 (输入)
 * @return SV_TRUE 有效, SV_FALSE 无效
 */
static sv_bool_t sv_psched_handle_valid(const sv_period_sched_t *sched);

/**
 * @brief 归一化创建配置 (业务未填的字段补默认值)
 * @param in  业务传入配置指针 (输入, 允许为 SV_NULL)
 * @param out 归一化输出指针 (输出)
 */
static void sv_psched_norm_cfg(const sv_period_sched_cfg_t *in,
                               sv_period_sched_cfg_t       *out);

/**
 * @brief 计算两个 16 位无符号数的最大公约数
 * @param a 操作数1 (输入)
 * @param b 操作数2 (输入)
 * @return 最大公约数 (入参含 0 时返回 1, 避免除零)
 */
static sv_uint16_t sv_psched_gcd16(sv_uint16_t a, sv_uint16_t b);

/**
 * @brief 计算两个 16 位无符号数的最小公倍数
 * @param a 操作数1 (输入)
 * @param b 操作数2 (输入)
 * @return 最小公倍数 (入参含 0 时返回 1, 避免除零)
 */
static sv_uint32_t sv_psched_lcm32(sv_uint16_t a, sv_uint16_t b);

/**
 * @brief 为新注册条目自动挑选冲突最小的相位偏移
 * @param sched 调度器实例指针 (输入)
 * @param cfg   条目配置指针 (输入)
 * @return 分配到的相位偏移 (ms)
 * @note 判据: off % gcd(T_new,T_m) == offset_m % gcd(T_new,T_m) 则会周期性碰撞,
 *       代价 = 1 + 65536/lcm, 取代价最小者; 代价相同时取较小相位, 保证可复现
 */
static sv_uint16_t sv_psched_pick_phase(const sv_period_sched_t    *sched,
                                        const sv_psched_item_cfg_t *cfg);

/**
 * @brief 比较两个条目的触发先后顺序
 * @param sched 调度器实例指针 (输入)
 * @param ia    条目A槽位号 (输入)
 * @param ib    条目B槽位号 (输入)
 * @return <0: A 在前, 0: 等价, >0: B 在前
 * @note 排序键: prio 升序 → defer_cur 降序 (老化防饿死) → 槽位升序 (注册先后)
 */
static sv_int32_t sv_psched_cmp(const sv_period_sched_t *sched,
                                sv_uint8_t               ia,
                                sv_uint8_t               ib);

/**
 * @brief 对到期候选数组按优先级插入排序
 * @param sched 调度器实例指针 (输入/输出)
 * @param cnt   候选数量 (输入)
 */
static void sv_psched_sort_cand(sv_period_sched_t *sched, sv_uint8_t cnt);

/**
 * @brief 推进条目到下个周期相位, 并消除追赶风暴
 * @param item 条目指针 (输入/输出)
 * @param now  当前时刻 (输入)
 * @note 先 next_tick += period (避免累积漂移), 若仍落后 now 则跳相位并计丢弃
 */
static void sv_psched_advance(sv_psched_item_t *item, sv_uint32_t now);

/**
 * @brief 处理单条到期候选 (触发 / 顺延 / 丢弃 三选一)
 * @param ctx 派发上下文指针 (输入/输出)
 */
static void sv_psched_dispatch(sv_psched_dsp_ctx_t *ctx);

/**
 * @brief 库内部心跳线程入口 (绝对时刻补偿延时, 避免累积漂移)
 * @param arg 调度器实例指针
 * @note 退出前必须置 thread_exited, 供 deinit 判断能否安全回收
 */
static void sv_psched_thread_entry(void *arg);

/**
 * @brief 把事件条目的 next_tick 置待触发态 (0xFFFFFFFF), 不再参与收集
 * @param item 条目指针 (输入/输出)
 */
static void sv_psched_event_idle(sv_psched_item_t *item);

/**
 * @brief 把事件条目按模式激活: 设定 remain 与下一到期时刻
 * @param item 条目指针 (输入/输出)
 * @param now  当前时刻 (输入)
 * @note 由 sv_period_sched_trigger 在临界区内调用; 重复调用会重置发送序列
 */
static void sv_psched_event_arm(sv_psched_item_t *item, sv_uint32_t now);

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

sv_period_sched_t *sv_period_sched_create(const sv_period_sched_cfg_t *cfg)
{
    sv_psched_norm_ctx_t norm = {
        .in  = cfg,
        .out = SV_NULL
    };
    sv_period_sched_t *sched = sv_psched_pool_alloc();

    if (sched == SV_NULL) {
        SV_LOG_INFO("[ERROR] [PSCHED] create: handle pool full (max=%u)",
                    (unsigned int)SV_PSCHED_CFG_MAX_HANDLE);
        return SV_NULL;
    }

    /* 归一化配置: 业务未填的字段补库默认值 */
    norm.out = &sched->cfg;
    sv_psched_norm_cfg(norm.in, norm.out);

    /* 相位基准取当前时刻, 保证各条目相位关系确定 */
    sched->base_tick = sv_os_get_tick_ms();

    /*
     * 关键顺序: running 必须在 sv_thread_create 之前置位。
     * FreeRTOS 后端在 xTaskCreate 时就已启动任务, 若置位晚于 create,
     * 新任务会读到 running==FALSE 并立即退出, 导致库静默失效。
     */
    sched->running       = SV_TRUE;
    sched->thread_exited = SV_FALSE;

    {
        sv_thread_cfg_t th_cfg = {
            .name       = (sched->cfg.name == SV_NULL) ? "psched" : sched->cfg.name,
            .entry      = sv_psched_thread_entry,
            .arg        = sched,
            .stack_size = sched->cfg.stack_size,
            .priority   = sched->cfg.priority,
        };
        sched->thread = sv_thread_create(&th_cfg);
    }

    if (sched->thread.handle == SV_OS_NULL) {
        SV_LOG_INFO("[ERROR] [PSCHED] create: thread create failed");
        (void)memset(sched, 0, sizeof(struct sv_period_sched_obj));
        return SV_NULL;
    }

    sv_thread_startup(sched->thread);

    SV_LOG_INFO("[INFO] [PSCHED] create: name=%s tick=%ums budget=%u prio=%u",
                (sched->cfg.name == SV_NULL) ? "psched" : sched->cfg.name,
                (unsigned int)sched->cfg.tick_ms,
                (unsigned int)sched->cfg.budget,
                (unsigned int)sched->cfg.priority);

    return sched;
}

sv_int32_t sv_period_sched_register(sv_period_sched_t          *sched,
                                    const sv_psched_item_cfg_t *item)
{
    sv_psched_tick_ctx_t ctx = {
        .sched  = sched,
        .now    = 0U,
        .budget = 0U,
        .cnt    = 0U,
        .i      = 0U
    };
    sv_uint16_t offset;

    if ((ctx.sched == SV_NULL) || (item == SV_NULL)) {
        return (sv_int32_t)SV_ERROR_PARAM;
    }
    /* 周期条目: period_ms 必须 > 0; 事件条目: period_ms 允许为 0 (无相位) */
    if (item->emit == SV_NULL) {
        SV_LOG_INFO("[ERROR] [PSCHED] register: emit must not be NULL");
        return (sv_int32_t)SV_ERROR_PARAM;
    }
    if ((!item->is_event) && (item->period_ms == 0U)) {
        SV_LOG_INFO("[ERROR] [PSCHED] register: period_ms must be > 0 for periodic item");
        return (sv_int32_t)SV_ERROR_PARAM;
    }
    /* 事件条目: 模式合法性检查 */
    if (item->is_event) {
        if (item->event_mode == SV_PSCHED_EVENT_BURST) {
            if (item->event_count == 0U) {
                SV_LOG_INFO("[ERROR] [PSCHED] register: BURST event_count must be > 0");
                return (sv_int32_t)SV_ERROR_PARAM;
            }
            if (item->event_period_ms == 0U) {
                SV_LOG_INFO("[ERROR] [PSCHED] register: BURST event_period_ms must be > 0");
                return (sv_int32_t)SV_ERROR_PARAM;
            }
        } else if (item->event_mode == SV_PSCHED_EVENT_HOLD) {
            if (item->event_period_ms == 0U) {
                SV_LOG_INFO("[ERROR] [PSCHED] register: HOLD event_period_ms must be > 0");
                return (sv_int32_t)SV_ERROR_PARAM;
            }
        } else {
            /* SINGLE: 无附加约束 */
        }
    }
    /* 句柄有效性校验: 拒绝非法指针与已摧毁的句柄 */
    if (!sv_psched_handle_valid(ctx.sched)) {
        SV_LOG_INFO("[ERROR] [PSCHED] register: invalid handle");
        return (sv_int32_t)SV_ERROR_PARAM;
    }

    /* 1. 原子预留槽位: 保证多线程同时 register 不会抢到同一槽 */
    sv_os_enter_critical();
    if (ctx.sched->count >= SV_PSCHED_CFG_MAX_ITEMS) {
        sv_os_exit_critical();
        SV_LOG_INFO("[ERROR] [PSCHED] register: item table full (max=%u)",
                    (unsigned int)SV_PSCHED_CFG_MAX_ITEMS);
        return (sv_int32_t)SV_ERROR_NO_MEMORY;
    }
    ctx.cnt = ctx.sched->count;
    ctx.sched->count++;
    ctx.sched->items[ctx.cnt].used = SV_FALSE;   /* 预留但未发布 */
    sv_os_exit_critical();

    /*
     * 2. 相位计算放在临界区外: 该步骤复杂度 O(n*win), 最坏数千次迭代,
     *    放在关中断区间内会显著拉长中断关闭时间。
     *    此处只读已发布条目 (调度线程不会写这些字段), 安全性由槽位预留保证。
     */
    offset = sv_psched_pick_phase(ctx.sched, item);

    /* 3. 原子发布条目: 先填字段, 最后置 used, 保证调度线程只看到完整条目 */
    sv_os_enter_critical();
    ctx.sched->items[ctx.cnt].cfg       = *item;
    ctx.sched->items[ctx.cnt].emit_cnt  = 0U;
    ctx.sched->items[ctx.cnt].defer_cnt = 0U;
    ctx.sched->items[ctx.cnt].drop_cnt  = 0U;
    ctx.sched->items[ctx.cnt].defer_cur = 0U;
    ctx.sched->items[ctx.cnt].remain    = 0U;
    if (item->is_event) {
        /* 事件条目: 不分配相位, 置待触发态 (armed=0, 不参与收集, 直到被 trigger 激活) */
        ctx.sched->items[ctx.cnt].offset_ms = 0U;
        ctx.sched->items[ctx.cnt].next_tick = 0xFFFFFFFFU;
        ctx.sched->items[ctx.cnt].armed     = 0U;
    } else {
        /* 周期条目: 按相位偏移发布, 注册即生效 */
        ctx.sched->items[ctx.cnt].offset_ms = offset;
        ctx.sched->items[ctx.cnt].next_tick = ctx.sched->base_tick + offset;
        ctx.sched->items[ctx.cnt].armed     = 1U;
    }
    ctx.sched->items[ctx.cnt].used      = SV_TRUE;
    sv_os_exit_critical();

    SV_LOG_INFO("[INFO] [PSCHED] register: slot=%u name=%s %s prio=%u %s",
                (unsigned int)ctx.cnt,
                (item->name == SV_NULL) ? "na" : item->name,
                item->is_event ? "EVENT" : "PERIOD",
                (unsigned int)item->prio,
                item->is_event
                    ? ((item->event_mode == SV_PSCHED_EVENT_SINGLE) ? "mode=SINGLE"
                       : (item->event_mode == SV_PSCHED_EVENT_BURST)
                           ? "mode=BURST"
                           : "mode=HOLD")
                    : "offset=...ms");

    if (!item->is_event) {
        SV_LOG_INFO("[INFO] [PSCHED]   slot=%u offset=%ums",
                    (unsigned int)ctx.cnt, (unsigned int)offset);
    }

    return (sv_int32_t)ctx.cnt;
}

sv_err_t sv_period_sched_destroy(sv_period_sched_t *sched)
{
    sv_psched_exit_ctx_t exit_ctx = {
        .sched    = sched,
        .wait     = 0U,
        .max_wait = SV_PSCHED_EXIT_WAIT_TICKS
    };

    if (sched == SV_NULL) {
        return SV_ERROR_PARAM;
    }
    if (!sv_psched_handle_valid(sched)) {
        /* 无效或未分配句柄直接返回成功, 保证 destroy 幂等 */
        return SV_OK;
    }

    /*
     * 禁止从 emit 回调内调用 destroy (自删除):
     * 此时调用者就是内部线程本身, 等待其退出必然超时并触发强制删除自身。
     */
    {
        sv_thread_t self = sv_thread_self();
        if ((sched->thread.handle != SV_OS_NULL) &&
            (self.handle == sched->thread.handle)) {
            SV_LOG_INFO("[ERROR] [PSCHED] destroy: must not be called from emit callback");
            return SV_ERROR_BUSY;
        }
    }

    /*
     * 1. 停止线程: 置 running=0 后等待 thread_exited。
     *    RT-Thread 下线程函数返回即由内核自动回收, 此时再调 rt_thread_delete
     *    属于二次释放, 故"已自行退出"时必须跳过 delete。
     */
    if (sched->thread.handle != SV_OS_NULL) {
        sched->running = SV_FALSE;

        for (exit_ctx.wait = 0U; exit_ctx.wait < exit_ctx.max_wait; exit_ctx.wait++) {
            if (sched->thread_exited) {
                break;
            }
            sv_os_delay_ms((sv_tick_t)sched->cfg.tick_ms);
        }

        if (!sched->thread_exited) {
            /* 超时: 线程可能卡在用户回调中, 强制删除并告警 */
            SV_LOG_INFO("[WARN] [PSCHED] destroy: thread exit timeout, force delete");
            (void)sv_thread_delete(sched->thread);
        }
        sched->thread.handle = SV_OS_NULL;
    }
    sched->running = SV_FALSE;

    /* 2. 打印一次运行统计汇总 */
    SV_LOG_INFO("[INFO] [PSCHED] destroy: name=%s summary begin",
                (sched->cfg.name == SV_NULL) ? "psched" : sched->cfg.name);
    {
        sv_uint8_t i;

        for (i = 0U; i < sched->count; i++) {
            const sv_psched_item_t *it = &sched->items[i];
            if (!it->used) {
                continue;
            }
            SV_LOG_INFO("[INFO] [PSCHED]   slot=%u name=%s T=%ums offset=%ums emit=%u defer=%u drop=%u",
                        (unsigned int)i,
                        (it->cfg.name == SV_NULL) ? "na" : it->cfg.name,
                        (unsigned int)it->cfg.period_ms,
                        (unsigned int)it->offset_ms,
                        (unsigned int)it->emit_cnt,
                        (unsigned int)it->defer_cnt,
                        (unsigned int)it->drop_cnt);
        }
    }
    SV_LOG_INFO("[INFO] [PSCHED] destroy: summary end");

    /* 3. 清零对象并归还句柄到池中 (in_use 随 memset 一并清零) */
    (void)memset(sched, 0, sizeof(struct sv_period_sched_obj));

    return SV_OK;
}

sv_err_t sv_period_sched_trigger(sv_period_sched_t *sched, sv_int32_t slot)
{
    sv_psched_evt_ctx_t ctx = {
        .sched = sched,
        .slot  = slot,
        .item  = SV_NULL,
        .now   = 0U
    };

    if (ctx.sched == SV_NULL) {
        return SV_ERROR_PARAM;
    }
    if (!sv_psched_handle_valid(ctx.sched)) {
        SV_LOG_INFO("[ERROR] [PSCHED] trigger: invalid handle");
        return SV_ERROR_PARAM;
    }
    if ((ctx.slot < 0) || ((sv_uint8_t)ctx.slot >= ctx.sched->count)) {
        SV_LOG_INFO("[ERROR] [PSCHED] trigger: slot=%d out of range[0,%u)",
                    (int)ctx.slot, (unsigned int)ctx.sched->count);
        return SV_ERROR_PARAM;
    }

    sv_os_enter_critical();
    ctx.item = &ctx.sched->items[ctx.slot];
    if (!ctx.item->used || !ctx.item->cfg.is_event) {
        sv_os_exit_critical();
        SV_LOG_INFO("[ERROR] [PSCHED] trigger: slot=%d is not an event item",
                    (int)ctx.slot);
        return SV_ERROR_PARAM;
    }
    /* 重复 trigger 重置发送序列 (值持续变化则持续重发) */
    ctx.now = sv_os_get_tick_ms();
    sv_psched_event_arm(ctx.item, ctx.now);
    sv_os_exit_critical();

    return SV_OK;
}

sv_err_t sv_period_sched_stop(sv_period_sched_t *sched, sv_int32_t slot)
{
    sv_psched_evt_ctx_t ctx = {
        .sched = sched,
        .slot  = slot,
        .item  = SV_NULL,
        .now   = 0U
    };

    if (ctx.sched == SV_NULL) {
        return SV_ERROR_PARAM;
    }
    if (!sv_psched_handle_valid(ctx.sched)) {
        SV_LOG_INFO("[ERROR] [PSCHED] stop: invalid handle");
        return SV_ERROR_PARAM;
    }
    if ((ctx.slot < 0) || ((sv_uint8_t)ctx.slot >= ctx.sched->count)) {
        SV_LOG_INFO("[ERROR] [PSCHED] stop: slot=%d out of range[0,%u)",
                    (int)ctx.slot, (unsigned int)ctx.sched->count);
        return SV_ERROR_PARAM;
    }

    sv_os_enter_critical();
    ctx.item = &ctx.sched->items[ctx.slot];
    if (!ctx.item->used || !ctx.item->cfg.is_event) {
        sv_os_exit_critical();
        SV_LOG_INFO("[ERROR] [PSCHED] stop: slot=%d is not an event item",
                    (int)ctx.slot);
        return SV_ERROR_PARAM;
    }
    /* SINGLE/BURST 发送完自动回待触发, 无需 stop; 此处对 HOLD 立即停药 */
    ctx.item->remain = 0U;
    sv_psched_event_idle(ctx.item);
    sv_os_exit_critical();

    return SV_OK;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief 库内部心跳线程入口 (绝对时刻补偿延时, 避免累积漂移)
 * @param arg 调度器实例指针
 */
static void sv_psched_thread_entry(void *arg)
{
    sv_psched_tick_ctx_t ctx = {
        .sched  = (sv_period_sched_t *)arg,
        .now    = 0U,
        .budget = 0U,
        .cnt    = 0U,
        .i      = 0U
    };

    if (ctx.sched == SV_NULL) {
        return;
    }

    while (ctx.sched->running) {
        /* 1. 本 tick 时刻与剩余预算 */
        ctx.now    = sv_os_get_tick_ms();
        ctx.budget = ctx.sched->cfg.budget;
        ctx.cnt    = 0U;

        /* 2. 收集到期条目 (仅处理已发布条目) */
        for (ctx.i = 0U; ctx.i < ctx.sched->count; ctx.i++) {
            if (!ctx.sched->items[ctx.i].used) {
                continue;
            }
            if (!ctx.sched->items[ctx.i].armed) {
                /* 待触发事件条目: 尚未被 trigger 激活, 不参与收集 */
                continue;
            }
            if ((sv_int32_t)(ctx.now - ctx.sched->items[ctx.i].next_tick) < 0) {
                continue;
            }
            ctx.sched->cand[ctx.cnt] = ctx.i;
            ctx.cnt++;
        }

        /* 3. 排序 + 派发 */
        if (ctx.cnt > 0U) {
            sv_psched_sort_cand(ctx.sched, ctx.cnt);
            for (ctx.i = 0U; ctx.i < ctx.cnt; ctx.i++) {
                sv_psched_dsp_ctx_t dsp_ctx = {
                    .sched  = ctx.sched,
                    .item   = &ctx.sched->items[ctx.sched->cand[ctx.i]],
                    .now    = ctx.now,
                    .budget = &ctx.budget
                };
                sv_psched_dispatch(&dsp_ctx);
            }
        }

        /* 4. 绝对时刻补偿延时 (禁止直接 delay(tick_ms) 累加, 会漂移) */
        {
            sv_uint32_t target = ctx.now + ctx.sched->cfg.tick_ms;
            sv_uint32_t cur    = sv_os_get_tick_ms();
            if ((sv_int32_t)(target - cur) > 0) {
                sv_os_delay_ms((sv_tick_t)(target - cur));
            } else {
                /* 已迟到: 至少让出一个节拍, 避免 delay(0) 退化为自旋让步 */
                sv_os_delay_ms(1U);
            }
        }
    }

    /* 退出前置位, deinit 据此判断是否可安全回收 */
    ctx.sched->thread_exited = SV_TRUE;
}

/**
 * @brief 从静态池中申请一个空闲对象
 * @return 非 NULL: 已占用的对象指针; NULL: 池满
 */
static sv_period_sched_t *sv_psched_pool_alloc(void)
{
    sv_psched_pool_ctx_t ctx = {
        .found = SV_NULL,
        .i     = 0U,
        .idx   = 0U
    };

    sv_os_enter_critical();
    for (ctx.i = 0U; ctx.i < SV_PSCHED_CFG_MAX_HANDLE; ctx.i++) {
        if (!s_psched_pool[ctx.i].in_use) {
            s_psched_pool[ctx.i].in_use = SV_TRUE;
            ctx.found = &s_psched_pool[ctx.i];
            break;
        }
    }
    sv_os_exit_critical();

    if (ctx.found != SV_NULL) {
        /* 清空历史残留, 保证新句柄从干净状态起步 */
        (void)memset(ctx.found, 0, sizeof(struct sv_period_sched_obj));
        ctx.found->in_use = SV_TRUE;
    }

    return ctx.found;
}

/**
 * @brief 校验句柄是否为本库已分配的有效对象
 * @param sched 待校验句柄 (输入)
 * @return SV_TRUE 有效, SV_FALSE 无效
 */
static sv_bool_t sv_psched_handle_valid(const sv_period_sched_t *sched)
{
    sv_psched_pool_ctx_t ctx = {
        .found = SV_NULL,
        .i     = 0U,
        .idx   = 0U
    };

    if (sched == SV_NULL) {
        return SV_FALSE;
    }

    for (ctx.i = 0U; ctx.i < SV_PSCHED_CFG_MAX_HANDLE; ctx.i++) {
        if (&s_psched_pool[ctx.i] == sched) {
            ctx.found = (sv_period_sched_t *)sched;
            break;
        }
    }

    if (ctx.found == SV_NULL) {
        return SV_FALSE;   /* 不在池范围内, 非法指针 */
    }

    return (s_psched_pool[ctx.i].in_use) ? SV_TRUE : SV_FALSE;
}

/**
 * @brief 归一化创建配置 (业务未填的字段补默认值)
 * @param in  业务传入配置指针 (输入, 允许为 SV_NULL)
 * @param out 归一化输出指针 (输出)
 */
static void sv_psched_norm_cfg(const sv_period_sched_cfg_t *in,
                               sv_period_sched_cfg_t       *out)
{
    (void)memset(out, 0, sizeof(sv_period_sched_cfg_t));

    if (in == SV_NULL) {
        out->name       = SV_NULL;
        out->tick_ms    = SV_PSCHED_CFG_DEF_TICK_MS;
        out->budget     = SV_PSCHED_CFG_DEF_BUDGET;
        out->stack_size = SV_PSCHED_CFG_DEF_STACK_SIZE;
        out->priority   = SV_PSCHED_CFG_DEF_PRIORITY;
        return;
    }

    out->name       = in->name;
    out->tick_ms    = (in->tick_ms == 0U)    ? SV_PSCHED_CFG_DEF_TICK_MS    : in->tick_ms;
    out->budget     = (in->budget == 0U)     ? SV_PSCHED_CFG_DEF_BUDGET     : in->budget;
    out->stack_size = (in->stack_size == 0U) ? SV_PSCHED_CFG_DEF_STACK_SIZE : in->stack_size;
    out->priority   = (in->priority == 0U)   ? SV_PSCHED_CFG_DEF_PRIORITY   : in->priority;
}

/**
 * @brief 计算两个 16 位无符号数的最大公约数
 * @param a 操作数1 (输入)
 * @param b 操作数2 (输入)
 * @return 最大公约数 (入参含 0 时返回 1, 避免除零)
 */
static sv_uint16_t sv_psched_gcd16(sv_uint16_t a, sv_uint16_t b)
{
    sv_uint16_t t;

    while (b != 0U) {
        t = b;
        b = (sv_uint16_t)(a % b);
        a = t;
    }

    return (a == 0U) ? 1U : a;
}

/**
 * @brief 计算两个 16 位无符号数的最小公倍数
 * @param a 操作数1 (输入)
 * @param b 操作数2 (输入)
 * @return 最小公倍数 (入参含 0 时返回 1, 避免除零)
 */
static sv_uint32_t sv_psched_lcm32(sv_uint16_t a, sv_uint16_t b)
{
    sv_uint16_t g;

    if ((a == 0U) || (b == 0U)) {
        return 1U;
    }

    g = sv_psched_gcd16(a, b);

    return (sv_uint32_t)((sv_uint32_t)(a / g) * (sv_uint32_t)b);
}

/**
 * @brief 为新注册条目自动挑选冲突最小的相位偏移
 * @param sched 调度器实例指针 (输入)
 * @param cfg   条目配置指针 (输入)
 * @return 分配到的相位偏移 (ms)
 */
static sv_uint16_t sv_psched_pick_phase(const sv_period_sched_t    *sched,
                                        const sv_psched_item_cfg_t *cfg)
{
    sv_psched_phase_ctx_t ctx = {
        .sched     = sched,
        .period    = cfg->period_ms,
        .win       = 0U,
        .off       = 0U,
        .best      = 0U,
        .cost      = 0U,
        .best_cost = SV_PSCHED_COST_INFINITE,
        .m         = 0U
    };

    /* 确定搜索窗口: offset_max_ms=0 表示不限制, 库在 [0,period) 内自选 */
    if ((cfg->offset_max_ms == 0U) || (cfg->offset_max_ms >= cfg->period_ms)) {
        ctx.win = ctx.period;
    } else {
        ctx.win = cfg->offset_max_ms;
    }

    for (ctx.off = 0U; ctx.off < ctx.win; ctx.off++) {
        ctx.cost = 0U;

        for (ctx.m = 0U; ctx.m < sched->count; ctx.m++) {
            const sv_psched_item_t *other = &sched->items[ctx.m];
            sv_uint16_t             g;
            sv_uint32_t             lcm;

            /* 只与已发布条目比较, 跳过尚未发布的预留槽位 */
            if (!other->used) {
                continue;
            }
            /* 事件条目无相位, 不参与周期相位冲突计算 */
            if (other->cfg.is_event) {
                continue;
            }

            g = sv_psched_gcd16(ctx.period, other->cfg.period_ms);
            if ((ctx.off % g) != (other->offset_ms % g)) {
                continue;   /* 永不相交 */
            }

            lcm       = sv_psched_lcm32(ctx.period, other->cfg.period_ms);
            ctx.cost += 1U + (SV_PSCHED_COST_WEIGHT / ((lcm == 0U) ? 1U : lcm));
        }

        if (ctx.cost < ctx.best_cost) {
            ctx.best_cost = ctx.cost;
            ctx.best      = ctx.off;
            if (ctx.best_cost == 0U) {
                break;   /* 已无碰撞, 无需继续穷举 */
            }
        }
    }

    return ctx.best;
}

/**
 * @brief 比较两个条目的触发先后顺序
 * @param sched 调度器实例指针 (输入)
 * @param ia    条目A槽位号 (输入)
 * @param ib    条目B槽位号 (输入)
 * @return <0: A 在前, 0: 等价, >0: B 在前
 */
static sv_int32_t sv_psched_cmp(const sv_period_sched_t *sched,
                                sv_uint8_t               ia,
                                sv_uint8_t               ib)
{
    const sv_psched_item_t *a = &sched->items[ia];
    const sv_psched_item_t *b = &sched->items[ib];

    /* 1. 优先级升序 (0 最高) */
    if (a->cfg.prio != b->cfg.prio) {
        return (sv_int32_t)a->cfg.prio - (sv_int32_t)b->cfg.prio;
    }

    /* 2. 已顺延时间降序 (老化机制, 防止低优先级饿死) */
    if (a->defer_cur != b->defer_cur) {
        return (sv_int32_t)b->defer_cur - (sv_int32_t)a->defer_cur;
    }

    /* 3. 槽位升序 (注册先后, 先注册者先发) */
    return (sv_int32_t)ia - (sv_int32_t)ib;
}

/**
 * @brief 对到期候选数组按优先级插入排序
 * @param sched 调度器实例指针 (输入/输出)
 * @param cnt   候选数量 (输入)
 */
static void sv_psched_sort_cand(sv_period_sched_t *sched, sv_uint8_t cnt)
{
    sv_psched_sort_ctx_t ctx = {
        .sched = sched,
        .i     = 1U,
        .j     = 0U,
        .key   = 0U
    };

    for (ctx.i = 1U; ctx.i < cnt; ctx.i++) {
        ctx.key = ctx.sched->cand[ctx.i];
        ctx.j   = ctx.i;
        while ((ctx.j > 0U) &&
               (sv_psched_cmp(ctx.sched, ctx.sched->cand[ctx.j - 1U], ctx.key) > 0)) {
            ctx.sched->cand[ctx.j] = ctx.sched->cand[ctx.j - 1U];
            ctx.j--;
        }
        ctx.sched->cand[ctx.j] = ctx.key;
    }
}

/**
 * @brief 推进条目到下个周期相位, 并消除追赶风暴
 * @param item 条目指针 (输入/输出)
 * @param now  当前时刻 (输入)
 */
static void sv_psched_advance(sv_psched_item_t *item, sv_uint32_t now)
{
    sv_uint16_t period;

    /* 事件条目无 period_ms, 顺延基准改用 event_period_ms, 避免退化成 now+1 */
    period = item->cfg.is_event ? item->cfg.event_period_ms : item->cfg.period_ms;
    if (period == 0U) {
        item->next_tick = now + 1U;
        return;
    }

    item->next_tick += period;

    /* 追赶风暴保护: 挂起过久时跳相位而非补发, 避免单 tick 内突发大量回调 */
    while ((sv_int32_t)(now - item->next_tick) >= 0) {
        item->next_tick += period;
        item->drop_cnt++;
    }
}

/**
 * @brief 处理单条到期候选 (触发 / 顺延 / 丢弃 三选一)
 * @param ctx 派发上下文指针 (输入/输出)
 */
static void sv_psched_dispatch(sv_psched_dsp_ctx_t *ctx)
{
    /* budget=0 表示不限次数; 否则预算耗尽时进入顺延/丢弃判定 */
    if ((ctx->sched->cfg.budget != 0U) && (*(ctx->budget) == 0U)) {
        sv_uint16_t max_defer;
        sv_uint16_t min_defer;
        sv_uint16_t base_period;

        /* 事件条目以 event_period_ms 作为抖动容忍基准 (period_ms 为 0) */
        base_period = ctx->item->cfg.is_event
                          ? ctx->item->cfg.event_period_ms
                          : ctx->item->cfg.period_ms;
        max_defer = base_period / SV_PSCHED_DEFER_DIVISOR;
        min_defer = (sv_uint16_t)(SV_PSCHED_DEFER_MIN_TICKS * ctx->sched->cfg.tick_ms);

        /* 下限: 至少容忍 2 个节拍, 避免短周期帧抖动容忍度过低被过早丢弃 */
        if (max_defer < min_defer) {
            max_defer = min_defer;
        }

        if (ctx->item->defer_cur > max_defer) {
            /* 顺延超时: 丢弃本帧, 直接进入下个周期 */
            ctx->item->drop_cnt++;
            ctx->item->defer_cur = 0U;
            sv_psched_advance(ctx->item, ctx->now);
            return;
        }

        /* 预算不足但未超时: 整条顺延到下个 tick */
        ctx->item->next_tick += ctx->sched->cfg.tick_ms;
        ctx->item->defer_cur += ctx->sched->cfg.tick_ms;
        ctx->item->defer_cnt++;
        return;
    }

    /* 触发回调 */
    if (ctx->item->cfg.emit != SV_NULL) {
        ctx->item->cfg.emit(ctx->item->cfg.arg);
    }

    if (*(ctx->budget) > 0U) {
        *(ctx->budget) = (sv_uint16_t)(*(ctx->budget) - 1U);
    }
    ctx->item->emit_cnt++;
    ctx->item->defer_cur = 0U;

    if (ctx->item->cfg.is_event) {
        /* 事件条目: 按模式推进, 不调用周期 advance */
        switch (ctx->item->cfg.event_mode) {
        case SV_PSCHED_EVENT_SINGLE:
            /* 发 1 帧后回待触发态 */
            sv_psched_event_idle(ctx->item);
            break;

        case SV_PSCHED_EVENT_BURST:
            if (ctx->item->remain > 1U) {
                ctx->item->remain--;
                ctx->item->next_tick = ctx->now + ctx->item->cfg.event_period_ms;
            } else {
                /* 最后一帧: 回待触发态 */
                ctx->item->remain = 0U;
                sv_psched_event_idle(ctx->item);
            }
            break;

        case SV_PSCHED_EVENT_HOLD:
            /* 按 event_period_ms 持续推进, 直到 stop */
            ctx->item->next_tick += ctx->item->cfg.event_period_ms;
            break;

        default:
            sv_psched_event_idle(ctx->item);
            break;
        }
    } else {
        sv_psched_advance(ctx->item, ctx->now);
    }
}

/**
 * @brief 把事件条目的 next_tick 置待触发态 (0xFFFFFFFF), 不再参与收集
 * @param item 条目指针 (输入/输出)
 */
static void sv_psched_event_idle(sv_psched_item_t *item)
{
    item->next_tick = 0xFFFFFFFFU;
    item->armed     = 0U;   /* 回到待触发态: 不再参与收集 */
}

/**
 * @brief 把事件条目按模式激活: 设定 remain 与下一到期时刻
 * @param item 条目指针 (输入/输出)
 * @param now  当前时刻 (输入)
 * @note 由 sv_period_sched_trigger 在临界区内调用; 重复调用会重置发送序列
 */
static void sv_psched_event_arm(sv_psched_item_t *item, sv_uint32_t now)
{
    switch (item->cfg.event_mode) {
    case SV_PSCHED_EVENT_SINGLE:
        item->remain    = 1U;
        break;
    case SV_PSCHED_EVENT_BURST:
        item->remain    = item->cfg.event_count;
        break;
    case SV_PSCHED_EVENT_HOLD:
        item->remain    = 0xFFFFU;   /* 持续发送标记 */
        break;
    default:
        item->remain    = 1U;
        break;
    }
    /* 下个 tick 即触发 (最小延迟), 重复 trigger 会重置 remain 与时刻 */
    item->next_tick = now + 1U;
    item->armed     = 1U;   /* 激活: 允许被收集并发送 */
}
