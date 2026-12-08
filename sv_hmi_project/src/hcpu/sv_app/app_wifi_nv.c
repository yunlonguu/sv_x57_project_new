/**
 * @file app_wifi_nv.c
 * @brief WiFi 投屏上屏模块 (设备 SoftAP 热点 + TCP Server 收流 → LVGL 全屏显示)
 *
 * ============================================================================
 * 一、数据流与线程
 * ============================================================================
 *
 *   投屏端(手机/PC) 连本设备热点 → TCP 连入 :2025 (SV_WIFI_SERVER_PORT_CFG)
 *     → s_wifi_rx_entry()            [本模块收流线程: accept + recv, 写帧槽]
 *     → wifi_nv_get_frame()          [本模块: HMI 线程取帧]
 *     → wifi_nv_img_show()           [本模块: LVGL 全屏显示]
 *     → wifi_nv_release_frame()      [本模块: 换帧后归还旧槽]
 *
 *   本模块是独立完整的投屏模块: 初始化时自建 SoftAP 热点 + TCP Server,
 *   收流线程写帧槽, HMI(LVGL) 线程取帧上屏;
 *   只调 SDK 原厂接口 (rt_wlan_* 启热点, lwIP BSD socket 收流), 不经过 Server 层,
 *   也不调用项目 BSP/HAL 层函数 (仅引用板级配置宏常量)。
 *   app_wifi_ap.c 是另一个独立文件, 本模块不调用它。
 *
 * ============================================================================
 * 二、帧槽生命周期 (重要)
 * ============================================================================
 *
 *   帧槽三态: IDLE → READY → USING → IDLE。
 *   LVGL 的 lv_img_set_src() 只保存描述符指针, 绘制时才解码 (延迟解码),
 *   因此显示期间不得归还帧槽, 必须等下一帧完成上屏后再归还上一帧。
 *
 * ============================================================================
 * 三、上下文约束
 * ============================================================================
 *
 *   - app_wifi_nv_init()          : app_task_init() 上下文, 不碰 LVGL;
 *   - app_wifi_nv_display_update(): HMI(LVGL) 线程, 每 25ms 轮询;
 *   - app_wifi_nv_reset()         : 任意线程, 只置标志, 收起动作在 LVGL 线程执行。
 *
 * @note 帧协议: SOL2.0 投屏协议 (与参考 app_cast_wifi.c 一致):
 *       线上帧 = [cateID 1B][flag 1B][len 2B LE][cmd 2B LE][length 2B LE][payload];
 *       CMD59 的 payload = 12B 分片头 [total_len4][index4][data_len2][type1][rsv1] + 码流;
 *       按 total_len/index/type 组帧, 首包扫 FF D8 FF 跳过业务前导;
 *       握手命令(40/43/45/47/51/53)由本模块独立回固定应答 (不碰 sv_cast_screen 单例)。
 */

/* 57x 移植阶段不启用 WiFi (aic8800d40/SDIO2 适配后续单独进行):
   仅 58x 编译完整实现; 57x 编译下方 #else 的空壳函数, 保持链接可用 */
#include "sv_bsp_common_cfg.h"  /* 板级常量宏, 提供 SV_BSP_SOC_SF32LB57X 判断 */

#if defined(SV_BSP_SOC_SF32LB58X) || !defined(SV_BSP_SOC_SF32LB57X)

#include <rtthread.h>
#include <string.h>

#include "app_wifi_nv.h"
#include "common_typedefs.h"
#include "common_log.h"
#include "sv_os.h"              /* sv_thread / sv_mutex 接口 */
#include "sv_cast_screen.h"     /* SOL2.0 协议常量宏: CMD59 / 12B 包头 / 分片类型 (仅取宏, 不用其单例) */
#include "app_main_page.h"      /* hmi_var_set_turn_light: 转向灯/双闪控制 (与 app_bt.c 同路径) */
#include "app_screen_casting.h" /* sc_set_display_mode / SC_MODE_DASHBOARD: 退出投屏恢复主界面 */
#include "app_mem.h"            /* app_cache_calloc/app_cache_free: 帧池走 PSRAM, 不占系统堆 */

#include <wlan_mgnt.h>          /* SDK 原厂 WLAN 框架: rt_wlan_set_mode/start_ap/stop */

/* 调试: 打开 aic8800 wpa_supplicant 日志, 定位 "Start of WPA task failed" 根因。
   级别见 wpa_debug.h: MSG_EXCESSIVE=0, MSG_MSGDUMP=1, MSG_DEBUG=2, MSG_INFO=3...
   设为 MSG_DEBUG(2); 定位完后改回 MSG_INFO(3) 或删除。 */
extern int wpa_debug_level;
#define WIFI_NV_WPA_DEBUG_LEVEL   2   /* MSG_DEBUG */

#include "lvgl.h"

#ifdef RT_USING_LWIP
#include <lwip/sockets.h>
#endif

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief JPEG 标记字节 (ITU-T T.81 标记码) */
#define WIFI_NV_JPEG_SOI_0              0xFFU
#define WIFI_NV_JPEG_SOI_1              0xD8U
#define WIFI_NV_JPEG_EOI                0xD9U
#define WIFI_NV_JPEG_RST_MIN            0xD0U
#define WIFI_NV_JPEG_RST_MAX            0xD7U
#define WIFI_NV_JPEG_SOF_MIN            0xC0U
#define WIFI_NV_JPEG_SOF_MAX            0xCFU
#define WIFI_NV_JPEG_SOF_DHT            0xC4U
#define WIFI_NV_JPEG_SOF_JPG            0xC8U
#define WIFI_NV_JPEG_SOF_DAC            0xCCU

#define WIFI_NV_JPEG_SOF_FIELD_LEN      9U
#define WIFI_NV_JPEG_SOF_H_OFFSET       5U
#define WIFI_NV_JPEG_SOF_W_OFFSET       7U
#define WIFI_NV_MARKER_LEN              2U
#define WIFI_NV_SEG_LEN_BYTES           2U

/** @brief 帧槽四态 (对齐 app_bt_nv.c: NV_SLOT_FREE/FILLING/READY/DISPLAYING)
 *  @note DISPLAYING = 正被 LVGL/EPIC 异步绘制引用, 收流线程绝不覆盖, 防撕裂 */
#define WIFI_NV_SLOT_IDLE               0U   /* 空闲可写 (等价 FREE)        */
#define WIFI_NV_SLOT_FILLING            1U   /* 正在组装                    */
#define WIFI_NV_SLOT_READY              2U   /* 组帧完成待上屏              */
#define WIFI_NV_SLOT_DISPLAYING         3U   /* 正被 LVGL 引用, 不可覆盖    */

/** @brief 帧槽数量 / 单帧容量 / 收流缓冲
 *  @note 8 槽 (对齐参考工程 app_cast_wifi.c CASTV_BUF_CNT=8):
 *        收流(21fps)与显示(~12fps)解耦, 多缓冲吸收节拍差, 避免 3 槽下
 *        cur+prev 占用后无槽组帧导致 disp 被压低; PSRAM 8×128KB=1MB 充足 */
#define WIFI_NV_FRAME_SLOT_NUM          8U
/** @brief 收流缓冲: 必须 >= 4B 传输头 + 单条内层帧上限(24KB),
 *  @note CMD44 协商 packet_length_file=20480, 手机按此切包, 8KB 会导致首片溢出 */
#define WIFI_NV_RECV_BUF_SIZE           (4U + 24U * 1024U)
#define WIFI_NV_FRAME_MAX               SV_WIFI_FRAME_MAX

/** @brief 收流线程参数 */
#define WIFI_NV_RX_STACK_SIZE           2560U
#define WIFI_NV_RX_PRIORITY             5U
#define WIFI_NV_EXIT_WAIT_MS            200U

/* ======================================================================
 * SOL2.0 投屏协议 (与参考工程 app_cast_wifi.c 对齐, 仅在本文件内独立实现)
 * ====================================================================== */
/** @brief TCP 传输层头: [cateID 1B][flag 1B][len 2B 小端], len = 4 + payload */
#define WIFI_NV_TP_HDR_LEN               4U
#define WIFI_NV_TP_CATE                  0x01U   /* SV_BT_BLE_CATE_DFU: 投屏通道 */
#define WIFI_NV_TP_FLAG                  0x00U   /* 单包 (TCP 上恒为 0) */
/** @brief 内层头: [msg_id 2B 小端][length 2B 小端] */
#define WIFI_NV_INNER_HDR_LEN            4U
/** @brief CMD59 的 12B 分片头长度: [total_len4][index4][data_len2][type1][rsv1] */
#define WIFI_NV_PKT_HDR_LEN              12U
/** @brief 单条内层命令最大长度 (含 4B 内层头): 20480B 分片 + 12B 包头 + 余量 */
#define WIFI_NV_INNER_MAX                (24U * 1024U)
/** @brief CMD59 首包业务前导扫描上限 */
#define WIFI_NV_SOI_PROBE_LIMIT          64U

/** @brief 协议命令号 (十进制) */
#define WIFI_NV_CMD_VER_REQ              40U
#define WIFI_NV_CMD_VER_RSP              41U
#define WIFI_NV_CMD_FILE_INIT_REQ        43U
#define WIFI_NV_CMD_FILE_INIT_RSP        44U
#define WIFI_NV_CMD_INIT_DONE_REQ        45U
#define WIFI_NV_CMD_INIT_DONE_RSP        46U
#define WIFI_NV_CMD_FILE_START_REQ       47U
#define WIFI_NV_CMD_FILE_START_RSP       48U
#define WIFI_NV_CMD_FILE_END_REQ         51U
#define WIFI_NV_CMD_FILE_END_RSP         52U
#define WIFI_NV_CMD_TOTAL_END_REQ        53U
#define WIFI_NV_CMD_TOTAL_END_RSP        54U
#define WIFI_NV_CMD_DATA_RSP             50U
#define WIFI_NV_CMD_DATA_PKT             59U

