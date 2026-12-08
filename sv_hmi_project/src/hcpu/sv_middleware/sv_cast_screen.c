/**
 * @file sv_cast_screen.c
 * @brief 投屏中间件实现 — SOL2.0 协议解析层 + 指令响应层 + 下行组包层
 * @note 分层位置 / 上下文约定 / 协议依据 见 sv_cast_screen.h
 * @note 下行组包在本层完成: 传输层头(cate_id) + 内层命令包;
 *       组好的整帧交注入的 send_fn 下沉, 应用层只做"转发 + 错误码映射", 不再组包
 * @note 下行节奏: tx_ring 是**唯一的发送缓冲** —— 应答组包后直接压入环形字节流
 *       (记录 = [帧长 1B][帧体]), 由任务上下文从环内连续字节整帧直接下发(无中转拷贝);
 *       环空间不足丢最新帧(计 tx_full_drop), 不覆盖旧应答
 * @note 内层包覆盖范围: 协议 ② 握手阶段(40→41 / 43→44 / 45→46 / 47→48 / 51→52 /
 *       53→54 / 56→57)、③④⑤⑥ 数据循环(59/50)、链路检查(35/36/58)、组包错误(60)、
 *       模式切换(61)、中止(55): 未实现具体语义的命令只登记入口并标 TODO
 */

/* ======================================================================
 * 包含头文件
 * ====================================================================== */
#include "sv_cast_screen.h"
#include "common_log.h"
#include "common_bluetooth.h"   /* SV_BT_BLE_CATE_DFU: 下行传输层 cate_id(单一出处) */
#include <string.h>             /* memcpy / memset */

/* ======================================================================
 * 运行期日志开关
 * ====================================================================== */

/** @brief 逐包日志开关 (0 = 关闭, 1 = 打开)
 *  @note 每收一个 CMD 59 包会打 2 行(收到/回 50), 115200 波特率下约 12~15ms;
 *        printf 是阻塞的且发生在登记应答之前, 会直接抬高 50 应答的往返时间,
 *        实测把投屏帧率压到 8fps 左右 —— 抓帧率/性能时务必保持 0
 *  @note 排查协议(分包序号/长度/应答位)时临时改 1 即可 */
#define SV_CAST_LOG_PER_PKT          0

/** @brief 47 帧首次到达时 dump 的最大字节数 (联调用, 超出不打印)
 *  @note 只打印一次; 用于核对 App 侧字段布局与字节序 */
#define SV_CAST_LOG_DUMP_MAX         32U

/* ======================================================================
 * 私有宏定义: SOL2.0 内层命令包与 CMD 59 包头 (协议常量)
 * ====================================================================== */

/** @brief 内层命令包头: [cmd 2B 小端][len 2B 小端] */
#define SV_CAST_HDR_LEN              4U
/** @brief CMD 59 包头长度 (紧接内层包头之后): 12B */
#define SV_CAST_PKT_HDR_LEN          12U
/** @brief CMD 59 包头字段偏移 (小端) */
#define SV_CAST_PKT_OFF_LEN          0U    /* u32 原始文件总长(不含本 12B 头) */
#define SV_CAST_PKT_OFF_INDEX        4U    /* u32 拆分计数, 从 1 开始        */
#define SV_CAST_PKT_OFF_DLEN         8U    /* u16 本包数据长度               */
#define SV_CAST_PKT_OFF_TYPE         10U   /* u8  分片类型                   */
#define SV_CAST_PKT_OFF_RSV          11U   /* u8  Reserved 位域              */
/** @brief CMD 59 包头 Reserved 位域 (与手机 SDK makeReservedFlag(needRsp, flag) 对应) */
#define SV_CAST_RSV_NEED_RSP         0x01U /* bit0: 回复位(1 = 本包要回 CMD 50) */
#define SV_CAST_RSV_ERR_NEW_PKT      0x02U /* bit1: 出错新包标志(手机侧置位)    */

/* ======================================================================
 * 私有宏定义: CMD 70/71 应用数据通道 (dox/投屏协议/数据协议流程.md §10)
 * ====================================================================== */

/** @brief TLV 序列每项的头部: [type id 1B][数据长度 1B] (§10.2) */
#define SV_CAST_TLV_HDR_LEN          2U

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/** @brief SOL2.0 命令号 (十进制, 与协议文档一致) */
typedef enum {
    SV_CAST_CMD_LINK_CHK_REQ   = 35,   /* 链路检查请求   车机→手机 */
    SV_CAST_CMD_LINK_CHK_RSP   = 36,   /* 链路检查应答   手机→车机 (建议收到35后等3s再回) */
    SV_CAST_CMD_VER_REQ        = 40,   /* 版本请求       手机→车机 */
    SV_CAST_CMD_VER_RSP        = 41,   /* 版本应答       车机→手机 */
    SV_CAST_CMD_REBOOT_REQ     = 42,   /* 重启指令       手机→车机 */
    SV_CAST_CMD_FILE_INIT_REQ  = 43,   /* 文件初始化请求 手机→车机 */
    SV_CAST_CMD_FILE_INIT_RSP  = 44,   /* 初始化应答     车机→手机 */
    SV_CAST_CMD_INIT_DONE_REQ  = 45,   /* 初始化完成请求 手机→车机 */
    SV_CAST_CMD_INIT_DONE_RSP  = 46,   /* 初始化完成应答 车机→手机 */
    SV_CAST_CMD_FILE_START_REQ = 47,   /* 文件开始请求   手机→车机 */
    SV_CAST_CMD_FILE_START_RSP = 48,   /* 文件开始应答   车机→手机 */
    SV_CAST_CMD_DATA_RSP       = 50,   /* 数据应答       车机→手机 */
    SV_CAST_CMD_FILE_END_REQ   = 51,   /* 文件结束请求   手机→车机 */
    SV_CAST_CMD_FILE_END_RSP   = 52,   /* 文件结束应答   车机→手机 */
    SV_CAST_CMD_TOTAL_END_REQ  = 53,   /* 总体结束请求   手机→车机 */
    SV_CAST_CMD_TOTAL_END_RSP  = 54,   /* 总体结束应答   车机→手机 */
    SV_CAST_CMD_ABORT          = 55,   /* 中止           车机→手机 (App 停止发送且不回复) */
    SV_CAST_CMD_CANCEL_REQ     = 56,   /* 取消请求       手机→车机 */
    SV_CAST_CMD_CANCEL_RSP     = 57,   /* 取消应答       车机→手机 */
    SV_CAST_CMD_LINK_DONE      = 58,   /* 链路检查完成   车机→手机 */
    SV_CAST_CMD_DATA_PKT       = 59,   /* 连续数据包     手机→车机 (BLE 按 10KB 分块) */
    SV_CAST_CMD_PACK_ERR       = 60,   /* 组包错误       车机→手机 */
    SV_CAST_CMD_MODE_SWITCH    = 61,   /* 模式切换       车机→手机 */
    SV_CAST_CMD_APP_DATA       = 70,   /* 应用数据       双向 (TLV; App→车机需应答) */
    SV_CAST_CMD_APP_DATA_ACK   = 71    /* 应用数据应答   车机→手机 (负载 Result 2B) */
} sv_cast_cmd_t;

/* ======================================================================
 * 私有常量: 固定应答负载
 *   字段顺序见协议文档; 文档未给精确字节的按 0 占位并标 TODO
 * ====================================================================== */

/** @brief CMD 41 版本应答负载: [Result 2B][OTA version 2B][Need reboot 2B]
 *  @note 全 0 = 成功 / 版本 0 / 不重启; 拼包后内层 10B, 线上整帧 14B:
 *        01 00 0A 00 | 29 00 | 06 00 | 00 00 | 00 00 | 00 00
 *  @note 按实机取 6B 负载(Need reboot 占 2B): 手机侧对该应答是按 6B 解析的,
 *        dox/投屏协议/数据协议流程(1).md §1.3 记的"5B + local_version=6"不适用 */
static const sv_uint8_t s_pl_ver_rsp[] = {
    0x00U, 0x00U,     /* Result      = 0 : 成功     */
    0x00U, 0x00U,     /* OTA version = 0            */
    0x00U, 0x00U,     /* Need reboot = 0 : 不重启   */
};

/** @brief CMD 44 初始化应答负载 (18B)
 *  @note 字段布局(合计 18B; 与 dox/投屏协议/数据协议流程(1).md §3.3 的字段表一致):
 *        result 2B / local_version 2B / num_of_rsp_file 1B / num_of_rsp_bin 1B /
 *        resume_state 2B / resume_file_index 4B / fs_block 2B /
 *        packet_length_file 2B / packet_length_bin 2B
 *        拼包后内层 22B, 线上整帧 26B:
 *        01 00 16 00 | 2c 00 | 12 00 | 00 00 | 00 00 | 03 | 00 | 00 00 |
 *        00 00 00 00 | 00 00 | 00 50 | 00 00
 *  @note 手机端解析要求内层包 >= 22B(即负载 >= 18B), 否则报
 *        SFError code=110 "parseFileInitResponse result less than 22 bytes"
 *  @note 这两个字段是**数据流节奏的总开关**(文档 §3 "数据流节奏全在这里定死"):
 *        - num_of_rsp_file = 3: 手机每 3 个 59 包才置一次 need_rsp;
 *          取 1(每包都等 50 应答)时是逐包 stop-and-wait, 实测被 42ms/包 的
 *          往返卡死在 ~8fps; 改 3 后同一帧的多个分片可连续下发, 不再逐包等
 *        - packet_length_file = 20480 = 0x5000: 手机端 maxDataLen 照抄此值,
 *          WiFi 分支文档允许 20480(SPP/PAN 才是 10240), 一帧 30KB 由 3 包降为 2 包
 *        - local_version = 0: 与 CMD 41 保持一致(SDK 默认 6)
 *        - num_of_rsp_bin / packet_length_bin: 升级路径字段, 投屏不用, 取 0
 *  @note 放大 packet_length_file 后, 接收侧缓冲(app_cast_wifi.c 的
 *        CAST_RX_PAYLOAD_MAX)必须同步放大, 否则会被长度闸门判超长断链 */
/* 44 应答需动态填 resume_state / resume_file_index（断点续传），故**不能是 const**：
   查表里只保存指针，改数组内容即对后续所有 44 生效。 */
static sv_uint8_t s_pl_file_init_rsp[] = {
    0x00U, 0x00U,               /* Result             = 0 : 成功       */
    0x00U, 0x00U,               /* local_version      = 0              */
    0x03U,                      /* num_of_rsp_file    = 3 (每 3 包一次) */
    0x14U,                      /* num_of_rsp_bin     = 20 (升级: 每 20 包一次应答) */
    0x00U, 0x00U,               /* resume_state       = 0 (动态: 见 set_resume_info) */
    0x00U, 0x00U, 0x00U, 0x00U, /* resume_file_index  = 0 (动态)       */
    0x00U, 0x00U,               /* fs_block           = 0              */
    0x00U, 0x50U,               /* packet_length_file = 20480 (0x5000) */
    0x02U, 0x24U,               /* packet_length_bin  = 9218 (0x2402, OTA 59 单包上限) */
};

