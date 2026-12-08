/**
 * @file app_ble.c
 * @brief BLE 投屏应用：BLE 链路接入 + SOL2.0 协议回调 + 周期上报任务
 *
 * 分层：
 *   app_bt.c          : 经典蓝牙 Server 启动 / 事件 / 数据缓存
 *   app_ble.c         : BLE 投屏链路、协议回调、控制与上报（本文件）
 *   app_ble_nv.c      : BLE 投屏帧攒帧与 LVGL 上屏
 *   sv_cast_screen.c  : SOL2.0 协议解析 / 应答组包
 */

#include "app_ble.h"
#include "app_ble_nv.h"
#include "common_typedefs.h"
#include "common_log.h"
#include "sv_os.h"
#include "sv_server_bluetooth.h"
#include "sv_cast_screen.h"
#include "custom/app_main_page.h"   /* hmi_var_get_* / hmi_var_set_turn_light */
#include <string.h>

/* ---- 车锁运行态 ---- */
static volatile sv_uint8_t  s_ble_lock_state;    /* 0=上锁 / 1=解锁 */
static volatile sv_uint8_t  s_ble_lock_pending;  /* 1=锁状态待上报 */
static volatile sv_uint32_t s_ble_lock_ms;       /* 解锁时刻(ms) */
static sv_bt_event_ble_state_t s_ble_state;      /* BLE 链路状态缓存 (事件回调更新) */

/** @brief CMD 70 上报要求的最小 ATT MTU */
#define APP_BLE_REPORT_MTU_MIN     208U

/** @brief BLE 周期任务参数 */
#define APP_BLE_POLL_MS            20U
#define APP_BLE_TASK_STACK_SIZE    8192U
#define APP_BLE_TASK_PRIORITY      4U

static sv_uint8_t s_ble_inited;

/* ======================================================================
 * 投屏链路接入 (注入 sv_cast_screen 的发送/数据/会话回调)
 *   下行: sv_cast_screen_send() → app_ble_send(): 把中间件组好的整帧下沉给 Server
 *         (组包 = 传输层 cate_id 头 + 内层命令包, 已在中间件内完成)
 *   上行: BLE 数据回调 → 按 cate_id 分流 → sv_cast_screen_recv()
 *                        → (中间件解析) → app_ble_nv 攒帧 → LVGL 线程上屏
 * ====================================================================== */

/**
 * @brief 投屏下行发送回调 (注入给投屏中间件, 即"实际链路发送")
 * @param[in] frame 中间件组好的完整下行帧: [cate_id 1B][内层命令包]
 * @param[in] len   完整帧长度(字节, 含首字节 cate_id)
 * @return SV_CAST_OK:已交给 Server; 其他:Server 错误码(负值)
 * @note 本函数只做"转发 + 错误码映射": 组包(补 cate_id)已由中间件完成,
 *       收到的缓冲即中间件的待发帧缓冲, 无需再拷贝一次
 * @note 帧首字节 cate_id 由 Server 透传至 HAL; 其后 [flag]/[serialLen] 两字节
 *       由 SDK 的串行传输服务拼装(多包一层会被判为 CMD=1)
 * @note 在任务上下文被中间件调用: 链路发送是"发消息 + 等协议栈回执"的同步调用,
 *       严禁改到 BLE 回调里调用
 * @note 发送失败由中间件统一记录(本函数只回传错误码, 不重复打日志)
 */
static sv_int32_t app_ble_send(const sv_uint8_t *frame, sv_uint16_t len)
{
    sv_bluetooth_err_t ret = sv_server_bluetooth_ble_send(frame, (sv_uint32_t)len);

    /* 诊断: 下行帧 + Server 返回值。
       ret == SV_BT_OK 只代表"已交给协议栈", 不代表空口已发出;
       若手机侧收不到, 需要对这份 hex 与手机侧 ▼RX 对照, 确认到底哪一步丢了 */
    if (frame != SV_NULL) {
        SV_LOG_INFO("APP_BLE: cast tx len=%u ret=%d hex=%02X %02X %02X %02X | %02X %02X %02X %02X",
                    (unsigned int)len, (int)ret,
                    (unsigned int)((len > 0U) ? frame[0] : 0U),
                    (unsigned int)((len > 1U) ? frame[1] : 0U),
                    (unsigned int)((len > 2U) ? frame[2] : 0U),
                    (unsigned int)((len > 3U) ? frame[3] : 0U),
                    (unsigned int)((len > 4U) ? frame[4] : 0U),
                    (unsigned int)((len > 5U) ? frame[5] : 0U),
                    (unsigned int)((len > 6U) ? frame[6] : 0U),
                    (unsigned int)((len > 7U) ? frame[7] : 0U));
    }

    return (ret == SV_BT_OK) ? (sv_int32_t)SV_CAST_OK : (sv_int32_t)ret;
}

/** @brief CMD 47 file_type 取值: 1 = 投屏资源, 3 = OTA_BIN (投屏/OTA 复用同一会话) */
#define APP_BLE_FILE_TYPE_CAST      1U
#define APP_BLE_FILE_TYPE_OTA       3U

/**
 * @brief 文件开始回调 (CMD 47) — 由投屏中间件在收到 47 时调用
 * @param[in] file_type   文件类型: 1 = 投屏资源, 3 = OTA_BIN
 * @param[in] file_index  文件序号(单文件为 0)
 * @param[in] file_length 文件总长(字节)
 * @param[in] pkt_count   分包数
 * @param[in] already_len 断点续传已发字节数(全新为 0)
 * @return CMD 48 的 result: 0 = 允许开始; 非 0 = 拒收(原值回给手机)
 * @note 在 BLE 协议栈回调上下文执行: 只做判断/置标志, 禁止阻塞与耗时操作
 * @note 投屏(1)与 OTA(3)复用同一套 40~53 会话, 靠 file_type 分流;
 *       OTA 数据链(落盘/校验/升级)尚未接入, 此处**显式拒收**, 否则 OTA_BIN
 *       会被当成投屏帧送进 app_ble_nv 解码, 上屏必然是花屏
 */
static sv_uint16_t app_ble_file_start(sv_uint8_t file_type,
                                       sv_uint32_t file_index,
                                       sv_uint32_t file_length,
                                       sv_uint32_t pkt_count,
                                       sv_uint32_t already_len)
{
    SV_LOG_INFO("APP_BLE: cast file start type=%u idx=%u len=%u pkt=%u already=%u",
                (unsigned int)file_type, (unsigned int)file_index,
                (unsigned int)file_length, (unsigned int)pkt_count,
                (unsigned int)already_len);

    switch (file_type) {
    case APP_BLE_FILE_TYPE_OTA:
        /* TODO: OTA 接入点 —— 在此登记镜像(总长/分包数/续传偏移)并与 OTA 模块对接;
           接入前一律拒收, 让手机侧明确失败而不是把固件当图像解 */
        SV_LOG_INFO("APP_BLE: OTA file refused (OTA path not wired)");
        return 1U;

    case APP_BLE_FILE_TYPE_CAST:
    default:
        return 0U;  /* 投屏资源(及其它未定义类型): 允许开始, 等价于未注入本回调 */
    }
}

/**
 * @brief 投屏会话事件回调 (注入给投屏中间件)
 * @param[in] evt 会话事件 (开始/结束/文件收全)
 * @note 在 BLE 协议栈回调上下文执行: 只做状态复位(置标志), 不碰 LVGL
 * @note SESSION_START = 清除上一会话残留(避免跨会话拼接);
 *       SESSION_END   = 收起画面(app_ble_nv 内置标志, 实际收起在 LVGL 线程执行);
 *       FILE_END      = 本路文件收全, **不得 reset** —— 攒帧缓冲里正是刚收全的
 *                       数据, 复位会把它丢掉; 会话结束以 53(SESSION_END) 为准
 */