/* ---- CMD70 控制 TLV / 车锁状态机 (与 app_bt.c 的 APP_CAST_* 逐值对齐) ---- */
/** @brief V0.8 命令 id (data 段解出的业务类型, 非传输层 cmd) */
#define WIFI_NV_V08_CMD_VAR_WRITE        0x0003U    /* 变量写: TLV 控制项 */
#define WIFI_NV_V08_CMD_AUTH             0x000AU    /* 认证: 16B 定长码 */
/** @brief 控制 TLV type id */
#define WIFI_NV_CTL_TID_TURN_LEFT        0x33U
#define WIFI_NV_CTL_TID_TURN_RIGHT       0x34U
#define WIFI_NV_CTL_TID_HAZARD           0x35U
#define WIFI_NV_CTL_TID_LOCK_CMD         0x39U      /* App→车机: 开锁指令 */
#define WIFI_NV_TID_LOCK_STATE           0x70U      /* 车机→App: 锁状态上报 */
/** @brief TLV 头 [type id 1B][len 1B] 与控制值长度 */
#define WIFI_NV_TLV_HDR_LEN              2U
#define WIFI_NV_CTL_VAL_LEN              1U
/** @brief 开锁动作 */
#define WIFI_NV_LOCK_ACT_LOCK            0x00U
#define WIFI_NV_LOCK_ACT_UNLOCK          0x01U
#define WIFI_NV_LOCK_ACT_QUERY           0x02U
/** @brief 71 结果码 */
#define WIFI_NV_LOCK_RSP_OK              0
#define WIFI_NV_LOCK_RSP_FAIL            1
/** @brief 开锁后自动回锁时间 (ms, 协议安全约束 60s) */
#define WIFI_NV_LOCK_AUTO_RELOCK_MS      60000U
/** @brief 控制 TLV 命中类型 */
#define WIFI_NV_CTL_HIT_NONE             0U
#define WIFI_NV_CTL_HIT_LIGHT            1U
#define WIFI_NV_CTL_HIT_LOCK             2U
/** @brief 认证码长度与结果 */
#define WIFI_NV_AUTH_CODE_LEN            16U
#define WIFI_NV_AUTH_RESULT_OK           0
#define WIFI_NV_AUTH_RESULT_BAD          1
#define WIFI_NV_AUTH_RESULT_LEN          2

/** @brief 帧率统计: 汇总周期(ms) 与 逐帧日志保留次数(前 N 帧便于首帧核对) */
#define WIFI_NV_FPS_PERIOD_MS            1000U
#define WIFI_NV_LOG_PER_FRAMES           3U

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/** @brief 显示帧槽
 *  @note 【修复 2026-11-30】每槽独立描述符 (对齐 app_bt_nv.c + 开机动画 lv_seqimg):
 *        lv_img_set_src() 存描述符指针, LVGL image cache 以 src 指针为 key;
 *        8 槽各有独立 dsc → src 地址不同 → 每帧强制重解码, 彻底消除
 *        3-dsc 轮转复用导致的"旧帧复活"(如倒计时 30 隔几帧又冒出来)。 */
typedef struct {
    sv_uint8_t     state;
    sv_uint32_t    len;
    sv_uint8_t    *buf;
    sv_uint32_t    ready_seq;          /* 组帧完成序号: get_frame 取最新 READY, 防多 READY 乱序 */
    lv_img_dsc_t   dsc;                /* 每槽独立描述符: src 地址不同, 强制重解码 */
} wifi_nv_slot_t;

/** @brief 模块运行上下文 */
typedef struct {
    sv_uint8_t       inited;        /* 模块已初始化              */
    sv_uint8_t       hide_req;      /* 收起请求 (非 LVGL 线程置位) */
    sv_uint8_t       has_frame;     /* cur_slot 是否有效          */
    volatile sv_uint8_t session_stopped; /* 会话已结束: 拒绝晚到分片上屏, 防画面复活 */

    /* 链路 */
    sv_int32_t       listen_fd;     /* TCP 监听句柄, <0 未建立    */
    sv_int32_t       conn_fd;       /* 已连接句柄, <0 未连接      */
    sv_thread_t      rx_task;       /* 收流线程                  */
    sv_uint8_t       rx_running;
    sv_uint8_t       rx_exited;
    sv_mutex_t       lock;          /* 保护 conn_fd 与帧槽状态    */

    /* 帧池 (动态分配, 避免大块 BSS) */
    sv_uint8_t      *frame_pool;
    wifi_nv_slot_t   slots[WIFI_NV_FRAME_SLOT_NUM];
    sv_uint32_t      cur_slot;      /* 当前显示持有的槽索引(仍在被 LVGL 引用) */
    sv_uint32_t      prev_slot;     /* 【修复 2026-11-30】上一帧槽: 延迟归还用 */
    sv_uint8_t       has_prev;      /* 【修复 2026-11-30】prev_slot 是否有效    */
    volatile sv_uint32_t frame_seq; /* 组帧完成序号递增源(收流线程写) */
    /* 【修复 2026-11-30】上屏序号门限: get_frame 只取 seq > last_shown_seq 的帧,
       杜绝从堆积的 READY 中取到比上次更旧的帧(旧帧复活/倒计时回跳)。 */
    sv_uint32_t      last_shown_seq;

    /* CMD59 分片组帧状态 (SOL2.0 协议; 按 total_len/index/type 组帧, 非 SOI/EOI) */
    sv_uint8_t       pkt_active;    /* 是否正在组一帧 JPEG        */
    sv_uint32_t      pkt_slot;      /* 组帧占用的帧槽索引         */
    sv_uint32_t      pkt_total;     /* 12B 头的 total_len         */
    sv_uint32_t      pkt_got;       /* 已拷贝的码流字节数         */
    sv_uint32_t      pkt_next_idx;  /* 下一个期望分片序号(从 2 开始) */
    sv_uint32_t      pkt_skip;      /* 首包业务前导跳过字节数     */

    /* LVGL 图片对象
       【修复 2026-11-30】描述符已移到每个 slot 内 (slot->dsc), 每帧 src 地址不同,
       配合投屏期间 lv_img_cache_set_size(1) (对齐开机动画), 消除旧帧复活。 */
    lv_obj_t        *img;
    sv_uint8_t       img_external;   /* 1=img 由 NV 页提供, hide 时只隐藏不删除 */

    /* CMD70 控制状态: recv 回调只写状态/置 pending, LVGL 线程轮询上报 */
    sv_uint8_t       lock_state;      /* 0=已上锁(默认) / 1=已解锁       */
    sv_uint8_t       lock_pending;    /* 1=0x70 锁状态待上报             */
    sv_uint32_t      lock_ms;         /* 解锁时刻(ms); 0=未解锁哨兵      */
    sv_uint8_t       turn_left;       /* 左转闪 0/1                      */
    sv_uint8_t       turn_right;      /* 右转闪 0/1                      */
    sv_uint8_t       hazard;          /* 双闪 0/1                        */
    sv_uint8_t       auth_expected[WIFI_NV_AUTH_CODE_LEN]; /* 期望认证码 ~A */
    sv_uint8_t       auth_activated;  /* 1=本次上电已认证通过            */

    /* 运行统计 (仅 HMI 线程写入) */
    sv_uint32_t      st_get;
    sv_uint32_t      st_disp_ok;
    sv_uint32_t      st_drop;
    sv_uint32_t      st_bytes;

    /* 帧率统计: 收流侧 (收流线程写, HMI 线程读, 单字写原子)
       st_ready_cnt  = 组帧完成总帧数
       st_ready_ms   = 上次组帧完成时刻(ms), 用于算帧间隔
       st_ready_gap  = 最近一帧间隔(ms)
       st_gap_min/max= 本统计周期帧间隔极值(抖动指标) */
    volatile sv_uint32_t st_ready_cnt;
    volatile sv_uint32_t st_ready_ms;
    volatile sv_uint32_t st_ready_gap;
    volatile sv_uint32_t st_gap_min;
    volatile sv_uint32_t st_gap_max;

    /* 帧率统计: HMI 线程侧 (每秒汇总一次) */
    sv_uint32_t      st_fps_tick;        /* 上次汇总时刻(ms)          */
    sv_uint32_t      st_ready_prev;      /* 上次汇总时的 ready 计数    */
    sv_uint32_t      st_disp_prev;       /* 上次汇总时的 disp 计数     */
    sv_uint8_t       st_log_left;        /* 剩余逐帧日志次数(前 N 帧)  */
} app_wifi_nv_var_t;

/** @brief 取帧结果 (替代旧 sv_wifi_frame_t, 仅模块内使用) */
typedef struct {
    sv_uint8_t *data;
    sv_uint32_t len;
    sv_uint32_t index;
} wifi_nv_frame_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

static app_wifi_nv_var_t s_wifi_nv;

/* 收流缓冲: 仅由 wifiNvRx 线程访问, 单一会话串行 recv, 不可重入。
   放 static 而非栈上: 8KB > 收流线程栈(2560B), 栈上分配会溢出死机。 */
static sv_uint8_t s_wifi_nv_rx_buf[WIFI_NV_RECV_BUF_SIZE];

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

static sv_uint8_t wifi_nv_jpeg_dim(const sv_uint8_t *data, sv_uint32_t len,
                                   sv_uint32_t *out_w, sv_uint32_t *out_h);
static sv_uint8_t wifi_nv_img_ensure(void);
static void       wifi_nv_img_show(wifi_nv_slot_t *slot,
                                   sv_uint32_t jpg_w, sv_uint32_t jpg_h);
static void       wifi_nv_hide(void);
static void       wifi_nv_store_frame(const sv_cast_screen_pkt_t *pkt);  /* CMD59 分片组帧 */
static sv_int32_t wifi_nv_alloc_slot(void);   /* 找可写槽: 优先 IDLE, 可抢 READY, 绝不抢 DISPLAYING */
static void       wifi_nv_slots_reset(void);  /* 会话结束: 强制归还所有槽(含 FILLING), 防再次导航无槽可用 */
static sv_uint8_t wifi_nv_get_frame(wifi_nv_frame_t *frame);
static void       wifi_nv_release_frame(wifi_nv_frame_t *frame);

/* SOL2.0 协议: 复用 sv_cast_screen 单例 (BLE/WiFi 互斥, 当前 BT 关闭故 WiFi 独占) */
static sv_int32_t wifi_nv_cast_send(const sv_uint8_t *frame, sv_uint16_t len);
static sv_uint8_t wifi_nv_cast_data(const sv_cast_screen_pkt_t *pkt, sv_uint32_t *new_index);
static void       wifi_nv_cast_event(sv_cast_screen_evt_t evt);
/* CMD70 控制状态机 (ctl_data_fn 在 recv 上下文调; tick/report 在 LVGL 线程调) */
static sv_int16_t wifi_nv_ctl_on_data(sv_uint16_t cmd_id, const sv_uint8_t *data, sv_uint16_t len);
static void       wifi_nv_ctl_init(void);
static void       wifi_nv_lock_tick(void);
static void       wifi_nv_lock_report(void);
static void       wifi_nv_fps_report(void);   /* HMI 线程每秒汇总收流/上屏帧率 */
static sv_int32_t wifi_nv_read_exact(sv_int32_t fd, sv_uint8_t *buf, sv_uint32_t want);
static void       wifi_nv_rx_entry(void *arg);
static sv_err_t   wifi_nv_link_init(void);
static void       wifi_nv_link_deinit(void);

/* ======================================================================
 * SOL2.0 协议: 复用 sv_cast_screen 单例的三个回调
 *   send_fn : 中间件组好的下行帧 [cate 1B][cmd2][len2][pl] → 补 4B TCP 头发出
 *   data_fn : CMD59 分片 → 本模块组帧 (中间件负责按 need_rsp 回 CMD50)
 *   event_fn: 会话起止 → 置收起/复位标志
 * ====================================================================== */

