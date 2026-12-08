/**
 * @file sv_cast_screen.h
 * @brief 投屏中间件 — SOL2.0 投屏协议解析层 + 指令响应层 + 下行组包层
 *
 * 分层位置 (自下而上):
 *   链路层 (sv_hal / sv_bsp): BLE 串行传输, 按 cate_id 收发完整帧;
 *   本层   (sv_middleware)  : 做 SOL2.0 投屏协议 —— 解析内层命令包、维护握手
 *                             应答表、按协议规则登记待发应答(指令响应)、把 CMD 59
 *                             数据包的解析结果上交应用; 并负责**下行组包**: 在内层
 *                             命令包前补传输层头(cate_id), 组好的整帧交注入的发送
 *                             函数下沉(本层不碰协议栈);
 *   应用层 (sv_app)         : 链路接入(注入发送/数据/会话回调) + 任务调度(app_bt.c);
 *                             数据组装(攒帧)与 LVGL 上屏(app_bt_nv.c)。
 *
 * 职责边界:
 *   做什么  : 命令号识别、应答组包(内层命令包 + 传输层 cate_id 头)、应答入环
 *             (环形字节流, 按帧保序)与下发时机、CMD 59 包头字段解析、
 *             会话起止事件上报、协议级异常计数;
 *             CMD 70 上报: 缓存应用喂进来的各 type id 最新值, 被触发时拼成 TLV
 *             帧入待发环(入口见 sv_cast_screen_report_write / _flush);
 *   不做什么: 不初始化外设、不创建线程、不碰 LVGL/文件系统、**不自己计时**
 *             (什么时候上报由应用决定, 本层只在被触发时拼帧)、CMD 59 数据段
 *             解析后原样上交(怎么用由应用决定)、不直接操作 BLE 协议栈
 *             (真正发送由注入的 send_fn 完成)。
 *
 * 协议依据: dox/投屏协议/SOL2.0_投屏连接握手时序.html
 *           dox/投屏协议/数据协议流程.md (§10: CMD 70/71 车机↔App 数据通道)
 *           SOL2.0_OTA_18.docx §3.2.11 (CMD 50) / §3.2.22 (CMD 59)
 *
 * 上下文约定 (重要):
 *   - sv_cast_screen_recv(): BLE 协议栈回调上下文。只解析 + 组包拷贝 + 登记待发
 *     应答, 严禁阻塞/耗时操作/操作 LVGL; 入参数据指针仅在本次调用内有效;
 *   - sv_cast_screen_send(): 任务上下文。链路发送是"发消息 + 等协议栈回执"的同步
 *     调用, 严禁在 BLE 回调里调用(等于等自己返回, 会阻塞);
 *   - sv_cast_screen_init()/deinit(): 开机/关机各一次, 不做任何外设初始化。
 *
 * 依赖: 本头文件仅 common_typedefs.h; 实现(.c)另取 common_log.h 与
 *       common_bluetooth.h 的 cate_id 宏(SV_BT_BLE_CATE_DFU);
 *       无 RTOS/LVGL/链路层驱动依赖
 */

#ifndef __SV_CAST_SCREEN_H__
#define __SV_CAST_SCREEN_H__

#include "common_typedefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EXTERN_SV_CAST_SCREEN extern

/* ======================================================================
 * 配置常量 (Configuration Macros)
 * ====================================================================== */

/** @brief 传输层头长度(字节): 仅 cate_id 1 字节
 *  @note 组包顺序(本层产出): [cate_id 1B][内层命令包: cmd 2B + len 2B + 负载];
 *        flag / serialLen 两字节由 SDK 串行传输服务拼装, 不在本层 */
#define SV_CAST_SCREEN_TP_HDR_LEN     1U

/** @brief 单帧下行(内层命令包)最大长度(字节)
 *  @note 取 205 = 传输层头 1B + 内层包 4B + CMD 70 负载上限 200B(§10.4);
 *        本值同时受"待发环记录用 1 字节存帧长"约束: **帧长必须 < 0xFF**,
 *        205 满足; 若日后把 APP_DATA_MAX 调大, 必须同步把
 *        SV_CAST_TX_REC_PREFIX_LEN 改成 2 字节, 否则帧长被截断、环记录错位 */
#define SV_CAST_SCREEN_PKT_MAX        205U