static void app_ble_event(sv_cast_screen_evt_t evt)
{
    switch (evt) {
    case SV_CAST_EVT_SESSION_START:
        SV_LOG_INFO("APP_BLE: cast session start");
        app_ble_nv_reset();
        break;

    case SV_CAST_EVT_SESSION_END:
        SV_LOG_INFO("APP_BLE: cast session end");
        app_ble_nv_reset();
        break;

    case SV_CAST_EVT_FILE_END:
        SV_LOG_INFO("APP_BLE: cast file recv complete");
        break;

    default:
        SV_LOG_INFO("APP_BLE: cast unknown evt=%d", (int)evt);
        break;
    }
}

/* ======================================================================
 * CMD 70 上报 (车机 → App 数据通道)
 *   协议: dox/投屏协议/数据协议流程.md §10; type id / 周期: V0.8 §3.1 / §3.2
 *   分工: **计时在本层** —— app_ble_task 自己数节拍(200ms 帧 / 1s 帧, 与 V0.8
 *         §3.1 分组一致; 中间件不介入计时); 到点用
 *         sv_cast_screen_report_write(type id, &值) 写各项值(data 值长度由中间件
 *         按 id 查定长表决定), 再触发一次 report_flush 拼帧压入待发环,
 *         由 sv_cast_screen_send() 送出蓝牙
 * ====================================================================== */

/** @brief 上报节拍(ms): V0.8 §3.1 的 200ms 帧 */
#define APP_BLE_REPORT_200MS_PERIOD 200U
/** @brief 上报节拍(ms): V0.8 §3.1 的 1s 帧 */
#define APP_BLE_REPORT_1S_PERIOD    1000U

/** @brief 周期信号帧(车速/挡位/ODO 等)下发开关 —— 对齐 WiFi 链路 CAST_RPT_SIGNAL_ENABLE
 *  @note 0 = 关闭(当前): app_ble_report_200ms/1s 不采值、不入环;
 *        1 = 恢复。锁状态机(60s 自动回锁 / 翻转处理)与本开关无关, 照常执行。 */
#define APP_BLE_RPT_SIGNAL_ENABLE  0U

/** @brief 0x70 锁状态「事件上报」开关 —— 对齐 WiFi 链路 CAST_LOCK_REPORT_ENABLE
 *  @note 协议 §10.3.1: 0x70 是**事件驱动**(执行 0x39 后 ≤1s / 60s 自动回锁 / 状态翻转),
 *        不是周期发送。**必须保持 1** —— 若关掉, App 收不到开锁标识(71 只是"指令
 *        执行成功", 不是锁状态), 三段式确认会永远等不到第 2 步而超时关锁。
 *        WiFi 链路 2026-11-10 踩过这个坑, 本处保持恒开。 */
#define APP_BLE_LOCK_REPORT_ENABLE 1U

/** @brief 上报: 车速 type id (V0.8 §3.2, 1B, 单位 km/h) */
#define APP_BLE_TID_SPEED        0x01U
/** @brief 车速上报长度(字节) */
#define APP_BLE_SPEED_LEN        1U
/** @brief 车速有效上限 (V0.8 §3.3: 单字节信号无效值为 0xFF, 有效范围收为 0~0xFE) */
#define APP_BLE_SPEED_MAX        254U
/** @brief 车速无效值 */
#define APP_BLE_SPEED_INVALID    0xFFU

/** @brief 上报: ODO 总里程 type id (V0.8 §3.2, 4B, 单位 km) */
#define APP_BLE_TID_ODO          0x02U
/** @brief ODO 上报长度(字节) —— 须与中间件定长表里 0x02 的长度一致 */
#define APP_BLE_ODO_LEN          4U

/** @brief 上报: 短里程 A(小计) type id (V0.8 §3.2, 4B, km = 值/10) */
#define APP_BLE_TID_TRIP_A       0x03U
/** @brief 短里程 A 上报长度(字节) */
#define APP_BLE_TRIP_A_LEN       4U

/** @brief 上报: 平均油耗 A type id (V0.8 §3.2, 2B, km/L = 值/10) */
#define APP_BLE_TID_AVG_FUEL     0x04U
/** @brief 平均油耗 A 上报长度(字节) */
#define APP_BLE_AVG_FUEL_LEN     2U
/** @brief 平均油耗无效值 (V0.8 §3.3: 双字节无效值 0xFFFF)
 *  @note 演示期**不发**本值: 本工程暂无油耗信号, 先发 APP_BLE_AVG_FUEL_DEMO,
 *        使 App 端能显示正常数值; 接入真实信号后, 不适用车型再按 §3.3 发无效值 */
#define APP_BLE_AVG_FUEL_INVALID 0xFFFFU
/** @brief 平均油耗演示值: 5.0 km/L → 协议原始值 = 5.0 × 10 = 50 (0x0032) */
#define APP_BLE_AVG_FUEL_DEMO    50U

/** @brief 上报: 燃油量 type id (V0.8 §3.2, 1B, 0x00~0x0F 格数/状态) */
#define APP_BLE_TID_FUEL_LEVEL   0x09U
/** @brief 燃油量无效值 (0x0F, V0.7 已定义 Invalid) */
#define APP_BLE_FUEL_LEVEL_INVALID 0x0FU
/** @brief 燃油量演示值: 8 格 (有效范围 0x00~0x0E, 0x0F = 无效) */
#define APP_BLE_FUEL_LEVEL_DEMO    8U

/** @brief 上报: 水温表 type id (V0.8 §3.2, 1B, ℃ = 值-40) */
#define APP_BLE_TID_WATER_TEMP   0x0BU
/** @brief 水温无效值 (V0.8 §3.3: 单字节无效值 0xFF) */
#define APP_BLE_WATER_TEMP_INVALID 0xFFU
/** @brief 水温演示值: 90℃ → 协议原始值 = 90 + 40 = 130 (0x82) */
#define APP_BLE_WATER_TEMP_DEMO    130U

/** @brief 上报: 挡位 type id (V0.8 §3.2, 1B, 0x00=N … 0x06=6档) */
#define APP_BLE_TID_GEAR         0x0EU

/**
 * @brief 写一项上报值 (失败只记日志, 不中断本批)
 * @param[in] type_id 上报 type id (须在中间件定长表内, 否则会被拒绝)
 * @param[in] data    数据值首地址; 多字节值**须已转成大端**
 * @note 单项失败不影响其余项与本批触发: 缺项由 App 沿用上一帧
 * @note 只写值不发送: 本批各项写完后再调一次 report_flush 统一拼帧
 */
static void app_ble_report_put(sv_uint8_t type_id, const void *data)
{
    sv_cast_screen_err_t ret = sv_cast_screen_report_write(type_id, data);

    if (ret != SV_CAST_OK) {
        SV_LOG_INFO("APP_BLE: report write tid=0x%02X ret=%d",
                    (unsigned int)type_id, (int)ret);
    } else {
        /* 写入成功: 值已进中间件值表, 等本批末尾的 flush 统一拼帧 */
    }
}