/**
 * @brief send_fn: 把中间件组好的下行帧补 4B TCP 头发出
 * @param[in] frame 中间件组好的帧 [cate 1B][cmd 2B LE][len 2B LE][payload]
 * @param[in] len   帧长
 * @note 线上帧 = [cate 1B][flag 1B][len 2B LE][cmd 2B LE][length 2B LE][payload]
 *       其中 len = 4 + payload_len = (传入 len) - 1 (去掉中间件的 1B cate 头)
 */
static sv_int32_t wifi_nv_cast_send(const sv_uint8_t *frame, sv_uint16_t len)
{
    sv_uint8_t  out[WIFI_NV_TP_HDR_LEN + WIFI_NV_INNER_HDR_LEN + 64U];
    sv_uint16_t inner_len;

    if ((frame == SV_NULL) || (len < (1U + WIFI_NV_INNER_HDR_LEN))
        || (len > sizeof(out)) || (s_wifi_nv.conn_fd < 0)) {
        return SV_ERROR;
    }
    inner_len = (sv_uint16_t)(len - 1U);            /* 去掉中间件 1B cate 头 */
    memset(out, 0, sizeof(out));
    out[0] = WIFI_NV_TP_CATE;                        /* cate = 0x01 */
    out[1] = WIFI_NV_TP_FLAG;                        /* flag = 0 */
    out[2] = (sv_uint8_t)(inner_len & 0xFFU);        /* len 小端 */
    out[3] = (sv_uint8_t)((inner_len >> 8U) & 0xFFU);
    (void)memcpy(&out[WIFI_NV_TP_HDR_LEN], &frame[1U],
                 (size_t)inner_len);                 /* [cmd2][len2][payload] 原样搬 */
    if (send(s_wifi_nv.conn_fd, (const char *)out,
             (size_t)(WIFI_NV_TP_HDR_LEN + inner_len), 0) < 0) {
        return SV_ERROR;
    }
    return SV_CAST_OK;
}

/**
 * @brief data_fn: CMD59 分片交给本模块组帧 (中间件负责 CMD50 应答)
 */
static sv_uint8_t wifi_nv_cast_data(const sv_cast_screen_pkt_t *pkt, sv_uint32_t *new_index)
{
    if (pkt == SV_NULL) {
        return (sv_uint8_t)SV_CAST_RESULT_ERR;
    }
    /* 直接把中间件解析结果交给组帧 (pkt->data_bytes 为权威实收长度, 可达 20KB) */
    wifi_nv_store_frame(pkt);
    (void)new_index;
    return (sv_uint8_t)SV_CAST_RESULT_OK;
}

/**
 * @brief event_fn: 会话事件 (投屏结束 → 请求收起画面)
 */
static void wifi_nv_cast_event(sv_cast_screen_evt_t evt)
{
    if ((evt == SV_CAST_EVT_SESSION_END) || (evt == SV_CAST_EVT_FILE_END)) {
        s_wifi_nv.hide_req = 1U;                     /* 只置标志, LVGL 线程收起 */
        s_wifi_nv.session_stopped = 1U;              /* 拒绝晚到分片, 防画面复活 */
        s_wifi_nv.pkt_active = 0U;                   /* 丢弃未完成半帧 */
        s_wifi_nv.pkt_got    = 0U;
        wifi_nv_slots_reset();                       /* 强制归还所有槽(含 FILLING), 防再次导航无槽可用 */
        /* 会话结束: 挂起的 0x70 作废, 锁状态回落安全侧(对齐 app_bt.c:137-141) */
        s_wifi_nv.lock_pending = 0U;
        s_wifi_nv.lock_state   = 0U;
        s_wifi_nv.lock_ms      = 0U;
        /* 退出导航投屏: 把显示模式切回仪表 (对齐 BLE 断连 app_screen_c casting.c:694)。
           sc_set_display_mode(DASHBOARD) 置 need_restore, 由 app_main_loop 下轮
           隐藏导航页+显示主界面。本函数只写标志不碰 LVGL, 收流线程调用安全。 */
        (void)sc_set_display_mode(SC_MODE_DASHBOARD);
        SV_LOG_INFO("WIFI_NV: session end -> restore dashboard\r\n");
    }
}

/* ======================================================================
 * CMD70 控制状态机 (移植自 app_bt.c, 与 BLE 侧协议行为逐值对齐)
 *   0x0003 TLV: [33/34/35] 灯光闪 / [39] 开锁指令
 *   0x000A    : 16B 认证码 (期望 = ~激活码)
 *   0x70 上报  : 执行 0x39 后 ≤1s 内必须主动上报, App 三段式确认只认它
 * ====================================================================== */

/** @brief 模拟激活码 A (联调期固定 16B 0x00~0x0F, 与 app_bt.c 一致) */
static const sv_uint8_t s_wifi_activate_code[WIFI_NV_AUTH_CODE_LEN] = {
    0x00U, 0x01U, 0x02U, 0x03U, 0x04U, 0x05U, 0x06U, 0x07U,
    0x08U, 0x09U, 0x0AU, 0x0BU, 0x0CU, 0x0DU, 0x0EU, 0x0FU,
};

/** @brief 认证态初始化: 期望码 C[i] = ~A[i] */
static void wifi_nv_ctl_init(void)
{
    sv_uint32_t i;

    for (i = 0U; i < (sv_uint32_t)WIFI_NV_AUTH_CODE_LEN; i++) {
        s_wifi_nv.auth_expected[i] = (sv_uint8_t)(~s_wifi_activate_code[i]);
    }
    s_wifi_nv.auth_activated = 0U;
    s_wifi_nv.lock_state     = 0U;
    s_wifi_nv.lock_pending   = 0U;
    s_wifi_nv.lock_ms        = 0U;
    s_wifi_nv.turn_left      = 0U;
    s_wifi_nv.turn_right     = 0U;
    s_wifi_nv.hazard         = 0U;
}

/** @brief 执行一条开锁指令 (recv 上下文: 只改状态 + 置 pending, 不碰待发环) */
static sv_int16_t wifi_nv_lock_cmd(sv_uint8_t act)
{
    sv_uint32_t now_ms;

    switch (act) {
    case WIFI_NV_LOCK_ACT_LOCK:
        s_wifi_nv.lock_state = 0U;
        s_wifi_nv.lock_ms    = 0U;
        s_wifi_nv.lock_pending = 1U;
        SV_LOG_INFO("WIFI_NV: lock cmd -> LOCKED\r\n");
        return (sv_int16_t)WIFI_NV_LOCK_RSP_OK;

    case WIFI_NV_LOCK_ACT_UNLOCK:
        now_ms = (sv_uint32_t)sv_os_get_tick_ms();
        if (s_wifi_nv.lock_state == 0U) {
            s_wifi_nv.lock_state = 1U;
            s_wifi_nv.lock_ms    = (now_ms != 0U) ? now_ms : 1U;  /* 0 是未解锁哨兵 */
            SV_LOG_INFO("WIFI_NV: lock cmd -> UNLOCKED\r\n");
        } else {
            s_wifi_nv.lock_ms = now_ms;             /* 幂等: 顺延 60s 计时 */
        }
        s_wifi_nv.lock_pending = 1U;
        return (sv_int16_t)WIFI_NV_LOCK_RSP_OK;

    case WIFI_NV_LOCK_ACT_QUERY:
        s_wifi_nv.lock_pending = 1U;
        SV_LOG_INFO("WIFI_NV: lock cmd -> QUERY (%s)\r\n",
                    (s_wifi_nv.lock_state != 0U) ? "UNLOCKED" : "LOCKED");
        return (sv_int16_t)WIFI_NV_LOCK_RSP_OK;

    default:
        SV_LOG_INFO("WIFI_NV: lock cmd bad act=0x%02X\r\n", (unsigned int)act);
        return (sv_int16_t)WIFI_NV_LOCK_RSP_FAIL;
    }
}

/** @brief 应用一条控制 TLV 项, 返回命中类型与 71 结果 */
static sv_uint8_t wifi_nv_ctl_apply(sv_uint8_t type_id, const sv_uint8_t *val,
                                    sv_uint8_t val_len, sv_int16_t *out_rsp)
{
    if ((val == SV_NULL) || (val_len != WIFI_NV_CTL_VAL_LEN)) {
        return WIFI_NV_CTL_HIT_NONE;
    }
    switch (type_id) {
    case WIFI_NV_CTL_TID_TURN_LEFT:
        s_wifi_nv.turn_left  = (val[0] != 0U) ? 1U : 0U;
        return WIFI_NV_CTL_HIT_LIGHT;
    case WIFI_NV_CTL_TID_TURN_RIGHT:
        s_wifi_nv.turn_right = (val[0] != 0U) ? 1U : 0U;
        return WIFI_NV_CTL_HIT_LIGHT;
    case WIFI_NV_CTL_TID_HAZARD:
        s_wifi_nv.hazard     = (val[0] != 0U) ? 1U : 0U;
        return WIFI_NV_CTL_HIT_LIGHT;
    case WIFI_NV_CTL_TID_LOCK_CMD: {
        sv_int16_t rsp = wifi_nv_lock_cmd(val[0]);
        if (out_rsp != SV_NULL) {
            *out_rsp = rsp;
        }
        return WIFI_NV_CTL_HIT_LOCK;
    }
    default:
        return WIFI_NV_CTL_HIT_NONE;                /* 未知项: 静默忽略 */
    }
}

/** @brief 校验 16B 认证码 (常量时间比较), 返回 71 结果 */
static sv_int16_t wifi_nv_auth_verify(const sv_uint8_t *code, sv_uint16_t code_len)
{
    sv_uint32_t i;
    sv_uint8_t  diff = 0U;

    if ((code == SV_NULL) || (code_len != (sv_uint16_t)WIFI_NV_AUTH_CODE_LEN)) {
        return (sv_int16_t)WIFI_NV_AUTH_RESULT_LEN;
    }
    for (i = 0U; i < (sv_uint32_t)WIFI_NV_AUTH_CODE_LEN; i++) {
        diff |= (sv_uint8_t)(code[i] ^ s_wifi_nv.auth_expected[i]);
    }
    if (diff == 0U) {
        s_wifi_nv.auth_activated = 1U;
        return (sv_int16_t)WIFI_NV_AUTH_RESULT_OK;
    }
    return (sv_int16_t)WIFI_NV_AUTH_RESULT_BAD;
}