/**
 * @brief 设置 44 应答里的断点续传字段（由 OTA 应用层在断链 / 开新会话时调用）
 *
 * @param state 0 = 无未完成传输（App 从头传）；1 = 有（App 应按 index 续传）
 * @param index 下一个期望的 59 index（从 1 开始）；state=0 时忽略
 *
 * @note 之所以用"主动推送"而不是在回 44 时回调查询：44 由握手查表自动回复，
 *       时机早于 SV_CAST_EVT_SESSION_START 事件，应用层来不及在那时设置。
 */
void sv_cast_screen_set_resume_info(sv_uint8_t state, sv_uint32_t index)
{
    if (state == 0U) {
        s_pl_file_init_rsp[6]  = 0x00U;
        s_pl_file_init_rsp[7]  = 0x00U;
        s_pl_file_init_rsp[8]  = 0x00U;
        s_pl_file_init_rsp[9]  = 0x00U;
        s_pl_file_init_rsp[10] = 0x00U;
        s_pl_file_init_rsp[11] = 0x00U;
        return;
    }
    s_pl_file_init_rsp[6]  = 0x01U;             /* resume_state = 1   */
    s_pl_file_init_rsp[7]  = 0x00U;
    s_pl_file_init_rsp[8]  = (sv_uint8_t)(index & 0xFFU);          /* 小端 */
    s_pl_file_init_rsp[9]  = (sv_uint8_t)((index >> 8) & 0xFFU);
    s_pl_file_init_rsp[10] = (sv_uint8_t)((index >> 16) & 0xFFU);
    s_pl_file_init_rsp[11] = (sv_uint8_t)((index >> 24) & 0xFFU);
}

/** @brief CMD 46 初始化完成应答负载 (8B; 注意 LeftBlock 为 4B)
 *  @note 拼包后内层 12B, 线上整帧 16B:
 *        01 00 0C 00 | 2e 00 | 08 00 | 00 00 | 00 00 | 00 00 00 00
 *  @note 字段布局(按手机端应答样例, 合计 8B): Result 2B / Reserved 2B / LeftBlock 4B */
static const sv_uint8_t s_pl_init_done_rsp[] = {
    0x00U, 0x00U,               /* Result    = 0 : 成功          */
    0x00U, 0x00U,               /* Reserved  = 0                 */
    0x00U, 0x00U, 0x00U, 0x00U, /* LeftBlock = 0 (剩余块数)      */
};

/** @brief CMD 48 文件开始应答负载: [Result]
 *  @note TODO: 字段长度待补齐 */
static const sv_uint8_t s_pl_file_start_rsp[] = {
    0x00U, 0x00U,     /* Result = 0 : 成功 */
};

/** @brief CMD 52 文件结束应答负载: [Result]
 *  @note result=19 时手机会从 CMD 47 重发整个 bin; TODO: 字段长度待补齐 */
static const sv_uint8_t s_pl_file_end_rsp[] = {
    0x00U, 0x00U,     /* Result = 0 : 成功 */
};

/** @brief CMD 54 总体结束应答负载: [Result]
 *  @note TODO: 字段长度待补齐 */
static const sv_uint8_t s_pl_total_end_rsp[] = {
    0x00U, 0x00U,     /* Result = 0 : 成功 */
};

/** @brief CMD 57 取消应答负载: [Result] 0=可退出 1=必须传完 */
static const sv_uint8_t s_pl_cancel_rsp[] = {
    0x00U, 0x00U,     /* Result = 0 : 可退出 */
};

/** @brief CMD 50 数据应答负载 (8B): [Result 2B][Reserved 2B][New index 4B]
 *  @note 依据 SOL2.0_OTA_18.docx §3.2.11 DFU_FILE_PACKET_RESPONSE_EXT:
 *          域:   Message id | Length | Result | Reserved | New Index
 *          长度: 2          | 2      | 2      | 2        | 4
 *          值:   50         | 8+x    |        |          |
 *        拼包后内层 12B, 线上整帧 16B (内层 = msg 2B + len 2B + 载荷 8B):
 *        01 00 0C 00 | 32 00 | 08 00 | 00 00 | 00 00 | 00 00 00 00
 *  @note Result: 0 = 正常; 13 = 漏包(配 New index 告诉手机从哪个下标重传);
 *                15 = 校验错误
 *  @note New index: 默认 0, 仅 Result=13 时有效
 *  @note 本表是"正常且无需重传"的模板; 需带 13/New index 时由调用处就地组包 */
static const sv_uint8_t s_pl_data_rsp[] = {
    0x00U, 0x00U,               /* Result    = 0 : 正常      */
    0x00U, 0x00U,               /* Reserved  = 0             */
    0x00U, 0x00U, 0x00U, 0x00U, /* New index = 0 (无需重传)  */
};

/** @brief 上报项长度表项: 一个 type id 对应的数据值长度 */
typedef struct {
    sv_uint8_t type_id;     /* V0.8 §3.2 设备→App 的 type id */
    sv_uint8_t len;         /* 该 id 的数据值长度(字节)      */
} sv_cast_tid_len_t;

/** @brief 上报项长度表 —— V0.8 §3.2 中"设备→App"且**定长**的信号
 *  @note 本表是 sv_cast_screen_report_write() 推断长度的唯一依据: 调用者只给
 *        type id 与值首地址, 长度在此决定(编号区间与 §10.3 的方向约定一致);
 *  @note **变长项不在表内**: 0xFC 软件版本(n B, ≤64) / 0xFD 硬件版本(n B, ≤16)
 *        —— 长度无法由 id 唯一决定, 走 report_write 会被明确拒绝;
 *  @note 列顺序 = 查找顺序(按 type id 递增, 便于与 V0.8 §3.2 表逐行对照),
 *        长度取值一律照该表, 不使用索引指示符 */
static const sv_cast_tid_len_t s_cast_tid_len[] = {
    { .type_id = 0x01U, .len = 1U },    /* 车速 (km/h)               */
    { .type_id = 0x02U, .len = 4U },    /* ODO 总里程 (km)           */
    { .type_id = 0x03U, .len = 4U },    /* 短里程 A (km = 值/10)     */
    { .type_id = 0x04U, .len = 2U },    /* 平均油耗 A (km/L = 值/10) */
    { .type_id = 0x05U, .len = 1U },    /* 平均车速 A (km/h)         */
    { .type_id = 0x06U, .len = 4U },    /* 短里程 B                  */
    { .type_id = 0x07U, .len = 2U },    /* 平均油耗 B                */
    { .type_id = 0x08U, .len = 1U },    /* 平均车速 B                */
    { .type_id = 0x09U, .len = 1U },    /* 燃油量 (格数/状态)        */
    { .type_id = 0x0AU, .len = 2U },    /* 续航里程 (km)             */
    { .type_id = 0x0BU, .len = 1U },    /* 水温表 (℃ = 值-40)       */
    { .type_id = 0x0CU, .len = 1U },    /* 水温指示灯 (0/1)          */
    { .type_id = 0x0DU, .len = 1U },    /* 电池电压 (V = 值/10)      */
    { .type_id = 0x0EU, .len = 1U },    /* 档位                      */
    { .type_id = 0x0FU, .len = 4U },    /* 保养提示剩余里程 (km)     */
    { .type_id = 0x10U, .len = 1U },    /* 保养指示灯 (0/1)          */
    { .type_id = 0x11U, .len = 2U },    /* 发动机转速 (rpm)          */
    { .type_id = 0x12U, .len = 1U },    /* 手把开关                  */
    { .type_id = 0x13U, .len = 1U },    /* 骑行模式                  */
    { .type_id = 0x14U, .len = 1U },    /* 骑行模式标识              */
    { .type_id = 0x15U, .len = 1U },    /* 快速换档 (0/1)            */
    { .type_id = 0x16U, .len = 1U },    /* TCU 手动/自动             */
    { .type_id = 0x17U, .len = 1U },    /* 前轮胎压 (kPa = 值*2)     */
    { .type_id = 0x18U, .len = 1U },    /* 后轮胎压                  */
    { .type_id = 0x19U, .len = 1U },    /* 前轮胎温 (℃ = 值-50)     */
    { .type_id = 0x1AU, .len = 1U },    /* 后轮胎温                  */
    { .type_id = 0x1BU, .len = 1U },    /* 里程单位状态 (0=公制)     */
    { .type_id = 0x1CU, .len = 1U },    /* 温度单位状态 (0=℃)      */
    { .type_id = 0x1DU, .len = 1U },    /* 时间单位状态 (0=12H)      */
    { .type_id = 0x1FU, .len = 1U },    /* 语言选择状态              */
    { .type_id = 0x2AU, .len = 1U },    /* TCS 设置 (0/1)            */
    { .type_id = 0x2BU, .len = 1U },    /* 速度单位 (0=km/h)         */
    { .type_id = 0x2CU, .len = 1U },    /* 油耗单位                  */
    { .type_id = 0x2DU, .len = 1U },    /* 胎压单位                  */
    { .type_id = 0x2EU, .len = 1U },    /* 电池 SOC (%)              */
    { .type_id = 0x2FU, .len = 1U },    /* 电池温度 (℃ = 值-40)     */
    { .type_id = 0x30U, .len = 1U },    /* 电机/控制器温度           */
    { .type_id = 0x31U, .len = 2U },    /* 剩余充电时间 (分钟)       */
    { .type_id = 0x32U, .len = 1U },    /* 助力档位 (0~5)            */
    /* 注意: 这里的 0x70 是 **V0.8 data 段的 TLV type id**(车锁状态),
       不是传输层的 CMD 70 (APP_DATA)。层级:
         传输层 CMD 70 (cateID=0x01)
           └─ V0.8 帧 cmd_id=0x0002 (车机上报)
                └─ TLV: type_id=0x70 len=1 val=0上锁/1解锁
       协议 03 §10.3 / §10.3.1 新增; 不登记会 report_write() 报 not fixed-length */
    { .type_id = 0x70U, .len = 1U },    /* 车锁状态 (TLV type id)    */
    { .type_id = 0xFBU, .len = 6U },    /* 厂商标识 (ASCII)          */
    { .type_id = 0xFEU, .len = 2U },    /* 交互协议版本 (0x0001)     */
};

/** @brief 上报项长度表项数 */
#define SV_CAST_TID_LEN_NUM   (sizeof(s_cast_tid_len) / sizeof(s_cast_tid_len[0]))

/** @brief 握手应答表项 (收请求 → 回固定应答) */
typedef struct {
    sv_uint16_t       req_cmd;      /* 收到的请求命令号       */
    sv_uint16_t       rsp_cmd;      /* 应答命令号             */
    const sv_uint8_t *pl;           /* 应答负载(SV_NULL=空)   */
    sv_uint16_t       pl_len;       /* 应答负载长度(字节)     */
} sv_cast_handshake_item_t;

/** @brief 握手应答表 (只需"收请求即回固定应答"的命令)
 *  @note 需按负载内容/运行上下文判断的命令(42 重启 / 59 数据包 / 36 链路检查应答)
 *        不在此表, 在 cast_recv 的 switch 内单独处理 */