/** @brief CMD 70/71 的内层负载(payload)上限(字节)
 *  @note 依据 dox/投屏协议/数据协议流程.md §10.4: 本通道双向单包
 *        (不依赖传输层分片), 内层 length ≤ 200 Byte;
 *        该 200B 是 **V0.8 帧总长**(见下方 V08 段), 不是裸 TLV 长度;
 *        超限由本层拆成多帧 70 */
#define SV_CAST_SCREEN_APP_DATA_MAX   200U

/* ======================================================================
 * CMD 70 / 71 的 payload: 完整 V0.8 帧 (《数据协议流程》§10.2, 2026-10 协议更新)
 *   55 AA | 01 | MsgSN | 控制段 | 长度段(2B BE) | 命令 id(2B BE) | data | crc16(2B BE)
 *   · 长度段 = data 长度 + 命令 id 2B + crc16 2B = data + 4; 整帧 = 长度段 + 7
 *   · crc16  = CRC-16/CCITT-FALSE (init 0xFFFF / poly 0x1021 / 不反射 / 无异或),
 *              校验范围 = 版本段 ~ data 末字节 (不含 55 AA、不含 crc16 自身)
 *   · 多字节字段(长度段 / 命令 id / crc16)一律 **大端**, 与内层 cmd/len 的小端相反
 *   · data 段内容: 命令 0x0002/0x0003 = TLV; 0x000A = 16B 定长认证码(非 TLV)
 * ====================================================================== */

/** @brief V0.8 帧固定开销(不含 data): 包头2 + 版本1 + MsgSN1 + 控制段1 +
 *         长度段2 + 命令 id2 + crc16 2 */
#define SV_CAST_V08_OVERHEAD          11U

/** @brief V0.8 帧内 data 段的起始偏移 (55AA + 版本 + MsgSN + 控制段 + 长度段 + 命令id) */
#define SV_CAST_V08_DATA_OFF          9U

/** @brief V0.8 帧 data 段长度上限: §10.4 给的 187 (帧总长 ≤ 200) */
#define SV_CAST_V08_DATA_MAX          187U

/** @brief V0.8 帧最大总长(字节) */
#define SV_CAST_V08_FRAME_MAX         (SV_CAST_V08_OVERHEAD + SV_CAST_V08_DATA_MAX)

/** @brief V0.8 帧: 协议格式版本 */
#define SV_CAST_V08_VER               0x01U

/** @brief V0.8 控制段: 需应答位(bit7) 置 0 */
#define SV_CAST_V08_CTRL_NO_RSP       0x00U

/** @brief V0.8 控制段: 需应答位(bit7) 置 1 —— App 下发帧 / 71 应答帧 */
#define SV_CAST_V08_CTRL_RSP          0x80U

/** @brief 车机上报帧(命令 0x0002)实际使用的控制段 = 0x00
 *  @note 取值依据(2026-10 与 App 侧对齐口径):
 *        §10.2 规则 4「车机→App 上报置 0」; App 侧解析文档标注
 *        「0x00 = 上报 / 0x80 = 下发(需应答)」。上报不需应答, 故 bit7 = 0。
 *        §10.8 例 1 的实发字节 `80` 与该规则矛盾, 判定为文档样例笔误, 不采纳。
 *  @note 若现场发现 App 按样例校验 bit7 = 1, 只改本宏为 SV_CAST_V08_CTRL_RSP,
 *        其余代码无需变动 */
#define SV_CAST_V08_CTRL_REPORT       SV_CAST_V08_CTRL_NO_RSP

/** @brief V0.8 命令 id: 变量事件报告 (车机 → App 周期上报, data = TLV) */
#define SV_CAST_V08_CMD_VAR_REPORT    0x0002U

/** @brief V0.8 命令 id: 变量写 (App → 车机 控制下发, data = TLV) */
#define SV_CAST_V08_CMD_VAR_WRITE     0x0003U

/** @brief V0.8 命令 id: 认证 (App → 车机 data = 16B 认证码; 应答 data = 1B 结果) */
#define SV_CAST_V08_CMD_AUTH          0x000AU

/** @brief 71 应答帧的 data 长度: 1 Byte 结果 (§10.2 规则 12) */
#define SV_CAST_V08_ACK_DATA_LEN      1U

/** @brief 上报值表项数上限 (V0.8 §3.1 三组合计 43 项, 取 64 留余量) */
#define SV_CAST_SCREEN_REPORT_MAX     64U