/**
 * @brief 一个 200ms 上报节拍的数据更新 (更新各项值 → 触发拼帧)
 * @note 追加信号: 在"更新各项值"区加一行 app_ble_report_put(自己的 id, &值)——
 *       数据值长度由中间件按 type id 查定长表决定, 本层不必给长度;
 *       同节的多个 id 由末尾一次 flush 拼进同一帧(V0.8 §3.1 同周期同帧)
 * @note 传进去的缓冲必须与该 id 的长度一致(如 4B 的短里程用 4 字节大端数组),
 *       否则会多发字节或越界读
 * @note **多字节值须先转大端**(V0.8 §2.3 规则 5), 直接传 uint32 变量地址会发反
 * @note 车型不适用项按 V0.8 §3.3 传**无效值**(1B 0xFF / 2B 0xFFFF / 4B 0xFFFFFFFF)
 * @note 运行在 app_ble_task 上下文; 本函数只在 BLE 已连通(STREAMING)时被调用,
 *       故"连接上就开始上报"由 app_ble_task 的连接判断与本节拍共同保证
 */
static void app_ble_report_200ms(void)
{
    sv_cast_screen_err_t ret;
    sv_uint32_t          speed;
    sv_uint32_t          trip_raw;
    sv_uint8_t           speed_val[APP_BLE_SPEED_LEN];
    sv_uint8_t           avg_fuel_val[APP_BLE_AVG_FUEL_LEN];
    sv_uint8_t           trip_val[APP_BLE_TRIP_A_LEN];

    /* --- 1) 更新本周期各项值(只写中间件的值表, 不发送) --- */
    /* 车速 0x01: 1B, km/h (无效值 0xFF) */
    speed        = hmi_var_get_speed_kmh();
    speed_val[0] = (speed > APP_BLE_SPEED_MAX) ? APP_BLE_SPEED_INVALID
                                                : (sv_uint8_t)speed;
    app_ble_report_put(APP_BLE_TID_SPEED, speed_val);

    /* 挡位 0x0E: 1B, 0x00=N … 0x06=6档 (无效值 0x0F); 本工程为两个档位图标的演示值 */
    {
        sv_uint8_t gear_val = hmi_var_get_gear();

        app_ble_report_put(APP_BLE_TID_GEAR, &gear_val);
    }

    /* 水温表 0x0B: 1B, ℃ = 值-40; 暂无水温信号 → 发演示值 90℃(0x82),
       避免 App 收到 0xFF 按"不适用"不显示 */
    {
        sv_uint8_t water_val = (sv_uint8_t)APP_BLE_WATER_TEMP_DEMO;

        app_ble_report_put(APP_BLE_TID_WATER_TEMP, &water_val);
    }

    /* 平均油耗 A 0x04: 2B 大端, km/L = 值/10; 暂无油耗信号 → 演示值 5.0 km/L(0x0032) */
    avg_fuel_val[0] = (sv_uint8_t)((APP_BLE_AVG_FUEL_DEMO >> 8U) & 0xFFU);
    avg_fuel_val[1] = (sv_uint8_t)(APP_BLE_AVG_FUEL_DEMO & 0xFFU);
    app_ble_report_put(APP_BLE_TID_AVG_FUEL, avg_fuel_val);

    /* 短里程 A(小计) 0x03: 4B 大端, km = 值/10 (取值单位为 0.1km) */
    trip_raw    = hmi_var_get_trip_a_kmx10();
    trip_val[0] = (sv_uint8_t)((trip_raw >> 24U) & 0xFFU);
    trip_val[1] = (sv_uint8_t)((trip_raw >> 16U) & 0xFFU);
    trip_val[2] = (sv_uint8_t)((trip_raw >> 8U) & 0xFFU);
    trip_val[3] = (sv_uint8_t)(trip_raw & 0xFFU);
    app_ble_report_put(APP_BLE_TID_TRIP_A, trip_val);

    /* 燃油量 0x09: 1B, 0x00~0x0E 格数(0x0F = 无效); 暂无油量信号 → 演示值 8 格 */
    {
        sv_uint8_t fuel_val = (sv_uint8_t)APP_BLE_FUEL_LEVEL_DEMO;

        app_ble_report_put(APP_BLE_TID_FUEL_LEVEL, &fuel_val);
    }

    /* --- 2) 触发: 把本周期更新的项拼成 CMD 70 帧压入待发环(由 send 送出) --- */
    ret = sv_cast_screen_report_flush();
    if ((ret != SV_CAST_OK) && (ret != SV_CAST_ERROR)) {
        /* SV_CAST_ERROR = 本批无更新项, 属常态 */
        SV_LOG_INFO("APP_BLE: report flush ret=%d", (int)ret);
    }
}

/**
 * @brief 一个 1s 上报节拍的数据更新 (慢变量: ODO 等 → 触发拼帧)
 * @note 追加信号: 与 200ms 节拍同理, 加一行 app_ble_report_put(自己的 id, &值);
 *       同节的多个 id 由末尾一次 flush 拼进同一帧(V0.8 §3.1 同周期同帧)
 * @note **多字节值必须先转成大端**再交给中间件(V0.8 §2.3 规则 5: 数据值大端,
 *       与内层头的小端相反) —— 直接传 uint32 变量的地址会把字节序发反
 * @note V0.8 §3.1 的 1s 帧还包括短里程 / 续航 / 油耗 / 保养里程等, 接数据源后按行追加
 */
static void app_ble_report_1s(void)
{
    sv_cast_screen_err_t ret;
    sv_uint32_t          odo_km;
    sv_uint8_t           odo_val[APP_BLE_ODO_LEN];

    /* --- 1) 更新本周期各项值(只写中间件的值表, 不发送) --- */
    odo_km     = hmi_var_get_odo_km();
    /* ODO 0x02: 4B, km; 逐字节转大端(高字节在前) */
    odo_val[0] = (sv_uint8_t)((odo_km >> 24U) & 0xFFU);
    odo_val[1] = (sv_uint8_t)((odo_km >> 16U) & 0xFFU);
    odo_val[2] = (sv_uint8_t)((odo_km >> 8U) & 0xFFU);
    odo_val[3] = (sv_uint8_t)(odo_km & 0xFFU);
    app_ble_report_put(APP_BLE_TID_ODO, odo_val);

    /* --- 2) 触发: 把本周期更新的项拼成 CMD 70 帧压入待发环(由 send 送出) --- */
    ret = sv_cast_screen_report_flush();
    if ((ret != SV_CAST_OK) && (ret != SV_CAST_ERROR)) {
        /* SV_CAST_ERROR = 本批无更新项, 属常态 */
        SV_LOG_INFO("APP_BLE: report flush ret=%d", (int)ret);
    }
}

/* ======================================================================
 * CMD 70 下发处理 (App → 车机)
 *   协议: §10.2(帧格式/payload = 完整 V0.8 帧) / §10.3(方向与 type id) / §10.5(必须应答)
 *   分工: 中间件拆 V0.8 帧后把 命令 id + data 段交本层(ctl_data_fn),
 *        本层按命令 id 分派: 0x0003 → TLV 控制项; 0x000A → 认证码;
 *        回调跑在 BLE 协议栈上下文 → 只置标志, 图标动作由 HMI 线程执行
 * ====================================================================== */

/** @brief 下发控制: 左转向灯 type id (V0.8 §3.2, 1B, 0=灭 / 1=**闪烁**) */
#define APP_BLE_CTL_TID_TURN_LEFT   0x33U
/** @brief 下发控制: 右转向灯 type id (V0.8 §3.2, 1B, 0=灭 / 1=**闪烁**) */
#define APP_BLE_CTL_TID_TURN_RIGHT  0x34U
/** @brief 下发控制: 双闪 type id (V0.8 §3.2, 1B, 0=灭 / 1=**闪烁**) */
#define APP_BLE_CTL_TID_HAZARD      0x35U
/** @brief TLV 项头长度: [type id 1B][数据长度 1B] (§10.2) */
#define APP_BLE_TLV_HDR_LEN         2U
/** @brief 转向灯/双闪数据值长度(字节) */
#define APP_BLE_CTL_VAL_LEN         1U
/** @brief 71 应答结果: 成功 (§10.5) */
#define APP_BLE_RESULT_OK           0