/** @brief ctl_data_fn: CMD70 解析出的命令 id + data 段 (recv 上下文) */
static sv_int16_t wifi_nv_ctl_on_data(sv_uint16_t cmd_id, const sv_uint8_t *data, sv_uint16_t len)
{
    if (cmd_id == (sv_uint16_t)WIFI_NV_V08_CMD_VAR_WRITE) {
        sv_uint32_t i = 0U;
        sv_uint8_t  applied = 0U;
        sv_int16_t  rsp = (sv_int16_t)WIFI_NV_LOCK_RSP_OK;

        if ((data == SV_NULL) || (len == 0U)) {
            return rsp;
        }
        while (((sv_uint32_t)i + (sv_uint32_t)WIFI_NV_TLV_HDR_LEN) <= (sv_uint32_t)len) {
            sv_uint8_t tid = data[i];
            sv_uint8_t vlen = data[i + 1U];
            if (((sv_uint32_t)i + WIFI_NV_TLV_HDR_LEN + (sv_uint32_t)vlen) > (sv_uint32_t)len) {
                SV_LOG_INFO("WIFI_NV: 0003 tlv overflow tid=0x%02X vlen=%u\r\n",
                            (unsigned int)tid, (unsigned int)vlen);
                break;
            }
            if (wifi_nv_ctl_apply(tid, &data[i + WIFI_NV_TLV_HDR_LEN], vlen, &rsp)
                == WIFI_NV_CTL_HIT_LIGHT) {
                applied = 1U;
            }
            i = (sv_uint32_t)(i + WIFI_NV_TLV_HDR_LEN + (sv_uint32_t)vlen);
        }
        if (applied != 0U) {
            hmi_var_set_turn_light(s_wifi_nv.turn_left, s_wifi_nv.turn_right,
                                   s_wifi_nv.hazard);
            SV_LOG_INFO("WIFI_NV: 0003 ctl left=%u right=%u hazard=%u\r\n",
                        (unsigned int)s_wifi_nv.turn_left,
                        (unsigned int)s_wifi_nv.turn_right,
                        (unsigned int)s_wifi_nv.hazard);
        }
        return rsp;
    }
    if (cmd_id == (sv_uint16_t)WIFI_NV_V08_CMD_AUTH) {
        return wifi_nv_auth_verify(data, len);
    }
    SV_LOG_INFO("WIFI_NV: 70 cmd=0x%04X ignored (no 71)\r\n", (unsigned int)cmd_id);
    return -1;                                      /* 未知命令: 不回 71 */
}

/** @brief 开锁后 60s 无动作自动回锁 (LVGL 线程每拍调用) */
static void wifi_nv_lock_tick(void)
{
    sv_uint32_t now_ms;

    if ((s_wifi_nv.lock_state == 0U) || (s_wifi_nv.lock_ms == 0U)) {
        return;
    }
    now_ms = (sv_uint32_t)sv_os_get_tick_ms();
    if ((sv_uint32_t)(now_ms - s_wifi_nv.lock_ms) >= WIFI_NV_LOCK_AUTO_RELOCK_MS) {
        s_wifi_nv.lock_state = 0U;
        s_wifi_nv.lock_ms    = 0U;
        s_wifi_nv.lock_pending = 1U;
        SV_LOG_INFO("WIFI_NV: lock auto-relock (60s)\r\n");
    }
}

/** @brief 上报一次 0x70 锁状态 (LVGL 线程: report_write + flush, 帧由 send 走 TCP) */
static void wifi_nv_lock_report(void)
{
    sv_uint8_t v = s_wifi_nv.lock_state;

    /* 本帧只允许含 0x70 一项: 清掉可能残留的车辆数据 dirty, 避免绕过门控 */
    (void)sv_cast_screen_report_clear();
    (void)sv_cast_screen_report_write((sv_uint8_t)WIFI_NV_TID_LOCK_STATE, &v);
    (void)sv_cast_screen_report_flush();
    SV_LOG_INFO("WIFI_NV: 0x70 lock report: %s\r\n", (v != 0U) ? "UNLOCKED" : "LOCKED");
}

/**
 * @brief 每秒汇总一次帧率 (HMI/LVGL 线程调用)
 * @note 收流 fps = 组帧完成的完整 JPEG 帧率; 上屏 fps = 实际 LVGL 上屏帧率。
 *       两者差距大说明 HMI/LVGL 线程或串口日志成为瓶颈; 帧间隔 min/max 反映抖动。
 */
static void wifi_nv_fps_report(void)
{
    sv_uint32_t now_ms = (sv_uint32_t)sv_os_get_tick_ms();
    sv_uint32_t el = now_ms - s_wifi_nv.st_fps_tick;
    sv_uint32_t ready, disp;
    sv_uint32_t gmin, gmax;

    if (el < WIFI_NV_FPS_PERIOD_MS) {
        return;
    }
    ready = s_wifi_nv.st_ready_cnt - s_wifi_nv.st_ready_prev;
    disp  = s_wifi_nv.st_disp_ok  - s_wifi_nv.st_disp_prev;
    gmin  = s_wifi_nv.st_gap_min;
    gmax  = s_wifi_nv.st_gap_max;

    SV_LOG_INFO("WIFI_NV: FPS recv=%u.%u disp=%u.%u gap=%u..%u ms (ready=%u disp=%u drop=%u bytes=%u)\r\n",
                (unsigned int)(ready * 1000U / el), (unsigned int)((ready * 10000U / el) % 10U),
                (unsigned int)(disp * 1000U / el), (unsigned int)((disp * 10000U / el) % 10U),
                (unsigned int)gmin, (unsigned int)gmax,
                (unsigned int)s_wifi_nv.st_ready_cnt, (unsigned int)s_wifi_nv.st_disp_ok,
                (unsigned int)s_wifi_nv.st_drop, (unsigned int)s_wifi_nv.st_bytes);

    /* 重置本周期基准 */
    s_wifi_nv.st_fps_tick = now_ms;
    s_wifi_nv.st_ready_prev = s_wifi_nv.st_ready_cnt;
    s_wifi_nv.st_disp_prev  = s_wifi_nv.st_disp_ok;
    s_wifi_nv.st_gap_min = 0U;
    s_wifi_nv.st_gap_max = 0U;
}

/**
 * @brief 从 TCP socket 精确读 want 字节 (read 返回 0/错误即断链)
 * @return 1:读满; 0:暂无数据(nonblock EAGAIN); -1:断链
 */