static const sv_cast_handshake_item_t s_handshake[] = {
    {
        .req_cmd = (sv_uint16_t)SV_CAST_CMD_VER_REQ,
        .rsp_cmd = (sv_uint16_t)SV_CAST_CMD_VER_RSP,
        .pl      = s_pl_ver_rsp,
        .pl_len  = (sv_uint16_t)sizeof(s_pl_ver_rsp),
    },  /* 40 版本请求 → 41 版本应答 (握手关键路径) */
    {
        .req_cmd = (sv_uint16_t)SV_CAST_CMD_FILE_INIT_REQ,
        .rsp_cmd = (sv_uint16_t)SV_CAST_CMD_FILE_INIT_RSP,
        .pl      = s_pl_file_init_rsp,
        .pl_len  = (sv_uint16_t)sizeof(s_pl_file_init_rsp),
    },  /* 43 文件初始化请求 → 44 初始化应答 (会话开始) */
    {
        .req_cmd = (sv_uint16_t)SV_CAST_CMD_INIT_DONE_REQ,
        .rsp_cmd = (sv_uint16_t)SV_CAST_CMD_INIT_DONE_RSP,
        .pl      = s_pl_init_done_rsp,
        .pl_len  = (sv_uint16_t)sizeof(s_pl_init_done_rsp),
    },  /* 45 初始化完成请求 → 46 初始化完成应答 */
    {
        .req_cmd = (sv_uint16_t)SV_CAST_CMD_FILE_START_REQ,
        .rsp_cmd = (sv_uint16_t)SV_CAST_CMD_FILE_START_RSP,
        .pl      = s_pl_file_start_rsp,
        .pl_len  = (sv_uint16_t)sizeof(s_pl_file_start_rsp),
    },  /* 47 文件开始请求 → 48 文件开始应答 */
    {
        .req_cmd = (sv_uint16_t)SV_CAST_CMD_FILE_END_REQ,
        .rsp_cmd = (sv_uint16_t)SV_CAST_CMD_FILE_END_RSP,
        .pl      = s_pl_file_end_rsp,
        .pl_len  = (sv_uint16_t)sizeof(s_pl_file_end_rsp),
    },  /* 51 文件结束请求 → 52 文件结束应答 */
    {
        .req_cmd = (sv_uint16_t)SV_CAST_CMD_TOTAL_END_REQ,
        .rsp_cmd = (sv_uint16_t)SV_CAST_CMD_TOTAL_END_RSP,
        .pl      = s_pl_total_end_rsp,
        .pl_len  = (sv_uint16_t)sizeof(s_pl_total_end_rsp),
    },  /* 53 总体结束请求 → 54 总体结束应答 (会话结束) */
    {
        .req_cmd = (sv_uint16_t)SV_CAST_CMD_CANCEL_REQ,
        .rsp_cmd = (sv_uint16_t)SV_CAST_CMD_CANCEL_RSP,
        .pl      = s_pl_cancel_rsp,
        .pl_len  = (sv_uint16_t)sizeof(s_pl_cancel_rsp),
    },  /* 56 取消请求 → 57 取消应答 */
};

/** @brief 握手应答表项数 */
#define SV_CAST_HANDSHAKE_NUM   (sizeof(s_handshake) / sizeof(s_handshake[0]))

/* ======================================================================
 * 私有变量 (运行状态集中在本上下文, 无散落 static)
 * ====================================================================== */

/** @brief 投屏中间件上下文 (静态单例; 零初始化 = 未初始化) */
static sv_cast_screen_ctx_t s_cast;

/* ----------------------------------------------------------------------
 * CMD 70 上报值表 (§10 车机 → App 数据通道)
 *   写值  : 应用调 sv_cast_screen_report_write() 把各 type id 最新值写进表
 *           (同一 id 覆盖; 只写不发, 什么时候上报由应用决定);
 *   触发  : 应用调 sv_cast_screen_report_flush() 把本批更新过的项拼成 TLV 帧入环
 *           (同周期的一组值拼在同一帧);
 *   发送  : 待发环由 sv_cast_screen_send() 在任务上下文送出蓝牙。
 *   并发  : 同一任务上下文读写(与 send 同侧), 不加锁。
 * ---------------------------------------------------------------------- */

/** @brief 上报值表项 (一个 type id 的当前值 + 本批更新标记) */
typedef struct {
    sv_uint8_t type_id;                          /* 上报 type id (§10.3 车机→App 区间) */
    sv_uint8_t len;                              /* 当前值长度(字节); 0 = 空闲表项     */
    sv_uint8_t dirty;                            /* 本批是否已更新: 1 = flush 时参与拼帧 */
    sv_uint8_t val[SV_CAST_SCREEN_REPORT_VAL_MAX]; /* 当前值(多字节大端)              */
} sv_cast_report_item_t;

/** @brief 上报值表 (静态: 表项随 len != 0 占用, 由 flush 清 dirty) */
static sv_cast_report_item_t s_report_item[SV_CAST_SCREEN_REPORT_MAX];

/** @brief CMD 70 上报: 待拼 TLV 的 data 段缓冲 (文件内静态, 不入栈; 仅 flush 用) */
static sv_uint8_t s_report_data[SV_CAST_V08_DATA_MAX];

/** @brief 连续多少包都没收到 need_rsp 时打一次诊断告警
 *  @note 协议 08 §3.2 / §4.2 明确: **50 只在 need_rsp=1 时回, 车机不得自行计数**。
 *        所以车机侧绝不能"到数就回", 否则 App 的重传/节奏逻辑会乱。
 *        但反过来, 若 App 一直不置位, 车机永远不回 50, App 等应答就会停发,
 *        2 秒后触发心跳超时(reason=6)。本计数只用于**打日志提示 App 违约**,
 *        不参与任何应答决策。 */
#define SV_CAST_NO_RSP_WARN_PKTS    (100U)

/** @brief 距上次置 need_rsp=1 已收到的 59 包数 (仅诊断用) */
static sv_uint32_t s_pkt_no_rsp_cnt;

/** @brief CMD 70 上报: 套上 V0.8 帧头与 crc16 后的整帧缓冲 (文件内静态) */
static sv_uint8_t s_report_frame[SV_CAST_V08_FRAME_MAX];

/* ======================================================================
 * 协议解析层: 拆包 / 组包 / 待发环形字节流
 *   拆包: 小端读取 + CMD 59 包头解析
 *   待发: tx_ring 是唯一的发送缓冲 —— 应答组包后直接压进环(生产者 = recv),
 *         send() 从环内连续字节直接下发(消费者 = send), 无中转拷贝
 * ====================================================================== */

/** @brief 环内一条待发记录的长度前缀字节数: [帧长 1B]
 *  @note 用 1 字节而不是 2 字节: 一帧上限 65B, 1 字节足够; 且尾部跳转标记
 *        (见下)只占 1 字节, 尾部剩 1 字节时也能写下标记 */
#define SV_CAST_TX_REC_PREFIX_LEN    1U

/** @brief 环尾跳转标记(写在帧长前缀位置, 值 0xFF)
 *  @note 尾部剩余空间放不下整条记录时, 生产者写本标记并绕到环头, 保证记录**不跨环尾**
 *        (消费者才能直接从环内连续字节下发); 消费者读到本标记即跳回环头
 *  @note 合法帧长 5 ~ 65, 与 0xFF 不冲突 */
#define SV_CAST_TX_REC_MARK          0xFFU

/**
 * @brief 小端读取 16 位整数
 * @param[in] p 首地址(至少 2 字节可读)
 * @return 读到的数值
 */
static sv_uint16_t cast_rd_u16(const sv_uint8_t *p)
{
    return (sv_uint16_t)((sv_uint16_t)p[0] | ((sv_uint16_t)p[1] << 8U));
}

/**
 * @brief 小端读取 32 位整数
 * @param[in] p 首地址(至少 4 字节可读)
 * @return 读到的数值
 */
static sv_uint32_t cast_rd_u32(const sv_uint8_t *p)
{
    return ((sv_uint32_t)p[0])
         | ((sv_uint32_t)p[1] << 8U)
         | ((sv_uint32_t)p[2] << 16U)
         | ((sv_uint32_t)p[3] << 24U);
}

/* ---- 待发环形字节流 (单生产者 recv / 单消费者 send, 靠 volatile 下标交接) ---- */

/**
 * @brief 环下标推进 (前进 len 字节, 越尾回绕到环头)
 * @param[in] pos 当前下标(0 ~ 容量-1)
 * @param[in] len 前进字节数
 * @return 前进后的下标
 * @note 单次前进量 <= 记录前缀 + 一帧上限(约 66B) < 环容量, 故越界最多减一次
 */
static sv_uint16_t cast_tx_advance(sv_uint16_t pos, sv_uint16_t len)
{
    sv_uint16_t next = (sv_uint16_t)(pos + len);

    if (next >= (sv_uint16_t)SV_CAST_SCREEN_TX_RING_SIZE) {
        next = (sv_uint16_t)(next - (sv_uint16_t)SV_CAST_SCREEN_TX_RING_SIZE);
    }

    return next;
}

/**
 * @brief 环内已占用字节数 (写位置 - 读位置, 允许回绕)
 * @return 已占用字节数; 0 = 无待发
 * @note 尾部跳转标记与它后面的空隙同样计入(消费者跳到环头时一并跨过)
 */
static sv_uint16_t cast_tx_used(void)
{
    sv_uint16_t head = s_cast.tx_head;
    sv_uint16_t tail = s_cast.tx_tail;

    return (head >= tail) ? (sv_uint16_t)(head - tail)
                          : (sv_uint16_t)(SV_CAST_SCREEN_TX_RING_SIZE - tail + head);
}

/**
 * @brief 登记一帧待发应答 (直接组包压入环形字节流)
 * @param[in] cmd    应答命令号
 * @param[in] pl     应答负载(SV_NULL 表示空负载)
 * @param[in] pl_len 应答负载长度(字节)
 * @note 运行在 recv 上下文: 只做写入 + 推进写下标, 不阻塞; **无中间组装缓冲**
 * @note 环内记录 = [帧长 1B][cate_id 1B][cmd 2B 小端][len 2B 小端][负载];
 *       帧边界完整落在环内连续字节上(不跨环尾), 消费者据此整帧下发
 * @note 环空间不足时丢弃本帧(计 tx_full_drop): 保留环内已排队的旧应答(那才是
 *       手机正在等的), 丢新帧由手机侧超时重发兜底
 * @note 写下标最后推进: 消费者只能看到"记录已写完整"的数据, 不会读到半条记录
 */