/** @brief 单个上报值的长度上限(字节) = 值表每项的值缓冲容量
 *  @note 必须 >= 本层定长表里的最大长度(当前最长 6B: 0xFB 厂商标识), 取 8 留余量;
 *        变长项(0xFC 软件版本 / 0xFD 硬件版本)不在定长表内, 首版不支持 */
#define SV_CAST_SCREEN_REPORT_VAL_MAX 8U

/** @brief 待发应答环形字节缓冲容量(字节, 静态)
 *  @note tx_ring 是**唯一的发送缓冲**(环形字节流): 组包后直接压进环, 由任务侧
 *        按整帧直接从环内连续字节下发, 无中间缓冲、无相互覆盖;
 *        环空间不足时丢弃**最新**帧并计 tx_full_drop
 *  @note 单帧记录 = [帧长 1B][帧体 ≤ 传输层头 + PKT_MAX], 故容量必须大于一帧
 *        记录; 取 1024B 是为了吸收一个轮询周期内的应答突发
 *        (CMD 50 应答记录约 14B, 可容纳数十条; CMD 70 上报帧记录最大约 262B,
 *         仍可容纳 3 条) */
#define SV_CAST_SCREEN_TX_RING_SIZE   1024

/** @brief CMD 59 包头[10] 分片类型 (与手机端 Type 字段一致)
 *  @note 只管"一帧怎么分片", 与帧内容类型(JPEG/导航)无关 */
#define SV_CAST_PKT_WHOLE             0U    /* 整包(一包即一帧)     */
#define SV_CAST_PKT_FIRST             1U    /* 首包                 */
#define SV_CAST_PKT_MIDDLE            2U    /* 中间包               */
#define SV_CAST_PKT_ENDING            3U    /* 尾包                 */

/** @brief CMD 50 (数据应答) 的 Result 取值: 由数据回调返回, 本层据此组应答 */
#define SV_CAST_RESULT_OK             0U    /* 正常                         */
#define SV_CAST_RESULT_LOST           13U   /* 漏包: New index 给出重传起点 */
#define SV_CAST_RESULT_ERR            15U   /* 校验/解析错误                */

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief 投屏中间件错误码 (范围: -400 ~ -499)
 * @note 状态类接口统一返回本枚举, 调用方用 == SV_CAST_OK 判定成功
 */
typedef enum {
    SV_CAST_OK                   = 1,       /* 操作成功                        */
    SV_CAST_ERROR                = -400,    /* 通用错误(含"无待发应答")        */
    SV_CAST_ERROR_PARAM          = -401,    /* 参数错误(空指针/长度非法)       */
    SV_CAST_ERROR_NOT_INIT       = -402,    /* 未初始化(未 init 或已 deinit)   */
    SV_CAST_ERROR_SEND_FAILED    = -403,    /* 应答下发失败(注入方返回失败)    */
    SV_CAST_ERROR_NOT_SUPPORT    = -404     /* 功能未支持(预留)                */
} sv_cast_screen_err_t;

/** @brief 会话事件 (协议层识别出的投屏会话起止, 供应用复位数据/收起画面) */
typedef enum {
    SV_CAST_EVT_SESSION_START = 0,          /* 收到 CMD 43 文件初始化请求: 会话开始 */
    SV_CAST_EVT_SESSION_END   = 1,          /* 收到 CMD 53 总体结束请求  : 会话结束 */
    SV_CAST_EVT_FILE_END      = 2           /* 收到 CMD 51 文件结束请求  : 文件收全
                                               (投屏/OTA 共用; 53 才是整个会话结束) */
} sv_cast_screen_evt_t;

/**
 * @brief CMD 59 连续数据包的解析结果 (本层解析后交给数据回调)
 * @note 字段偏移: 内层包 = [cmd 2B][len 2B][12B 包头][本包数据];
 *       12B 包头 = length(4) | index(4) | data_len(2) | Type(1) | Reserved(1)
 * @note data/data_bytes 指向入参缓冲的数据段, 仅在本次 recv 调用内有效:
 *       应用须在回调内消费完或自行拷贝
 */
typedef struct {
    sv_uint32_t       total_len;        /* 包头[0..3] 原始文件总长(字节)           */
    sv_uint32_t       index;            /* 包头[4..7] 拆分计数, 从 1 开始          */
    sv_uint16_t       hdr_data_len;     /* 包头[8..9] 本包数据长度字段             */
    sv_uint8_t        pkt_type;         /* 包头[10]   分片类型 (SV_CAST_PKT_*)     */
    sv_uint8_t        need_rsp;         /* 包头[11].bit0 回复位: 1 = 本包要回 50   */
    sv_uint8_t        err_new_pkt;      /* 包头[11].bit1 出错新包标志(手机侧置位)  */
    sv_uint16_t       data_bytes;       /* 本包数据段实际字节数(按实收裁剪, 权威值) */
    const sv_uint8_t *data;             /* 本包数据段首地址(12B 包头之后)          */
} sv_cast_screen_pkt_t;

