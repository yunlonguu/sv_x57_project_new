# `sv_countdown_tick_lib` 内部工作原理 — 架构流程图

> 日期：2026-09-09
> 库文件：`sv_lib/sv_countdown_tick_lib.{h,c}` + `sv_lib/sv_countdown_tick_lib_cfg.h`
> 定位：**多路时间的到期判定**（超时 / 延时 / 周期查询）
> 目的：展示库的内部工作机制，便于理解与评审

---

## 目录

1. [功能定位](#一功能定位)
2. [整体架构](#二整体架构)
3. [实例池与生命周期](#三实例池与生命周期)
4. [`tick` 心跳主流程](#四tick-心跳主流程)
5. [停滞保护与周期重载](#五停滞保护与周期重载)
6. [事件状态机](#六事件状态机)
7. [上报：回调 vs 轮询](#七上报回调-vs-轮询)
8. [适用场景](#八适用场景)
9. [设计要点与风险](#九设计要点与风险)

---

## 一、功能定位

| 维度 | 取值 / 说明 |
| --- | --- |
| **功能定位** | 多路时间的**到期判定**（超时 / 延时 / 周期查询） |
| 线程归属 | **业务线程驱动**（库不建线程） |
| 时间基准 | 业务 tick 时刻（GLOBAL 物理时间轴） |
| 对外函数数 | **5**（`create` / `register` / `tick` / `is_expired` / `stop`）+ 可选 `destroy` |
| 上报方式 | **回调 或 轮询标志**（二选一，注册时由 `cfg.cb` 决定） |
| 核心能力 | ① deadline 判定 ② 停滞保护 ③ 周期自动重载 ④ 代次防 ABA |
| 实例池容量 | `SV_CD_CFG_MAX_INST` = 4 张表 |
| 事件容量 | `SV_CD_CFG_EVENTS_PER_INST` = 8 条 / 表 |
| 锁策略 | `SV_CD_CFG_INST_LOCK_EN`=0（一表一线程，默认不加实例锁） |
| 停滞判定阈值 | 1000ms（`SV_CD_CFG_STALL_MS`） |
| 周期重载策略 | `SV_CD_CFG_CATCHUP_ALIGN`=1（对齐追赶） |
| eid 编码 | `[15:8]`=代次 gen, `[7:0]`=槽位 slot |
| 适用 | 超时判定 / 延时 / 软件定时 / 喂狗 / UI 定时 |
| 不适用 | 需要独立高优先级线程的精准发送、裸机 ISR 上下文 |

---

## 二、整体架构

```mermaid
graph TB
    subgraph TH["业务线程 (一表一线程)"]
        T1["app_xxx_task1ms()"]
        T2["① sv_countdown_tick(hdl)"]
        T3["② sv_countdown_is_expired(hdl,eid)"]
        T4["到期动作 (本线程上下文<br/>可耗时/可刷 UI)"]
        T1 --> T2 --> T3 --> T4
    end

    subgraph POOL["库内部静态池 (最大 4 表)"]
        P1["s_pool[0]"]
        P2["s_pool[1]"]
        P3["s_pool[2]"]
        P4["s_pool[3]"]
    end

    subgraph OBJ["时间表 struct sv_cd_obj"]
        O1["events[8] 事件池"]
        O2["last_tick 上次心跳"]
        O3["stall_cnt 停滞计数"]
        O4["in_tick 重入保护"]
    end

    subgraph NODE["事件节点 sv_cd_node_t"]
        N1["deadline 到期时刻"]
        N2["period_ms 周期"]
        N3["mode ONESHOT/PERIODIC"]
        N4["rounds/repeat 计次"]
        N5["state 状态"]
        N6["expired 标志 (轮询)"]
        N7["cb 回调 (回调方式)"]
        N8["gen 代次"]
    end

    TH --> POOL --> OBJ --> NODE

    style OBJ fill:#FFF3E0
    style NODE fill:#F3E5F5
```

### eid 代次编码（防 ABA）

```mermaid
flowchart LR
    subgraph EID["sv_cd_eid_t (16 bit)"]
        G["[15:8] 代次 gen<br/>8 bit"]
        S["[7:0] 槽位 slot<br/>8 bit"]
    end

    A1["分配槽位 s=3, gen=0"] -->|"组合"| E1["eid = 0x0003"]
    E1 --> A2["stop → 释放槽位 3"]
    A2 --> A3["再次分配槽位 s=3, gen=1"]
    A3 -->|"组合"| E2["eid = 0x0103"]

    E1 -.->|"旧 eid 失效"| X["is_expired(0x0003)<br/>→ 代次不匹配, 拒绝"]
    E2 -.->|"新 eid 有效"| Y["is_expired(0x0103)<br/>→ 正常查询"]

    style X fill:#FFCDD2
    style Y fill:#C8E6C9
```

每次分配槽位时 `s_gen++` → 旧 eid 自动失效，**避免"释放后句柄复用"导致的误判**。

---

## 三、实例池与生命周期

```mermaid
stateDiagram-v2
    [*] --> 空闲: 上电 (静态池全清零)

    空闲 --> 已占用: sv_countdown_create()<br/>查找空闲槽 → 初始化 events[8]
    已占用 --> 已占用: sv_countdown_register()<br/>分配事件槽位 + gen++<br/>deadline = now + period
    已占用 --> 已占用: 业务线程周期性<br/>sv_countdown_tick(hdl)
    已占用 --> 已占用: sv_countdown_is_expired()<br/>查询并清标志
    已占用 --> 空闲: sv_countdown_destroy()<br/>清零实例归还

    note right of 已占用
        一表一线程约束
        (默认 INST_LOCK_EN=0)
        跨线程需置 1
    end note

    note right of 空闲
        池满(4张)时 create
        返回 SV_NULL 并告警
    end note
```

### 并发安全要点

| 机制 | 实现 |
| --- | --- |
| 重入保护 | `in_tick` 标志，防止回调内再次调 `tick` |
| 池分配 | 查找空闲槽 + 置位 |
| 句柄校验 | 校验指针落在池范围内 |
| 实例锁 | `SV_CD_CFG_INST_LOCK_EN`（默认 0，一表一线程） |
| 回调执行 | **锁外**执行，避免持锁回调导致死锁 |
| 停滞保护 | `stall_cnt` 计数，供诊断系统挂起 |

---

## 四、`tick` 心跳主流程

```mermaid
flowchart TD
    S(["sv_countdown_tick(hdl)"]) --> LOCK["SV_CD_LOCK()"]
    LOCK --> VALID{"句柄有效?"}
    VALID -->|否| UL1["SV_CD_UNLOCK()"] --> RET(["返回"])

    VALID -->|是| REENTRY{"in_tick != 0 ?<br/>重入保护"}
    REENTRY -->|是| UL1
    REENTRY -->|否| SETIT["in_tick = 1"]
    SETIT --> NOW["now = get_tick_ms()"]

    NOW --> STALL{"now - last_tick<br/>> STALL_MS(1000) ?"}
    STALL -->|是| SFLAG["stall=1<br/>stall_cnt++<br/>⚠ 判定系统挂起/长时间未心跳"]
    STALL -->|否| SCLR["stall=0"]
    SFLAG --> LT["last_tick = now"]
    SCLR --> LT

    LT --> SCAN{"遍历 slot 0..7"}
    SCAN -->|每个| RUN{"used &&<br/>state==RUNNING ?"}
    RUN -->|否| SCAN

    RUN -->|是| STCHK{"stall ?"}
    STCHK -->|是| REALIGN["deadline = now + period<br/>重新对齐, 不补发"] --> SCAN

    STCHK -->|否| DUE{"now - deadline >= 0 ?"}
    DUE -->|否| SCAN
    DUE -->|是| EXP["rounds++"]

    EXP --> FINAL{"ONESHOT 或<br/>rounds >= repeat ?"}
    FINAL -->|是| TIMEOUT["event=EVT_TIMEOUT<br/>state=EXPIRED"]
    FINAL -->|否| PERIOD["event=EVT_PERIOD<br/>reload() 重载"]

    TIMEOUT --> NOTIFY
    PERIOD --> NOTIFY
    NOTIFY["sv_cd_notify()<br/>回调(锁外) 或 置 expired 标志"] --> SCAN

    SCAN -->|遍历完| CLRIT["in_tick = 0"]
    CLRIT --> UL2["SV_CD_UNLOCK()"]
    UL2 --> LOG{"stall ?"}
    LOG -->|是| LOGS["输出停滞告警"]
    LOG -->|否| RET
    LOGS --> RET

    style SFLAG fill:#FFCDD2
    style REALIGN fill:#FFCCBC
    style NOTIFY fill:#C8E6C9
```

---

## 五、停滞保护与周期重载

```mermaid
flowchart LR
    subgraph A["停滞保护 (STALL)"]
        A1["now - last_tick > 1000ms"]
        A2["判定: 系统挂起/<br/>长时间未调用 tick"]
        A3["动作: 所有事件<br/>deadline = now + period<br/>重新对齐, 不补发"]
        A4["stall_cnt++ (诊断)"]
        A1 --> A2 --> A3 --> A4
    end

    subgraph B["周期重载 (CATCHUP_ALIGN=1)"]
        B1["到期: deadline 已过"]
        B2["next = deadline + period"]
        B3{"next <= now ?<br/>落后过多"}
        B4["对齐: next = deadline + period<br/>保持相位, 不漂移"]
        B5["追赶: next = now + period<br/>放弃追赶, 防风暴"]
        B1 --> B2 --> B3
        B3 -->|否| B4
        B3 -->|是| B5
    end

    A --> B

    style A fill:#FFEBEE
    style B fill:#E3F2FD
```

### 追赶策略对照（与 `sv_period_sched_lib`）

| 场景 | 本库（ALIGN=1） | 对照：`sv_period_sched_lib` |
| --- | --- | --- |
| 正常到期 | `deadline += period`（相位不漂移） | `next_tick += period`（相位不漂移） |
| 落后 < 1 周期 | 保持 `deadline+period` | 跳相位，计 `drop_cnt` |
| 落后 ≥ 1 周期 | `now+period`，放弃追赶 | 跳相位并计 `drop_cnt`，禁止补发 |
| 长时间无心跳 | **停滞保护**：>1000ms 全部重新对齐 | 无专门机制（靠 budget + 防追赶兜底） |

---

## 六、事件状态机

```mermaid
stateDiagram-v2
    [*] --> UNUSED: 池初始化
    UNUSED --> RUNNING: sv_countdown_register()<br/>分配槽位 + gen++<br/>deadline = now + period

    RUNNING --> RUNNING: tick 到期且 PERIODIC 未满次数<br/>rounds++ → reload → 上报 EVT_PERIOD
    RUNNING --> EXPIRED: tick 到期且 ONESHOT<br/>或 rounds >= repeat<br/>→ 上报 EVT_TIMEOUT

    RUNNING --> STOPPED: sv_countdown_stop()<br/>清 expired 标志
    EXPIRED --> STOPPED: sv_countdown_stop()
    STOPPED --> STOPPED: tick 跳过 (不参与判定)

    STOPPED --> [*]
    EXPIRED --> [*]

    note right of UNUSED
        stop 后槽位仍占用
        无单事件删除接口
        需重新计时请再次 register
    end note

    note right of EXPIRED
        终态: 单次到期
        或周期次数用尽
    end note
```

---

## 七、上报：回调 vs 轮询

```mermaid
flowchart TD
    S(["到期: sv_cd_notify()"]) --> J{"evt->cb != NULL ?"}

    J -->|是 回调方式| CB["锁外执行 cb(hdl, eid, event, arg)"]
    CB --> CBW["⚠ 在 tick 上下文<br/>禁止阻塞/耗时/跨线程 UI<br/>不置 expired 标志"]
    CBW --> CBQ["is_expired() 对其<br/>恒返回 SV_FALSE"]

    J -->|否 轮询方式| FLAG["置 evt->expired = TRUE"]
    FLAG --> Q["业务调 is_expired(hdl,eid)"]
    Q --> R{"已置位?"}
    R -->|是| RC["清标志 + 返回 SV_TRUE"]
    R -->|否| RF["返回 SV_FALSE"]

    RC --> ACT["到期动作<br/>业务线程上下文<br/>可耗时/可刷 UI"]

    style CB fill:#FFEBEE
    style FLAG fill:#E8F5E9
    style ACT fill:#C8E6C9
```

### 两种方式对比

| 维度 | 回调方式 | 轮询方式 |
| --- | --- | --- |
| 触发时机 | `tick` 内立即执行 | 业务查询时才感知 |
| 执行上下文 | **tick 上下文**（禁止耗时） | **业务线程上下文**（可耗时） |
| 能否刷 UI | ❌ 禁止（跨线程） | ✅ 可以 |
| `is_expired` 行为 | 恒返回 `SV_FALSE` | 读即清，返回 `SV_TRUE` |
| 时序精度 | 高（tick 内立即） | 依赖查询周期（延迟 0~1 查询周期） |
| 适用 | 轻量即时响应 | UI 刷新 / 需耗时操作 |

> **读即清语义**：`is_expired` 返回 `SV_TRUE` 的同时清除标志 → **查询周期长于事件周期会合并丢失**。

---

## 八、适用场景

| 场景 | 是否适用 | 理由 |
| --- | --- | --- |
| 通信超时判定 | ✅ **推荐** | ONESHOT 模式天然契合 |
| LED 闪烁 / UI 定时刷新 | ✅ **推荐** | 轮询方式可在业务线程安全刷 UI |
| 按键去抖 / 长按判定 | ✅ 适用 | 不需要独立线程 |
| 喂狗 / 心跳监测 | ✅ **推荐** | 停滞保护可诊断系统异常 |
| 周期查询计数（`is_expired` 计数） | ✅ 适用 | 周期事件 + 轮询标志 |
| 精准周期报文发送 | ❌ 不适用 | 精度依赖 tick 调用周期（延迟 0~1 tick），应用 `sv_period_sched_lib` |
| 裸机 ISR 上下文调用 | ❌ 不适用 | 需业务线程上下文 |
| 单表跨多线程操作 | ⚠ 需配置 | 默认 `INST_LOCK_EN`=0，需置 1 |

---

## 九、设计要点与风险

### 9.1 已实现的防护

| 项 | 说明 |
| --- | --- |
| 32 位 tick 回绕安全 | `(sv_int32_t)(now - deadline) >= 0` 有符号差值 |
| 停滞保护 | >1000ms 未心跳时全部重新对齐，不补发 |
| 防追赶风暴 | 落后过多时 `now+period` 放弃追赶 |
| 代次防 ABA | eid 含 gen，旧句柄自动失效 |
| 重入保护 | `in_tick` 标志，防止回调内再入 |
| 锁外回调 | 回调在锁外执行，避免死锁 |
| 读即清语义 | `is_expired` 返回 TRUE 同时清标志，避免重复处理 |

### 9.2 残留风险

| # | 等级 | 风险 | 触发条件 | 缓解 |
| --- | --- | --- | --- | --- |
| R1 | 中 | 轮询方式合并丢失 | 查询周期 > 事件周期 | 保证查询周期 ≤ 事件周期的一半 |
| R2 | 中 | 单表跨多线程数据竞争 | `INST_LOCK_EN`=0 时多线程操作同一表 | 置 `SV_CD_CFG_INST_LOCK_EN`=1 |
| R3 | 低 | 回调内耗时阻塞后续事件 | 回调方式下执行耗时操作 | 改用轮询方式 |
| R4 | 低 | 无单事件删除接口 | stop 后需重新计时 | 再次 `register` 获取新 eid |
| R5 | 低 | 精度依赖 tick 调用周期 | 业务 tick 调用不及时 | 保证 tick 周期稳定 |

### 9.3 使用约束

| 约束 | 说明 |
| --- | --- |
| 一表一线程 | 默认 `INST_LOCK_EN`=0，一张表应只由一个线程驱动 tick 与查询 |
| 回调内禁止耗时 | 回调在 tick 上下文执行，阻塞会延迟后续所有事件 |
| 回调内禁止再入 tick | 由 `in_tick` 标志拦截 |
| eid 需业务保存 | 应保存 `register` 返回的 eid，而非自行编号 |
| 跨线程 UI 刷新 | 必须用轮询方式，回调方式禁止跨线程刷 UI |