static void cast_queue_reply(sv_uint16_t cmd, const sv_uint8_t *pl,
                             sv_uint16_t pl_len)
{
    sv_uint16_t frame_len = (sv_uint16_t)(SV_CAST_SCREEN_TP_HDR_LEN
                                          + SV_CAST_HDR_LEN + pl_len);
    sv_uint16_t need      = (sv_uint16_t)(SV_CAST_TX_REC_PREFIX_LEN + frame_len);
    sv_uint16_t head      = s_cast.tx_head;
    sv_uint16_t free_total;
    sv_uint16_t room;
    sv_uint16_t body;

    /* 负载非法 / 帧超上限: 组包不合法, 直接丢弃 */
    if (((pl == SV_NULL) && (pl_len != 0U))
        || (frame_len > (sv_uint16_t)(SV_CAST_SCREEN_TP_HDR_LEN
                                      + SV_CAST_SCREEN_PKT_MAX))) {
        s_cast.tx_fail++;
        SV_LOG_INFO("[CAST] build failed, cmd=%u pl_len=%u (frame too long?)",
                    (unsigned int)cmd, (unsigned int)pl_len);
        return;
    }

    free_total = (sv_uint16_t)(SV_CAST_SCREEN_TX_RING_SIZE - cast_tx_used());
    room       = (sv_uint16_t)(SV_CAST_SCREEN_TX_RING_SIZE - head);  /* 到环尾的连续可写字节 */

    /* 环满(须至少留 1 字节空位, 否则"满"与"空"同判据): 丢本帧, 不碰环内旧应答 */
    if (need >= free_total) {
        s_cast.tx_full_drop++;
        SV_LOG_INFO("[CAST] tx ring full(used %u need %u), drop frame cmd=%u (drop=%u)",
                    (unsigned int)cast_tx_used(), (unsigned int)need,
                    (unsigned int)cmd, (unsigned int)s_cast.tx_full_drop);
        return;
    }

    /* 记录不跨环尾: 尾部放不下整条时, 写跳转标记并绕到环头(环头同样需容得下) */
    if (need > room) {
        if (need >= (sv_uint16_t)(free_total - room)) {
            s_cast.tx_full_drop++;
            SV_LOG_INFO("[CAST] tx ring full at tail(room %u need %u), drop frame cmd=%u (drop=%u)",
                        (unsigned int)room, (unsigned int)need,
                        (unsigned int)cmd, (unsigned int)s_cast.tx_full_drop);
            return;
        }
        s_cast.tx_ring[head] = (sv_uint8_t)SV_CAST_TX_REC_MARK;
        head = 0U;
    }

    /* 组包入环: head ~ head+need-1 连续且不跨尾, 故可直接按下标写入
       帧内偏移(相对 body) = [0] cate_id | [1..2] cmd 小端 | [3..4] len 小端 | [5..] 负载
       不变式: body + 传输层头 + 内层包头 + pl_len == head + need (负载末字节即记录末字节) */
    body = (sv_uint16_t)(head + SV_CAST_TX_REC_PREFIX_LEN);

    s_cast.tx_ring[head]        = (sv_uint8_t)frame_len;
    s_cast.tx_ring[body]        = (sv_uint8_t)SV_BT_BLE_CATE_DFU;             /* 传输层头 */
    s_cast.tx_ring[body + 1U]   = (sv_uint8_t)(cmd & 0xFFU);                  /* cmd 小端 */
    s_cast.tx_ring[body + 2U]   = (sv_uint8_t)((cmd >> 8U) & 0xFFU);
    s_cast.tx_ring[body + 3U]   = (sv_uint8_t)(pl_len & 0xFFU);               /* len 小端 */
    s_cast.tx_ring[body + 4U]   = (sv_uint8_t)((pl_len >> 8U) & 0xFFU);

    if (pl_len != 0U) {
        /* 负载首字节在 cate_id(1B) + 内层包头(4B) 之后 —— 少加这 1 字节就会整体左移一位 */
        (void)memcpy(&s_cast.tx_ring[body + SV_CAST_SCREEN_TP_HDR_LEN
                                     + SV_CAST_HDR_LEN],
                     pl, (size_t)pl_len);
    }

    s_cast.tx_head = cast_tx_advance(head, need);   /* 发布: 记录已写完整 */
}

/**
 * @brief 上送会话事件 (未注入回调则只计数)
 * @param[in] evt 会话事件
 */
static void cast_notify_event(sv_cast_screen_evt_t evt)
{
    s_cast.evt_cnt++;
    if (s_cast.event_fn != SV_NULL) {
        s_cast.event_fn(evt);
    } else {
        SV_LOG_INFO("[CAST] session evt=%d (no event callback)",
                    (int)evt);
    }
}

/**
 * @brief 解析 CMD 59 数据包负载 (12B 包头 + 本包数据)
 * @param[in]  pl     负载首地址(指向 12B 包头)
 * @param[in]  pl_len 负载可用长度(字节, 已按实收裁剪)
 * @param[out] out    解析结果(字段含义见 sv_cast_screen_pkt_t)
 * @return SV_CAST_OK:解析成功; SV_CAST_ERROR_PARAM:负载不足 12B 包头
 * @note 数据段长度以"实际收到的字节数"为准, 包头 data_len 字段仅作交叉校验
 */
static sv_cast_screen_err_t cast_parse_pkt(const sv_uint8_t *pl,
                                           sv_uint16_t pl_len,
                                           sv_cast_screen_pkt_t *out)
{
    sv_uint8_t reserved;

    if ((pl == SV_NULL) || (out == SV_NULL)
        || (pl_len < (sv_uint16_t)SV_CAST_PKT_HDR_LEN)) {
        SV_LOG_INFO("[CAST] 59 drop: payload < 12B pkt hdr (len=%u)",
                    (unsigned int)pl_len);
        return SV_CAST_ERROR_PARAM;
    }

    (void)memset(out, 0, sizeof(*out));
    out->total_len    = cast_rd_u32(&pl[SV_CAST_PKT_OFF_LEN]);
    out->index        = cast_rd_u32(&pl[SV_CAST_PKT_OFF_INDEX]);
    out->hdr_data_len = cast_rd_u16(&pl[SV_CAST_PKT_OFF_DLEN]);
    out->pkt_type     = pl[SV_CAST_PKT_OFF_TYPE];
    reserved          = pl[SV_CAST_PKT_OFF_RSV];
    out->need_rsp     = (sv_uint8_t)(((reserved & SV_CAST_RSV_NEED_RSP) != 0U) ? 1U : 0U);
    out->err_new_pkt  = (sv_uint8_t)(((reserved & SV_CAST_RSV_ERR_NEW_PKT) != 0U) ? 1U : 0U);
    out->data_bytes   = (sv_uint16_t)(pl_len - (sv_uint16_t)SV_CAST_PKT_HDR_LEN);
    out->data         = &pl[SV_CAST_PKT_HDR_LEN];

    if (out->pkt_type > (sv_uint8_t)SV_CAST_PKT_ENDING) {
        SV_LOG_INFO("[CAST] WARN bad pkt_type=%u (>3), 12B split may differ",
                    (unsigned int)out->pkt_type);
    }
    if ((out->hdr_data_len != 0U) && (out->hdr_data_len != out->data_bytes)) {
        SV_LOG_INFO("[CAST] NOTE data_len=%u != rx %u, use rx",
                    (unsigned int)out->hdr_data_len,
                    (unsigned int)out->data_bytes);
    }
    return SV_CAST_OK;
}

/**
 * @brief 处理一包 CMD 59 数据: 解析 → 上交应用 → 按协议规则登记 CMD 50 应答
 * @param[in] pl  负载首地址(位于 4B 内层包头之后, 指向 12B 包头)
 * @param[in] len 负载可用长度(字节, 已按实收裁剪)
 * @note 上下文: recv(协议栈回调) —— 只解析/拷贝/登记, 不发送
 */
static void cast_on_data_pkt(const sv_uint8_t *pl, sv_uint16_t len)
{
    sv_cast_screen_pkt_t pkt;
    sv_uint32_t          new_index = 0U;
    sv_uint8_t           result;
    const char          *tag;

    if (cast_parse_pkt(pl, len, &pkt) != SV_CAST_OK) {
        s_cast.rx_drop++;
        return;
    }

    /* 打印: 首次包 / 分包 / 尾包 一眼可辨(只打关键字段, 不打数据本体, 便于日志检索)
       —— 逐包日志会阻塞在串口上(115200 下每帧 2~3 行 ≈ 12~15ms), 直接拉长
       50 应答的 RTT, 实测会把投屏帧率压到 8fps 左右, 故默认关闭
       (SV_CAST_LOG_PER_PKT = 0) */
#if (SV_CAST_LOG_PER_PKT != 0)
    tag = (pkt.pkt_type == (sv_uint8_t)SV_CAST_PKT_MIDDLE) ? "MID"
        : (pkt.pkt_type == (sv_uint8_t)SV_CAST_PKT_ENDING) ? "END"
        : (pkt.pkt_type == (sv_uint8_t)SV_CAST_PKT_WHOLE)  ? "WHOLE"
        : "FIRST";
    if (pkt.index == 1U) {
        /* idx 从 1 起且 1 必为新一帧首包: 分片类型字段偶有不准时以 idx 为准 */
        tag = "FIRST";
    }
    SV_LOG_INFO("[CAST] 59 %s idx=%u total=%uB pkt=%uB type=%u rsp=%u",
                tag, (unsigned int)pkt.index, (unsigned int)pkt.total_len,
                (unsigned int)pkt.data_bytes, (unsigned int)pkt.pkt_type,
                (unsigned int)pkt.need_rsp);
#else
    (void)tag;                          /* 日志关闭时避免未使用告警 */
#endif

    /* 数据上交应用(未注入数据回调 = 不消费数据, 协议应答照做) */
    result = (s_cast.data_fn != SV_NULL)
             ? s_cast.data_fn(&pkt, &new_index) : (sv_uint8_t)SV_CAST_RESULT_OK;

    /* 应答时机: 本包要 ACK(回复位 = 1) 或本包是帧尾(整包/尾包)才回;
       帧尾必回是为了满足"文件最后一个包同样要 ACK"。
       @note 协议 08 §3.2 明确"车机只认 need_rsp 位, 不按收到的包数自行计数",
             因此这里**不能**加"每 20 包主动回"的逻辑 —— 应答节奏由 App 控制 */
    if ((pkt.need_rsp == 0U)
        && (pkt.pkt_type != (sv_uint8_t)SV_CAST_PKT_WHOLE)
        && (pkt.pkt_type != (sv_uint8_t)SV_CAST_PKT_ENDING)) {
        /* 诊断(不参与决策): App 若长期不置 need_rsp, 车机永远不回 50,
           App 等应答会停发, 2 s 后触发心跳超时 abort —— 现场很难看出来,
           所以这里每累计 100 包提示一次 */
        s_pkt_no_rsp_cnt++;
        if (s_pkt_no_rsp_cnt >= (sv_uint32_t)SV_CAST_NO_RSP_WARN_PKTS) {
            s_pkt_no_rsp_cnt = 0U;
            SV_LOG_INFO("[CAST] warn: %u pkts without need_rsp, App violates rsp cadence",
                        (unsigned int)SV_CAST_NO_RSP_WARN_PKTS);
        }
        return;
    }
    s_pkt_no_rsp_cnt = 0U;              /* 收到 need_rsp=1, 诊断计数清零 */

    /* CMD 50 数据应答: 负载 8B = [Result 2B][Reserved 2B][New index 4B] (§3.2.11)
       内层 12B, 线上整帧 16B: 01 00 0C 00 | 32 00 | 08 00 | rr 00 | 00 00 | ii ii ii ii */
    if (result == (sv_uint8_t)SV_CAST_RESULT_OK) {
        cast_queue_reply((sv_uint16_t)SV_CAST_CMD_DATA_RSP, s_pl_data_rsp,
                         (sv_uint16_t)sizeof(s_pl_data_rsp));
    } else {
        sv_uint8_t rsp[8];

        rsp[0] = (sv_uint8_t)(result & 0xFFU);              /* Result 小端    */
        rsp[1] = 0x00U;
        rsp[2] = 0x00U;                                     /* Reserved       */
        rsp[3] = 0x00U;
        rsp[4] = (sv_uint8_t)(new_index & 0xFFU);           /* New index 小端 */
        rsp[5] = (sv_uint8_t)((new_index >> 8U) & 0xFFU);
        rsp[6] = (sv_uint8_t)((new_index >> 16U) & 0xFFU);
        rsp[7] = (sv_uint8_t)((new_index >> 24U) & 0xFFU);
        cast_queue_reply((sv_uint16_t)SV_CAST_CMD_DATA_RSP, rsp,
                         (sv_uint16_t)sizeof(rsp));
    }
}