static sv_int32_t wifi_nv_read_exact(sv_int32_t fd, sv_uint8_t *buf, sv_uint32_t want)
{
    sv_uint32_t got = 0U;
    sv_int32_t  ret;

    while (got < want) {
        ret = (sv_int32_t)recv(fd, buf + got, want - got, 0);
        if (ret > 0) {
            got += (sv_uint32_t)ret;
        } else if (ret == 0) {
            return -1;
        } else if ((errno == EAGAIN) || (errno == EWOULDBLOCK)) {
            sv_os_delay_ms(1U);
        } else {
            return -1;
        }
    }
    return 1;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief 从 JPEG 数据解析宽高 (定位 SOF 段)
 */
static sv_uint8_t wifi_nv_jpeg_dim(const sv_uint8_t *data, sv_uint32_t len,
                                   sv_uint32_t *out_w, sv_uint32_t *out_h)
{
    sv_uint32_t pos = 0U;

    if ((data == SV_NULL) || (out_w == SV_NULL) || (out_h == SV_NULL)) {
        return SV_FALSE;
    }
    if ((len < (WIFI_NV_MARKER_LEN + WIFI_NV_SEG_LEN_BYTES)) ||
        (data[0] != WIFI_NV_JPEG_SOI_0) || (data[1] != WIFI_NV_JPEG_SOI_1)) {
        return SV_FALSE;
    }

    pos = WIFI_NV_MARKER_LEN;
    while ((pos + WIFI_NV_MARKER_LEN + WIFI_NV_SEG_LEN_BYTES) <= len) {
        sv_uint8_t  marker;
        sv_uint16_t seg_len;

        if (data[pos] != WIFI_NV_JPEG_SOI_0) {
            pos++;
            continue;
        }

        marker = data[pos + 1U];
        if (marker == WIFI_NV_JPEG_SOI_0) {
            pos++;
            continue;
        }
        if ((marker == WIFI_NV_JPEG_SOI_1) || (marker == WIFI_NV_JPEG_EOI) ||
            ((marker >= WIFI_NV_JPEG_RST_MIN) && (marker <= WIFI_NV_JPEG_RST_MAX))) {
            pos += WIFI_NV_MARKER_LEN;
            continue;
        }

        seg_len = (sv_uint16_t)(((sv_uint16_t)data[pos + 2U] << 8) |
                                 (sv_uint16_t)data[pos + 3U]);
        if (seg_len < WIFI_NV_SEG_LEN_BYTES) {
            return SV_FALSE;
        }

        if ((marker >= WIFI_NV_JPEG_SOF_MIN) && (marker <= WIFI_NV_JPEG_SOF_MAX) &&
            (marker != WIFI_NV_JPEG_SOF_DHT) && (marker != WIFI_NV_JPEG_SOF_JPG) &&
            (marker != WIFI_NV_JPEG_SOF_DAC)) {
            if ((pos + WIFI_NV_JPEG_SOF_FIELD_LEN) > len) {
                return SV_FALSE;
            }
            *out_h = ((sv_uint32_t)data[pos + WIFI_NV_JPEG_SOF_H_OFFSET] << 8) |
                     (sv_uint32_t)data[pos + WIFI_NV_JPEG_SOF_H_OFFSET + 1U];
            *out_w = ((sv_uint32_t)data[pos + WIFI_NV_JPEG_SOF_W_OFFSET] << 8) |
                     (sv_uint32_t)data[pos + WIFI_NV_JPEG_SOF_W_OFFSET + 1U];
            return SV_TRUE;
        }

        if ((pos + WIFI_NV_MARKER_LEN + (sv_uint32_t)seg_len) > len) {
            return SV_FALSE;
        }
        pos += WIFI_NV_MARKER_LEN + (sv_uint32_t)seg_len;
    }

    return SV_FALSE;
}

/** @brief 确认显示目标可用 (必须在 LVGL 线程)
 *  @note 投屏画面只显示在 NV 页通过 app_wifi_nv_set_img() 提供的 nv_img 上,
 *        不再自建全屏 img、不再隐藏主屏子对象 —— 保证导航画面与上半部分元素同时显示。
 */
static sv_uint8_t wifi_nv_img_ensure(void)
{
    if (s_wifi_nv.img == SV_NULL) {
        /* 没有外部 img(未进 NV 页): 不上屏, 帧保持 READY 等自动跳转后进 NV 再显示 */
        return SV_FALSE;
    }
    /* [花屏修复] 不在此每帧调 lv_img_cache_set_size():
       该函数每次都会 invalidate 整个 cache + free/realloc cache 数组 + close 所有 decoder。
       每帧调用会在 LVGL 正在解码/绘制当前帧时 close 掉它的 decoder、释放 frame_cache,
       导致绘制读到已释放内存 → 花屏/撕裂。
       cache size 只在 set_img() 切换显示目标时设置一次。 */
    return SV_TRUE;
}

/** @brief 用本槽独立描述符整屏显示一帧 (必须在 LVGL 线程)
 *  @note 【修复 2026-11-30】每槽独立 dsc (对齐 app_bt_nv.c + 开机动画 lv_seqimg):
 *        src 指针每帧不同 → LVGL cache key 不同 → 每帧强制重解码,
 *        从根上消除"旧帧复活"。配合投屏期间 cache_size=1, 只缓存当前帧。 */
static void wifi_nv_img_show(wifi_nv_slot_t *slot,
                             sv_uint32_t jpg_w, sv_uint32_t jpg_h)
{
    lv_img_dsc_t *dsc = &slot->dsc;

    dsc->data      = slot->buf;
    dsc->data_size = slot->len;
    dsc->header.cf = LV_IMG_CF_JPG;
    dsc->header.w  = (lv_coord_t)jpg_w;
    dsc->header.h  = (lv_coord_t)jpg_h;

    lv_img_cache_invalidate_src(dsc);

    lv_obj_set_size(s_wifi_nv.img, (lv_coord_t)jpg_w, (lv_coord_t)jpg_h);
    lv_obj_clear_flag(s_wifi_nv.img, LV_OBJ_FLAG_HIDDEN);
    lv_img_set_src(s_wifi_nv.img, dsc);
    /* nv_img 挂在 container_2 下, 固定相对 (0,0) (= 绝对 (0,100)) */
    lv_obj_set_pos(s_wifi_nv.img, 0, 0);
    lv_obj_move_foreground(s_wifi_nv.img);
    lv_obj_invalidate(s_wifi_nv.img);
}

/** @brief 收起画面 (必须在 LVGL 线程)
 *  @note 只隐藏外部 nv_img + 清 src, 不删除对象(由 NV 页切页统一销毁),
 *        不隐藏/恢复任何主屏元素 —— 导航画面与上半部分元素互不干扰。
 */
static void wifi_nv_hide(void)
{
    if (s_wifi_nv.img != SV_NULL) {
        if (lv_obj_is_valid(s_wifi_nv.img) != 0U) {
            lv_img_set_src(s_wifi_nv.img, NULL);
            lv_obj_add_flag(s_wifi_nv.img, LV_OBJ_FLAG_HIDDEN);
        }
        s_wifi_nv.img = SV_NULL;
        lv_img_cache_set_size(LV_IMG_CACHE_DEF_SIZE);
    }
    if (s_wifi_nv.has_frame != 0U) {
        wifi_nv_frame_t f;
        f.index = s_wifi_nv.cur_slot;
        wifi_nv_release_frame(&f);
        s_wifi_nv.has_frame = 0U;
    }
    /* 【修复 2026-11-30】延迟归还引入 prev 槽, 收起时一并归还 */
    if (s_wifi_nv.has_prev != 0U) {
        wifi_nv_frame_t f;
        f.index = s_wifi_nv.prev_slot;
        wifi_nv_release_frame(&f);
        s_wifi_nv.has_prev = 0U;
    }
}

/**
 * @brief 申请一个可写入的帧槽 (对齐 app_bt_nv.c:nv_alloc_slot)
 * @return 槽索引; -1 = 无可用槽
 * @note 优先取 IDLE; 没有则抢 READY(旧帧反正会被新帧取代);
 *       **绝不抢 DISPLAYING** —— 它正被 LVGL/EPIC 异步绘制引用, 覆盖即撕裂
 */
static sv_int32_t wifi_nv_alloc_slot(void)
{
    sv_uint32_t i;

    for (i = 0U; i < WIFI_NV_FRAME_SLOT_NUM; i++) {
        if ((s_wifi_nv.slots[i].state == WIFI_NV_SLOT_IDLE)
            && (s_wifi_nv.slots[i].buf != SV_NULL)) {
            return (sv_int32_t)i;
        }
    }
    for (i = 0U; i < WIFI_NV_FRAME_SLOT_NUM; i++) {
        if ((s_wifi_nv.slots[i].state == WIFI_NV_SLOT_READY)
            && (s_wifi_nv.slots[i].buf != SV_NULL)) {
            return (sv_int32_t)i;
        }
    }
    return -1;
}

/**
 * @brief 会话结束: 强制归还所有帧槽 (收流线程调用, 不碰 LVGL)
 * @note 延迟归还策略下 cur+prev 占 2 个 DISPLAYING, 再加一个 FILLING 就占满 3 槽。
 *       若会话结束时 FILLING 槽未复位, 它会永久卡住 → 再次导航时无槽可用,
 *       首包 alloc_slot 失败 → 后续分片全部 index mismatch。
 *       这里把所有槽强制 IDLE; 画面对象的收起仍由 LVGL 线程的 hide_req 处理。
 */
static void wifi_nv_slots_reset(void)
{
    sv_uint32_t i;

    (void)sv_mutex_take(s_wifi_nv.lock);
    for (i = 0U; i < WIFI_NV_FRAME_SLOT_NUM; i++) {
        s_wifi_nv.slots[i].state = WIFI_NV_SLOT_IDLE;
        s_wifi_nv.slots[i].len   = 0U;
    }
    (void)sv_mutex_release(s_wifi_nv.lock);
    s_wifi_nv.has_frame = 0U;
    s_wifi_nv.has_prev  = 0U;
    /* 【修复 2026-11-30】会话复位同步上屏门限: frame_seq 单调递增不清零,
       把门限设到当前 seq, 新会话首帧(seq+1)正常通过, 不会被旧门限挡住。 */
    s_wifi_nv.last_shown_seq = s_wifi_nv.frame_seq;
}

/**
 * @brief CMD59 数据包组帧: 按中间件解析结果的 total_len/index/type 组一帧 JPEG
 * @param[in] pkt sv_cast_screen 中间件解析的 CMD59 结果 (data_bytes 为权威实收长度)
 * @note 参考 app_cast_wifi.c 的 cast_on_data(): 首包扫 FF D8 FF 求 skip,
 *       只在首包拷贝时跳过业务前导; 中间/尾包全量追加; index 必须连续。
 */
static void wifi_nv_store_frame(const sv_cast_screen_pkt_t *pkt)
{
    wifi_nv_slot_t *slot;
    sv_uint32_t     total_len;
    sv_uint32_t     index;
    sv_uint8_t      pkt_type;
    sv_uint32_t     data_bytes;
    sv_uint8_t      is_first, is_last;
    sv_uint32_t     i;

    if (pkt == SV_NULL) {
        return;
    }
    /* 会话已结束: 丢弃 TCP 缓冲区里晚到的分片, 防止 hide 后画面被重新组帧复活。
       (日志证据: session end 后 ready 仍从 4814 涨到 4824, disp 3551→3558) */
    if (s_wifi_nv.session_stopped != 0U) {
        return;
    }
    /* 1) 字段直接取中间件的权威解析结果 (不重建 12B 头, 不截断 data_bytes) */
    total_len  = pkt->total_len;
    index      = pkt->index;
    pkt_type   = pkt->pkt_type;
    data_bytes = pkt->data_bytes;
    /* 分片类型以 index 为准兜底 (对齐 app_bt.c:636-639 已验证经验):
       idx 从 1 起且 1 必为新一帧首包, 手机侧 pkt_type 字段偶有不准
       (导航帧首包被标成 WHOLE/ENDING 会导致本帧首包被当尾包提前复位,
        后续 2/3 号包全部 index mismatch)。 */
    is_first = (sv_uint8_t)((index == 1U) || (pkt_type == SV_CAST_PKT_FIRST)
                            || (pkt_type == SV_CAST_PKT_WHOLE));
    /* index==1 是多分片帧首包: 即使 pkt_type 误标 ENDING 也不能当尾包,
       否则首包数据刚写入就以 pkt_got!=total_len 被丢弃。
       只有 WHOLE(一包即一帧) 或 非首包的 ENDING 才结束帧。 */
    is_last = (sv_uint8_t)((pkt_type == SV_CAST_PKT_WHOLE) ||
                           ((index != 1U) && (pkt_type == SV_CAST_PKT_ENDING)));

    /* 2) 首包: 校验 total_len、找空闲槽、扫描 JPEG SOI 求 skip */
    if (is_first != 0U) {
        s_wifi_nv.pkt_active = 0U;                    /* 新帧强制复位, 丢弃上一帧半包 */
        if ((total_len == 0U) || (total_len > WIFI_NV_FRAME_MAX)) {
            SV_LOG_INFO("WIFI_NV: pkt total_len=%u invalid, drop\r\n",
                        (unsigned int)total_len);
            return;
        }
        {
            sv_int32_t sid;
            /* 【修复 2026-11-30】alloc_slot + 置 FILLING 必须在同一把锁内:
               否则与 HMI 线程 get_frame(READY→DISPLAYING) 有竞态窗口 ——
               alloc 判 READY 后、置 FILLING 前, get_frame 可能已把它切到 DISPLAYING,
               随后本线程 memcpy 覆盖正在绘制的 buf → 撕裂。 */
            (void)sv_mutex_take(s_wifi_nv.lock);
            sid = wifi_nv_alloc_slot();
            if (sid >= 0) {
                s_wifi_nv.pkt_slot = (sv_uint32_t)sid;
                s_wifi_nv.pkt_total = total_len;
                s_wifi_nv.pkt_got = 0U;
                s_wifi_nv.pkt_next_idx = index + 1U;
                s_wifi_nv.pkt_skip = 0U;
                s_wifi_nv.pkt_active = 1U;
                s_wifi_nv.slots[sid].state = WIFI_NV_SLOT_FILLING;
            }
            (void)sv_mutex_release(s_wifi_nv.lock);
            if (sid < 0) {
                return;                              /* 无可用槽(全 DISPLAYING/FILLING), 丢弃本帧 */
            }
        }
        /* 在前 64B 内找 FF D8 FF, 命中位置即业务前导长度 */
        {
            sv_uint32_t lim = (data_bytes > WIFI_NV_SOI_PROBE_LIMIT)
                              ? WIFI_NV_SOI_PROBE_LIMIT : data_bytes;
            for (i = 0U; (i + 3U) <= lim; i++) {
                if ((pkt->data[i] == WIFI_NV_JPEG_SOI_0) &&
                    (pkt->data[i + 1U] == WIFI_NV_JPEG_SOI_1) &&
                    (pkt->data[i + 2U] == 0xFFU)) {
                    s_wifi_nv.pkt_skip = i;
                    break;
                }
            }
        }
    } else {
        /* 3) 中间/尾包: 必须处于组帧中且 index 连续 */
        if ((s_wifi_nv.pkt_active == 0U) || (index != s_wifi_nv.pkt_next_idx)) {
            if (s_wifi_nv.pkt_active != 0U) {
                s_wifi_nv.slots[s_wifi_nv.pkt_slot].state = WIFI_NV_SLOT_IDLE; /* 释放 FILLING 槽 */
            }
            s_wifi_nv.pkt_active = 0U;                /* 漏包: 整帧作废 */
            s_wifi_nv.pkt_got = 0U;
            SV_LOG_INFO("WIFI_NV: pkt index mismatch (%u), abort\r\n",
                        (unsigned int)index);
            return;
        }
        s_wifi_nv.pkt_next_idx = index + 1U;
    }

    /* 4) 拷贝数据: 首包跳前导, 其余全量 */
    slot = &s_wifi_nv.slots[s_wifi_nv.pkt_slot];
    {
        sv_uint32_t off = (is_first != 0U) ? s_wifi_nv.pkt_skip : 0U;
        sv_uint32_t cnt = data_bytes;

        if (off > cnt) {
            off = cnt;
        }
        cnt -= off;
        if ((s_wifi_nv.pkt_got + cnt) > WIFI_NV_FRAME_MAX) {
            s_wifi_nv.slots[s_wifi_nv.pkt_slot].state = WIFI_NV_SLOT_IDLE;    /* 释放 FILLING 槽 */
            s_wifi_nv.pkt_active = 0U;
            s_wifi_nv.pkt_got = 0U;
            SV_LOG_INFO("WIFI_NV: frame overflow, drop\r\n");
            return;
        }
        if (cnt != 0U) {
            (void)memcpy(slot->buf + s_wifi_nv.pkt_got, pkt->data + off, cnt);
            s_wifi_nv.pkt_got += cnt;
        }
    }

    /* 5) 尾包: 总长校验 (vgot + vskip == total_len) 后提交, 并回 CMD50 */
    if (is_last != 0U) {
        if ((s_wifi_nv.pkt_got + s_wifi_nv.pkt_skip) != s_wifi_nv.pkt_total) {
            s_wifi_nv.slots[s_wifi_nv.pkt_slot].state = WIFI_NV_SLOT_IDLE;    /* 释放 FILLING 槽 */
            SV_LOG_INFO("WIFI_NV: pkt len mismatch got=%u skip=%u total=%u, drop\r\n",
                        (unsigned int)s_wifi_nv.pkt_got,
                        (unsigned int)s_wifi_nv.pkt_skip,
                        (unsigned int)s_wifi_nv.pkt_total);
        } else {
            sv_uint32_t now_ms;

            slot->len = s_wifi_nv.pkt_got;
            (void)sv_mutex_take(s_wifi_nv.lock);
            s_wifi_nv.frame_seq++;              /* 序号递增(锁内, 收流线程唯一写者) */
            slot->ready_seq = s_wifi_nv.frame_seq;
            slot->state = WIFI_NV_SLOT_READY;
            (void)sv_mutex_release(s_wifi_nv.lock);

            /* 帧率统计: 完整一帧组帧完成, 记录帧间隔 (收流线程写, 单字原子) */
            now_ms = (sv_uint32_t)sv_os_get_tick_ms();
            if (s_wifi_nv.st_ready_ms != 0U) {
                s_wifi_nv.st_ready_gap = now_ms - s_wifi_nv.st_ready_ms;
                if (s_wifi_nv.st_gap_min == 0U) {
                    s_wifi_nv.st_gap_min = s_wifi_nv.st_ready_gap;
                } else if (s_wifi_nv.st_ready_gap < s_wifi_nv.st_gap_min) {
                    s_wifi_nv.st_gap_min = s_wifi_nv.st_ready_gap;
                }
                if (s_wifi_nv.st_ready_gap > s_wifi_nv.st_gap_max) {
                    s_wifi_nv.st_gap_max = s_wifi_nv.st_ready_gap;
                }
            }
            s_wifi_nv.st_ready_ms = now_ms;
            s_wifi_nv.st_ready_cnt++;

#if 0   /* [性能] 逐帧日志屏蔽: 21fps 下串口 printf 阻塞 LVGL/收流线程; 需要调试时打开 */
            /* 【诊断 2026-11-30】常开打印: 组帧完成用哪个槽 + 序号, 追踪槽切换 */
            SV_LOG_INFO("WIFI_NV: [RDY] slot=%u seq=%u len=%u dsc=%p\r\n",
                        (unsigned int)s_wifi_nv.pkt_slot,
                        (unsigned int)slot->ready_seq,
                        (unsigned int)slot->len,
                        (void *)&slot->dsc);
#endif
        }
        s_wifi_nv.pkt_active = 0U;
        s_wifi_nv.pkt_got = 0U;
        /* CMD50 应答由 sv_cast_screen 的 data_fn 机制按 need_rsp 自动回, 此处不再重复 */
    }
}

/** @brief 从帧槽取一帧 (非阻塞, HMI 线程) */
static sv_uint8_t wifi_nv_get_frame(wifi_nv_frame_t *frame)
{
    sv_uint32_t i;

    if (frame == SV_NULL) {
        return SV_FALSE;
    }
    {
        sv_int32_t best = -1;

        (void)sv_mutex_take(s_wifi_nv.lock);
        /* 【修复 2026-11-30】只取 seq > last_shown_seq 的 READY 帧:
           杜绝从堆积的 READY 中取到比上次显示更旧的帧(旧帧复活/倒计时回跳)。
           取其中 seq 最大的(最新); 若全是旧帧则返回 FALSE 等下一帧。 */
        for (i = 0U; i < WIFI_NV_FRAME_SLOT_NUM; i++) {
            wifi_nv_slot_t *slot = &s_wifi_nv.slots[i];
            if ((slot->state == WIFI_NV_SLOT_READY)
                && (slot->ready_seq > s_wifi_nv.last_shown_seq)) {
                if ((best < 0) || (slot->ready_seq > s_wifi_nv.slots[best].ready_seq)) {
                    best = (sv_int32_t)i;
                }
            }
        }
        if (best >= 0) {
            wifi_nv_slot_t *slot = &s_wifi_nv.slots[best];
            slot->state = WIFI_NV_SLOT_DISPLAYING;     /* LVGL/EPIC 引用中, 组帧不可覆盖 */
            frame->data  = slot->buf;
            frame->len   = slot->len;
            frame->index = (sv_uint32_t)best;

            /* 【帧率优化】丢弃其它所有旧 READY 槽, 只保留取出的最新一帧:
               收 21fps / 显示 9fps 时若不丢, READY 会堆 5 帧, 显示永远追旧帧,
               且旧槽被收流线程抢去覆盖时 LVGL 正在解码 → 花屏。
               DISPLAYING(best) 与 prev(已在别处延迟归还) 不动, 只清 READY。 */
            {
                sv_uint32_t k;
                for (k = 0U; k < WIFI_NV_FRAME_SLOT_NUM; k++) {
                    if ((k != (sv_uint32_t)best) &&
                        (s_wifi_nv.slots[k].state == WIFI_NV_SLOT_READY)) {
                        s_wifi_nv.slots[k].state = WIFI_NV_SLOT_IDLE;
                    }
                }
            }
            (void)sv_mutex_release(s_wifi_nv.lock);
#if 0   /* [性能] 逐帧日志屏蔽, 需要调试时打开 */
            /* 【诊断 2026-11-30】取帧: 取到哪个槽/seq, 当时有几个 READY */
            {
                sv_uint32_t nready = 0U, k;
                for(k = 0U; k < WIFI_NV_FRAME_SLOT_NUM; k++) {
                    if(s_wifi_nv.slots[k].state == WIFI_NV_SLOT_READY) nready++;
                }
                SV_LOG_INFO("WIFI_NV: [GET] slot=%u seq=%u ready_left=%u\r\n",
                            (unsigned int)best, (unsigned int)slot->ready_seq,
                            (unsigned int)nready);
            }
#endif
            return SV_TRUE;
        }
        (void)sv_mutex_release(s_wifi_nv.lock);
    }
    return SV_FALSE;
}

/** @brief 归还帧槽 (get/release 成对) */
static void wifi_nv_release_frame(wifi_nv_frame_t *frame)
{
    if ((frame == SV_NULL) || (frame->index >= WIFI_NV_FRAME_SLOT_NUM)) {
        return;
    }
    (void)sv_mutex_take(s_wifi_nv.lock);
    s_wifi_nv.slots[frame->index].state = WIFI_NV_SLOT_IDLE;
    (void)sv_mutex_release(s_wifi_nv.lock);
}

/**
 * @brief 收流线程: 循环 accept 投屏端 → 按 SOL2.0 帧读满 → 交协议中间件
 * @note  手机每次投屏会新建 TCP 连接, 故断链后回到 accept 等待下一次, 不退出线程。
 */
static void wifi_nv_rx_entry(void *arg)
{
    sv_int32_t lfd;
    sv_int32_t fd;
    sv_int32_t ret;
    sv_uint8_t link_up;

    (void)arg;
    lfd = s_wifi_nv.listen_fd;
    if (lfd < 0) {
        s_wifi_nv.rx_exited = 1U;
        return;
    }

    while (s_wifi_nv.rx_running != 0U) {
        /* 1) 等待下一个 TCP 连接 (可多次: App 每次投屏重建连接) */
        fd = (sv_int32_t)accept(lfd, (struct sockaddr *)SV_NULL, SV_NULL);
        if (fd < 0) {
            if (s_wifi_nv.rx_running == 0U) {
                break;
            }
            sv_os_delay_ms(20U);
            continue;
        }
        (void)sv_mutex_take(s_wifi_nv.lock);
        s_wifi_nv.conn_fd = fd;
        (void)sv_mutex_release(s_wifi_nv.lock);
        s_wifi_nv.session_stopped = 0U;              /* 新连接: 清除上次的停止标志 */
        SV_LOG_INFO("WIFI_NV: peer connected, fd=%d\r\n", (int)fd);

        /* 2) 本连接内: 按 4B 传输头精确读满一条内层命令帧, 剥头交中间件 */
        link_up = 1U;
        while ((s_wifi_nv.rx_running != 0U) && (link_up != 0U)) {
            sv_uint16_t inner_len;

            ret = wifi_nv_read_exact(fd, s_wifi_nv_rx_buf, WIFI_NV_TP_HDR_LEN);
            if (ret < 0) {
                SV_LOG_INFO("WIFI_NV: peer closed (tp hdr)\r\n");
                link_up = 0U;
                break;
            }
            inner_len = (sv_uint16_t)(((sv_uint16_t)s_wifi_nv_rx_buf[2]) |
                                      ((sv_uint16_t)s_wifi_nv_rx_buf[3] << 8U));
            if ((inner_len < WIFI_NV_INNER_HDR_LEN) || (inner_len > WIFI_NV_INNER_MAX)) {
                SV_LOG_INFO("WIFI_NV: inner len=%u out of range, drop link\r\n",
                            (unsigned int)inner_len);
                link_up = 0U;
                break;
            }
            ret = wifi_nv_read_exact(fd, s_wifi_nv_rx_buf + WIFI_NV_TP_HDR_LEN,
                                     (sv_uint32_t)inner_len);
            if (ret < 0) {
                SV_LOG_INFO("WIFI_NV: peer closed (inner)\r\n");
                link_up = 0U;
                break;
            }
            (void)sv_cast_screen_recv(&s_wifi_nv_rx_buf[WIFI_NV_TP_HDR_LEN],
                                      (sv_uint32_t)inner_len);

            /* 全部下行集中在收流线程 (对齐参考 app_cast_wifi.c:2493-2513):
               ① 车锁 60s tick + 补发 pending 0x70 (report_write/flush 入环)
               ② send 一次清空 tx_ring (CMD50 应答 / 0x70 上报 / 握手应答)
               单消费者无锁, 不依赖 LVGL 线程节拍, CMD50 RTT 最短。 */
            wifi_nv_lock_tick();
            if (s_wifi_nv.lock_pending != 0U) {
                s_wifi_nv.lock_pending = 0U;
                wifi_nv_lock_report();
            }
            (void)sv_cast_screen_send();
        }

        /* 3) 断链清理: 关 fd + 复位组帧与协议会话, 继续等下一次连接 */
        (void)sv_mutex_take(s_wifi_nv.lock);
        s_wifi_nv.conn_fd = -1;
        (void)sv_mutex_release(s_wifi_nv.lock);
        (void)close(fd);
        s_wifi_nv.pkt_active = 0U;
        s_wifi_nv.pkt_got    = 0U;
        (void)sv_cast_screen_reset();               /* 清旧会话待发应答 */
        /* TCP 断链(手机可能不发 CMD53 直接断开): 等价 BLE 断连,
           收起画面 + 切回仪表模式, 否则导航页残留 */
        s_wifi_nv.hide_req = 1U;
        s_wifi_nv.session_stopped = 1U;              /* 拒绝晚到分片, 防画面复活 */
        wifi_nv_slots_reset();                       /* 强制归还所有槽(含 FILLING) */
        s_wifi_nv.lock_pending = 0U;
        s_wifi_nv.lock_state   = 0U;
        s_wifi_nv.lock_ms      = 0U;
        (void)sc_set_display_mode(SC_MODE_DASHBOARD);
        SV_LOG_INFO("WIFI_NV: link down -> restore dashboard\r\n");
    }

    s_wifi_nv.rx_exited = 1U;
    SV_LOG_INFO("WIFI_NV: rx thread exit\r\n");
}

/**
 * @brief 启动 SoftAP 热点 (SDK 原厂方式, 参考 example/rt_device/wifi/p2p/src/main.c)
 * @return SV_OK:成功
 * @note  SDK 方式不做任何 GPIO / SDIO 手动初始化:
 *        - SDIO2 控制器由 BSP_USING_SDMMC2 的 INIT_DEVICE_EXPORT 自动初始化;
 *        - WiFi 模组供电 PB58 已在板级 BSP_PIN_Init 常高;
 *        - aic8800 驱动开机自动注册 wlan1(AP_ONLY) 设备;
 *        App 只调 RT-Thread 原厂 rt_wlan_* + rt_device_* 接口。
 */
static sv_err_t wifi_nv_hw_init(void)
{
    const char *ap_password;

    /* 等待模组内部固件启动 (供电已在板级完成) */
    rt_thread_mdelay(200U);

    /* 启动 SoftAP 热点 (阻塞等 AP_START, 超时 10s)
       @note 只调 rt_wlan_set_mode, 不手动 rt_device_open:
             rt_device_open 与 rt_wlan_set_mode 都会触发 wlan_init(aic8800_init),
             两者同时调用会重复 probe 导致 aic_wifi_init 冲突 (wifi_open fail -1)。
             参考原厂 example/rt_device/wifi/p2p/src/main.c 只调 rt_wlan_set_mode。
       @note SDK rt_wlan_start_ap 只要 password 非 NULL 就设为 WPA2,
             所以 nopass 必须传 RT_NULL 而不是空串 "" */
    ap_password = (SV_WIFI_PASSWORD_CFG[0] == '\0') ? RT_NULL : SV_WIFI_PASSWORD_CFG;
    if ((rt_wlan_set_mode(SV_WIFI_DEV_NAME_CFG, RT_WLAN_AP) != RT_EOK) ||
        (rt_wlan_start_ap(SV_WIFI_SSID_CFG, ap_password) != RT_EOK)) {
        SV_LOG_INFO("WIFI_NV: start AP fail\r\n");
        return SV_ERROR;
    }
    SV_LOG_INFO("WIFI_NV: AP started (ssid=%s gw=%s)\r\n",
                SV_WIFI_SSID_CFG, SV_WIFI_SERVER_IP_CFG);
    return SV_OK;
}

/**
 * @brief 停止 SoftAP (SDK 原厂方式)
 * @note  SDIO/GPIO 由 SDK + 板级 BSP 管理, App 不释放
 */
static void wifi_nv_hw_deinit(void)
{
    /* 只停 AP; 不手动 rt_device_close (init 由 rt_wlan 框架管理, 未手动 open) */
    (void)rt_wlan_ap_stop();
}

/**
 * @brief 建立链路: SDK rt_wlan 启 SoftAP → 创建 TCP server → 起收流线程
 */
static sv_err_t wifi_nv_link_init(void)
{
    struct sockaddr_in addr;
    sv_int32_t fd;
    sv_int32_t reuse = 1;
    sv_thread_cfg_t t_cfg;

    /* 1) SDK 原厂 rt_wlan 启热点 (不经 BSP/Server/HAL) */
    if (wifi_nv_hw_init() != SV_OK) {
        SV_LOG_INFO("WIFI_NV: hw init fail\r\n");
        return SV_ERROR;
    }

    /* 2) TCP server: bind INADDR_ANY:port + listen */
    (void)memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(SV_WIFI_SERVER_PORT_CFG);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    fd = (sv_int32_t)socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        SV_LOG_INFO("WIFI_NV: socket fail (%d)\r\n", (int)fd);
        wifi_nv_hw_deinit();
        return SV_ERROR;
    }
    (void)setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    if ((bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) ||
        (listen(fd, 1) < 0)) {
        SV_LOG_INFO("WIFI_NV: bind/listen fail (errno=%d)\r\n", (int)errno);
        (void)close(fd);
        wifi_nv_hw_deinit();
        return SV_ERROR;
    }
    s_wifi_nv.listen_fd = fd;
    SV_LOG_INFO("WIFI_NV: AP=%s gw=%s, tcp listen :%u\r\n",
                SV_WIFI_SSID_CFG, SV_WIFI_SERVER_IP_CFG,
                (unsigned int)SV_WIFI_SERVER_PORT_CFG);

    /* 3) 收流线程 (阻塞 accept + recv) */
    (void)memset(&t_cfg, 0, sizeof(t_cfg));
    t_cfg.name       = "wifiNvRx";
    t_cfg.entry      = wifi_nv_rx_entry;
    t_cfg.arg        = SV_NULL;
    t_cfg.stack_size = WIFI_NV_RX_STACK_SIZE;
    t_cfg.priority   = WIFI_NV_RX_PRIORITY;
    s_wifi_nv.rx_task = sv_thread_create(&t_cfg);
    if (s_wifi_nv.rx_task.handle == SV_OS_NULL) {
        SV_LOG_INFO("WIFI_NV: rx thread create fail\r\n");
        (void)close(fd);
        s_wifi_nv.listen_fd = -1;
        wifi_nv_hw_deinit();
        return SV_ERROR;
    }
    s_wifi_nv.rx_running = 1U;
    (void)sv_thread_startup(s_wifi_nv.rx_task);

    return SV_OK;
}