/**
 * @brief 下行发送回调: 由应用注入, 把本层组好的完整下行帧下沉到投屏链路
 * @param[in] frame 完整下行帧首地址: [cate_id 1B][内层命令包]; cate_id 已由本层补齐
 * @param[in] len   完整帧长度(字节, 2 ~ SV_CAST_SCREEN_PKT_MAX + SV_CAST_SCREEN_TP_HDR_LEN)
 * @return SV_CAST_OK:已交给链路; 负值:失败(注入方可直接返回链路错误码, 本层只记录)
 * @note 组包(补 cate_id)已在本层完成 —— 注入方只做"转发 + 错误码映射", 不再组包;
 *       该帧就是本层环形缓冲内的连续字节, 无需拷贝, 仅在本次调用内有效
 * @note 由 sv_cast_screen_send() 在任务上下文调用, 注入方内部可阻塞等待发送完成
 */
typedef sv_int32_t (*sv_cast_screen_send_fn_t)(const sv_uint8_t *frame, sv_uint16_t len);

/**
 * @brief 数据回调: CMD 59 数据包解析完成后由本层上交应用(组帧/落盘/上屏缓冲)
 * @param[in]  pkt           解析结果(字段含义见 sv_cast_screen_pkt_t; 仅本次调用内有效)
 * @param[out] out_new_index 漏包重传起点下标(仅返回 SV_CAST_RESULT_LOST 时有效; 可为 SV_NULL)
 * @return CMD 50 的 Result: SV_CAST_RESULT_OK / SV_CAST_RESULT_LOST / SV_CAST_RESULT_ERR
 * @note 在 recv 上下文(= BLE 协议栈回调)执行: 只允许解析/拷贝/轻量日志,
 *       禁止阻塞与操作 LVGL
 * @note 本层据"返回值 + 本包回复位 + 分片类型"决定是否回 CMD 50, 应用不必关心应答时机
 * @note 传 SV_NULL 表示应用不消费数据: 本层仍按回复位/帧尾规则回 CMD 50
 */
typedef sv_uint8_t (*sv_cast_screen_data_fn_t)(const sv_cast_screen_pkt_t *pkt,
                                               sv_uint32_t *out_new_index);

/**
 * @brief 会话事件回调: 由本层在收到会话起止命令时上报
 * @param[in] evt 会话事件 (SV_CAST_EVT_*)
 * @note 在 recv 上下文执行: 禁止阻塞/操作 LVGL; 需碰显示时只置标志位, 由显示线程处理
 */
typedef void (*sv_cast_screen_event_fn_t)(sv_cast_screen_evt_t evt);

/**
 * @brief 应用数据回调: 收到 CMD 70(App → 车机)并解析出 V0.8 帧后, 把命令 id
 *        与 data 段上交(§10.2)
 * @param[in] cmd_id 命令 id (大端解出): 0x0003 变量写 / 0x000A 认证 …
 * @param[in] data   data 段首地址(0x0002/0x0003 为 TLV; 0x000A 为 16B 认证码)
 * @param[in] len    data 段长度(字节, 已按帧内长度段裁剪; 0 = 空 data)
 * @return CMD 71 应答帧的 data(1 Byte 结果): >= 0 → 回 71, 该值即结果
 *         (0 = 成功, 1 = 认证码错, 2 = 长度错 …);
 *         < 0 → **本帧不回 71**(未知命令/方向不符等按协议静默丢弃, §10.6 规则 4)
 * @note 在 recv 上下文(= BLE 协议栈回调)执行: 只允许解析 + 置标志,
 *       禁止阻塞、禁止操作 LVGL; 实际动作交给任务/显示线程
 * @note 本层只做 V0.8 帧的拆解与应答组帧, 不解释 data 内容(不通晓业务 type id);
 *       遍历与分发由应用完成, 方向约定与已知 type id 见《数据协议流程》§10.3
 * @note 传 SV_NULL = 应用不消费下发数据(本层仍按 §10.5 回 71, 结果 = 0)
 */