/* ======================================================================
 * CMD 70 上报: 值表 / 拼帧入环 (§10 车机 → App 数据通道)
 *   本层不自己计时: 值何时更新、何时触发上报由应用决定;
 *   本层只做两件事 —— 缓存各 type id 最新值、被触发时把本批值拼成一帧 CMD 70。
 * ====================================================================== */

/**
 * @brief 查上报项长度表: 取某 type id 的数据值长度
 * @param[in] type_id 上报 type id (§10.3 车机→App 区间)
 * @return 该 id 的数据值长度(字节); 0 = 不在表内(未登记 / 变长项)
 */
static sv_uint8_t cast_report_tid_len(sv_uint8_t type_id)
{
    sv_uint32_t i;

    for (i = 0U; i < (sv_uint32_t)SV_CAST_TID_LEN_NUM; i++) {
        if (s_cast_tid_len[i].type_id == type_id) {
            return s_cast_tid_len[i].len;   /* 命中: 用表内长度         */
        } else {
            /* 不是本项: 继续查下一项 */
        }
    }

    return 0U;                              /* 未命中: 交给调用处拒绝   */
}

/**
 * @brief 清空所有表项的本批更新标记
 * @note 复位(断连)时调用: 本批没来得及发出去的更新作废, 表内最新值保留
 */
static void cast_report_clear_dirty(void)
{
    sv_uint32_t i;

    for (i = 0U; i < (sv_uint32_t)SV_CAST_SCREEN_REPORT_MAX; i++) {
        s_report_item[i].dirty = 0U;
    }
}

/* ======================================================================
 * V0.8 帧: CMD 70 / 71 的 payload 组帧与拆帧 (§10.2)
 *   55 AA | 01 | MsgSN | 控制段 | 长度段(2B 大端) | 命令 id(2B 大端) | data | crc16(2B 大端)
 *   · 长度段 = data 长度 + 4; 整帧 = 长度段 + 7
 *   · crc16 范围 = 版本段 ~ data 末字节 (不含 55 AA、不含 crc16 自身)
 *   · 内层 cmd / len 仍是小端(由 cast_queue_reply 负责), 与本帧无关
 * ====================================================================== */

/** @brief V0.8 帧包头高/低字节 (固定 0x55AA) */
#define SV_CAST_V08_MAGIC_HI          0x55U
#define SV_CAST_V08_MAGIC_LO          0xAAU

/** @brief V0.8 长度段相对 data 的固定增量: 命令 id 2B + crc16 2B (§10.2 规则 2) */
#define SV_CAST_V08_LEN_BIAS          4U

/** @brief V0.8 帧内 crc16 之前的前导字节数: 包头 2B + crc16 2B 不参与校验 */
#define SV_CAST_V08_CRC_SKIP          4U

/**
 * @brief CRC-16/CCITT-FALSE (init 0xFFFF / poly 0x1021 / 不反射 / 无异或)
 * @param[in] data 首地址
 * @param[in] len  字节数
 * @return 16 位 CRC
 * @note 自检: 对 ASCII "123456789" 应为 0x29B1;
 *       V0.8 §1.5 例 3 的 V0.7 实测帧重算应为 0x0913 (与本层同一算法/范围)
 */
static sv_uint16_t cast_crc16_ccitt_false(const sv_uint8_t *data, sv_uint32_t len)
{
    sv_uint16_t crc = 0xFFFFU;
    sv_uint32_t i;
    sv_uint8_t  bit;

    for (i = 0U; i < len; i++) {
        crc ^= (sv_uint16_t)((sv_uint16_t)data[i] << 8U);
        for (bit = 0U; bit < 8U; bit++) {
            if ((crc & 0x8000U) != 0U) {
                crc = (sv_uint16_t)((crc << 1U) ^ 0x1021U);
            } else {
                crc = (sv_uint16_t)(crc << 1U);
            }
        }
    }

    return crc;
}

/**
 * @brief 取下一个下行 MsgSN (1~254 循环; 0x00 / 0xFF 为异常值, 不使用)
 * @return 本次使用的 MsgSN
 * @note 上报帧与 71 应答共用同一条计数器(与协议样例的递增形态一致)
 */
static sv_uint8_t cast_v08_next_sn(void)
{
    s_cast.tx_sn++;

    if ((s_cast.tx_sn == 0U) || (s_cast.tx_sn == 0xFFU)) {
        s_cast.tx_sn = 1U;                  /* 越过异常值, 回绕到 1 */
    } else {
        /* 1~254: 直接用 */
    }

    return s_cast.tx_sn;
}

/**
 * @brief 组一帧完整 V0.8 帧 (§10.2)
 * @param[out] dst      输出缓冲, 容量需 >= SV_CAST_V08_OVERHEAD + data_len
 * @param[in]  cmd_id   命令 id (大端写入)
 * @param[in]  ctrl     控制段 (SV_CAST_V08_CTRL_*)
 * @param[in]  data     data 段首地址; 仅当 data_len == 0 时可为 SV_NULL
 * @param[in]  data_len data 段长度 (<= SV_CAST_V08_DATA_MAX)
 * @return 帧总长(字节); 0 = 参数非法(未组帧)
 */
static sv_uint16_t cast_v08_build(sv_uint8_t *dst, sv_uint16_t cmd_id, sv_uint8_t ctrl,
                                  const sv_uint8_t *data, sv_uint16_t data_len)
{
    sv_uint16_t total;
    sv_uint16_t len_field;
    sv_uint16_t crc;

    if ((dst == SV_NULL) || (data_len > (sv_uint16_t)SV_CAST_V08_DATA_MAX)
        || ((data == SV_NULL) && (data_len != 0U))) {
        return 0U;
    }

    total     = (sv_uint16_t)((sv_uint16_t)SV_CAST_V08_OVERHEAD + data_len);
    len_field = (sv_uint16_t)(data_len + (sv_uint16_t)SV_CAST_V08_LEN_BIAS);

    dst[0] = (sv_uint8_t)SV_CAST_V08_MAGIC_HI;
    dst[1] = (sv_uint8_t)SV_CAST_V08_MAGIC_LO;
    dst[2] = (sv_uint8_t)SV_CAST_V08_VER;
    dst[3] = cast_v08_next_sn();                              /* MsgSN        */
    dst[4] = ctrl;                                            /* 控制段        */
    dst[5] = (sv_uint8_t)((len_field >> 8U) & 0xFFU);         /* 长度段: 大端 */
    dst[6] = (sv_uint8_t)(len_field & 0xFFU);
    dst[7] = (sv_uint8_t)((cmd_id >> 8U) & 0xFFU);            /* 命令 id: 大端 */
    dst[8] = (sv_uint8_t)(cmd_id & 0xFFU);

    if (data_len != 0U) {
        (void)memcpy(&dst[SV_CAST_V08_DATA_OFF], data, (size_t)data_len);
    } else {
        /* 空 data: 只有帧头与 crc16 */
    }

    crc = cast_crc16_ccitt_false(&dst[2], (sv_uint32_t)(total - (sv_uint16_t)SV_CAST_V08_CRC_SKIP));
    dst[total - 2U] = (sv_uint8_t)((crc >> 8U) & 0xFFU);      /* crc16: 大端 */
    dst[total - 1U] = (sv_uint8_t)(crc & 0xFFU);

    return total;
}

/**
 * @brief 拆一帧 V0.8 帧: 校验包头/版本/长度段/crc16, 取出命令 id 与 data 段
 * @param[in]  pl       负载首地址(CMD 70 的 payload)
 * @param[in]  pl_len   负载实收长度(字节)
 * @param[out] out_cmd  命令 id (大端解出, 偏移[7..8])
 * @param[out] out_data data 段首地址(指向 pl 内部)
 * @param[out] out_len  data 段长度(字节)
 * @return SV_CAST_OK:合法; SV_CAST_ERROR_PARAM:非法帧(调用处丢弃且不回应答)
 * @note 校验顺序: 固定长度 → 包头 → 版本 → 长度段 → crc16, 任一不符即丢弃
 * @note 帧内长度段小于实收时按长度段取 data(允许尾部填充字节), 反之判非法
 */
static sv_cast_screen_err_t cast_v08_parse(const sv_uint8_t *pl, sv_uint16_t pl_len,
                                           sv_uint16_t *out_cmd,
                                           const sv_uint8_t **out_data,
                                           sv_uint16_t *out_data_len)
{
    sv_uint16_t len_field;
    sv_uint16_t data_len;
    sv_uint16_t total;
    sv_uint16_t crc_calc;
    sv_uint16_t crc_recv;

    if ((pl == SV_NULL) || (out_cmd == SV_NULL) || (out_data == SV_NULL)
        || (out_data_len == SV_NULL) || (pl_len < (sv_uint16_t)SV_CAST_V08_OVERHEAD)) {
        return SV_CAST_ERROR_PARAM;
    }
    if ((pl[0] != (sv_uint8_t)SV_CAST_V08_MAGIC_HI)
        || (pl[1] != (sv_uint8_t)SV_CAST_V08_MAGIC_LO)) {
        return SV_CAST_ERROR_PARAM;                        /* 包头不是 55 AA */
    }
    if (pl[2] != (sv_uint8_t)SV_CAST_V08_VER) {
        return SV_CAST_ERROR_PARAM;                        /* 版本不符 */
    }

    len_field = (sv_uint16_t)(((sv_uint16_t)pl[5] << 8U) | (sv_uint16_t)pl[6]);
    if (len_field < (sv_uint16_t)SV_CAST_V08_LEN_BIAS) {
        return SV_CAST_ERROR_PARAM;                        /* 装不下 命令id + crc16 */
    }

    data_len = (sv_uint16_t)(len_field - (sv_uint16_t)SV_CAST_V08_LEN_BIAS);
    total    = (sv_uint16_t)((sv_uint16_t)SV_CAST_V08_OVERHEAD + data_len);
    if ((data_len > (sv_uint16_t)SV_CAST_V08_DATA_MAX) || (total > pl_len)) {
        return SV_CAST_ERROR_PARAM;                        /* 超上限 / 实收不足 */
    }

    crc_recv = (sv_uint16_t)(((sv_uint16_t)pl[total - 2U] << 8U)
                             | (sv_uint16_t)pl[total - 1U]);
    crc_calc = cast_crc16_ccitt_false(&pl[2],
                                      (sv_uint32_t)(total - (sv_uint16_t)SV_CAST_V08_CRC_SKIP));
    if (crc_recv != crc_calc) {
        return SV_CAST_ERROR_PARAM;                        /* crc16 不符 */
    }

    *out_cmd      = (sv_uint16_t)(((sv_uint16_t)pl[7] << 8U) | (sv_uint16_t)pl[8]);
    *out_data     = &pl[SV_CAST_V08_DATA_OFF];
    *out_data_len = data_len;

    return SV_CAST_OK;
}