/* ---- 认证 (V0.8 命令 id 0x000A, 《数据协议流程》§10.2) ----
 * 认证码不再是 TLV type id, 而是命令 0x000A 的 data 段(16 Byte 定长);
 * 应答走 71, 其 data = 1 Byte 结果(§10.8 例 6) */

/** @brief 认证码字节数 (协议固定 16B) */
#define APP_BLE_AUTH_CODE_LEN       16U
/** @brief 71 应答结果: 认证通过 */
#define APP_BLE_AUTH_RESULT_OK      0
/** @brief 71 应答结果: 认证码错误 */
#define APP_BLE_AUTH_RESULT_BAD     1
/** @brief 71 应答结果: 认证码长度错误 */
#define APP_BLE_AUTH_RESULT_LEN     2

/** @brief 下发控制的当前状态 (只在 BLE 回调上下文读写, 无需加锁)
 *  @note 取值 = 协议原值: 0 = 灭 / 1 = 闪烁(车机自持闪烁, 不是常亮) */
static struct {
    sv_uint8_t turn_left;    /* 左转向灯: 0=灭 1=闪烁 */
    sv_uint8_t turn_right;   /* 右转向灯: 0=灭 1=闪烁 */
    sv_uint8_t hazard;       /* 双闪:     0=灭 1=闪烁 */
} s_cast_ctrl;

/* ----------------------------------------------------------------------
 * 远程开锁 / 车锁状态 (协议 03 §10.3.1)
 *   App → 车机: CMD 70 { 0x0003 变量写, TLV [39][01][动作] }
 *               动作 00=上锁 / 01=开锁 / 02=查询(不改状态)
 *   车机 → App: CMD 71 { result }  00=成功 / 01=失败 / 02=不支持 / 03=条件不满足
 *   车机 → App: CMD 70 { TLV [70][01][状态] }  00=已上锁 / 01=已解锁
 *               时机: 执行 0x39 后 ≤1s / 状态变化时
 *   业务约束: **周期上报的车辆数据 (0x01~0x32) 只在解锁状态发送**;
 *             上锁即停发, 且上锁瞬间要清掉"已写入未发送"的残留项,
 *             否则下一帧 flush 会把它们带出去, 绕过本门控。
 *             0x70 锁状态本身**不受**该门控 (上锁时也必须报 00)。
 * ---------------------------------------------------------------------- */

/** @brief TLV type id: 开锁指令 (App→车机) / 锁状态上报 (车机→App)
 *  @note 这是 V0.8 **data 段的 TLV type id**, 不是传输层命令号:
 *        传输层是 CMD 70(APP_DATA) / CMD 71(APP_DATA_ACK);
 *        协议表格里 0x70 与 CMD 70 数值相近, 容易看串 */
#define APP_BLE_CTL_TID_LOCK_CMD    0x39U   /* App→车机: 开锁指令 */
#define APP_BLE_TID_LOCK_STATE      0x70U   /* 车机→App: 锁状态  */

/** @brief 开锁动作取值 */
#define APP_BLE_LOCK_ACT_LOCK       0x00U   /* 上锁     */
#define APP_BLE_LOCK_ACT_UNLOCK     0x01U   /* 开锁     */
#define APP_BLE_LOCK_ACT_QUERY      0x02U   /* 查询状态 */

/** @brief 71 应答 result (协议 §10.3.1) */
#define APP_BLE_LOCK_RSP_OK         0       /* 成功         */
#define APP_BLE_LOCK_RSP_FAIL       1       /* 失败         */
#define APP_BLE_LOCK_RSP_UNSUP      2       /* 不支持       */
#define APP_BLE_LOCK_RSP_COND       3       /* 条件不满足   */

/** @brief 开锁后无动作自动上锁 (ms, 协议安全约束: 60s) */
#define APP_BLE_LOCK_AUTO_RELOCK_MS 60000U

/** @brief 控制 TLV 项命中类型 (供分发侧决定是否刷新灯光状态) */
#define APP_BLE_CTL_HIT_NONE        0U   /* 未命中(未知项/长度不符)  */
#define APP_BLE_CTL_HIT_LIGHT       1U   /* 命中灯光类, 需刷新显示   */
#define APP_BLE_CTL_HIT_LOCK        2U   /* 命中车锁类, 只回 71 结果 */

/* 前置声明: 锁状态上报由任务侧调用(recv 侧只置 pending) */
static void app_ble_lock_report(void);

/**
 * @brief 上报一次锁状态 (0x70), 写完立即 flush
 * @note 协议要求「执行 0x39 后 ≤1s 内必报」; 这里是同步组帧入环,
 *       下一次 sv_cast_screen_send() 就发出去, 远小于 1s
 * @note 不受「仅解锁才上报」门控限制 —— 上锁时的 00 也必须报
 * @note 上下文: 任务(app_ble_task), 与 report_write/flush 同一侧
 */
static void app_ble_lock_report(void)
{
#if (APP_BLE_LOCK_REPORT_ENABLE == 0U)
    /* 应急关闭口: 正常构建恒为 1。关掉后车机不再回报锁状态,
       App 三段式确认会超时关锁, 仅在定位协议问题时临时使用。 */
    return;
#else
    sv_uint8_t v = s_ble_lock_state;

    /* 本帧只允许含锁状态一项: 值表里可能还残留着已 report_write、尚未 flush 的
       车辆数据(dirty=1), 不清掉的话 flush 会把它们和 0x70 拼进同一帧一起发出去,
       "未解锁不上报"的门控就被绕过了 */
    (void)sv_cast_screen_report_clear();

    (void)sv_cast_screen_report_write((sv_uint8_t)APP_BLE_TID_LOCK_STATE, &v);
    (void)sv_cast_screen_report_flush();

    SV_LOG_INFO("APP_BLE: 0x70 lock report: %s", (v != 0U) ? "UNLOCKED" : "LOCKED");
#endif
}

/**
 * @brief 补发待上报的 0x70 锁状态 (任务每轮调用) —— 对齐 WiFi cast_lock_poll()
 * @note 三道约束(顺序不可换):
 *       ① MTU 未协商(mtu<208)时 **保留 pending 不消费** —— 重连时 MTU=23,
 *          若此时自动上锁触发 0x70, 19B 帧加 SDK flag/ATT 头顶到 MTU 边界,
 *          走分片路径破坏堆(2026-10-19 / 2026-11-23 两次 rt_memheap_free 断言)。
 *          等 MTU 交换完成(日志 "70 report start")后再补发, 帧才能安全下发。
 *       ② 未见效的 pending 一直保留, App 三段式确认需要这次 0x70。
 *       ③ 只在链路 STREAMING 时调用, 断连时 pending 由 reset 清掉。
 * @note 与"解锁才上报"门控无关: 上锁瞬间的 00 也必须报(协议 §10.3.1)。
 */
static void app_ble_lock_poll(void)
{
    if (s_ble_lock_pending == 0U) {
        return;
    }
    if ((*app_ble_get_state()).mtu < (sv_uint16_t)APP_BLE_REPORT_MTU_MIN) {
        return;                             /* 保留 pending, 等 MTU 到位补发 */
    }
    s_ble_lock_pending = 0U;
    app_ble_lock_report();
}