typedef sv_int16_t (*sv_cast_screen_ctl_data_fn_t)(sv_uint16_t cmd_id,
                                                   const sv_uint8_t *data,
                                                   sv_uint16_t len);

/**
 * @brief 文件开始回调: 收到 CMD 47 时上交应用, 由应用决定是否接管该文件
 * @param[in] file_type   47[0..1]  文件类型: 1 = 投屏资源, **3 = OTA_BIN**
 * @param[in] file_index  47[2..3]  文件序号(单文件 = 0)
 * @param[in] file_length 47[4..7]  文件总长(OTA: 镜像1 = 128B 头 + 数据区)
 * @param[in] pkt_count   47[8..11] 分包数(OTA: ceil(file_length / 548))
 * @param[in] already_len 47[12..15]断点续传已发字节数(全新 = 0)
 * @return CMD 48 的 result: 0 = 允许开始; 非 0 = 拒收(原值回给手机)
 * @note 在 recv 上下文执行: 只允许开文件/复位状态, 禁止阻塞与耗时操作
 * @note 未注入本回调时按 0(成功) 应答, 与原行为一致
 * @note OTA 与投屏复用同一套 40~53 会话, 靠 file_type 分流: 3 → OTA, 其它 → 投屏
 */
typedef sv_uint16_t (*sv_cast_screen_file_fn_t)(sv_uint8_t file_type,
                                                sv_uint32_t file_index,
                                                sv_uint32_t file_length,
                                                sv_uint32_t pkt_count,
                                                sv_uint32_t already_len);

/** @brief 投屏中间件初始化配置 (应用注入链路发送与数据消费回调) */
typedef struct {
    sv_cast_screen_send_fn_t     send_fn;      /* 实际链路发送回调, 不可为 SV_NULL */
    sv_cast_screen_data_fn_t     data_fn;      /* 数据回调, SV_NULL = 不消费数据   */
    sv_cast_screen_event_fn_t    event_fn;     /* 会话事件回调, SV_NULL = 不上报   */
    sv_cast_screen_ctl_data_fn_t ctl_data_fn;  /* CMD 70 下发回调(命令 id+data),
                                                  SV_NULL = 不消费下发数据        */
    sv_cast_screen_file_fn_t     file_fn;      /* CMD 47 文件开始回调,
                                                  SV_NULL = 一律按成功应答        */
} sv_cast_screen_init_cfg_t;

/**
 * @brief 投屏中间件运行上下文 (只读快照, 供诊断/统计)
 * @note 待发应答为**环形字节流**(tx_ring): 生产者只有 recv(BLE 协议栈回调),
 *       消费者只有 send(任务上下文), 单生产者/单消费者, 靠 volatile 读写下标
 *       交接(先把整条记录写完, 再推进 tx_head), 不引入 RTOS 锁
 * @note 环空间不足时丢弃**最新**帧并累加 tx_full_drop: 保留已入环的旧应答
 *       (那才是手机正在等的), 丢新帧由手机侧超时重发兜底
 * @note tx_ring 是唯一的发送缓冲: 生产者组包后直接写入, 消费者直接从环内
 *       连续字节下发, 两侧都不需要额外的中转缓冲
 */
typedef struct {
    sv_cast_screen_send_fn_t     send_fn;     /* 已注入的下行发送回调             */
    sv_cast_screen_data_fn_t     data_fn;     /* 已注入的数据回调(可空)           */
    sv_cast_screen_event_fn_t    event_fn;    /* 已注入的会话事件回调(可空)       */
    sv_cast_screen_ctl_data_fn_t ctl_data_fn; /* 已注入的 CMD 70 下发回调(可空)   */
    sv_cast_screen_file_fn_t     file_fn;     /* 已注入的 CMD 47 回调(可空)       */
    sv_uint8_t                inited;       /* 初始化标志 (0 = 未初始化)         */
    sv_uint8_t                tx_sn;        /* 下行 V0.8 帧的 MsgSN (1~254, 254 后回绕到 1) */
    volatile sv_uint16_t      tx_head;      /* 生产者写位置(下一字节写入处)       */
    volatile sv_uint16_t      tx_tail;      /* 消费者读位置(下一字节读出位置)     */
    sv_uint8_t                tx_ring[SV_CAST_SCREEN_TX_RING_SIZE];   /* 唯一发送缓冲(环形字节流) */
    sv_uint32_t               rx_cnt;       /* 累计收到的命令包数                */
    sv_uint32_t               tx_cnt;       /* 累计下发的应答数                  */
    sv_uint32_t               tx_full_drop; /* 环空间不足丢弃的帧数(0 = 从未丢)   */
    sv_uint32_t               tx_fail;      /* 组包失败/发送失败的帧数            */
    sv_uint32_t               rx_drop;      /* 累计丢弃的非法/异常命令包数        */
    sv_uint32_t               evt_cnt;      /* 累计上送的会话事件数              */
    sv_uint32_t               app_tx;       /* 累计下发的 CMD 70 上报帧数          */
    sv_uint32_t               app_rx;       /* 累计收到的 CMD 70 帧数(>0 = App 用
                                               过该通道; 仅诊断, 不参与任何门禁)    */
} sv_cast_screen_ctx_t;