/**
 * @brief 拆除链路: 停收流线程 → 关 socket → 停 SoftAP
 */
static void wifi_nv_link_deinit(void)
{
    sv_uint32_t i;
    sv_int32_t fd;

    s_wifi_nv.rx_running = 0U;
    fd = s_wifi_nv.listen_fd;
    if (fd >= 0) {
        (void)shutdown(fd, SHUT_RDWR);          /* 唤醒阻塞的 accept */
    }
    fd = s_wifi_nv.conn_fd;
    if (fd >= 0) {
        (void)shutdown(fd, SHUT_RDWR);          /* 唤醒阻塞的 recv */
    }
    for (i = 0U; (i < WIFI_NV_EXIT_WAIT_MS / 10U) && (s_wifi_nv.rx_exited == 0U); i++) {
        sv_os_delay_ms(10U);
    }
    if (s_wifi_nv.rx_task.handle != SV_OS_NULL) {
        (void)sv_thread_delete(s_wifi_nv.rx_task);
        s_wifi_nv.rx_task.handle = SV_OS_NULL;
    }
    fd = s_wifi_nv.conn_fd;
    if (fd >= 0) {
        (void)close(fd);
    }
    fd = s_wifi_nv.listen_fd;
    if (fd >= 0) {
        (void)close(fd);
    }
    s_wifi_nv.conn_fd   = -1;
    s_wifi_nv.listen_fd = -1;

    wifi_nv_hw_deinit();
}

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

