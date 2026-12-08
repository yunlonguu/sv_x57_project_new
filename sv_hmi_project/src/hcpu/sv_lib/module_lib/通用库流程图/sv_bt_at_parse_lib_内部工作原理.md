# `sv_bt_at_parse_lib` 内部工作原理 — 架构流程图

> 日期：2026-09-09
> 库文件：`sv_lib/sv_bt_at_parse_lib.{h,c}`
> 定位：蓝牙模组 AT 上行流的 **行分帧 + 表驱动关键字解析 → 统一事件上报**
> 目的：展示库的内部工作机制，便于理解与评审

---

## 目录

1. [功能定位](#一功能定位)
2. [整体架构](#二整体架构)
3. [核心思路：两级解析](#三核心思路两级解析)
4. [接收缓冲与行的生命周期](#四接收缓冲与行的生命周期)
5. [`feed` 主流程](#五feed-主流程)
6. [单行分发：五道闸门](#六单行分发五道闸门)
7. [关键字表设计](#七关键字表设计)
8. [负载解析器族](#八负载解析器族)
9. [`pending_cmd`：回包 vs 主动上报](#九pending_cmd回包-vs-主动上报)
10. [超时机制](#十超时机制)
11. [完整时序示例](#十一完整时序示例)
12. [性能分析](#十二性能分析)
13. [设计要点与风险](#十三设计要点与风险)

---

## 一、功能定位

| 维度 | 取值 / 说明 |
| --- | --- |
| **功能定位** | 蓝牙模组 AT 上行流的**分帧、识别、字段解析、事件化** |
| 线程归属 | **业务线程驱动**（库不建线程），由 BT 轮询任务周期性调用 |
| 轮询周期 | 5ms（`SV_SERVER_BT_POLL_INTERVAL_MS`） |
| 时间基准 | `sv_os_get_tick()` / `sv_os_get_tickdiff()` |
| 对外函数数 | **3**（`init` / `add_at_parse_event` / `feed`） |
| 上报方式 | **仅回调**（`sv_bluetooth_event_callback_t`） |
| 核心能力 | ① CRLF 行分帧 ② 表驱动前缀匹配 ③ 负载字段解析 ④ 命令期望与超时 ⑤ 回包/事件分流 |
| 实例模型 | **单例**（文件内 `static s_ctx`，零上下文暴露） |
| 接收缓冲 | `SV_BT_AT_PARSE_BUF_SIZE` = **1024 字节**（跨 feed 累积） |
| 行缓冲 | 栈上 `line_buf[1024]`（每次 `feed` 复用） |
| 关键字表项数 | **58 项**（`s_at_key_table[]`，`static const`） |
| 专职解析器 | **9 个** handler |
| 锁策略 | **无锁**（隐含单线程调用约束） |
| 帧界定 | `CRLF`（`0x0D 0x0A`） |
| 适用 | BT936D/E 等**文本行式 AT 指令模组** |
| 不适用 | SICHE 平台（走 BSP 回调路径）、二进制协议、多线程并发喂数据 |

---

## 二、整体架构

```mermaid
graph TB
    subgraph APP["Server 层 (sv_server_bluetooth.c)"]
        S1["sv_server_bluetooth_task()<br/>5ms 轮询"]
        S2["sv_bsp_bluetooth_read(rx_buf)"]
        S3["sv_bt_at_parse_feed(rx_buf, len)"]
        S4["sv_bt_add_at_parse_event()<br/>发命令时登记期望"]
        S1 --> S2 --> S3
    end

    subgraph API["对外 3 接口"]
        A1["sv_bt_at_parse_init()<br/>注册 callback"]
        A2["sv_bt_add_at_parse_event()<br/>登记 pending_cmd + 超时"]
        A3["sv_bt_at_parse_feed()<br/>喂数据 + 驱动解析"]
    end

    subgraph CTX["库内部单例上下文 s_ctx"]
        C1["callback 事件回调"]
        C2["pending_cmd 当前等待的命令"]
        C3["timeout_ms / start_tick"]
        C4["rx_buf[1024] 接收累积缓冲"]
        C5["rx_len 有效长度"]
    end

    subgraph CORE["内部核心机制"]
        K1["① 行分帧<br/>find_crlf + remove_line"]
        K2["② 关键字匹配<br/>match_key 线性扫表"]
        K3["③ 负载解析<br/>9 个 handler"]
        K4["④ pending 分流<br/>回包 or 事件"]
        K5["⑤ 超时判定<br/>check_timeout"]
    end

    subgraph TABLE["静态只读数据"]
        T1["s_at_key_table[58]<br/>prefix + event + arg"]
    end

    APP --> API --> CTX
    CTX --> K1 --> K2 --> K3 --> K4
    K2 -.->|查表| TABLE
    K4 -->|"callback and event"| CB["sv_server_bt_internal_callback<br/>→ App 层事件处理"]
    K5 -->|超时| CB

    style CTX fill:#FFF3E0
    style CORE fill:#F3E5F5
    style TABLE fill:#E8F5E9
```

**解耦要点**：库不 include 任何 `sv_server_bluetooth.h` / `sv_bsp_*.h`，只通过 `sv_bluetooth_event_callback_t` 反向调用业务。换模组只需改 `s_at_key_table[]` 与各 handler，调用方零改动。

---

## 三、核心思路：两级解析

**这不是字符级状态机，而是"行缓冲 + 表驱动前缀匹配"**。传输层负责"凑出一行"，协议层负责"认出这行是什么"。

```mermaid
flowchart LR
    subgraph L1["① 传输层: 行分帧"]
        A1["UART 字节流<br/>半包 / 粘包 / 多包"] --> A2["s_ctx.rx_buf[1024]<br/>跨 feed 累积"]
        A2 --> A3["find_crlf 定位 CRLF"]
        A3 --> A4["line_buf 拷贝 + 补结束符"]
    end

    subgraph L2["② 协议层: 关键字匹配"]
        B1["短路判断<br/>OK / ERROR / ERR"] --> B2["线性扫 s_at_key_table[58]"]
        B2 --> B3["首个前缀命中<br/>命中即 return"]
        B3 --> B4["data_start = strlen prefix"]
    end

    subgraph L3["③ 语义层: 负载解析"]
        C1["payload = line + data_start"] --> C2["sscanf 或 strchr 切字段"]
        C2 --> C3["填 sv_bluetooth_event_data_t"]
        C3 --> C4["s_ctx.callback 上报"]
    end

    L1 --> L2 --> L3

    style L1 fill:#E3F2FD
    style L2 fill:#FFF9C4
    style L3 fill:#E8F5E9
```

### 三个关键设计

**1. 前缀匹配，不是全等匹配**

表项里写的就是**含 `=` 的完整前缀**（`"+HFPSTAT="`），所以 `strlen(prefix)` 天然等于**负载起始偏移** —— 不需要额外配长度字段，也不需要在表里存长度：

```c
/* 从第2个字符开始比较, 兼容 '-'/'~' 前缀 */
if (strncmp(&line[1], &s_at_key_table[i].prefix[1], (size_t)(prefix_len - 1U)) == 0) {
    *data_start = prefix_len;
    return &s_at_key_table[i];      /* 首个命中即返回 */
}
```

**2. 首字符单独放行，兼容多路耳机**

模组用 `-` / `~` 替代 `+` 区分第二/三路耳机（`-HFPDEV` / `~HFPDEV`）。因为比较从 `line[1]` 起，三种前缀**共用同一表项**，表不用写三遍。

**3. 零拷贝**

`payload` 直接是指向 `line_buf` 的指针，**不做二次拷贝**：

```c
at_parse_report_resp(&line[data_start], line_len - data_start);
```

---

## 四、接收缓冲与行的生命周期

```mermaid
stateDiagram-v2
    [*] --> 空: sv_bt_at_parse_init<br/>rx_len = 0

    空 --> 累积中: feed 追加数据<br/>rx_len += len
    累积中 --> 累积中: 无完整 CRLF<br/>数据留在缓冲区<br/>等下次 feed 接着拼
    累积中 --> 行就绪: 找到 CRLF
    行就绪 --> 累积中: remove_line<br/>memmove 前移剩余数据<br/>继续找下一行
    行就绪 --> 解析中: at_parse_line_dispatch
    解析中 --> 空: remove_line 后剩余为 0

    累积中 --> 空: 溢出<br/>rx_len + len >= 1024<br/>整包丢弃
    累积中 --> 空: at_parse_rx_reset<br/>add_event 或 超时时清空

    note right of 累积中
        半包保护: 本次没凑齐 CRLF
        数据不丢, 留在 rx_buf
        下次 feed 继续拼接
    end note

    note right of 行就绪
        remove_line 在 dispatch 之前
        先摘行再解析
    end note

    note right of 空
        缓冲区满或 reset 时
        未解析数据一并丢失
        feed 返回 void, 调用方无感知
    end note
```

### 缓冲区管理三个函数

| 函数 | 职责 | 关键点 |
| --- | --- | --- |
| `at_parse_find_crlf()` | 在 `rx_buf` 中查找 CRLF，返回 **LF 的下标** | `len < 2` 直接返回 -1 |
| `at_parse_remove_line()` | `memmove` 前移剩余数据 | **在 dispatch 之前调用** |
| `at_parse_rx_reset()` | `memset(1024)` + `rx_len = 0` | 每发一条命令就清一次 |

---

## 五、`feed` 主流程

```mermaid
flowchart TD
    S(["sv_bt_at_parse_feed(data, len)"]) --> C0{"len > 1024 ?"}
    C0 -->|是| E1(["return + 告警"])

    C0 -->|否| TMO["at_parse_check_timeout<br/>见第十章"]
    TMO --> CBC{"callback 非空 ?"}
    CBC -->|否| E1

    CBC -->|是| APPEND{"data 非空<br/>且 len > 0 ?"}
    APPEND -->|否| LOOP
    APPEND -->|是| OVF{"rx_len + len<br/>>= 1024 ?"}

    OVF -->|是| RST["at_parse_rx_reset<br/>整包丢弃"] --> E1
    OVF -->|否| CP["memcpy 追加到 rx_buf 尾部<br/>rx_len += len"]

    CP --> LOOP
    LOOP{"外层 for 循环<br/>find_crlf"}
    LOOP -->|"crlf_pos 小于 0"| BRK(["无完整行, 退出<br/>数据留在 rx_buf"])
    LOOP -->|找到| LEN["line_len = crlf_pos - 1<br/>超长则截断到 1023"]

    LEN --> CPY["memcpy 到栈上 line_buf<br/>末尾补结束符"]
    CPY --> RM["at_parse_remove_line<br/>先摘行"]
    RM --> DISP["at_parse_line_dispatch<br/>见第六章"]
    DISP --> LOOP

    style OVF fill:#FFCDD2
    style RST fill:#FFCDD2
    style DISP fill:#C8E6C9
    style BRK fill:#E3F2FD
```

**一次 `feed` 可解析多行**：`for(;;)` 循环直到缓冲区里不再有完整的 CRLF。

---

## 六、单行分发：五道闸门

```mermaid
flowchart TD
    S(["at_parse_line_dispatch(line, line_len)"]) --> G0{"line 为空 或<br/>len 为 0 或<br/>callback 为空 ?"}
    G0 -->|是| RET(["return"])
    G0 -->|否| G1{"闸门1<br/>前 2 字符是 OK ?"}

    G1 -->|是| R1["report_cmd_done 0<br/>成功"] --> RET
    G1 -->|否| G2{"闸门2<br/>前 5 字符是 ERROR ?"}

    G2 -->|是| R2["report_cmd_done -1<br/>兼容旧固件"] --> RET
    G2 -->|否| G3{"闸门3<br/>前 3 字符是 ERR ?"}

    G3 -->|是| R3["解析数字码 001 到 008<br/>rtn_code = -code"] --> RET
    G3 -->|否| G4{"闸门4<br/>line 首字符是 + - ~ ?"}

    G4 -->|否| R4["未知行, 打日志丢弃"] --> RET
    G4 -->|是| G5{"闸门5<br/>线性扫 s_at_key_table[58]<br/>首个前缀命中?"}

    G5 -->|"未命中"| R4
    G5 -->|命中| SW{"switch item->event"}

    SW -->|CMD_DONE| H1["report_resp<br/>带 resp_data"]
    SW -->|SCAN_RESULT| H2["handle_scan"]
    SW -->|DATA_RECEIVED| H3["handle_data"]
    SW -->|CONNECT_PHONE| H4["handle_hfpstat<br/>一拆三路"]
    SW -->|PBAP_STAT| H5["handle_pbstat"]
    SW -->|"PBAP_PHONEBOOK 或 CALLLOG"| H6["handle_pbdata<br/>按 type 二选一"]
    SW -->|QUERY_PAIR| H7["handle_plist"]
    SW -->|LYRICS| H8{"arg 是 TRACKSTAT ?"}
    SW -->|MEDIA_STATUS| H9{"arg 是哨兵值 ?"}
    SW -->|"MEDIA_PREV 或 MEDIA_NEXT"| H10["report_simple_event"]
    SW -->|"NONE 或 其他"| H11["仅打日志"]

    H8 -->|是| H8A["handle_trackstat"]
    H8 -->|否| H8B["handle_trackinfo"]
    H9 -->|是 需解析| H9A["handle_playstat"]
    H9 -->|否 固定值| H9B["report_media_status arg"]

    style G1 fill:#FFF9C4
    style G2 fill:#FFF9C4
    style G3 fill:#FFF9C4
    style G4 fill:#FFF9C4
    style G5 fill:#FFCCBC
    style H8 fill:#F3E5F5
    style H9 fill:#F3E5F5
```

**为什么要前三道短路**：`OK` / `ERROR` / `ERR<code>` 是模组的**结果行**，没有 `+` 前缀，进不了关键字表，必须提前拦截。

---

## 七、关键字表设计

### 7.1 表项结构

```c
typedef struct {
    const char                *prefix;   /* "+HFPSTAT=" 含 = 的完整前缀 */
    sv_bluetooth_event_type_t  event;    /* 映射到的事件类型 */
    sv_uint32_t                arg;      /* 事件附加参数 / 子类型 / 哨兵 */
} sv_bt_at_key_item_t;
```

### 7.2 58 项的事件分布

| event | 项数 | 代表关键字 |
| --- | --- | --- |
| `SV_BT_AT_EVENT_NONE` | **25** | `+PWRSTAT` `+ADV` `+HFPCID` `+A2DPSTAT` `+PBCNT` … |
| `SV_BT_EVENT_CMD_DONE` | **16** | `+VER` `+NAME` `+ADDR` `+BAUD` `+RSSI` `+SPKVOL` … |
| `SV_BT_EVENT_DATA_RECEIVED` | 4 | `+SPPDATA` `+GATTDATA` `+IAPDATA` `+AAPDATA` |
| `SV_BT_EVENT_MEDIA_STATUS` | 4 | `+PLAYSTAT` `+CTPAUSE` `+CTPLAY` `+CTSTOP` |
| `SV_BT_EVENT_LYRICS` | 2 | `+TRACKINFO` `+TRACKSTAT` |
| `SV_BT_EVENT_SCAN_RESULT` | 1 | `+SCAN` |
| `SV_BT_EVENT_CONNECT_PHONE` | 1 | `+HFPSTAT` |
| `SV_BT_EVENT_PBAP_STAT` | 1 | `+PBSTAT` |
| `SV_BT_EVENT_PBAP_PHONEBOOK` | 1 | `+PBDATA` |
| `SV_BT_EVENT_QUERY_PAIR` | 1 | `+PLIST` |
| `SV_BT_EVENT_MEDIA_PREV` | 1 | `+CTBACK` |
| `SV_BT_EVENT_MEDIA_NEXT` | 1 | `+CTFWD` |
| **合计** | **58** | |

> `SV_BT_AT_EVENT_NONE` 占 43%：这些关键字**已识别但业务暂无事件映射**，只打日志。保留表项的价值是"避免它们落到'未知行'分支，便于后续扩展与日志排查"。

### 7.3 `arg` 字段：一个字段四种用法

```mermaid
flowchart TD
    ARG["item->arg"] --> U1["① 子类型区分<br/>event = LYRICS"]
    ARG --> U2["② 固定状态值<br/>event = MEDIA_STATUS"]
    ARG --> U3["③ 哨兵值 0xFFFFFFFF<br/>event = MEDIA_STATUS"]
    ARG --> U4["④ 无意义, 填 0<br/>其余所有 event"]

    U1 --> U1A["0 = TRACKINFO 歌曲信息<br/>1 = TRACKSTAT 播放进度"]
    U2 --> U2A["CTPAUSE = 2 暂停<br/>CTPLAY = 1 播放<br/>CTSTOP = 0 停止"]
    U3 --> U3A["PLAYSTAT<br/>需解析负载取状态"]
    U4 --> U4A["负载按参数个数解析"]

    style U1 fill:#FFF9C4
    style U3 fill:#FFCDD2
```

**哨兵值技巧**：`+PLAYSTAT` 和 `+CTPAUSE` 都映射到 `MEDIA_STATUS`，但前者状态在负载里、后者状态是固定的。用 `SV_BT_AT_MEDIA_ARG_PARSE (0xFFFFFFFF)` 作哨兵一次区分，避免了为它们拆成两个 event。

---

## 八、负载解析器族

```mermaid
flowchart LR
    P["payload 指针<br/>指向 line_buf"] --> Q{"字段里<br/>可能含逗号 ?"}

    Q -->|否 结构固定| SS["sscanf 一次性解析<br/>利用返回值判断参数个数"]
    Q -->|是 如歌曲名| SL["strchr 手工切片<br/>按逗号位置切分"]

    SS --> S1["handle_scan<br/>6 字段 + CoD 角色推断"]
    SS --> S2["handle_hfpstat<br/>3 字段, 变参兼容"]
    SS --> S3["handle_pbdata<br/>4 字段 + type 分支"]
    SS --> S4["handle_plist<br/>4 字段"]
    SS --> S5["handle_pbstat / handle_playstat<br/>单字段"]
    SS --> S6["handle_trackstat<br/>秒转毫秒换算"]

    SL --> L1["handle_data<br/>第一个逗号切分 len 与 payload"]
    SL --> L2["handle_trackinfo<br/>切 title 与 artist"]

    style SS fill:#E3F2FD
    style SL fill:#FFF9C4
```

### 各 handler 要点

| Handler | 输入格式 | 关键处理 |
| --- | --- | --- |
| `handle_scan` | `idx,rssi,type,mac,name,cod` | 从 6 位十六进制 CoD 取 major class 推断角色；LE 设备（type 1~3）无 CoD 直接 UNKNOWN |
| `handle_data` | `len,payload` | 按**第一个**逗号切分，数据内可含分隔符；`decl_len` 与实长取小 |
| `handle_hfpstat` | `phone,ear1,ear2` | `sscanf` 返回值当参数个数，实现**变参兼容**；一拆三路上报 |
| `handle_pbstat` | `state` | 3 / 4 视为已连接 |
| `handle_pbdata` | `type,name,number,time` | `type 0~1` → 电话本；`type 2~5` → 通话记录；`"E"` 为结束标记 |
| `handle_plist` | `idx,profile,mac,name` | `"E"` 为结束标记 |
| `handle_playstat` | `state` | 0 停止 / 2 暂停 / 其余（1/3/4）按播放处理 |
| `handle_trackinfo` | `title,artist,album` | 只取前两个字段 |
| `handle_trackstat` | `state,cur_sec,total_sec` | 秒 × 1000 转毫秒 |

### 列表结束标记统一处理

`+SCAN=E` / `+PLIST=E` / `+PBDATA=E` 三种结束标记由同一个函数判定：

```c
static sv_bool_t at_parse_is_list_end(const char *payload, sv_uint32_t payload_len)
{
    if (payload_len != SV_BT_AT_LIST_END_LEN) { return SV_FALSE; }
    return (payload[0] == SV_BT_AT_LIST_END_CHAR) ? SV_TRUE : SV_FALSE;
}
```

### 连接状态的一拆三路

```mermaid
flowchart LR
    A["+HFPSTAT=3,0,0"] --> B["sscanf 得到<br/>phone=3 ear1=0 ear2=0<br/>count=3"]
    B --> C["state 大于等于 3 判为已连接"]
    C --> D1["slot=PHONE<br/>CONNECT_PHONE"]
    C --> D2["slot=EAR1<br/>DISCONN_EAR1"]
    C --> D3["slot=EAR2<br/>DISCONN_EAR2"]

    style D1 fill:#C8E6C9
    style D2 fill:#FFCDD2
    style D3 fill:#FFCDD2
```

---

## 九、`pending_cmd`：回包 vs 主动上报

**同一条匹配路径，靠 `pending_cmd` 区分语义**：

```mermaid
flowchart TD
    SEND["Server 发命令<br/>sv_bt_add_at_parse_event"] --> SET["pending_cmd = cmd_type<br/>记 start_tick"]
    SET --> WAIT["等待模组响应"]

    WAIT --> RECV["收到 +NAME=xxx"]
    RECV --> J{"pending_cmd<br/>小于 SV_BT_CMD_MAX ?"}

    J -->|是 有等待| A["包装成 CMD_DONE<br/>cmd_type + resp_data + resp_len<br/>清 pending, callback"]
    J -->|否 无等待| B["模组主动上报<br/>只打日志, 不上报事件"]

    A --> DONE(["App 收到命令结果"])
    B --> SKIP(["忽略"])

    OK["收到 OK / ERROR / ERR"] --> C["report_cmd_done rtn_code<br/>无 resp_data"] --> DONE

    style A fill:#C8E6C9
    style B fill:#FFEBEE
    style C fill:#FFF9C4
```

| 场景 | `pending_cmd` | 行为 |
| --- | --- | --- |
| 发命令后收到 `+VER=xxx` | 有效 cmd_type | 上报 `CMD_DONE` + `resp_data` |
| 模组自发 `+HFPSTAT=3,0,0` | `SV_BT_CMD_MAX` | 走事件分支，正常上报 |
| 收到 `OK` | 任意 | 上报 `CMD_DONE`，`rtn_code = 0` |
| 收到 `ERR003` | 任意 | 上报 `CMD_DONE`，`rtn_code = -3` |

---

## 十、超时机制

```mermaid
flowchart TD
    S(["at_parse_check_timeout<br/>在 feed 开头调用"]) --> C1{"pending_cmd<br/>有效 ?"}
    C1 -->|否| RET(["return"])
    C1 -->|是| C2{"timeout_ms 为 0 ?"}
    C2 -->|是 不超时| RET
    C2 -->|否| C3["elapsed = tickdiff 当前与 start_tick"]
    C3 --> C4{"elapsed 大于等于<br/>timeout_ms ?"}
    C4 -->|否| RET
    C4 -->|是| T["rx_reset<br/>report_cmd_done TIMEOUT<br/>清 pending"]
    T --> RET

    OV["sv_bt_add_at_parse_event<br/>前一条还没回"] --> OVJ{"已有 pending ?"}
    OVJ -->|是| OVR["补发 TIMEOUT 给前一条<br/>防止期望被覆盖后无人应答"]
    OVJ -->|否| OVN["直接登记新的"]
    OVR --> OVN

    style T fill:#FFCDD2
    style OVR fill:#FFF9C4
```

**命令超时查表**：Server 层默认表 `s_default_cmd_timeout_map[]`（默认 3000ms，`QUERY_VERSION` / `SET_NAME` 等为 2000ms），经 `sv_server_bluetooth_default_cfg_t.cmd_timeout_map` 下传，App 可传入自定义表覆盖。

> ### ⚠ 已知缺陷 R1（高优先级）
>
> `at_parse_check_timeout()` **只在 `feed()` 内被调用**，而 Server 层是：
>
> ```c
> rx_len = sv_bsp_bluetooth_read(rx_buf, sizeof(rx_buf));
> if (rx_len > 0) {                       /* ← 关键 */
>     sv_bt_at_parse_feed(rx_buf, (sv_uint32_t)rx_len);
> }
> ```
>
> **模组完全无响应时 `feed` 根本不被调用 → 超时判定永不执行 → `pending_cmd` 永久卡死**，后续所有命令都会先收到一条"覆盖 TIMEOUT"。
>
> **修复**：轮询任务内无条件调用 `sv_bt_at_parse_feed(SV_NULL, 0)`，让超时检查每次轮询都能跑到。

---

## 十一、完整时序示例

以 UART 分两次收到 `"+HFPSTAT=3,"` 和 `"0,0" + CRLF` 为例：

```mermaid
sequenceDiagram
    participant U as UART/BSP
    participant T as BT 轮询任务 (5ms)
    participant F as sv_bt_at_parse_feed
    participant B as rx_buf
    participant D as at_parse_line_dispatch
    participant K as s_at_key_table
    participant H as handle_hfpstat
    participant CB as App 回调

    T->>U: sv_bsp_bluetooth_read
    U-->>T: "+HFPSTAT=3," 共 11 字节
    T->>F: feed(data, 11)
    F->>B: memcpy 追加, rx_len = 11
    F->>B: find_crlf 返回 -1
    Note over F,B: 无完整行, 退出<br/>数据留在缓冲区

    T->>U: sv_bsp_bluetooth_read
    U-->>T: "0,0" + CRLF 共 5 字节
    T->>F: feed(data, 5)
    F->>B: memcpy 追加, rx_len = 16
    F->>B: find_crlf 返回 14 (LF 下标)
    F->>F: line_len = 13, line_buf = "+HFPSTAT=3,0,0"
    F->>B: remove_line(14) 前移, rx_len = 0

    F->>D: dispatch(line, 13)
    D->>D: OK? ERROR? ERR? 均否
    D->>D: 首字符是加号, 放行
    D->>K: 线性扫表
    K-->>D: 命中 "+HFPSTAT=", prefix_len = 9
    D->>H: handle_hfpstat("3,0,0", 4)

    H->>H: sscanf 得到 3,0,0 (count=3)
    H->>CB: CONNECT_PHONE (3 >= 3)
    H->>CB: DISCONN_EAR1 (0 < 3)
    H->>CB: DISCONN_EAR2 (0 < 3)
```

---

## 十二、性能分析

### 12.1 关键字匹配的真实开销

| 项 | 数值 |
| --- | --- |
| 表项数 | 58 |
| 每项开销 | `strlen`(约 8B) + `strncmp`(首字符常快速失败) ≈ 30~50 cycles |
| 单行最坏 | 58 × 40 ≈ **2300 cycles ≈ 8~13 µs** @240MHz |
| 实际常见 | 前几项命中，约 1~3 µs |

> 注：`s_at_key_table` 是 `static const`，`strlen` 大概率已被 GCC -O2 **常量折叠**，实际更接近 3~6 µs。

### 12.2 对比基准

| 对比对象 | 数值 | 解析占比 |
| --- | --- | --- |
| UART 收 30 字节 @115200 | 30 × 86.8µs = **2.6 ms** | **0.4%** |
| 5ms 轮询周期可收字节 | 5000 / 86.8 ≈ 57 B ≈ 2~3 行 | **0.4~0.8%** |

**结论**：UART 传输比解析慢**两个数量级**，CPU 99% 时间在等字节。**当前实现完全够用，无需优化。**

### 12.3 真正的开销在哪

| 排名 | 开销点 | 量级 |
| --- | --- | --- |
| 🥇 | **`sscanf`**（运行时解析格式串） | 12~40 µs/次，**单这一项就超过整表匹配** |
| 🥈 | `find_crlf` + `memmove` 的 **O(n²)** | 满 1KB 时累计搬运约 25KB |
| 🥉 | `at_parse_rx_reset()` 的 `memset(1024)` | 每发一条命令一次 |
| 4 | 关键字表线性扫描 | 8~13 µs/行 |

### 12.4 优化方案评估

| 方案 | 收益 | 成本 | 建议 |
| --- | --- | --- | --- |
| **按 `line[1]` 建 26 槽索引** | 58 → 最坏 15（H 桶）／平均 4，约 **4~14 倍** | +30 行，结构不变 | 真要优化时**首选** |
| 表项按命中频率重排 | 常见行 58 → 5 次内 | 挪几行代码 | **零成本，可做** |
| 表项缓存 `prefix_len` | 省 58 次 `strlen` | 改结构体 | 先确认未被编译器折叠 |
| 排序 + 二分 | 看似 6 次 | ⚠ **对前缀匹配是错的** | ❌ 别用 |
| 字符级 Trie / 状态机 | 理论最优 | 破坏表驱动可读性 | ❌ 不值 |

> **二分为何不适用**：字典序下"是 line 前缀的串"与"小于 line 但非前缀的串"会交错。例：`line = "ABD=1"`，表含 `"AB"` 与 `"ABC="`，二分取"最后一个 ≤ line"得 `"ABC="`，判定失败 —— 但 `"AB"` 其实匹配，被漏掉。

---

## 十三、设计要点与风险

### 13.1 已实现的防护

| 项 | 说明 |
| --- | --- |
| 半包拼接 | `rx_buf` 跨 feed 累积，没凑齐 CRLF 不丢数据 |
| 一包多行 | `for(;;)` 循环，一次 feed 解析所有完整行 |
| 首字符闸门 | 非 `+`/`-`/`~` 直接返回，一次 `strncmp` 都不做 |
| 多路耳机兼容 | 从 `line[1]` 起比较，`+`/`-`/`~` 共用表项 |
| 列表结束标记 | `"E"` 统一判定，三种列表复用 |
| 变参兼容 | `sscanf` 返回值当参数个数（`+HFPSTAT` 一拆三路） |
| pending 覆盖保护 | 新命令覆盖旧期望时，给旧命令补发 TIMEOUT |
| 回包/事件分流 | 无 pending 时响应只打日志，不误报事件 |
| 解析失败不崩 | 所有 `sscanf` 均校验返回值，失败只打日志 |
| 32 位 tick 回绕安全 | 用 `sv_os_get_tickdiff()` 有符号差值 |
| 缓冲区溢出保护 | `rx_len + len >= 1024` 时 reset（虽为全丢，但不越界） |

### 13.2 残留风险

| # | 等级 | 风险 | 触发条件 | 缓解 |
| --- | --- | --- | --- | --- |
| **R1** | **高** | **超时永不触发** | 模组完全无响应时 `feed` 不被调用 | 轮询任务内**无条件**调用 `feed(SV_NULL, 0)` |
| R2 | 中 | `resp_data` / `song_name` 悬垂指针 | 回调返回后仍持有这些指针 | 回调内立即消费；头文件加 `@warning` 说明 |
| R3 | 中 | 缓冲区满整包丢弃 | `rx_len + len >= 1024` | 改为丢弃旧数据保留新数据；`feed` 返回错误码 |
| R4 | 中 | `callback` 空指针检查不完整 | `init` 前调用 handler | `report_resp` 及各 handler 内补判空，与 `report_cmd_done` 统一 |
| R5 | 中 | `sscanf` 硬编码宽度与宏脱节 | 字段长度宏修改后 | 用 `SV_BT_AT_FIELD_*_LEN` 宏拼接格式串 |
| R6 | 低 | 关键字表顺序敏感 | 新增前缀是已有前缀的子串 | 长前缀必须排在前面；表头加注释固化约束 |
| R7 | 低 | `s_ctx` 无锁竞争 | `add_event` 与 `feed` 跨线程 | 加临界区，或约定单线程调用 |
| R8 | 低 | `find_crlf` + `memmove` 的 O(n²) | 满缓冲多短行 | 保留 `search_pos` 游标避免重复扫描 |
| R9 | 低 | `count >= 2` / `>= 3` 魔法数字 | — | 宏化为"参数个数"语义 |
| R10 | 低 | `ERR` code 截断为 `sv_int8_t` | code > 127 | 手册为 001~008，暂安全；建议改 `sv_int16_t` |

### 13.3 使用约束

| 约束 | 说明 |
| --- | --- |
| 单线程调用 | `s_ctx` 无锁，`feed` 与 `add_at_parse_event` 应在同一线程 |
| 回调内立即消费数据 | `resp_data` / `lyrics.song_name` 指向栈上 `line_buf`，返回即失效 |
| 回调内禁止阻塞 | 在 BT 轮询任务上下文执行，阻塞会延迟后续所有行解析 |
| `feed` 应无条件周期调用 | 否则 R1 超时失效 |
| 新增关键字注意顺序 | 首个前缀命中即返回，长前缀须在前 |
| 平台条件编译 | SICHE 平台走 BSP 回调路径，不走本库 |

### 13.4 扩展新关键字的标准步骤

1. 在"内部宏定义"区加 `#define SV_BT_AT_PREFIX_XXX "+XXX="`
2. 在 `s_at_key_table[]` 中按功能分区加表项（**注意长前缀优先**）
3. 若需专用解析，写 `at_parse_handle_xxx()` 并在 `at_parse_line_dispatch()` 的 `switch` 中加分支
4. 若仅打日志，令 `event = SV_BT_AT_EVENT_NONE`