/* ======================================================================
 * 对外接口 (External Functions)
 * ====================================================================== */

/**
 * @brief 初始化投屏中间件 (登记链路发送与数据消费回调)
 * @param[in] cfg 初始化配置 (不可为 SV_NULL; send_fn 必填)
 * @return SV_CAST_OK:成功; SV_CAST_ERROR_PARAM:参数非法
 * @note 幂等: 重复调用按最新配置覆盖登记, 并清空运行态(统计归零)
 * @note 前置条件: 链路(BLE 数据通道)由应用/BSP 负责拉起; 本层不初始化外设、不创建线程
 */
EXTERN_SV_CAST_SCREEN sv_cast_screen_err_t sv_cast_screen_init(
    const sv_cast_screen_init_cfg_t *cfg);

/**
 * @brief 反初始化 (注销回调, 清空运行态与统计)
 * @return SV_CAST_OK:成功(未初始化时同样返回成功, 幂等)
 */
EXTERN_SV_CAST_SCREEN sv_cast_screen_err_t sv_cast_screen_deinit(void);

/**
 * @brief 复位协议运行态 (断连 / 重新投屏时调用)
 * @return SV_CAST_OK:成功; SV_CAST_ERROR_NOT_INIT:未初始化
 * @note 清空环形字节流(丢弃环内未下发的应答: 旧会话的应答对不上新会话的请求),
 *       保留回调登记与累计统计
 */
EXTERN_SV_CAST_SCREEN sv_cast_screen_err_t sv_cast_screen_reset(void);

/**
 * @brief 设置 44 应答里的断点续传字段（协议 08 §4.2.1）
 *
 * @param[in] state 0 = 无未完成传输（App 从头传）；1 = 有（App 应按 index 续传）
 * @param[in] index 下一个期望的 59 index（从 1 开始）；state=0 时忽略
 *
 * @note 由 OTA 应用层在**断链**时推 1、**开新会话(47)**时推 0；
 *       不要在收到 43 时设置 —— 44 由握手查表自动回复，早于 SESSION_START 事件
 * @note 只改 44 的应答内容，投屏路径不读这两个字段，互不影响
 */
EXTERN_SV_CAST_SCREEN void sv_cast_screen_set_resume_info(sv_uint8_t state, sv_uint32_t index);

/**
 * @brief 更新一个上报项的值 (只写本层缓存, 不发送)
 * @param[in] type_id 上报 type id (§10.3 车机→App 区间)
 * @param[in] data    数据值首地址(多字节按 V0.8 大端), 不可为 SV_NULL;
 *                    长度**由 type_id 查本层定长表决定**, 调用者不必传
 * @return SV_CAST_OK:已更新; SV_CAST_ERROR_PARAM:参数非法 / 该 type id 不在
 *         定长表内(未登记, 或为变长项 0xFC 软件版本 / 0xFD 硬件版本);
 *         SV_CAST_ERROR_NOT_INIT:未初始化; SV_CAST_ERROR:值表已满
 * @note **什么时候上报由应用决定**(本层不自己计时): 应用按自己的节拍调本接口写好
 *       本周期各项, 再调一次 sv_cast_screen_report_flush() 触发拼帧
 * @note data 指向的缓冲必须**至少有该 type id 对应的字节数**(见本层定长表):
 *       给 1B 的 id 传 4B 变量会多发字节, 给 4B 的 id 传 1B 变量会越界读 ——
 *       调用点务必按 id 的长度传对变量类型
 * @note 同一 type id 重复更新 = 覆盖为最新值(同一帧内该 id 只发一次, §10.2 规则 4)
 * @note 车型不适用项按 V0.8 §3.3 传**无效值**(1B 0xFF / 2B 0xFFFF / 4B 0xFFFFFFFF),
 *       不要用 0 代替
 * @note 上下文: 任务(与 sv_cast_screen_send 同一侧), 不可在 BLE 回调里调用
 */