/**
 * @brief 把已拼好的 data 段套上 V0.8 帧, 登记为一帧 CMD 70 (进待发环)
 * @param[in] data_len data 段长度(字节); 0 = 无内容, 不登记
 * @note 命令 id 固定 0x0002(变量事件报告); 控制段取 SV_CAST_V08_CTRL_REPORT
 *       (= 0x00, 上报不需应答; 取值依据见该宏注释)
 */
static void cast_report_queue(sv_uint16_t data_len)
{
    sv_uint16_t frame_len;

    if (data_len == 0U) {
        return;
    }

    frame_len = cast_v08_build(s_report_frame, (sv_uint16_t)SV_CAST_V08_CMD_VAR_REPORT,
                               (sv_uint8_t)SV_CAST_V08_CTRL_REPORT,
                               s_report_data, data_len);
    if (frame_len == 0U) {
        s_cast.tx_fail++;
        SV_LOG_INFO("[CAST] report build failed: data_len=%u", (unsigned int)data_len);
        return;
    }

    /* 联调: 前 2 帧上报打印整帧 hex, 便于与 App 侧抓包逐字节对照 */
    {
        static sv_uint8_t s_dump_left = 2U;

        if (s_dump_left != 0U) {
            static const char k_hex[] = "0123456789ABCDEF";
            char        buf[(40U * 2U) + 1U];
            sv_uint16_t cnt = (frame_len > 40U) ? 40U : frame_len;
            sv_uint16_t i;
            sv_uint16_t n = 0U;

            s_dump_left--;
            for (i = 0U; i < cnt; i++) {
                buf[n] = k_hex[(s_report_frame[i] >> 4U) & 0x0FU];
                n++;
                buf[n] = k_hex[s_report_frame[i] & 0x0FU];
                n++;
            }
            buf[n] = '\0';
            SV_LOG_INFO("[CAST] 70 report tx(%uB): %s", (unsigned int)frame_len, buf);
        }
    }

    /* 复用应答入环路径: 环内帧 = [cate_id 01][46 00][len 小端][V0.8 帧] */
    cast_queue_reply((sv_uint16_t)SV_CAST_CMD_APP_DATA, s_report_frame, frame_len);
    s_cast.app_tx++;
}

/**
 * @brief 处理收到的 CMD 70 应用数据帧 (§10, App → 车机)
 * @param[in] pl  负载首地址(指向一帧完整 V0.8 帧)
 * @param[in] len 负载可用长度(字节, 已按实收裁剪)
 * @note 流程: 拆 V0.8 帧 → 命令 id + data 交 ctl_data_fn → 按返回值回 71
 * @note App→车机必须应答(§10.5): 71 的 payload 同样是 V0.8 帧 —— 命令 id 同请求、
 *       data = 1 Byte 结果; 应用返回负值(未知命令/方向不符)则静默丢弃不回 71
 * @note 非法帧(包头/版本/长度/crc 任一不符)直接丢弃且不回应答(§10.2 规则 1~3)
 * @note 运行在 BLE 协议栈回调上下文: 只解析 + 登记应答, 不阻塞、不碰 LVGL
 * @note data 内容本层**不解释**(不通晓业务 type id): 整段交 ctl_data_fn
 * @note 本层上报**不以收到本命令为前提**(BLE 连通即可上报), 故此处只记录与应答
 */
static void cast_on_app_data(const sv_uint8_t *pl, sv_uint16_t len)
{
    sv_uint16_t       cmd_id   = 0U;
    const sv_uint8_t *v08_data = SV_NULL;
    sv_uint16_t       data_len = 0U;
    sv_int16_t        result   = 0;
    sv_uint8_t        ack_data[SV_CAST_V08_ACK_DATA_LEN];
    sv_uint8_t        ack[SV_CAST_V08_OVERHEAD + SV_CAST_V08_ACK_DATA_LEN];
    sv_uint16_t       ack_len;

    s_cast.app_rx++;

    if (cast_v08_parse(pl, len, &cmd_id, &v08_data, &data_len) != SV_CAST_OK) {
        s_cast.rx_drop++;
        SV_LOG_INFO("[CAST] 70 drop: illegal V0.8 frame (len=%u)", (unsigned int)len);
        return;
    }

    /* data 段上交应用: 命令 id 决定业务类型(0x0003 控制 / 0x000A 认证),
       返回值即 71 应答的 1 Byte 结果(0 = 成功) */
    if (s_cast.ctl_data_fn != SV_NULL) {
        result = s_cast.ctl_data_fn(cmd_id, v08_data, data_len);
    } else {
        result = 0;                                    /* 未注入回调: 只应答不消费 */
    }

    /* 应用返回负值 = "本帧不要自动应答", 有两种合法情形:
         a) 应用自己已经发了 71 (如 OTA_META 需要回 JSON 应答, 1 字节 result 不够)
         b) 应用确实要静默丢弃 (协议 §10.6 规则 4)
       日志保持中性 —— 原先叫 "drop, no 71" 会让现场误以为该命令没被处理 */
    if (result < 0) {
        SV_LOG_INFO("[CAST] 70 cmd=0x%04X data=%u -> no auto 71 (handled by app)",
                    (unsigned int)cmd_id, (unsigned int)data_len);
        return;
    } else {
        /* 需应答: 组 71 帧, 命令 id 同请求, 控制段同请求口径(需应答位 = 1) */
    }

    ack_data[0] = (sv_uint8_t)(result & 0xFF);         /* 结果码 1 Byte */
    ack_len = cast_v08_build(ack, cmd_id, (sv_uint8_t)SV_CAST_V08_CTRL_RSP,
                             ack_data, (sv_uint16_t)SV_CAST_V08_ACK_DATA_LEN);
    if (ack_len == 0U) {
        s_cast.tx_fail++;
        SV_LOG_INFO("[CAST] 71 build failed: cmd=0x%04X", (unsigned int)cmd_id);
        return;
    }

    cast_queue_reply((sv_uint16_t)SV_CAST_CMD_APP_DATA_ACK, ack, ack_len);
    SV_LOG_INFO("[CAST] 70 cmd=0x%04X data=%u -> tx 71 result=%d (app_rx=%u)",
                (unsigned int)cmd_id, (unsigned int)data_len, (int)result,
                (unsigned int)s_cast.app_rx);
}

/* ======================================================================
 * 公共接口实现 (External Functions)
 * ====================================================================== */

sv_cast_screen_err_t sv_cast_screen_init(const sv_cast_screen_init_cfg_t *cfg)
{
    if ((cfg == SV_NULL) || (cfg->send_fn == SV_NULL)) {
        SV_LOG_INFO("[CAST] init failed: cfg or send_fn is NULL");
        return SV_CAST_ERROR_PARAM;
    }

    (void)memset(&s_cast, 0, sizeof(s_cast));
    /* 上报值表随初始化一并清空(len = 0 即空闲表项), 由应用重新写入 */
    (void)memset(s_report_item, 0, sizeof(s_report_item));
    s_cast.send_fn     = cfg->send_fn;
    s_cast.data_fn     = cfg->data_fn;
    s_cast.event_fn    = cfg->event_fn;
    s_cast.ctl_data_fn = cfg->ctl_data_fn;
    s_cast.file_fn     = cfg->file_fn;
    s_cast.inited      = 1U;

    SV_LOG_INFO("[CAST] init OK, data_cb=%u event_cb=%u ctl_data_cb=%u file_cb=%u",
                (unsigned int)((cfg->data_fn != SV_NULL) ? 1U : 0U),
                (unsigned int)((cfg->event_fn != SV_NULL) ? 1U : 0U),
                (unsigned int)((cfg->ctl_data_fn != SV_NULL) ? 1U : 0U),
                (unsigned int)((cfg->file_fn != SV_NULL) ? 1U : 0U));
    return SV_CAST_OK;
}

sv_cast_screen_err_t sv_cast_screen_deinit(void)
{
    (void)memset(&s_cast, 0, sizeof(s_cast));
    (void)memset(s_report_item, 0, sizeof(s_report_item));
    SV_LOG_INFO("[CAST] deinit OK");
    return SV_CAST_OK;
}

sv_cast_screen_err_t sv_cast_screen_reset(void)
{
    if (s_cast.inited == 0U) {
        return SV_CAST_ERROR_NOT_INIT;
    }

    /* 清空环形字节流(丢弃环内未下发的应答): 旧会话的应答对不上新会话的请求,
       下发反而会扰乱手机侧时序; 只动读位置, 与生产者的写位置互不干扰 */
    s_cast.tx_tail = s_cast.tx_head;

    /* 70 上报: 只清本批标记(未发出去的值作废), 表内各 id 最新值保留;
       累计统计(app_tx / app_rx)体现的是历史, 不复位 */
    cast_report_clear_dirty();

    /* 50 应答诊断计数: 新会话从 0 重新数 */
    s_pkt_no_rsp_cnt = 0U;

    SV_LOG_INFO("[CAST] reset");
    return SV_CAST_OK;
}

sv_cast_screen_err_t sv_cast_screen_report_write(sv_uint8_t type_id, const void *data)
{
    sv_uint32_t i;
    sv_uint8_t  len;

    if (data == SV_NULL) {
        SV_LOG_INFO("[CAST] report write failed: data is NULL (tid=0x%02X)",
                    (unsigned int)type_id);
        return SV_CAST_ERROR_PARAM;
    }
    if (s_cast.inited == 0U) {
        SV_LOG_INFO("[CAST] report write failed: not inited");
        return SV_CAST_ERROR_NOT_INIT;
    }

    /* 1) 长度由 type id 决定(定长表): 未登记的 id 与变长项(0xFC/0xFD)不猜长度,
          直接拒绝 —— 猜错长度会拼出对方无法解析的 TLV */
    len = cast_report_tid_len(type_id);
    if (len == 0U) {
        SV_LOG_INFO("[CAST] report write failed: tid=0x%02X not fixed-length",
                    (unsigned int)type_id);
        return SV_CAST_ERROR_PARAM;
    }
    if (len > (sv_uint8_t)SV_CAST_SCREEN_REPORT_VAL_MAX) {
        /* 表项缓冲放不下: 说明定长表与本层缓冲容量配置不一致(编译期就该避免) */
        SV_LOG_INFO("[CAST] report write failed: tid=0x%02X len=%u > val buf %u",
                    (unsigned int)type_id, (unsigned int)len,
                    (unsigned int)SV_CAST_SCREEN_REPORT_VAL_MAX);
        return SV_CAST_ERROR_PARAM;
    }

    /* 2) 该 type id 已有表项: 覆盖为最新值(同一帧内该 id 只发一次, §10.2 规则 4) */
    for (i = 0U; i < (sv_uint32_t)SV_CAST_SCREEN_REPORT_MAX; i++) {
        if (s_report_item[i].len == 0U) {
            continue;                                   /* 空闲表项: 不是它 */
        }
        if (s_report_item[i].type_id != type_id) {
            continue;                                   /* 不同 id: 继续找 */
        }

        (void)memcpy(s_report_item[i].val, data, (size_t)len);
        s_report_item[i].len   = len;
        s_report_item[i].dirty = 1U;                    /* 本批待发 */
        return SV_CAST_OK;
    }

    /* 3) 新 type id: 取第一个空闲表项 */
    for (i = 0U; i < (sv_uint32_t)SV_CAST_SCREEN_REPORT_MAX; i++) {
        if (s_report_item[i].len != 0U) {
            continue;                                   /* 已占用: 继续找 */
        }

        s_report_item[i].type_id = type_id;
        (void)memcpy(s_report_item[i].val, data, (size_t)len);
        s_report_item[i].len   = len;
        s_report_item[i].dirty = 1U;                    /* 本批待发 */
        return SV_CAST_OK;
    }

    SV_LOG_INFO("[CAST] report write failed: table full (%u)",
                (unsigned int)SV_CAST_SCREEN_REPORT_MAX);
    return SV_CAST_ERROR;
}

