# `sv_period_sched_lib` 内部工作原理 — 架构流程图

> 日期：2026-09-09
> 库文件：`sv_lib/sv_period_sched_lib.{h,c}` + `sv_lib/sv_period_sched_lib_cfg.h`
> 定位：**多路周期事件的发送时机调度**（解决同时到期造成的总线尖峰）
> 目的：展示库的内部工作机制，便于理解与评审

---

## 目录

1. [功能定位](#一功能定位)
2. [整体架构](#二整体架构)
3. [句柄池与生命周期](#三句柄池与生命周期)
4. [`create` 创建流程](#四create-创建流程)
5. [`register` 自动相位分配（核心）](#五register-自动相位分配核心)
6. [内部线程 tick 主循环](#六内部线程-tick-主循环)
7. [派发三选一：触发 / 顺延 / 丢弃](#七派发三选一触发--顺延--丢弃)
8. [相位错开效果示意](#八相位错开效果示意)
9. [适用场景](#九适用场景)
10. [设计要点与风险](#十设计要点与风险)

---

## 一、功能定位

| 维度 | 取值 / 说明 |
| --- | --- |
| **功能定位** | 多路周期事件的**发送时机调度**（解决同时到期造成的总线尖峰） |
| 线程归属 | **库自建内部线程**（业务零负担） |
| 时间基准 | `sv_os_get_tick_ms()`（GLOBAL 物理时间轴） |
| 对外函数数 | **3**（`create` / `register` / `destroy`） |
| 上报方式 | **仅回调**（`emit`，在库线程上下文执行） |
| 核心能力 | ① 自动相位错开 ② 优先级仲裁 ③ 预算顺延 ④ 防追赶风暴 |
| 句柄池容量 | `SV_PSCHED_CFG_MAX_HANDLE` = 4 个句柄 |
| 事件容量 | `SV_PSCHED_CFG_MAX_ITEMS` = 32 条 / 句柄 |
| 锁策略 | 临界区（池分配 + 条目发布） |
| 默认线程优先级 | **8**（`SV_PSCHED_CFG_DEF_PRIORITY`） |
| 默认节拍 | 1ms（`SV_PSCHED_CFG_DEF_TICK_MS`） |
| 默认预算 | 1 次 / tick（`SV_PSCHED_CFG_DEF_BUDGET`） |
| 默认栈大小 | 2048 字节（`SV_PSCHED_CFG_DEF_STACK_SIZE`） |
| 适用 | CAN / UART / SPI / LIN 等**精准周期发送** |
| 不适用 | 裸机（依赖 RTOS）、超时判定、UI 定时刷新 |

---

## 二、整体架构

```mermaid
graph TB
    subgraph BUS["业务层"]
        B1["app_can.c<br/>app_can_period_tx_init_demo()"]
    end

    subgraph API["对外 3 接口"]
        A1["sv_period_sched_create()"]
        A2["sv_period_sched_register()"]
        A3["sv_period_sched_destroy()"]
    end

    subgraph POOL["库内部静态池 (最大 4 句柄)"]
        P1["s_psched_pool[0]"]
        P2["s_psched_pool[1]"]
        P3["s_psched_pool[2]"]
        P4["s_psched_pool[3]"]
    end

    subgraph OBJ["单个调度对象 struct sv_period_sched_obj"]
        O1["cfg 配置"]
        O2["items[32] 条目数组"]
        O3["cand[32] 候选索引"]
        O4["thread 线程句柄"]
        O5["base_tick 相位基准"]
    end

    subgraph THREAD["库内部线程 (prio=8)"]
        T1["1ms 循环"]
        T2["收集到期 → 排序 → 预算派发"]
    end

    subgraph CORE["内部核心机制"]
        C1["自动相位分配<br/>gcd 判据"]
        C2["优先级仲裁<br/>prio→defer_cur→slot"]
        C3["预算与顺延"]
        C4["防追赶风暴"]
    end

    B1 --> A1 --> POOL
    B1 --> A2
    B1 --> A3
    POOL --> OBJ
    OBJ --> THREAD
    A2 --> C1
    THREAD --> C2 --> C3 --> C4
    THREAD -->|"emit(arg)"| SRV["Server 层<br/>sv_server_can_write_msg()"]
    SRV --> HW["BSP → HAL → 总线"]

    style POOL fill:#E8F5E9
    style THREAD fill:#FFEBEE
    style CORE fill:#F3E5F5
```

**解耦要点**：库不 include 任何 `sv_server_can.h` / `sv_bsp_*.h`，只通过 `void (*emit)(void *arg)` 反向调用业务。换 UART 只需换 emit 实现，库零改动。

---

## 三、句柄池与生命周期

```mermaid
stateDiagram-v2
    [*] --> 空闲: 上电 (静态池全清零)

    空闲 --> 已占用: sv_period_sched_create()<br/>临界区查找空闲槽 → in_use=TRUE<br/>归一化配置 → 建线程 → 启动
    已占用 --> 已占用: sv_period_sched_register()<br/>自动算相位 → 发布条目
    已占用 --> 已占用: 内部线程每 1ms 调度<br/>收集 → 排序 → 派发 emit
    已占用 --> 空闲: sv_period_sched_destroy()<br/>停线程 → 等 thread_exited<br/>打印统计 → memset 归还

    note right of 已占用
        句柄为不透明指针
        业务禁止解引用
        空间由库管理, 无需 free
    end note

    note right of 空闲
        池满(4个)时 create
        返回 SV_NULL 并告警
    end note
```

### 并发安全要点

| 机制 | 实现 |
| --- | --- |
| 池分配 | `sv_os_enter_critical()` 保护查找 + 置位 |
| 句柄校验 | `sv_psched_handle_valid()`：校验指针落在池范围内且 `in_use` |
| 条目发布 | 先填字段 → 最后 `used=TRUE`；槽位预留也在临界区内 |
| 线程退出 | `thread_exited` 标志 + 等待循环；已自退出则跳过 `thread_delete`（防二次释放） |
| 自删除防护 | `destroy` 用 `sv_thread_self()` 比对，禁止在 `emit` 回调内调用 |
| 节拍迟到 | `delay(1)` 兜底，避免 `delay(0)` 退化为自旋让步 |

---

## 四、`create` 创建流程

```mermaid
flowchart TD
    S(["sv_period_sched_create(cfg)"]) --> ALLOC["sv_psched_pool_alloc()<br/>临界区查找空闲槽位"]
    ALLOC --> FULL{"池满?"}
    FULL -->|是| ERR1(["返回 SV_NULL + 告警"])
    FULL -->|否| NORM["sv_psched_norm_cfg()<br/>未填字段补默认值<br/>prio=8 tick=1 budget=1 stack=2048"]

    NORM --> BASE["base_tick = sv_os_get_tick_ms()<br/>统一相位基准"]
    BASE --> SETRUN["running=TRUE<br/>thread_exited=FALSE<br/>⚠ 必须在 create 之前置位"]

    SETRUN --> CREATE["sv_thread_create()<br/>name/entry/arg/stack/priority"]
    CREATE --> CFAIL{"handle == SV_OS_NULL?"}
    CFAIL -->|是| CLEAN["memset 归还槽位"] --> ERR1
    CFAIL -->|否| START["sv_thread_startup()"]
    START --> LOG["SV_LOG_INFO 输出配置"]
    LOG --> OK(["返回句柄指针"])

    style SETRUN fill:#FFCDD2
```

> **⚠ 关键顺序**：`running=TRUE` 必须在 `sv_thread_create()` **之前**。
> FreeRTOS 后端在 `xTaskCreate` 时就已启动任务，若置位晚于 create，新任务会读到 `running==FALSE` 并立即退出，导致库静默失效。

---

## 五、`register` 自动相位分配（核心）

```mermaid
flowchart TD
    S(["sv_period_sched_register(sched, item)"]) --> CHK{"参数校验<br/>period>0 · emit!=NULL<br/>句柄有效?"}
    CHK -->|否| ERR(["返回负错误码"])

    CHK -->|是| WIN["确定搜索窗口<br/>offset_max_ms==0 或 >=period ?<br/>win=period : win=offset_max_ms"]

    WIN --> INIT["best=0<br/>best_cost=0xFFFFFFFF"]
    INIT --> OFF{"off = 0 .. win-1<br/>穷举候选相位"}

    OFF -->|每个 off| C["cost = 0"]
    C --> M{"m = 0 .. count-1<br/>与已注册条目比较"}

    M -->|每对| G["g = gcd(T_new, T_m)"]
    G --> J{"off % g ==<br/>offset_m % g ?"}
    J -->|否 永不相交| M
    J -->|是 会碰撞| ADD["lcm = lcm(T_new,T_m)<br/>cost += 1 + 65536/lcm<br/>lcm 越小代价越大"]
    ADD --> M

    M -->|遍历完| CMP{"cost < best_cost ?"}
    CMP -->|是| UPD["best_cost=cost<br/>best=off<br/>cost==0 提前跳出"] --> OFF
    CMP -->|否| OFF

    OFF -->|穷举完| PUB["临界区内发布条目<br/>cfg/计数清零 → offset_ms=best<br/>next_tick = base_tick + best<br/>最后 used=TRUE"]
    PUB --> CNT["count++"]
    CNT --> LOG["SV_LOG_INFO 输出<br/>slot/name/T/prio/offset"]
    LOG --> OK(["返回槽位号 >= 0"])

    style G fill:#FFF9C4
    style J fill:#FFF9C4
    style PUB fill:#C8E6C9
```

### 碰撞判据（数学基础）

```
两条任务到期时刻集合相交 ⟺ offset_i ≡ offset_j (mod gcd(T_i, T_j))
```

- 不同余 → **永不重叠**
- 同余 → 每 `lcm(T_i,T_j)` ms 重叠一次，代价 `1 + 65536/lcm`（lcm 越小越严重）

**先到先得**：新条目主动避让**所有**已注册条目 → 业务必须**按优先级从高到低顺序注册**。

---

## 六、内部线程 tick 主循环

```mermaid
flowchart TD
    ST(["sv_psched_thread_entry()"]) --> LOOP{"running ?"}
    LOOP -->|否| EXIT["thread_exited = TRUE"] --> END(["线程退出"])

    LOOP -->|是| NOW["now = sv_os_get_tick_ms()<br/>budget = cfg.budget<br/>cnt = 0"]

    NOW --> SCAN["遍历 i < count<br/>used && now >= next_tick<br/>→ 写入 cand[]"]
    SCAN --> EMPTY{"cnt == 0 ?"}
    EMPTY -->|是| DLY
    EMPTY -->|否| SORT["插入排序<br/>prio ↑ → defer_cur ↓ → slot ↑"]

    SORT --> PICK{"取 cand[i], i<cnt ?"}
    PICK -->|否| DLY
    PICK -->|是| DISP["sv_psched_dispatch()<br/>见第七章"]
    DISP --> PICK

    DLY["绝对时刻补偿延时<br/>target = now + tick_ms<br/>cur = get_tick_ms()"]
    DLY --> J{"target - cur > 0 ?"}
    J -->|是| D1["delay(target - cur)"]
    J -->|否| D2["delay(1)<br/>⚠ 至少让出一个节拍,<br/>避免 delay(0) 退化为自旋"]
    D1 --> LOOP
    D2 --> LOOP

    style D2 fill:#FFCCBC
```

### 三条铁律

1. `next_tick += period`（**禁止** `now + period`，会累积漂移）
2. 追赶风暴：跳相位并计 `drop_cnt`，禁止单 tick 补发
3. **tick 循环内零日志**（日志只在 create / register / destroy）

---

## 七、派发三选一：触发 / 顺延 / 丢弃

```mermaid
flowchart TD
    S(["sv_psched_dispatch(ctx)"]) --> BUD{"budget!=0<br/>且已耗尽?"}

    BUD -->|否 预算充足| EMIT["执行 emit(arg)<br/>budget--<br/>emit_cnt++"]
    EMIT --> CLR["归档 defer_max<br/>defer_cur = 0"]
    CLR --> ADV["sv_psched_advance()<br/>next_tick += period"]
    ADV --> CATCH{"仍 <= now ?<br/>追赶风暴"}
    CATCH -->|是| SKIP["next_tick += period<br/>drop_cnt++"] --> CATCH
    CATCH -->|否| RET(["完成"])

    BUD -->|是 预算耗尽| DEF["max_defer = max(period/10, 2*tick_ms)"]
    DEF --> J{"defer_cur > max_defer ?"}

    J -->|是 超时| DROP["drop_cnt++<br/>defer_cur=0<br/>next_tick += period"] --> ADV
    J -->|否 未超时| DEFER["整条顺延<br/>next_tick += tick_ms<br/>defer_cur += tick_ms<br/>defer_cnt++"]
    DEFER --> RET

    style EMIT fill:#C8E6C9
    style DEFER fill:#FFF9C4
    style DROP fill:#FFCDD2
```

**防饿死**：排序键含 `defer_cur` **降序**（老化），顺延越久权重越高。

---

## 八、相位错开效果示意

以 5/10/15/20/50/100ms 六路为例（库自动分配 offset = 0/1/2/3/4/6）：

```mermaid
gantt
    title 一个 100ms 超周期内的发送落点 (offset 自动分配结果)
    dateFormat X
    axisFormat %L ms

    section 5ms (off=0)
    帧 :a0, 0, 1
    帧 :a1, 5, 1
    帧 :a2, 10, 1
    帧 :a3, 15, 1
    帧 :a4, 20, 1

    section 10ms (off=1)
    帧 :b0, 1, 1
    帧 :b1, 11, 1
    帧 :b2, 21, 1

    section 15ms (off=2)
    帧 :c0, 2, 1
    帧 :c1, 17, 1

    section 20ms (off=3)
    帧 :d0, 3, 1
    帧 :d1, 23, 1

    section 50ms (off=4)
    帧 :e0, 4, 1
    帧 :e1, 54, 1

    section 100ms (off=6)
    帧 :f0, 6, 1
```

**关键**：任意两个时刻点都不重合 —— t=0 只有 5ms 帧，t=1 只有 10ms 帧……尖峰被彻底打散。

> 注意 20ms 帧的 offset 是 **6 而不是 5**：因为 `gcd(5,20)=5`，offset=5 ≡ 0 (mod 5) 会与 5ms 帧冲突，库自动跳到 6。这正是"算法由库决定"生效的证据。

---

## 九、适用场景

| 场景 | 是否适用 | 理由 |
| --- | --- | --- |
| CAN 周期报文（5/10/15/20/50/100ms） | ✅ **推荐** | 需相位错开避免总线尖峰；需高优先级保证准时 |
| UART 周期帧发送 | ✅ **推荐** | 波特率低于 CAN，更需错开；只需换 emit 实现 |
| SPI / LIN 周期轮询 | ✅ 适用 | 与总线无关，通用 |
| 多路报文且周期成整数倍关系 | ✅ **最适用** | gcd 判据可算出零冲突相位 |
| 超时判定 / 延时 | ❌ 不适用 | 应用倒计时库 `sv_countdown_tick_lib` |
| UI 定时刷新（需耗时操作） | ❌ 不适用 | `emit` 在库线程上下文，禁止耗时 |
| 裸机（无 RTOS） | ❌ **不支持** | 库自建线程，头文件已 `#error` 拦截 |

---

## 十、设计要点与风险

### 10.1 已实现的防护

| 项 | 说明 |
| --- | --- |
| 32 位 tick 回绕安全 | 全篇 `(sv_int32_t)(now - next_tick)` 有符号差值，49 天回绕无影响 |
| 防追赶风暴 | `next_tick += period` 后 `while` 跳相位，不补发 |
| 无累积漂移 | 用 `next_tick += period`，非 `now + period` |
| tick 循环零日志 | 避免日志风暴 |
| 老化防饿死 | 排序键含 `defer_cur` 降序 |
| 句柄有效性校验 | 拒绝野指针与已摧毁句柄 |
| `destroy` 幂等 | 无效句柄直接返回 `SV_OK` |
| 自删除防护 | 禁止在 `emit` 回调内调 `destroy` |

### 10.2 残留风险

| # | 等级 | 风险 | 触发条件 | 缓解 |
| --- | --- | --- | --- | --- |
| R1 | 中 | `emit` 回调阻塞导致 `destroy` 强制删线程 | 回调阻塞 > 20 节拍 | 头注释明令禁止阻塞 |
| R2 | 中 | 并发 `register` 可能拿到相同 offset | 多线程同时注册同周期 | 启动阶段单线程注册 |
| R3 | 低 | 乱序注册导致高优先级拿差相位 | 未按 prio 顺序注册 | 头注释已写明约定 |
| R4 | 低 | 运行期无诊断接口 | 线上丢帧/顺延 | 看 `destroy` 统计 |
| R5 | 低 | 多实例默认同名线程 `"psched"` | `cfg.name` 为 NULL | 业务显式填 name |

### 10.3 实测注意事项

**发送链路分两段**，分析仪测得的抖动 = 两段之和：

```
库线程(prio=8) → emit → sv_server_can_write_msg() → 入 Server TX 队列 → 立即返回
                                                        ↓
              can_poll 线程(prio=29, 1ms) → tx_process → sv_bsp_can_write_msg → 总线
```

库只负责"决定何时入队"，**入队后到真正上总线的延迟不受库控制**。若实测抖动超标，应调小 `sv_server_can.c` 的 `SV_SERVER_CAN_TASK_PRIORITY`，而非怀疑库调度误差。