EXTERN_SV_CAST_SCREEN sv_cast_screen_err_t sv_cast_screen_report_write(
    sv_uint8_t type_id, const void *data);

/**
 * @brief 触发一次上报: 把本批已更新的项拼成 CMD 70 帧压入待发环
 * @return SV_CAST_OK:已入环(≥1 帧); SV_CAST_ERROR:本批无更新项(正常情形);
 *         SV_CAST_ERROR_NOT_INIT:未初始化
 * @note 产出 = **一帧完整 V0.8 帧**装进 CMD 70 的 payload(§10.2):
 *       55 AA | 01 | MsgSN | 控制段 | 长度段 | 命令 id(0x0002) | data(TLV) | crc16
 *       其中 data 段 = 每项 [type id 1B][数据长度 1B][数据值 N B] 依次拼接;
 *       同一次触发内更新的项拼在同一个 data 段, 超过 187B 时自动拆成多帧 70
 * @note 入环后由 sv_cast_screen_send() 在任务上下文送出蓝牙 —— 本层不直接发
 * @note 帧入环后即清本批标记: 下次触发只发这之后新更新的项
 * @note 通道可用条件与《数据协议流程》§10.3 / §10.6 规则 3 一致: **BLE 链路连通
 *       (MTU 协商完成) 即可上报**, 不等 App 先发 CMD 70
 * @note 上下文: 任务, 不可在 BLE 回调里调用
 */
EXTERN_SV_CAST_SCREEN sv_cast_screen_err_t sv_cast_screen_report_flush(void);

/**
 * @brief 丢弃本批尚未上报的项(只清 dirty 标记, 不动值表内容与待发环)
 * @return SV_CAST_OK / SV_CAST_ERROR_NOT_INIT
 * @note 用途: 车锁上锁后要求"车辆数据一律不再上报", 但值表里可能还残留着
 *       上一次 report_write() 写入、尚未 flush 的项(dirty=1)。若不清掉,
 *       紧接着的 0x70 锁状态帧在 flush 时会把它们**一起带出去**, 绕过门控。
 * @note 与 sv_cast_screen_reset() 的区别: 后者还会清空 tx_ring(连 71 应答
 *       都会丢), 本接口只清 dirty, 是"少发"而不是"中断会话"
 * @note 上下文: 任务, 与 report_write / report_flush 同一侧
 */
EXTERN_SV_CAST_SCREEN sv_cast_screen_err_t sv_cast_screen_report_clear(void);

/**
 * @brief 主动发一帧 CMD 70 (应用自定义业务载荷, 如 OTA_RESULT)
 * @param[in] cmd_id   V0.8 帧的命令 id (大端写入)
 * @param[in] data     data 段首地址(可为 SV_NULL, 此时 len 必须为 0)
 * @param[in] len      data 段长度(字节), 上限 SV_CAST_V08_DATA_MAX(187)
 * @param[in] need_rsp 控制段需应答位: 1 = 置 0x80(要求 App 回 71), 0 = 上报
 * @return SV_CAST_OK:已入待发环; SV_CAST_ERROR_PARAM:参数非法/超长;
 *         SV_CAST_ERROR_NOT_INIT:未初始化; SV_CAST_ERROR:环满组包失败
 * @note 与 sv_cast_screen_report_flush 共用同一条 tx_ring 与同一个 send_fn:
 *       本接口只把**已拼好的 data 段**套上 V0.8 帧入环, 不做 TLV 封装
 * @note 上下文: 任务 —— 与 sv_cast_screen_send 同一侧, 严禁在 recv 回调里调用
 *       (环是单生产者结构: recv 已在生产, 另起一侧写会破坏记录完整性)
 * @note 典型用法: OTA 刷写完成后发 OTA_RESULT(JSON), need_rsp = 1
 */
EXTERN_SV_CAST_SCREEN sv_cast_screen_err_t sv_cast_screen_app_data_send(
    sv_uint16_t cmd_id, const sv_uint8_t *data, sv_uint16_t len, sv_uint8_t need_rsp);