sv_cast_screen_err_t sv_cast_screen_report_flush(void)
{
    sv_uint16_t pl_len    = 0U;     /* 当前帧已拼负载长度(字节) */
    sv_uint16_t frame_cnt = 0U;     /* 本次入环的帧数           */
    sv_uint32_t i;

    if (s_cast.inited == 0U) {
        return SV_CAST_ERROR_NOT_INIT;
    }

    /* 通道可用条件只有 BLE 链路连通(§10.6 规则 3): 不校验 App 是否发过 70;
       拼 data 段: 逐项 = [type id][数据长度][数据值], data 段放不下则
       先套帧入环、再续一帧(每帧 = 完整 V0.8 帧, §10.2/§10.4) */
    for (i = 0U; i < (sv_uint32_t)SV_CAST_SCREEN_REPORT_MAX; i++) {
        sv_cast_report_item_t *item = &s_report_item[i];
        sv_uint32_t item_len;

        if ((item->len == 0U) || (item->dirty == 0U)) {
            continue;               /* 空闲表项 / 本批未更新: 跳过 */
        }

        item_len = (sv_uint32_t)SV_CAST_TLV_HDR_LEN + (sv_uint32_t)item->len;

        /* 本帧 data 段余量能否放下本项(单值上限 8B + TLV 头 2B = 10B, 必定放得下) */
        if (((sv_uint32_t)pl_len + item_len) > (sv_uint32_t)SV_CAST_V08_DATA_MAX) {
            /* 放不下: 本帧(套 V0.8 帧后)先入环, 本项改为续开新帧 */
            cast_report_queue(pl_len);
            frame_cnt++;
            pl_len = 0U;
        } else {
            /* 放得下: 本项续在本帧 data 段末尾 */
        }

        s_report_data[pl_len]            = item->type_id;
        s_report_data[pl_len + 1U]       = item->len;                  /* 数据长度 */
        (void)memcpy(&s_report_data[pl_len + SV_CAST_TLV_HDR_LEN], item->val,
                     (size_t)item->len);
        pl_len = (sv_uint16_t)((sv_uint32_t)pl_len + item_len);

        /* 本项已入本批: 清标记(下次触发只发这之后新更新的项) */
        item->dirty = 0U;
    }

    if (pl_len != 0U) {
        /* 末帧(未满)入环 */
        cast_report_queue(pl_len);
        frame_cnt++;
    } else {
        /* 末帧已在循环内入环 / 本批本就无更新项 */
    }

    if (frame_cnt == 0U) {
        SV_LOG_INFO("[CAST] report flush: no updated item");
        return SV_CAST_ERROR;
    }

    /* 日志节流: 上报恢复后每 200ms 一帧, 逐条打印会在 115200 波特率下
       吃掉约 17ms/s 的串口时间, 并把 OTA/协议异常等关键日志冲掉。
       首 3 次逐条(便于确认刚连上时的节奏), 之后每 25 条打一次 */
    {
        static sv_uint32_t s_flush_log_cnt;

        s_flush_log_cnt++;
        if ((s_flush_log_cnt <= 3U) || ((s_flush_log_cnt % 25U) == 0U)) {
            SV_LOG_INFO("[CAST] report flush: %u frame(s) queued (#%u)",
                        (unsigned int)frame_cnt, (unsigned int)s_flush_log_cnt);
        }
    }
    return SV_CAST_OK;
}

sv_cast_screen_err_t sv_cast_screen_report_clear(void)
{
    if (s_cast.inited == 0U) {
        return SV_CAST_ERROR_NOT_INIT;
    }

    cast_report_clear_dirty();
    return SV_CAST_OK;
}

sv_cast_screen_err_t sv_cast_screen_app_data_send(sv_uint16_t cmd_id,
                                                  const sv_uint8_t *data,
                                                  sv_uint16_t len,
                                                  sv_uint8_t need_rsp)
{
    /* 静态复用的帧缓冲: 本接口只在任务上下文调用(与 send 同侧), 无并发 */
    static sv_uint8_t  s_frame[SV_CAST_V08_FRAME_MAX];
    sv_uint16_t        frame_len;
    sv_uint8_t         ctrl;

    if (s_cast.inited == 0U) {
        return SV_CAST_ERROR_NOT_INIT;
    }
    if (((data == SV_NULL) && (len != 0U))
        || (len > (sv_uint16_t)SV_CAST_V08_DATA_MAX)) {
        SV_LOG_INFO("[CAST] 70 app tx param err: data=%p len=%u",
                    (const void *)data, (unsigned int)len);
        return SV_CAST_ERROR_PARAM;
    }

    /* 需应答(App 要回 71) → 置 0x80; 否则按上报处理 */
    ctrl = (need_rsp != 0U) ? (sv_uint8_t)SV_CAST_V08_CTRL_RSP
                            : (sv_uint8_t)SV_CAST_V08_CTRL_REPORT;

    frame_len = cast_v08_build(s_frame, cmd_id, ctrl, data, len);
    if (frame_len == 0U) {
        s_cast.tx_fail++;
        SV_LOG_INFO("[CAST] 70 app tx build failed: cmd=0x%04X len=%u",
                    (unsigned int)cmd_id, (unsigned int)len);
        return SV_CAST_ERROR_PARAM;
    }

    cast_queue_reply((sv_uint16_t)SV_CAST_CMD_APP_DATA, s_frame, frame_len);
    s_cast.app_tx++;

    SV_LOG_INFO("[CAST] 70 app tx: cmd=0x%04X data=%uB -> frame %uB (app_tx=%u)",
                (unsigned int)cmd_id, (unsigned int)len, (unsigned int)frame_len,
                (unsigned int)s_cast.app_tx);
    return SV_CAST_OK;
}

sv_cast_screen_err_t sv_cast_screen_app_ack_send(const sv_uint8_t *data, sv_uint16_t len)
{
    if (s_cast.inited == 0U) {
        return SV_CAST_ERROR_NOT_INIT;
    }
    if (((data == SV_NULL) && (len != 0U)) || (len > (sv_uint16_t)SV_CAST_V08_DATA_MAX)) {
        SV_LOG_INFO("[CAST] 71 ack tx param err: len=%u", (unsigned int)len);
        return SV_CAST_ERROR_PARAM;
    }

    cast_queue_reply((sv_uint16_t)SV_CAST_CMD_APP_DATA_ACK, data, len);
    s_cast.app_tx++;

    SV_LOG_INFO("[CAST] 71 ack tx: %uB", (unsigned int)len);
    return SV_CAST_OK;
}