/**
 * @brief 执行一条开锁指令 (由 0x39 TLV 项调用)
 * @param[in] act 动作: 00 上锁 / 01 开锁 / 02 查询
 * @return 71 的 result 码: 0 成功 / 1 失败 / 3 条件不满足
 * @note 本车暂无锁体执行机构: 状态由软件维护, 接硬件时在标注处补驱动
 * @note 上下文: BLE 协议栈回调 —— 只改状态 + 置 pending, **不碰待发环**
 */
static sv_int16_t app_ble_lock_cmd(sv_uint8_t act)
{
    switch (act) {
    case APP_BLE_LOCK_ACT_LOCK:
        if (s_ble_lock_state != 0U) {
            s_ble_lock_state = 0U;
            s_ble_lock_ms    = 0U;
            /* TODO: 接锁体时在此下发上锁命令(GPIO/CAN) */
            SV_LOG_INFO("APP_BLE: lock cmd -> LOCKED");
        } else {
            /* 已是上锁态: 幂等, 但仍回一次状态 */
        }
        s_ble_lock_pending = 1U;
        return (sv_int16_t)APP_BLE_LOCK_RSP_OK;

    case APP_BLE_LOCK_ACT_UNLOCK:
        if (s_ble_lock_state == 0U) {
            /* TODO: 接锁体时在此下发开锁命令, 并做 P 档/车速 校验(不满足回 COND) */
            sv_uint32_t now_ms = (sv_uint32_t)sv_os_get_tick_ms();

            s_ble_lock_state = 1U;
            s_ble_lock_ms    = (now_ms != 0U) ? now_ms : 1U;   /* 0 是"未解锁"哨兵 */
            SV_LOG_INFO("APP_BLE: lock cmd -> UNLOCKED");
        } else {
            /* 已解锁: 幂等, 顺延自动上锁计时 */
            s_ble_lock_ms = (sv_uint32_t)sv_os_get_tick_ms();
        }
        s_ble_lock_pending = 1U;
        return (sv_int16_t)APP_BLE_LOCK_RSP_OK;

    case APP_BLE_LOCK_ACT_QUERY:
        /* 查询不改状态, 只回一次当前状态 */
        s_ble_lock_pending = 1U;
        SV_LOG_INFO("APP_BLE: lock cmd -> QUERY (%s)",
                    (s_ble_lock_state != 0U) ? "UNLOCKED" : "LOCKED");
        return (sv_int16_t)APP_BLE_LOCK_RSP_OK;

    default:
        SV_LOG_INFO("APP_BLE: lock cmd bad act=0x%02X", (unsigned int)act);
        return (sv_int16_t)APP_BLE_LOCK_RSP_FAIL;
    }
}

/**
 * @brief 车锁超时维护: 开锁后 60s 无动作自动上锁 (任务上下文, 每拍调用)
 * @note 必须放在上报门控**之前**: 上锁后门控会直接跳过本拍, 放后面就永远锁不上
 */
static void app_ble_lock_tick(void)
{
    sv_uint32_t now_ms;

    if ((s_ble_lock_state == 0U) || (s_ble_lock_ms == 0U)) {
        return;
    }

    now_ms = (sv_uint32_t)sv_os_get_tick_ms();
    if ((sv_uint32_t)(now_ms - s_ble_lock_ms) >= (sv_uint32_t)APP_BLE_LOCK_AUTO_RELOCK_MS) {
        s_ble_lock_state   = 0U;
        s_ble_lock_ms      = 0U;
        s_ble_lock_pending = 1U;              /* 由任务侧补发 0x70 */
        SV_LOG_INFO("APP_BLE: lock auto-relock (60s no action)");
    }
}

/**
 * @brief 应用一条下发控制 TLV 项
 * @param[in]  type_id 控制 type id (§10.3 App→车机 区间)
 * @param[in]  val     数据值首地址
 * @param[in]  val_len 数据值长度(字节)
 * @param[out] out_rsp 本项的 71 结果码(仅开锁类会改写; 可为 SV_NULL)
 * @return APP_BLE_CTL_HIT_NONE / _LIGHT / _LOCK (见命中类型宏)
 * @note 取值语义按 V0.8 §3.2: **1 = 闪烁(不是常亮)**, 0 = 灭;
 *       车机收到 1 后由 HMI 侧自持闪烁(见 hmi_task_100ms_turn_light), 收到 0 停止
 * @note 只改标志, 不碰 LVGL 与待发环: 本函数运行在 BLE 协议栈回调上下文
 * @note 未知/方向不符的 type id 必须静默忽略(§10.6 规则 4), 不报错、不应答错误
 */
static sv_uint8_t app_ble_ctl_apply(sv_uint8_t type_id, const sv_uint8_t *val,
                                     sv_uint8_t val_len, sv_int16_t *out_rsp)
{
    if ((val == SV_NULL) || (val_len != APP_BLE_CTL_VAL_LEN)) {
        return APP_BLE_CTL_HIT_NONE;    /* 指针空/长度与约定不符: 归入未知项忽略 */
    }

    switch (type_id) {
    case APP_BLE_CTL_TID_TURN_LEFT:
        s_cast_ctrl.turn_left = (val[0] != 0U) ? 1U : 0U;
        return APP_BLE_CTL_HIT_LIGHT;

    case APP_BLE_CTL_TID_TURN_RIGHT:
        s_cast_ctrl.turn_right = (val[0] != 0U) ? 1U : 0U;
        return APP_BLE_CTL_HIT_LIGHT;

    case APP_BLE_CTL_TID_HAZARD:
        s_cast_ctrl.hazard = (val[0] != 0U) ? 1U : 0U;
        return APP_BLE_CTL_HIT_LIGHT;

    case APP_BLE_CTL_TID_LOCK_CMD: {
        /* 远程开锁: 结果按项回给 App(0 成功 / 1 失败 / 3 条件不满足) */
        sv_int16_t rsp = app_ble_lock_cmd(val[0]);

        if (out_rsp != SV_NULL) {
            *out_rsp = rsp;
        }
        return APP_BLE_CTL_HIT_LOCK;
    }

    default:
        return APP_BLE_CTL_HIT_NONE;    /* 未知项: 静默忽略(§10.6 规则 4) */
    }
}

/* ----------------------------------------------------------------------
 * 认证流程 (V0.8 命令 id 0x000A, data = 16B 定长认证码)
 *   协议: 《数据协议流程》§10.2 ＋《激活码转认证码协议》
 *   规则: 车机持有激活码 A → 本地复算期望认证码 C[i] = ~A[i] (逐字节取反,
 *         长度不变) → 收到 App 下发的 16B 认证码后逐字节比对 → 一致置激活
 *         标志, 结果由 71 应答帧的 data(1 Byte)回给 App
 *   联调: 按《激活码转认证码协议》§11, A 固定写死两端、不出二维码、不经
 *         服务端; 正式流程须改回"车机生成 A 写入二维码 Act → App 上报服务端
 *         → 服务端核销后下发 C"
 * ---------------------------------------------------------------------- */

/** @brief 模拟激活码 A (联调期固定 16B: 0x00~0x0F, 协议 §11)
 *  @note 含 0x00, **不是可打印字符串**: 一律按字节序列比对, 不做字符集校验
 *  @note 【联调专用】联调结束后必须删除本表, 否则等于留下可绕过的后门 */
static const sv_uint8_t s_cast_activate_code[APP_BLE_AUTH_CODE_LEN] = {
    0x00U, 0x01U, 0x02U, 0x03U, 0x04U, 0x05U, 0x06U, 0x07U,
    0x08U, 0x09U, 0x0AU, 0x0BU, 0x0CU, 0x0DU, 0x0EU, 0x0FU,
};