/**
 * @brief 主动发一帧 CMD 71 (APP_DATA_ACK), 负载由调用方给定
 * @param[in] data 应答负载(JSON 或二进制), 可为 SV_NULL(此时 len 必须为 0)
 * @param[in] len  负载长度(字节)
 * @return SV_CAST_OK:已入待发环; 其它见 sv_cast_screen_err_t
 * @note 用途: 协议 08 §6.2 要求 OTA_META 的 71 应答体是
 *       `{"cmd":"OTA_META","result":0}`, 而中间件默认只回 1 字节 result,
 *       所以由应用层自己组 JSON 并调本接口发出
 * @note 调用方需让 ctl_data_fn 返回负值, 否则中间件还会再补一帧 1 字节的 71
 * @note 上下文: 与 cast_queue_reply 相同(收流任务/recv 回调内均可)
 */
EXTERN_SV_CAST_SCREEN sv_cast_screen_err_t sv_cast_screen_app_ack_send(
    const sv_uint8_t *data, sv_uint16_t len);

/**
 * @brief 数据接收: 处理一帧来自投屏链路的完整数据 (放 BLE 数据回调)
 * @param[in] data 内层命令包首地址(传输层头已由链路层剥离), 仅本次调用内有效
 * @param[in] len  内层命令包长度(字节)
 * @return SV_CAST_OK:已解析并按需登记应答; SV_CAST_ERROR_PARAM:非法包已丢弃;
 *         SV_CAST_ERROR_NOT_INIT:未初始化(未处理)
 * @note 上下文: BLE 协议栈回调 —— 禁止阻塞/耗时操作/操作 LVGL
 * @note 待发应答在此登记, 由 sv_cast_screen_send() 在任务上下文下发
 * @note CMD 70(App 下发) 也在此处理: payload 按 **完整 V0.8 帧**拆解(校验
 *       包头/版本/长度/crc16), 再把 命令 id + data 段交 ctl_data_fn(内容分发在
 *       应用层), 并按该回调返回的结果组 71 应答帧(命令 id 同请求, data = 1B);
 *       非法帧/未知命令静默丢弃, 不回 71(§10.2 规则 1~3 / §10.6 规则 4);
 *       本层上报不以收到它为条件 —— BLE 连通即按应用节拍发
 */
EXTERN_SV_CAST_SCREEN sv_cast_screen_err_t sv_cast_screen_recv(
    const sv_uint8_t *data, sv_uint32_t len);

/**
 * @brief 下发待发帧 (放任务上下文周期调用, 按帧逐条发完)
 * @return SV_CAST_OK:本轮已下发 ≥1 帧; SV_CAST_ERROR:环内无待发(正常空闲);
 *         SV_CAST_ERROR_NOT_INIT:未初始化
 * @note 环内帧有两个来源: 收到的请求所对应的应答(recv 内登记)、以及 CMD 70 上报帧
 *       (应用 report_write + report_flush 登记) —— 两者共用同一条环与同一个
 *       send_fn, 本函数是全部下行数据的唯一出口
 * @note 本层不自己计时: 上报什么时候发由应用决定(见 sv_cast_screen_report_flush),
 *       本函数只负责把已入环的帧送出去
 * @note 下发的是**整帧**: 传输层头(cate_id)已由本层组进环内记录, send_fn 收到的
 *       即可直接下沉的完整下行帧(不再由注入方补头)
 * @note 发送**只读 tx_ring**: 按入环顺序从环内连续字节整帧下发(无中转拷贝);
 *       发送完才释放该记录(发送期间生产者写不到它), 某帧下发失败则该帧丢弃并
 *       **停止本轮**(剩余帧留到下一轮), 避免链路异常时反复长时间阻塞任务
 * @note 上下文: 任务 —— 链路发送是同步等待协议栈回执的调用, 严禁在 BLE 回调中调用
 * @note 并发假设: recv 是环的唯一生产者, send 是唯一消费者; 环写满时丢弃最新帧
 *       (计 tx_full_drop), 不覆盖环内旧应答
 */
EXTERN_SV_CAST_SCREEN sv_cast_screen_err_t sv_cast_screen_send(void);

/**
 * @brief 获取运行上下文只读快照 (诊断/统计)
 * @return 上下文常量指针(未初始化时为全 0 结构); 调用方禁止写入
 */
EXTERN_SV_CAST_SCREEN const sv_cast_screen_ctx_t *sv_cast_screen_get_ctx(void);

#ifdef __cplusplus
}
#endif

#endif /* __SV_CAST_SCREEN_H__ */
