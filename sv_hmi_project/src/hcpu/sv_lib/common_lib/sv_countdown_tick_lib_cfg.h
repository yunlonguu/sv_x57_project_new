/**
 * @file sv_countdown_tick_lib_cfg.h
 * @brief 通用倒计时库 — 编译期配置 (实例句柄版)
 * @date 2026-09-09
 *
 * @note 风格对齐 sv_fifo_cfg.h / sv_period_sched_cfg.h:
 *       纯宏定义 + 头文件保护, 不依赖任何其它头文件
 */

#ifndef _SV_COUNTDOWN_TICK_LIB_CFG_H_
#define _SV_COUNTDOWN_TICK_LIB_CFG_H_

/* ======================================================================
 * 容量配置 (Capacity Configuration)
 * ====================================================================== */

/** @brief 最大实例数 (每个线程/业务域独占一个实例句柄) */
#define SV_CD_CFG_MAX_INST            4U

/** @brief 每张表的事件容量
 *  @note 本库无单事件删除接口, 槽位一经分配即占用到表销毁,
 *        故该值应按"单表生命周期内注册过的事件总数"配置, 而非"同时运行的事件数"
 *  @warning 上限 255, 受 eid 编码中 slot 字段宽度 (8bit) 限制 */
#define SV_CD_CFG_EVENTS_PER_INST     8U

/* 容量合法性编译期校验 */
#if (SV_CD_CFG_MAX_INST == 0U)
    #error "SV_CD_CFG_MAX_INST must be >= 1"
#endif

#if (SV_CD_CFG_EVENTS_PER_INST > 255U)
    #error "SV_CD_CFG_EVENTS_PER_INST must be <= 255 (eid slot field is 8bit)"
#endif

/* ======================================================================
 * 行为配置 (Behaviour Configuration)
 * ====================================================================== */

/** @brief 心跳停滞判定阈值 (ms)
 *  @par  now - last_tick 超过该值时, 本实例全部运行中的事件重新对齐 deadline,
 *        防止系统长时间停顿后集中补发 (回调风暴) */
#define SV_CD_CFG_STALL_MS            1000U

/** @brief 周期事件重载策略
 *  @par  0 = 丢弃积压 (SKIP): 每次到期按 deadline = now + period 重新计时。
 *            单次抖动会被注入下一周期, 若 tick 存在固定延迟 (如本周期打印),
 *            实际周期会出现**恒定正偏移**
 *  @par  1 = 对齐追赶 (ALIGN): 按 deadline += period 累加, 保持绝对节拍,
 *            无累积漂移、无恒定偏移; 仅当已落后**超过一个周期**时丢弃积压,
 *            故最多补发一次, 不会产生回调风暴 (推荐) */
#define SV_CD_CFG_CATCHUP_ALIGN       1U

/* ======================================================================
 * 功能开关 (Feature Switches)
 * ====================================================================== */

/** @brief 回调上报开关
 *  @par  0 = 关闭: 仅支持轮询 (sv_countdown_is_expired), cfg.cb 被忽略
 *  @par  1 = 开启: cfg.cb 非 NULL 时到期在 tick 上下文中立即回调
 *  @note 关闭时可节省少量代码体积, 但 cfg.cb 字段仍保留 (语义上被忽略) */
#define SV_CD_CFG_CB_EN               1U

/** @brief 实例数据锁开关 (保护 events / last_tick / in_tick 等实例内数据)
 *  @par  0 = 无锁 (**推荐**): 一个句柄仅由一个线程 tick 与访问,
 *             实例内数据无跨线程写者, 加锁纯属开销
 *  @par  1 = 加临界区: 业务确实存在"跨线程访问同一实例"时使用
 *  @note 选 0 时必须遵守"一句柄一线程"约定, 否则数据竞争由业务自行承担
 *  @note 无锁还可消除 rt_enter_critical() (关调度器) 带来的抢占延迟抖动,
 *        对 1ms 级高频 tick 尤其明显 */
#define SV_CD_CFG_INST_LOCK_EN        0U

/** @brief 实例池锁开关 (保护共享的 s_pool[] 占用标志与全局代次 s_gen)
 *  @par  0 = 无锁: **仅当** 全部 create / destroy 均在单线程初始化阶段调用时使用
 *  @par  1 = 加临界区 (**推荐**): 多线程可能并发 create / destroy 时必须开启,
 *             否则两个线程可能拿到同一个实例槽位
 *  @note create / destroy 是唯一触及库全局数据的接口, 故单独一把锁 */
#define SV_CD_CFG_POOL_LOCK_EN        1U

/** @brief 日志开关: 0=静默 1=启用 SV_LOG_INFO */
#define SV_CD_CFG_LOG_ENABLE          1U

#endif /* _SV_COUNTDOWN_TICK_LIB_CFG_H_ */