/** @brief 认证运行态 (init 里建表, 之后只在 BLE 回调上下文读写, 无需加锁) */
static struct {
    sv_uint8_t expected[APP_BLE_AUTH_CODE_LEN]; /* 本地复算的期望认证码 ~A */
    sv_uint8_t activated;                        /* 1 = 已认证通过(仅本次上电有效) */
} s_cast_auth;

/**
 * @brief 认证态初始化: 由本地激活码复算期望认证码 C[i] = ~A[i]
 * @note 取反两次还原(~~A = A), 可作为算法自检; 不补零、不截断、与字节序无关
 * @note 上下文: app_bt_init 内(BLE 数据回调注册之前), 此后只在回调里读
 */
static void app_ble_auth_init(void)
{
    sv_uint32_t i = 0U;

    for (i = 0U; i < (sv_uint32_t)APP_BLE_AUTH_CODE_LEN; i++) {
        s_cast_auth.expected[i] = (sv_uint8_t)(~s_cast_activate_code[i]);
    }
    s_cast_auth.activated = 0U;
}

/**
 * @brief 校验 App 下发的认证码, 得出 CMD 71 应答的 1 Byte 结果
 * @param[in] code     认证码首地址(命令 0x000A 的 data 段)
 * @param[in] code_len 认证码长度(字节, 协议固定 16)
 * @return 71 应答结果: 0 = 通过 / 1 = 认证码错误 / 2 = 长度错误
 * @note 长度不符回 2(长度错)而非静默丢弃 —— 与 §10.8 例 6 的结果码表一致
 * @note 常量时间比较: 逐字节异或累加, 不因中途不等提前返回(避免时序侧信道)
 * @note 运行在 BLE 协议栈回调上下文: 只比对 + 置标志, 不阻塞、不碰 LVGL
 */
static sv_int16_t app_ble_auth_verify(const sv_uint8_t *code, sv_uint16_t code_len)
{
    sv_uint32_t i    = 0U;
    sv_uint8_t  diff = 0U;

    /* 前置校验: data 段必须是 16 Byte 定长认证码 */
    if ((code == SV_NULL) || (code_len != (sv_uint16_t)APP_BLE_AUTH_CODE_LEN)) {
        SV_LOG_INFO("APP_BLE: auth len=%u != %u, reply 2 (len err)",
                    (unsigned int)code_len, (unsigned int)APP_BLE_AUTH_CODE_LEN);
        return (sv_int16_t)APP_BLE_AUTH_RESULT_LEN;
    }

    for (i = 0U; i < (sv_uint32_t)APP_BLE_AUTH_CODE_LEN; i++) {
        diff |= (sv_uint8_t)(code[i] ^ s_cast_auth.expected[i]);
    }

    if (diff == 0U) {
        if (s_cast_auth.activated == 0U) {
            /* 首次认证通过: 置激活标志 */
            s_cast_auth.activated = 1U;
            SV_LOG_INFO("APP_BLE: auth OK, activated");
        } else {
            /* 已激活: 重复认证只回结果, 不重复执行认证 */
            SV_LOG_INFO("APP_BLE: auth OK, already activated");
        }
        return (sv_int16_t)APP_BLE_AUTH_RESULT_OK;
    } else {
        /* 认证码不一致: 回错误结果, 不改激活标志 */
        SV_LOG_INFO("APP_BLE: auth FAIL (code mismatch)");
        return (sv_int16_t)APP_BLE_AUTH_RESULT_BAD;
    }
}

/**
 * @brief 处理命令 0x0003(变量写)的 TLV data 段: 逐项分发到控制状态
 * @param[in] tlv TLV 序列首地址: [type id 1B][数据长度 1B][数据值 N B] × N
 * @param[in] len 序列可用长度(字节)
 * @return 71 应答的 1 Byte 结果: 默认 0(成功); 含开锁指令时取该指令的执行结果
 * @note 逐项遍历, 一项校验一项: 长度越界立即停止(绝不越界读)
 * @note 一帧可带多项(如"左转闪 + 双闪闪"), 各项独立生效, 互不影响
 * @note 同一帧重复 type id 按"首次为准"处理即可: 重复项只是再赋一次值
 * @note 运行在 BLE 协议栈回调上下文: 只置标志 + 一行日志, 禁止阻塞/碰 LVGL
 */
static sv_int16_t app_ble_ctl_apply_tlv(const sv_uint8_t *tlv, sv_uint16_t len)
{
    sv_uint32_t i       = 0U;
    sv_uint8_t  applied = 0U;
    sv_int16_t  rsp     = (sv_int16_t)APP_BLE_RESULT_OK;

    if ((tlv == SV_NULL) || (len == 0U)) {
        return rsp;                      /* 空 data(如握手项 0x00): 无控制内容 */
    }

    while (((sv_uint32_t)i + (sv_uint32_t)APP_BLE_TLV_HDR_LEN) <= (sv_uint32_t)len) {
        sv_uint8_t type_id = tlv[i];
        sv_uint8_t val_len = tlv[i + 1U];

        /* 本项数据值越界: 后续内容不可信, 停止解析(已解析项保留生效) */
        if (((sv_uint32_t)i + (sv_uint32_t)APP_BLE_TLV_HDR_LEN + (sv_uint32_t)val_len)
            > (sv_uint32_t)len) {
            SV_LOG_INFO("APP_BLE: 0003 tlv overflow tid=0x%02X vlen=%u off=%u/%u",
                        (unsigned int)type_id, (unsigned int)val_len,
                        (unsigned int)i, (unsigned int)len);
            break;
        }

        {
            sv_uint8_t hit = app_ble_ctl_apply(type_id, &tlv[i + APP_BLE_TLV_HDR_LEN],
                                                val_len, &rsp);

            if (hit == APP_BLE_CTL_HIT_LIGHT) {
                applied = 1U;
            } else if (hit == APP_BLE_CTL_HIT_LOCK) {
                /* 开锁指令: 只回 71 结果(已写入 rsp), 不涉及灯光显示 */
            } else {
                /* 未知 type id / 长度不符 / 手机侧数据(0x20~0x29): 忽略本项 */
            }
        }

        i = (sv_uint32_t)(i + (sv_uint32_t)APP_BLE_TLV_HDR_LEN + (sv_uint32_t)val_len);
    }

    if (applied != 0U) {
        /* 只置标志: 图标显隐由 LVGL 线程按 100ms 节拍应用(image_19/image_24) */
        hmi_var_set_turn_light(s_cast_ctrl.turn_left, s_cast_ctrl.turn_right,
                               s_cast_ctrl.hazard);
        SV_LOG_INFO("APP_BLE: 0003 ctl blink left=%u right=%u hazard=%u",
                    (unsigned int)s_cast_ctrl.turn_left,
                    (unsigned int)s_cast_ctrl.turn_right,
                    (unsigned int)s_cast_ctrl.hazard);
    } else {
        /* 本帧无可执行控制项(握手/手机侧数据): 不动作 */
    }

    return rsp;
}

/**
 * @brief CMD 70 应用数据处理 (注入给投屏中间件的 ctl_data_fn)
 * @param[in] cmd_id V0.8 帧的命令 id: 0x0003 变量写 / 0x000A 认证 …
 * @param[in] data   data 段首地址(0x0003 为 TLV 序列; 0x000A 为 16B 认证码)
 * @param[in] len    data 段长度(字节; 0 = 空 data, 如握手项)
 * @return 71 应答的 1 Byte 结果: >= 0 → 回 71(0 = 成功);
 *         < 0 → 本帧不回 71(未知命令按协议静默丢弃, §10.6 规则 4)
 * @note 命令 id 决定业务类型(§10.2), type id 只在 0x0003 的 TLV 内才有意义
 * @note 运行在 BLE 协议栈回调上下文: 只置标志 + 一行日志, 禁止阻塞/碰 LVGL
 * @note 应答(71)由中间件按本函数返回值统一组帧回, 本层不重复回; 业务动作由
 *       HMI 线程按 100ms 节拍应用(见 hmi_var_set_turn_light)
 */