void app_wifi_nv_set_img(lv_obj_t *img)
{
    /* 切换显示目标前先收起旧画面(只隐藏+清 src, 不碰主屏元素) */
    if (s_wifi_nv.img != SV_NULL) {
        s_wifi_nv.hide_req = 0U;
        wifi_nv_hide();
    }
    s_wifi_nv.img = img;
    if (img != SV_NULL) {
        s_wifi_nv.img_external = 1U;
        lv_obj_add_flag(img, LV_OBJ_FLAG_HIDDEN);   /* 初始隐藏, 有帧才显示 */
        lv_img_cache_set_size(1U);
    } else {
        s_wifi_nv.img_external = 0U;
    }
}

void app_wifi_nv_init(void)
{
    sv_mutex_cfg_t          m_cfg;
    sv_uint32_t             i;
    sv_cast_screen_init_cfg_t cast_cfg;

    if (s_wifi_nv.inited != 0U) {
        return;                                 /* 幂等 */
    }

    /* 调试: 打开 wpa_supplicant 日志 (定位 AP 启动失败) */
    wpa_debug_level = WIFI_NV_WPA_DEBUG_LEVEL;

    (void)memset(&s_wifi_nv, 0, sizeof(s_wifi_nv));
    s_wifi_nv.listen_fd = -1;
    s_wifi_nv.conn_fd   = -1;

    /* 帧池 + 槽初始化
       @note 走 PSRAM 专用池 (app_cache_calloc + IMAGE_CACHE_PSRAM), 不占系统堆:
             128KB×3=384KB 若用 sv_malloc(rt_malloc) 会挤爆系统堆(日志 used>total),
             导致开机字体初始化时 malloc 返回 NULL → HardFault。
             PSRAM 池有 ~5.8MB 空闲, 384KB 占比小。 */
    s_wifi_nv.frame_pool = (sv_uint8_t *)app_cache_calloc(
                               1U, (size_t)(WIFI_NV_FRAME_MAX * WIFI_NV_FRAME_SLOT_NUM),
                               IMAGE_CACHE_PSRAM);
    if (s_wifi_nv.frame_pool == SV_NULL) {
        SV_LOG_INFO("WIFI_NV: frame pool alloc fail (PSRAM)\r\n");
        return;
    }
    for (i = 0U; i < WIFI_NV_FRAME_SLOT_NUM; i++) {
        s_wifi_nv.slots[i].state = WIFI_NV_SLOT_IDLE;
        s_wifi_nv.slots[i].buf   = s_wifi_nv.frame_pool + (i * WIFI_NV_FRAME_MAX);
        s_wifi_nv.slots[i].len   = 0U;
    }

    (void)memset(&m_cfg, 0, sizeof(m_cfg));
    m_cfg.name = "wifiNvLock";
    s_wifi_nv.lock = sv_mutex_create(&m_cfg);
    if (s_wifi_nv.lock.handle == SV_OS_NULL) {
        SV_LOG_INFO("WIFI_NV: mutex create fail\r\n");
        app_cache_free(s_wifi_nv.frame_pool);
        s_wifi_nv.frame_pool = SV_NULL;
        return;
    }

    /* CMD70 控制状态机初始化 (认证码/车锁/灯光) */
    wifi_nv_ctl_init();

    /* 协议中间件: 注入 WiFi 的四个回调 (BLE/WiFi 互斥, 当前 BT 关闭故 WiFi 独占单例) */
    memset(&cast_cfg, 0, sizeof(cast_cfg));
    cast_cfg.send_fn     = wifi_nv_cast_send;
    cast_cfg.data_fn     = wifi_nv_cast_data;
    cast_cfg.event_fn    = wifi_nv_cast_event;
    cast_cfg.ctl_data_fn = wifi_nv_ctl_on_data;     /* CMD70 0x0003/0x000A 下发控制 */
    if (sv_cast_screen_init(&cast_cfg) != SV_CAST_OK) {
        SV_LOG_INFO("WIFI_NV: cast screen init fail\r\n");
        (void)sv_mutex_delete(s_wifi_nv.lock);
        s_wifi_nv.lock.handle = SV_OS_NULL;
        app_cache_free(s_wifi_nv.frame_pool);
        s_wifi_nv.frame_pool = SV_NULL;
        return;
    }

    if (wifi_nv_link_init() != SV_OK) {
        (void)sv_mutex_delete(s_wifi_nv.lock);
        s_wifi_nv.lock.handle = SV_OS_NULL;
        app_cache_free(s_wifi_nv.frame_pool);
        s_wifi_nv.frame_pool = SV_NULL;
        return;
    }

    /* 帧率统计基准: 从 init 时刻起算, 避免首次汇总打印开机至今的无效周期 */
    s_wifi_nv.st_fps_tick  = (sv_uint32_t)sv_os_get_tick_ms();
    s_wifi_nv.st_log_left  = WIFI_NV_LOG_PER_FRAMES;

    s_wifi_nv.inited = 1U;
    SV_LOG_INFO("WIFI_NV: init ok (SoftAP + TCP server)\r\n");
}