sv_cast_screen_err_t sv_cast_screen_recv(const sv_uint8_t *data, sv_uint32_t len)
{
    sv_uint32_t i;
    sv_uint16_t cmd;
    sv_uint16_t pl_len;

    if (data == SV_NULL) {
        return SV_CAST_ERROR_PARAM;
    }
    if (s_cast.inited == 0U) {
        SV_LOG_INFO("[CAST] rx drop: not inited (len=%u)", (unsigned int)len);
        return SV_CAST_ERROR_NOT_INIT;
    }
    if (len < (sv_uint32_t)SV_CAST_HDR_LEN) {
        s_cast.rx_drop++;
        SV_LOG_INFO("[CAST] rx drop: len=%u < hdr", (unsigned int)len);
        return SV_CAST_ERROR_PARAM;
    }

    cmd    = cast_rd_u16(data);
    pl_len = cast_rd_u16(&data[2]);
    s_cast.rx_cnt++;

    /* CMD 59 由下方专用分支打印(首次包/分包/尾包), 此处不重复刷屏 */
    if (cmd != (sv_uint16_t)SV_CAST_CMD_DATA_PKT) {
        SV_LOG_INFO("[CAST] rx cmd=%u len=%u pkt=%u (cnt=%u)",
                    (unsigned int)cmd, (unsigned int)pl_len, (unsigned int)len,
                    (unsigned int)s_cast.rx_cnt);
    }

    /* --- 1) 固定应答表: 收请求 → 登记对应应答 --- */
    for (i = 0U; i < (sv_uint32_t)SV_CAST_HANDSHAKE_NUM; i++) {
        if (s_handshake[i].req_cmd != cmd) {
            continue;
        }

        if (cmd == (sv_uint16_t)SV_CAST_CMD_FILE_START_REQ) {
            /* 47: file_type 决定后续走投屏(1) 还是 OTA(3), 由应用回调裁决;
               应答负载只有 2B Result, 按回调结果动态组包(原表内固定 0) */
            sv_uint8_t  rsp[2]  = { 0x00U, 0x00U };
            sv_uint32_t avail  = len - (sv_uint32_t)SV_CAST_HDR_LEN;

            if (s_cast.file_fn != SV_NULL) {
                if (avail >= 16U) {                 /* 47 头部至少 16B(无文件名) */
                    const sv_uint8_t *pl = &data[SV_CAST_HDR_LEN];
                    sv_uint16_t       r;

                    /* 联调: 首次 47 打印原始字节 + 按协议解析出的字段,
                       用于核对 App 侧的字段布局与字节序(现场出现过 file_type
                       解析成 0、file_length 解析成 1.3G 的错位) */
                    {
                        static sv_uint8_t s_dump_done = 0U;

                        if (s_dump_done == 0U) {
                            static const char s_hex_char[] = "0123456789ABCDEF";          /* hex 查表 */
                            char              hex_str[(SV_CAST_LOG_DUMP_MAX * 3U) + 1U];  /* "XX " × n, 尾部 '\0' */
                            sv_uint32_t       k;
                            sv_uint32_t       n = 0U;

                            s_dump_done = 1U;

                            for (k = 0U; (k < avail) && (k < SV_CAST_LOG_DUMP_MAX); k++) {
                                hex_str[n++] = s_hex_char[(pl[k] >> 4U) & 0x0FU];  /* 高 4 位 */
                                hex_str[n++] = s_hex_char[pl[k] & 0x0FU];          /* 低 4 位 */
                                hex_str[n++] = ' ';
                            }
                            hex_str[n] = '\0';

                            /* 用项目日志宏而非 printf: 本工程走 RT-Thread 后端(rt_kprintf),
                               common_log.h 不引入 <stdio.h>, 裸 printf 无原型 */
                            SV_LOG_INFO("[CAST] 47 raw(%uB): %s| type=%u idx=%u len=%u pkt=%u already=%u",
                                        (unsigned int)avail, hex_str,
                                        (unsigned int)cast_rd_u16(&pl[0]),
                                        (unsigned int)cast_rd_u32(&pl[2]),
                                        (unsigned int)cast_rd_u32(&pl[4]),
                                        (unsigned int)cast_rd_u32(&pl[8]),
                                        (unsigned int)cast_rd_u32(&pl[12]));
                        }
                    }

                    /* file_index 是 u16(协议 §7.1 表), 不能按 u32 读:
                       按 u32 读会把 file_length 的低 2 字节一起吞进来 */
                    r = s_cast.file_fn((sv_uint8_t)(cast_rd_u16(&pl[0]) & 0xFFU),
                                       (sv_uint32_t)cast_rd_u16(&pl[2]),
                                       cast_rd_u32(&pl[4]),
                                       cast_rd_u32(&pl[8]),
                                       cast_rd_u32(&pl[12]));
                    rsp[0] = (sv_uint8_t)(r & 0xFFU);
                    rsp[1] = (sv_uint8_t)((r >> 8U) & 0xFFU);

                    if (r != 0U) {
                        SV_LOG_INFO("[CAST] 47 file_type=%u rejected, result=%u",
                                    (unsigned int)cast_rd_u16(&pl[0]),
                                    (unsigned int)r);
                    }
                } else {
                    rsp[0] = 0x01U;                 /* 参数非法(负载太短) */
                    SV_LOG_INFO("[CAST] 47 payload too short (%u)", (unsigned int)avail);
                }
            }

            cast_queue_reply((sv_uint16_t)SV_CAST_CMD_FILE_START_RSP, rsp,
                             (sv_uint16_t)sizeof(rsp));
            return SV_CAST_OK;
        }

        if (cmd == (sv_uint16_t)SV_CAST_CMD_FILE_INIT_REQ) {
            /* 43: 打印手机宣告的 phone_type / file_align —— file_align 决定长度校验
               公式, 且 =1(对齐) 时帧尾会多 4B CRC + 对齐填充(文档 §3.1/§6.1) */
            if (len >= (sv_uint32_t)(SV_CAST_HDR_LEN + 30U)) {
                /* 按协议 §5.3 布局打印: type 17 = 投屏 / 10 = 固件(07 §1.1) */
                SV_LOG_INFO("[CAST] 43 ver=%u type=%u file_count=%u file_len=%u phone=%u align=%u",
                            (unsigned int)cast_rd_u16(&data[SV_CAST_HDR_LEN + 0U]),
                            (unsigned int)cast_rd_u16(&data[SV_CAST_HDR_LEN + 2U]),
                            (unsigned int)cast_rd_u32(&data[SV_CAST_HDR_LEN + 4U]),
                            (unsigned int)cast_rd_u32(&data[SV_CAST_HDR_LEN + 8U]),
                            (unsigned int)data[SV_CAST_HDR_LEN + 28U],
                            (unsigned int)data[SV_CAST_HDR_LEN + 29U]);
            }
            cast_notify_event(SV_CAST_EVT_SESSION_START);
        } else if (cmd == (sv_uint16_t)SV_CAST_CMD_TOTAL_END_REQ) {
            /* 53 总体结束请求 = 整个投屏会话结束
               (dox/投屏协议/数据协议流程(1).md 流程表: TRAN_START → IDLE,
                "整个会话结束, 二维码页恢复"), 故立刻上报会话结束,
               不再依赖手机随后断开 BLE(实测断连要 1~2s 后才来)。
               注意: 51/52 只是"本路文件结束", 绝不能在此上报会话结束 */
            cast_notify_event(SV_CAST_EVT_SESSION_END);
        } else if (cmd == (sv_uint16_t)SV_CAST_CMD_FILE_END_REQ) {
            /* 51 文件结束请求 = 本路文件收全(投屏: 一帧资源; OTA: 整个镜像1),
               上报 FILE_END 让应用落盘/校验; **不能**在此上报会话结束(53 才是) */
            cast_notify_event(SV_CAST_EVT_FILE_END);
        } else {
            /* 其余请求无需额外上下文, 直接回固定应答 */
        }

        cast_queue_reply(s_handshake[i].rsp_cmd, s_handshake[i].pl,
                         s_handshake[i].pl_len);
        return SV_CAST_OK;
    }

    /* --- 2) 需按负载内容/运行上下文处理的命令 --- */
    switch (cmd) {
    case SV_CAST_CMD_REBOOT_REQ:
        /* TODO: 负载 Is reboot=1 时车机应重启并主动断线(重连后由手机重发下一条),
           重启动作未接入(需平台重启接口), 当前仅记录 */
        SV_LOG_INFO("[CAST] reboot req, TODO: reboot action not wired");
        break;

    case SV_CAST_CMD_DATA_PKT:
    {
        /* 59 连续数据包 (§3.2.22 DFU_FILE_CONTINUAL_PACKET): 12B 包头位于 4B 内层头之后;
           负载长度字段大于实收字节时只取实收, 避免越界读 */
        sv_uint32_t avail = len - (sv_uint32_t)SV_CAST_HDR_LEN;
        sv_uint32_t use   = ((sv_uint32_t)pl_len < avail) ? (sv_uint32_t)pl_len : avail;

        if ((sv_uint32_t)pl_len > avail) {
            SV_LOG_INFO("[CAST] 59 len field %u > rx %u, use rx",
                        (unsigned int)pl_len, (unsigned int)avail);
        }

        /* pl_len 为 uint16 字段, 故 use <= 65535, 收窄安全 */
        cast_on_data_pkt(&data[SV_CAST_HDR_LEN], (sv_uint16_t)use);
        break;
    }

    case SV_CAST_CMD_LINK_CHK_RSP:
        /* 36 链路检查应答: 本层尚未发起 CMD 35 链路检查, 故仅记录
           (协议 ④: 车机在收到 36 之前会忽略一切数据包) */
        SV_LOG_INFO("[CAST] link check rsp");
        break;

    case SV_CAST_CMD_APP_DATA:
    {
        /* 70 应用数据 (§10): 负载 = **完整 V0.8 帧**(55 AA … crc16), 不是裸 TLV;
           长度字段大于实收字节时只取实收, 避免越界读 */
        sv_uint32_t avail = len - (sv_uint32_t)SV_CAST_HDR_LEN;
        sv_uint32_t use   = ((sv_uint32_t)pl_len < avail) ? (sv_uint32_t)pl_len : avail;

        cast_on_app_data(&data[SV_CAST_HDR_LEN], (sv_uint16_t)use);
        break;
    }

    default:
        SV_LOG_INFO("[CAST] rx unhandled cmd=%u", (unsigned int)cmd);
        break;
    }

    return SV_CAST_OK;
}

sv_cast_screen_err_t sv_cast_screen_send(void)
{
    sv_uint16_t sent = 0U;

    if (s_cast.inited == 0U) {
        return SV_CAST_ERROR_NOT_INIT;
    }

    /* 逐条取出发送, 一轮把环清空; 环空 = 无待发(正常空闲);
       环内帧来自两处: 收到的请求对应的应答、以及应用触发上报(flush)登记的 CMD 70 */

    while (cast_tx_used() != 0U) {
        sv_uint16_t tail = s_cast.tx_tail;
        sv_uint16_t frame_len;
        sv_uint16_t rec_len;
        sv_uint16_t cmd;
        sv_int32_t  ret;

        /* 1) 尾部跳转标记: 上一条记录之后剩余空间放不下整条, 生产者已绕回环头 */
        if (s_cast.tx_ring[tail] == (sv_uint8_t)SV_CAST_TX_REC_MARK) {
            s_cast.tx_tail = 0U;
            continue;
        }

        /* 2) 帧长闸门: 合法 = 传输层头 + 内层包(>=4B) ~ 上限, 且记录须落在环内
              连续区间(生产者保证不跨尾); 越界说明环内容被破坏 → 清空重新开始 */
        frame_len = (sv_uint16_t)s_cast.tx_ring[tail];
        rec_len   = (sv_uint16_t)(SV_CAST_TX_REC_PREFIX_LEN + frame_len);

        if ((frame_len < (sv_uint16_t)(SV_CAST_SCREEN_TP_HDR_LEN + SV_CAST_HDR_LEN))
            || (frame_len > (sv_uint16_t)(SV_CAST_SCREEN_PKT_MAX
                                          + SV_CAST_SCREEN_TP_HDR_LEN))
            || (rec_len > cast_tx_used())
            || ((sv_uint16_t)(tail + rec_len) > (sv_uint16_t)SV_CAST_SCREEN_TX_RING_SIZE)) {
            s_cast.tx_fail++;
            SV_LOG_INFO("[CAST] tx ring broken: tail=%u frame_len=%u, clear ring",
                        (unsigned int)tail, (unsigned int)frame_len);
            s_cast.tx_tail = s_cast.tx_head;
            break;
        }

        cmd = cast_rd_u16(&s_cast.tx_ring[tail + SV_CAST_TX_REC_PREFIX_LEN
                                          + SV_CAST_SCREEN_TP_HDR_LEN]);   /* 跳过 cate_id */

        /* 3) 直接下发环内连续字节(无中转拷贝): 发送期间本记录保持占用,
              生产者写不到它(环满时只能丢弃新帧), 故不会被改坏 */
        ret = s_cast.send_fn(&s_cast.tx_ring[tail + SV_CAST_TX_REC_PREFIX_LEN],
                             frame_len);

        /* 4) 发送后释放本记录: 成功/失败都释放, 保证环不卡死; 失败则停止本轮,
              剩余帧留到下一轮(与"失败不回滚"语义一致, 该帧丢弃) */
        s_cast.tx_tail = cast_tx_advance(tail, rec_len);

        if (ret == (sv_int32_t)SV_CAST_OK) {
            s_cast.tx_cnt++;
            sent++;
#if (SV_CAST_LOG_PER_PKT != 0)
            SV_LOG_INFO("[CAST] tx cmd=%u frame=%u (incl tp hdr, cnt=%u left=%u)",
                        (unsigned int)cmd, (unsigned int)frame_len,
                        (unsigned int)s_cast.tx_cnt, (unsigned int)cast_tx_used());
#endif
        } else {
            s_cast.tx_fail++;
            SV_LOG_INFO("[CAST] tx failed cmd=%u frame=%u ret=%d (frame dropped)",
                        (unsigned int)cmd, (unsigned int)frame_len, (int)ret);
            break;
        }
    }

    return (sent != 0U) ? SV_CAST_OK : SV_CAST_ERROR;
}

const sv_cast_screen_ctx_t *sv_cast_screen_get_ctx(void)
{
    return &s_cast;
}