static sv_int16_t app_ble_on_app_data(sv_uint16_t cmd_id, const sv_uint8_t *data,
                                       sv_uint16_t len)
{
    if (cmd_id == (sv_uint16_t)SV_CAST_V08_CMD_VAR_WRITE) {
        /* 0x0003 变量写: data = TLV 序列, 逐项分发到控制状态;
           71 结果由具体项决定(含 0x39 开锁指令时回其执行结果, 否则 0) */
        return app_ble_ctl_apply_tlv(data, len);
    } else if (cmd_id == (sv_uint16_t)SV_CAST_V08_CMD_AUTH) {
        /* 0x000A 认证: data = 16 Byte 定长认证码(非 TLV) */
        return app_ble_auth_verify(data, len);
    } else {
        /* 其余命令(0x0001 探测 / 方向不符 / 未定义): 静默丢弃, 不回 71 */
        SV_LOG_INFO("APP_BLE: 70 cmd=0x%04X ignored (no 71)", (unsigned int)cmd_id);
        return -1;
    }
}

/* ======================================================================
 * BLE 上行数据: 按 cate_id 分流
 *   链路: HAL(收完整帧) → BSP(透传) → Server(回调分发) → 本层(按 cate_id 分流)
 * ====================================================================== */

/**
 * @brief BLE 上行数据回调 — 由 Server 层收到完整帧后调用
 * @param data 数据句柄 (含 cate_id / data / len / seq; 指针仅在本次回调内有效)
 * @note 运行在 BLE 协议栈上下文: 只做识别与分流, 禁止阻塞/耗时操作;
 *       帧数据必须在本回调(或其调用的处理函数)内立即消费或自行拷贝
 * @note 通道识别依据 data->cate_id: 当前仅
 *       0x01 SV_BT_BLE_CATE_DFU  SOL2.0 投屏命令(交投屏中间件解析并登记应答)
 */
static void app_ble_data_callback(sv_bt_ble_data_t *data)
{
    sv_cast_screen_err_t ret;

    if ((data == SV_NULL) || (data->data == SV_NULL) || (data->len == 0U)) {
        return;
    }

    /* 诊断: 手机侧到底发来了什么。
       cate_id 是独立字段, hex 从**内层首字节(cmd)开始**, 不含 cate;
       对照手机侧 ▲TX: 这里没有记录 = 卡在 手机→车机 下行;
       这里有、手机侧却没有 ▼RX = 卡在 车机→手机 上行 */
    SV_LOG_INFO("APP_BLE: BLE rx cate=0x%02X len=%u hex=%02X %02X %02X %02X | %02X %02X %02X %02X",
                (int)data->cate_id, (unsigned int)data->len,
                (unsigned int)data->data[0],
                (unsigned int)((data->len > 1U) ? data->data[1] : 0U),
                (unsigned int)((data->len > 2U) ? data->data[2] : 0U),
                (unsigned int)((data->len > 3U) ? data->data[3] : 0U),
                (unsigned int)((data->len > 4U) ? data->data[4] : 0U),
                (unsigned int)((data->len > 5U) ? data->data[5] : 0U),
                (unsigned int)((data->len > 6U) ? data->data[6] : 0U),
                (unsigned int)((data->len > 7U) ? data->data[7] : 0U));

    switch (data->cate_id) {
    case SV_BT_BLE_CATE_DFU:    /* 0x01 SOL2.0 投屏命令(版本请求/初始化/数据包...) */
        /* 交中间件: 解析 + 按需登记应答(下发由 app_ble_task 调度);
           非法包/未初始化的原因由中间件内部记录, 此处只上报"未初始化"这类配置错误 */
        ret = sv_cast_screen_recv(data->data, data->len);
        if (ret == SV_CAST_ERROR_NOT_INIT) {
            SV_LOG_INFO("APP_BLE: cast screen not inited, drop BLE data");
        }
        break;

    default:
        SV_LOG_INFO("APP_BLE: BLE data unknown cate_id=0x%02X len=%u",
                    (int)data->cate_id, (unsigned int)data->len);
        break;
    }
}

/* ======================================================================
 * 蓝牙 App 任务 (投屏应答下发调度)
 *   下行链路: 本层 → Server(透传) → BSP(透传) → HAL(串行传输封装) → 手机
 *   上下文  : 发送只能在任务上下文执行(HAL 侧为"发消息+等协议栈回执"的同步调用,
 *             在 BLE 协议栈回调里调用会阻塞), 故回调只登记待发应答, 由本任务下发
 * ====================================================================== */

/** @brief 投屏应答下发轮询周期(ms): 任务按此周期把中间件待发应答发完 */
#define APP_BLE_POLL_MS       20U

/** @brief CMD 70 上报要求的最小 ATT MTU —— 已前置到文件头(见 APP_BLE_REPORT_MTU_MIN) */

static sv_thread_t s_app_ble_task_handle;

/**
 * @brief 蓝牙 App 任务 — 按周期检查并下发待发应答
 * @param arg 未使用
 * @note 下行节奏: 应答由收到的请求驱动(请求-应答); CMD 70 上报由本任务按两档节拍
 *       主动触发(200ms 帧 / 1s 帧, 计时在本层, 与中间件无关)
 * @note 上报前置条件(三道门禁, 任一不满足即不产生车辆数据上报帧):
 *       ① ble_state.state = SV_BT_BLE_STATE_STREAMING(链路已连接)
 *          —— 未连接时任何上行都不发, 含 0x70 锁状态;
 *       ② ble_state.mtu ≥ APP_BLE_REPORT_MTU_MIN(链路握手 = MTU 协商已完成);
 *       ③ s_ble_lock_state = 1(已解锁) —— 未解锁一帧车辆数据都不发(协议 03 §10.3.1)。
 *          注意 0x70 锁状态本身**不受③约束**: 上锁瞬间也要主动报 00。
 *       MTU 由 HAL 在 SIBLES_MTU_EXCHANGE_IND 时随状态一起上报, 未协商时为 23;
 *       门禁②只挡 70 上报, **不挡应答**(应答都是 ≤23B 小帧, 且握手期间就要发)
 * @note 实际发送在中间件的 send 接口内完成(任务上下文), 严禁改到 BLE 回调里调
 */