sv_uint8_t app_wifi_nv_display_update(void)
{
    wifi_nv_frame_t frame;
    sv_uint32_t     jpg_w = 0U;
    sv_uint32_t     jpg_h = 0U;

    if (s_wifi_nv.inited == 0U) {
        return SV_FALSE;
    }

    /* 每秒汇总帧率 (收流/上屏/帧间隔), 便于定位帧率低与抖动 */
    wifi_nv_fps_report();

    /* 注: 协议下行 (CMD50/0x70) 已全部集中在收流线程 (对齐参考工程),
       LVGL 线程只负责取帧上屏, 不碰 tx_ring。 */

    if (s_wifi_nv.hide_req != 0U) {
        s_wifi_nv.hide_req = 0U;
        wifi_nv_hide();
        return SV_FALSE;
    }

    (void)memset(&frame, 0, sizeof(frame));
    if (wifi_nv_get_frame(&frame) != SV_TRUE) {
        return SV_FALSE;                        /* 暂无新帧 */
    }
    s_wifi_nv.st_get++;

    if ((frame.data == SV_NULL) || (frame.len == 0U)) {
        s_wifi_nv.st_drop++;
        wifi_nv_release_frame(&frame);
        return SV_FALSE;
    }

    /* 一次 recv = 一帧: 只上屏 JPEG, 其它数据丢弃 */
    if (wifi_nv_jpeg_dim(frame.data, frame.len, &jpg_w, &jpg_h) != SV_TRUE) {
        s_wifi_nv.st_drop++;
        SV_LOG_INFO("WIFI_NV: bad jpeg len=%u, drop\r\n", (unsigned int)frame.len);
        wifi_nv_release_frame(&frame);
        return SV_FALSE;
    }

    if (wifi_nv_img_ensure() != SV_TRUE) {
        s_wifi_nv.st_drop++;
        wifi_nv_release_frame(&frame);
        return SV_FALSE;
    }

#if 0   /* [性能] 逐帧日志屏蔽, 需要调试时打开 */
    /* 【诊断 2026-11-30】上屏: 显示槽/seq/分辨率/dsc, 以及即将归还的 prev 槽 */
    SV_LOG_INFO("WIFI_NV: [SHOW] slot=%u seq=%u %ux%u dsc=%p prev=%u rel=%u\r\n",
                (unsigned int)frame.index,
                (unsigned int)s_wifi_nv.slots[frame.index].ready_seq,
                (unsigned int)jpg_w, (unsigned int)jpg_h,
                (void *)&s_wifi_nv.slots[frame.index].dsc,
                (unsigned int)s_wifi_nv.prev_slot,
                (unsigned int)(s_wifi_nv.has_prev ? 1U : 0U));
#endif
    wifi_nv_img_show(&s_wifi_nv.slots[frame.index], jpg_w, jpg_h);

    /* 【修复 2026-11-30】延迟归还: lv_img_set_src() 只设 src, 真正解码/绘制在
       下一次 lv_task_handler() —— 当前 cur_slot 仍被 LVGL/EPIC 引用, 不能立即归还。
       改为归还 prev_slot(上上帧): 它已在上一次 lv_task_handler 绘制完成, 安全。
       8 槽轮换下同时占用 cur+prev+FILLING 共 3 槽, 余量充足。 */
    if (s_wifi_nv.has_prev != 0U) {
        wifi_nv_frame_t old;
        old.index = s_wifi_nv.prev_slot;
        wifi_nv_release_frame(&old);
    }
    s_wifi_nv.prev_slot = s_wifi_nv.cur_slot;   /* 当前帧降为 prev, 下一拍归还 */
    s_wifi_nv.has_prev  = s_wifi_nv.has_frame;
    s_wifi_nv.cur_slot  = frame.index;
    s_wifi_nv.has_frame = 1U;
    /* 【修复 2026-11-30】更新上屏门限: 之后只显示 seq 更新的帧 */
    s_wifi_nv.last_shown_seq = s_wifi_nv.slots[frame.index].ready_seq;
    s_wifi_nv.st_disp_ok++;
    s_wifi_nv.st_bytes += frame.len;

    /* 上屏不打逐帧日志: 收流侧 frame ready 已代表"收到完整一帧",
       这里再打 disp 会重复且串口开销拉低帧率 (见 app_bt_nv.c:627-630);
       上屏帧率看每秒 FPS 汇总 */
    return SV_TRUE;
}

void app_wifi_nv_reset(void)
{
    s_wifi_nv.hide_req = 1U;
}

sv_uint8_t app_wifi_nv_is_active(void)
{
    return s_wifi_nv.has_frame;
}

sv_uint8_t app_wifi_nv_is_connected(void)
{
    sv_uint8_t connected;

    (void)sv_mutex_take(s_wifi_nv.lock);
    connected = (s_wifi_nv.conn_fd >= 0) ? SV_TRUE : SV_FALSE;
    (void)sv_mutex_release(s_wifi_nv.lock);
    return connected;
}

sv_uint8_t app_wifi_nv_has_target(void)
{
    return (s_wifi_nv.img != SV_NULL) ? SV_TRUE : SV_FALSE;
}

sv_uint8_t app_wifi_nv_has_pending_frame(void)
{
    sv_uint8_t has = SV_FALSE;
    sv_uint32_t i;

    (void)sv_mutex_take(s_wifi_nv.lock);
    for (i = 0U; i < WIFI_NV_FRAME_SLOT_NUM; i++) {
        if ((s_wifi_nv.slots[i].state == WIFI_NV_SLOT_READY) &&
            (s_wifi_nv.slots[i].buf != SV_NULL)) {
            has = SV_TRUE;
            break;
        }
    }
    (void)sv_mutex_release(s_wifi_nv.lock);
    return has;
}

void app_wifi_nv_get_stat(sv_uint32_t *frame_get, sv_uint32_t *disp_ok,
                          sv_uint32_t *frame_drop, sv_uint32_t *bytes)
{
    if (frame_get != SV_NULL) { *frame_get = s_wifi_nv.st_get; }
    if (disp_ok   != SV_NULL) { *disp_ok   = s_wifi_nv.st_disp_ok; }
    if (frame_drop!= SV_NULL) { *frame_drop= s_wifi_nv.st_drop; }
    if (bytes     != SV_NULL) { *bytes     = s_wifi_nv.st_bytes; }
}

#else  /* SV_BSP_SOC_SF32LB57X: WiFi 未启用, 提供空壳保持链接 */

#include "app_wifi_nv.h"

void app_wifi_nv_init(void) { }
sv_uint8_t app_wifi_nv_display_update(void) { return 0U; }
void app_wifi_nv_reset(void) { }
sv_uint8_t app_wifi_nv_is_active(void) { return 0U; }
sv_uint8_t app_wifi_nv_is_connected(void) { return 0U; }
void app_wifi_nv_set_img(lv_obj_t *img) { (void)img; }
sv_uint8_t app_wifi_nv_has_pending_frame(void) { return 0U; }
sv_uint8_t app_wifi_nv_has_target(void) { return 0U; }
void app_wifi_nv_get_stat(sv_uint32_t *frame_get, sv_uint32_t *disp_ok,
                          sv_uint32_t *frame_drop, sv_uint32_t *bytes)
{
    if (frame_get != SV_NULL) { *frame_get = 0U; }
    if (disp_ok   != SV_NULL) { *disp_ok   = 0U; }
    if (frame_drop!= SV_NULL) { *frame_drop= 0U; }
    if (bytes     != SV_NULL) { *bytes     = 0U; }
}

#endif /* SV_BSP_SOC_SF32LB58X || !SV_BSP_SOC_SF32LB57X */