static void app_ble_task(void *arg)
{
    sv_cast_screen_err_t ret;
    sv_uint32_t          report_ms_200 = 0U;   /* 200ms 上报节拍计时(本层自管) */
    sv_uint32_t          report_ms_1s  = 0U;   /* 1s 上报节拍计时(本层自管)    */
    sv_uint8_t           mtu_hold      = 0U;   /* 1 = 已提示"等 MTU 协商"(防刷屏) */
    sv_uint8_t           report_ok     = 0U;   /* 1 = 本轮允许产生 70 上报帧      */
    sv_uint8_t           last_lock     = 0U;   /* 上一拍锁状态(初值 0 = 上锁, 与静态量一致) */

    (void)arg;

    while (1) {
        sv_os_delay_ms(APP_BLE_POLL_MS);

        /* 门禁一: BLE 链路已连接 —— 未连接时任何上行(含 0x70 锁状态)一律不发 */
        if (((*app_ble_get_state()).is_valid == 0U) ||
            ((*app_ble_get_state()).state != SV_BT_BLE_STATE_STREAMING)) {
            report_ms_200 = 0U;                /* 断开: 节拍复位, 重连从头计时 */
            report_ms_1s  = 0U;
            mtu_hold      = 0U;
            continue;
        }

        /* 开锁后 60s 无动作自动上锁: 必须早于上报门禁 —— 上锁后本拍会跳过上报,
           放在后面就永远锁不上(协议 03 §10.3.1 安全约束) */
        app_ble_lock_tick();

        /* 锁状态待上报(0x39 指令 / 自动上锁触发): 由 app_ble_lock_poll() 补发。
           对齐 WiFi cast_lock_poll(); poll 内部带 MTU 门禁, MTU=23 时保留 pending,
           等协商完成后再发, 避免重连瞬间发 0x70 走 SDK 分片破坏堆 */
        app_ble_lock_poll();

        /* 锁状态翻转处理:
           解锁 -> 节拍复位, 让首帧立刻发出;
           上锁 -> 丢掉值表里"已写入未发送"的车辆数据, 保证一帧都不多发 */
        if (s_ble_lock_state != last_lock) {
            last_lock     = s_ble_lock_state;
            report_ms_200 = 0U;
            report_ms_1s  = 0U;
            if (s_ble_lock_state == 0U) {
                (void)sv_cast_screen_report_clear();
                SV_LOG_INFO("APP_BLE: 70 report disabled (locked), pending items dropped");
            } else {
                SV_LOG_INFO("APP_BLE: 70 report enabled (unlocked)");
            }
        }

        /* 门禁二: 只有链路握手(MTU 协商)完成才**产生 70 上报帧**。
           连接建立 ≠ MTU 协商完成: 连接事件里 MTU 仍是默认 23, MTU 交换是此后
           由手机主动发起的独立过程; 未完成时 200B 级帧会被迫走 SDK 分片,
           实机已复现该路径破坏堆(rt_memheap_free 断言)。
           本门禁只挡"上报", **不挡应答** —— 握手应答(41/44…)本身就是协商前后
           要发的, 且都是 ≤23B 小帧(由 HAL 的单包闸门兜底) */
        if ((*app_ble_get_state()).mtu >= APP_BLE_REPORT_MTU_MIN) {
            report_ok = 1U;
            if (mtu_hold != 0U) {
                mtu_hold = 0U;
                SV_LOG_INFO("APP_BLE: 70 report start: mtu=%u",
                            (unsigned int)(*app_ble_get_state()).mtu);
                /* MTU 刚到位: 立刻补发之前挂起的锁状态(重连时挂起的自动回锁
                   0x70 在这里发出, 此时单包容量已够, 不会走 SDK 分片) */
                app_ble_lock_poll();
            } else {
                /* 门禁一直就绪 */
            }
        } else {
            report_ok = 0U;
            if (mtu_hold == 0U) {
                mtu_hold = 1U;
                SV_LOG_INFO("APP_BLE: 70 report hold: mtu=%u < %u (等 MTU 协商完成)",
                            (unsigned int)(*app_ble_get_state()).mtu,
                            (unsigned int)APP_BLE_REPORT_MTU_MIN);
            } else {
                /* 已提示过: 继续等待, 不重复打日志 */
            }
            report_ms_200 = 0U;                /* 放行后从完整周期开始 */
            report_ms_1s  = 0U;
        }

        /* 门禁三: 已解锁才允许产生车辆数据上报帧(上锁一帧都不发) */
        if ((report_ok != 0U) && (s_ble_lock_state != 0U)) {
            /* 1) 上报节拍到点: 分组更新各项值 → 触发拼帧入待发环(V0.8 §3.1 分帧) */
            report_ms_200 += APP_BLE_POLL_MS;
            report_ms_1s  += APP_BLE_POLL_MS;

            if (report_ms_200 >= APP_BLE_REPORT_200MS_PERIOD) {
                report_ms_200 = 0U;
#if (APP_BLE_RPT_SIGNAL_ENABLE != 0U)
                app_ble_report_200ms();
#endif
            } else {
                /* 未到 200ms 节拍: 本轮不发 200ms 帧 */
            }

            if (report_ms_1s >= APP_BLE_REPORT_1S_PERIOD) {
                report_ms_1s = 0U;
#if (APP_BLE_RPT_SIGNAL_ENABLE != 0U)
                app_ble_report_1s();
#endif
            } else {
                /* 未到 1s 节拍: 本轮不发 1s 帧 */
            }
        } else {
            /* 门禁未开(MTU 未就绪 / 未解锁): 节拍复位, 不发任何车辆数据帧 */
            report_ms_200 = 0U;
            report_ms_1s  = 0U;
        }

        /* 2) 把待发帧(应答 + 上报)按帧发完(环空则立即返回)。
           无待发(SV_CAST_ERROR)属常态; 其余失败详情由中间件记录 */
        ret = sv_cast_screen_send();
        if ((ret != SV_CAST_OK) && (ret != SV_CAST_ERROR)) {
            SV_LOG_INFO("APP_BLE: cast reply send ret=%d", (int)ret);
        }
    }
}



/* ======================================================================
 * 公共函数
 * ====================================================================== */

const sv_bt_event_ble_state_t *app_ble_get_state(void)
{
    return &s_ble_state;
}

void app_ble_on_state_event(const sv_bt_event_ble_state_t *state)
{
    if (state == SV_NULL) {
        return;
    }

    s_ble_state = *state;

    if ((state->is_valid != 0U) &&
        (state->state != SV_BT_BLE_STATE_STREAMING)) {
        (void)sv_cast_screen_reset();
        app_ble_nv_reset();
        s_ble_lock_pending = 0U;
        s_ble_lock_state   = 0U;
        s_ble_lock_ms      = 0U;
    }
}

void app_ble_init(void)
{
    sv_thread_cfg_t task_cfg;

    if (s_ble_inited != 0U) {
        return;
    }
    if (sv_server_bluetooth_check_state() == SV_FALSE) {
        SV_LOG_INFO("APP_BLE: BT server not initialized, BLE init skipped");
        return;
    }

    /* BLE 投屏协议中间件 + 攒帧模块 */
    app_ble_auth_init();
    {
        sv_cast_screen_init_cfg_t cast_cfg = { 0 };
        cast_cfg.send_fn     = app_ble_send;
        cast_cfg.data_fn     = app_ble_nv_on_data_pkt;
        cast_cfg.event_fn    = app_ble_event;
        cast_cfg.ctl_data_fn = app_ble_on_app_data;
        cast_cfg.file_fn     = app_ble_file_start;
        if (sv_cast_screen_init(&cast_cfg) != SV_CAST_OK) {
            SV_LOG_INFO("APP_BLE: cast screen init failed");
        }
    }
    app_ble_nv_init();

    /* BLE 上行数据通道 */
    if (sv_server_bluetooth_ble_reg_data_cb(app_ble_data_callback) != SV_BT_OK) {
        SV_LOG_INFO("APP_BLE: reg BLE data callback failed");
    }
    if (sv_server_bluetooth_ble_start() != SV_BT_OK) {
        SV_LOG_INFO("APP_BLE: BLE data channel start failed");
    }

    (void)memset(&task_cfg, 0, sizeof(task_cfg));
    task_cfg.name       = "app_ble";
    task_cfg.entry      = app_ble_task;
    task_cfg.arg        = SV_NULL;
    task_cfg.stack_size = APP_BLE_TASK_STACK_SIZE;
    task_cfg.priority   = APP_BLE_TASK_PRIORITY;
    if (sv_thread_create(&task_cfg).handle != SV_OS_NULL) {
        s_ble_inited = 1U;
        SV_LOG_INFO("APP_BLE: initialized");
    }
}
