/**
 * @file app_ble_nv.c
 * @brief BLE 导航画面数据组装实现 (SOL2.0 CMD 59 → 完整一帧 → LVGL 上屏)
 *
 * ============================================================================
 * 一、输入包结构 (12B 包头的切分由投屏中间件负责)
 * ============================================================================
 *
 *   CMD 59 内层包: [cmd 2B = 59][len 2B][12B 包头][本包数据 data_len B]
 *
 *   len      = 12 + 本包数据长度      (中间件日志里的 len)
 *   内层总长 = 4 + len = 16 + 本包数据 (中间件日志里的 pkt)
 *
 *   12B 包头 (本模块经 sv_cast_screen_pkt_t 消费, 不再自行按偏移取字节):
 *     length(4) | index(4) | data_len(2) | Type(1) | Reserved(1)
 *       length  : 原始文件总长
 *       index   : 拆分计数, 从 1 开始(1 = 新一帧首包)
 *       data_len: 本包数据长度字段(仅交叉校验, 以实收字节数为准)
 *       Type    : 0=整包 1=首包 2=中间包 3=尾包
 *       Reserved: bit0 回复位(1 = 要回 CMD 50) / bit1 出错新包标志
 *
 *   边界: 包头字段解析 / 应答时机 / 会话起止事件 = 投屏中间件(sv_cast_screen.c);
 *         数据段拼接 / 内容分流 / 上屏 = 本模块。
 *
 *   实机互证 (PktLenFile = CMD 44 应答里车机回给手机的值, 决定每包塞多少数据):
 *     PktLenFile = 240   → len = 252, pkt = 256    ← 日志实测
 *     PktLenFile = 10240 → len = 10252, pkt = 10256 ← 改成 10240 后
 *
 * ============================================================================
 * 二、帧内数据的两种模式 (对齐 ota_window.c 的 ota_handle_* 两条分支)
 * ============================================================================
 *
 *   各包的数据段按 index 顺序首尾相接拼成完整一帧。帧内可能带 10B 业务头:
 *     [type 2B][timestamp 4B][total_len 4B]   (type: 0=JPEG 1=MP3 2=EZIP 3=NAV_INFO)
 *   参考实现见 ble/ble_pan/.../ota_photoview_proc.c 的 judge_protocol(),
 *   其判定式 total_len + 10 == 文件总长 在本题里即 total_len + 10 == 本帧总长。
 *   上屏前自动识别并剥离该 10B 头。剥离后按内容分两种模式:
 *
 *   1) 整屏模式(FULL_MODE): 帧首为 FF D8 → 整屏 JPEG
 *        对应 ota_window.c: ota_handle_jpeg_info() → lv_img_set_src(cf=LV_IMG_CF_JPG)
 *
 *   2) 导航模式(NAV_MODE):  其余数据(非 JPEG / 非音频)
 *        对应 ota_window.c: ota_handle_nav_info(), 帧内布局:
 *          [json_len u32][json 文本][pic_len u32][pic]
 *          pic 自带 LVGL 图像头(lv_img_header_t), 即"ezip"数据:
 *          ota_window.c 里 dsc.data = pic + sizeof(lv_img_header_t)
 *        json 字段(参考 ota_window.c): roadName / distance / speed / remainTime /
 *          remainDistance / remainLights / turnIconChanged / turnIconName
 *
 *   模式判定沿用参考实现 ota_photoview_proc.c 的兜底规则:
 *     是 JPEG? → FULL ; 是音频? → 忽略 ; 其余 → NAV_INFO(导航模式)
 *
 * ============================================================================
 * 三、数据流与线程
 * ============================================================================
 *
 *   HAL(串行传输; 传输层分片已由 SDK 重组, 回调里拿到的是完整负载)
 *     → app_ble.c app_ble_data_callback()         [BLE 协议栈上下文: 按 cate_id 分流]
 *     → sv_cast_screen_recv()                    [BLE 协议栈上下文: 协议解析+登记应答]
 *     → app_ble_nv_on_data_pkt()                  [BLE 协议栈上下文: 只解析+拷贝]
 *     → app_ble_nv_display_update()               [HMI/LVGL 线程: 上屏]
 *   应答下行(任务上下文): app_ble_task → sv_cast_screen_send() → app_ble_send()
 *                         → Server(透传) → BSP → HAL → 手机
 */

#include <rtthread.h>
#include <stdio.h>          /* snprintf (与参考实现 ota_window.c 一致) */

#include "app_ble_nv.h"
#include "sv_cast_screen.h"     /* sv_cast_screen_pkt_t / SV_CAST_RESULT_* / SV_CAST_PKT_* */
#include "common_typedefs.h"
#include "common_log.h"

#include "lvgl.h"

/* ======================================================================
 * 配置常量
 * ====================================================================== */

/* 注: 12B 包头字段偏移 / Reserved 位域 / 分片类型(SV_CAST_PKT_*) 已由投屏中间件
 *     (sv_cast_screen.c) 解析, 本模块统一消费 sv_cast_screen_pkt_t, 不再自行维护
 *     一份协议布局常量(避免两处各定义一份, 改一处漏一处) */

/** 显示模式 (对齐参考实现 ota_photoview_proc.c 的 map_type_t) */
#define NV_MODE_NONE            0U   /* 尚未收到有效帧        */
#define NV_MODE_FULL            1U   /* 整屏 JPEG             */
#define NV_MODE_NAV             2U   /* JSON + 转向图标(ezip) */

/** 导航模式帧内布局: [json_len u32][json][pic_len u32][pic]
 *  @note json_len/pic_len 均为小端 u32; pic 自带 lv_img_header_t */
#define NV_NAV_JSON_MAX         (4U * 1024U) /* json 合理上限, 超出判为格式不符 */
#define NV_NAV_JSON_LOG_MAX     160U  /* 每次打印 json 的字节上限 */

/** 帧内可选业务头: [type 2B][timestamp 4B][total_len 4B]
 *  @note 协议模式下每帧第一包(index==1)开头带该 10B 头, type 直接声明内容类型,
 *        不必靠魔数猜; 老手机(无协议)没有该头, 才回退到按内容判 */
#define NV_BIZ_HDR_LEN          10U

/** 10B 业务头 type 字段取值 (dox/投屏协议/数据协议流程.md §6.2)
 *  @note 与 CMD 59 包头偏移 10 的分片 Type 同名但无关(那个是 0整/1首/2中/3尾) */
#define NV_BIZ_TYPE_JPEG        0U   /* 帧数据是 JPEG                    */
#define NV_BIZ_TYPE_MP3         1U   /* 帧数据是 MP3 (本模块不消费)      */
#define NV_BIZ_TYPE_EZIP        2U   /* 帧数据是 EZIP                    */
#define NV_BIZ_TYPE_NAV_INFO    3U   /* 帧数据是导航信息(JSON+转向图标)  */
#define NV_BIZ_TYPE_CAMERA_INFO 4U   /* 帧数据是相机信息                 */
/** 业务数据类型上界(= 合法 type 的最大值) */
#define NV_BIZ_TYPE_MAX         4U
/** 剥离业务头时用于兜底搜索 JPEG SOI 的窗口(字节) */
#define NV_SOI_SCAN_LEN         16U

/** 单帧最大字节数(PSRAM)。超出则丢帧并打日志, 按需调大
 *  @note 常驻 PSRAM = NV_SLOT_NUM(2) × 本值 = 128KB
 *  @note 定这个值的原因: 曾把 2×128KB=256KB 预分配启用后出现 BLE 控制器
 *        上电失败(未证实因果), 故先与 app_screen_casting 的单槽(64KB)同量级;
 *        若日志出现 "NV: 帧超缓冲(...)" 说明导航帧本身更大, 再往上调(如 128U*1024U) */
#define NV_FRAME_MAX            (64U * 1024U)
/** 组装槽数: 2 槽足够(一个组装中, 一个待显示/显示中) */
#define NV_SLOT_NUM             2U

/** 每次会话打印前 N 包的包头(用于钉死 12B 切分); 0 = 关闭 */
#define NV_DUMP_PKT_MAX         8U
/** 每次会话打印前 N 帧的"整帧诊断"(hex + 魔数扫描 + 块表 + SOI 探查); 0 = 关闭
 *  @note 每帧约 35~40 行日志, 且在 LVGL 线程里同步走 UART —— 实测会把上屏
 *        卡在打印上(帧率掉到 ~2FPS), 所以只对会话开头几帧开;
 *        之后每帧只保留 1 行"NV: 帧分流 ..."摘要 */
#define NV_DUMP_FRAME_MAX       2U
/** 解码器给出的尺寸合理性下界(小于则判为解析异常, 不上屏) */
#define NV_MIN_DIM              16U
/** 解码器给出的尺寸合理性上界(超过则判为解析异常, 不上屏) */
#define NV_MAX_DIM              2048U
/** 像素数/字节数最大比值: 用于校验"解码器给的 w×h 与数据量是否自洽"
 *  (允许 32 bit/像素, 即极限压缩); 超出说明解析出的尺寸是垃圾 */
#define NV_MAX_BITS_PER_BYTE    32U

/* ======================================================================
 * 内部类型
 * ====================================================================== */

/** 组装槽状态 */
typedef enum
{
    NV_SLOT_FREE = 0,       /* 空闲, 可写           */
    NV_SLOT_FILLING,        /* 正在写入(组装中)     */
    NV_SLOT_READY,          /* 组装完成, 待上屏     */
    NV_SLOT_DISPLAYING,     /* 已上屏, 缓冲仍被引用 */
} app_ble_nv_slot_state_t;

/** 组装槽 */
typedef struct
{
    sv_uint8_t   *data;     /* PSRAM 缓冲, NV_FRAME_MAX 字节 */
    sv_uint32_t   len;      /* 帧有效字节数                  */
    sv_uint8_t    state;    /* app_ble_nv_slot_state_t        */
    lv_img_dsc_t  dsc;      /* 每槽独立描述符: 保证 src 地址不同, 强制重解码 */
} app_ble_nv_slot_t;

/** 模块上下文 */
typedef struct
{
    app_ble_nv_slot_t  slot[NV_SLOT_NUM];
    struct rt_mutex   lock;

    sv_int32_t        fill_idx;       /* 组装中的槽索引, -1 = 无            */
    sv_uint32_t       fill_len;       /* 已组装字节数                       */
    sv_uint32_t       fill_total;     /* 期望总长(length 字段, 0 = 未知)    */
    sv_uint32_t       fill_last_idx;  /* 上一包序号(0 = 尚未收到包)         */
    sv_uint8_t        fill_gap;       /* 本次组装是否发生跳号               */

    sv_uint8_t        inited;         /* 是否初始化成功                     */
    sv_uint8_t        dump_left;      /* 本会话剩余"包头 dump"次数          */
    sv_uint8_t        dump_frame_left;/* 本会话剩余"整帧诊断"次数           */
    sv_uint8_t        hide_req;       /* 请求收起画面(复位时置位, LVGL 线程执行) */
    sv_uint8_t        disp_mode;      /* 上一帧模式(NV_MODE_*), 用于切界面  */
    lv_obj_t         *img;            /* 整屏模式: 全屏图片对象             */

    /* 转向图标自持缓冲 (参考实现 ota_window.c 的 nav_obj.ezip_data 同样是自持的):
       lv_img_set_src() 存的是**描述符指针**, 且 LVGL 是延迟解码(绘制时才读 data)。
       若直接引用槽的描述符/缓冲, 槽被下一帧复用后 "w/h/cf" 与实际数据不再匹配,
       解码参数非法 → epic(ACPU) 任务提交失败 → 断言死机(实测已复现) */
    sv_uint8_t       *icon_buf;       /* 图标数据原样拷贝(对齐分配)         */
    sv_uint32_t       icon_buf_sz;    /* 已分配容量                         */
    lv_img_dsc_t      icon_dsc;       /* 自持描述符(生命周期 = 本模块)      */

    /* 导航模式界面 (对应 ota_window.c 的 turn_icon / road_info / other_info) */
    lv_obj_t         *nav_cont;       /* 容器: 统一显示/隐藏                */
    lv_obj_t         *nav_icon;       /* 转向图标(pic/ezip)                 */
    lv_obj_t         *nav_road;       /* "xx米进入xx路, 速度:xx km/h"       */
    lv_obj_t         *nav_other;      /* 剩余时间/距离/红绿灯               */

    /* 统计 */
    sv_uint32_t       st_pkt;         /* 收到的 59 包数                     */
    sv_uint32_t       st_bytes;       /* 累计数据字节数                     */
    sv_uint32_t       st_frame_ok;    /* 组装成功帧数                       */
    sv_uint32_t       st_frame_drop;  /* 丢弃帧数                           */
    sv_uint32_t       st_disp_ok;     /* 实际上屏帧数                       */
    sv_uint32_t       st_gap;         /* 发生跳号的次数                     */
} app_ble_nv_ctx_t;

static app_ble_nv_ctx_t s_nv;

/* ======================================================================
 * 小工具: 小端读取 (逐字节拼装, 避免非对齐访问)
 * ====================================================================== */

static sv_uint16_t ble_nv_rd_u16(const sv_uint8_t *p)
{
    return (sv_uint16_t)((sv_uint16_t)p[0] | ((sv_uint16_t)p[1] << 8U));
}

static sv_uint32_t ble_nv_rd_u32(const sv_uint8_t *p)
{
    return ((sv_uint32_t)p[0])
         | ((sv_uint32_t)p[1] << 8U)
         | ((sv_uint32_t)p[2] << 16U)
         | ((sv_uint32_t)p[3] << 24U);
}

/* ======================================================================
 * 组装槽管理 (调用方须持有 lock)
 * ====================================================================== */

/**
 * @brief 申请一个可写入的槽
 * @return 槽索引; -1 = 无可用槽
 * @note 优先取 FREE; 没有 FREE 时抢一个 READY(旧帧反正会被新帧取代),
 *       但绝不抢 DISPLAYING(正被 LVGL 引用)
 */
static sv_int32_t ble_nv_alloc_slot(void)
{
    sv_int32_t i;
    sv_int32_t ret = -1;

    for (i = 0; i < (sv_int32_t)NV_SLOT_NUM; i++)
    {
        if (s_nv.slot[i].state == NV_SLOT_FREE)
        {
            ret = i;
            break;
        }
    }
    if (ret < 0)
    {
        for (i = 0; i < (sv_int32_t)NV_SLOT_NUM; i++)
        {
            if (s_nv.slot[i].state == NV_SLOT_READY)
            {
                ret = i;
                break;
            }
        }
    }
    return ret;
}

/**
 * @brief 丢弃当前未完成的组装 (调用方须持有 lock)
 */
static void ble_nv_fill_abort(void)
{
    if ((s_nv.fill_idx >= 0) && (s_nv.fill_idx < (sv_int32_t)NV_SLOT_NUM))
    {
        s_nv.slot[s_nv.fill_idx].state = NV_SLOT_FREE;
        s_nv.slot[s_nv.fill_idx].len = 0U;
    }
    s_nv.fill_idx = -1;
    s_nv.fill_len = 0U;
    s_nv.fill_total = 0U;
    s_nv.fill_last_idx = 0U;
}

/**
 * @brief 开始组装新的一帧 (调用方须持有 lock)
 * @param[in] total length 字段给出的期望总长, 0 = 未知
 */
static void ble_nv_fill_begin(sv_uint32_t total)
{
    ble_nv_fill_abort();
    s_nv.fill_idx = ble_nv_alloc_slot();
    if (s_nv.fill_idx >= 0)
    {
        s_nv.slot[s_nv.fill_idx].state = NV_SLOT_FILLING;
        s_nv.slot[s_nv.fill_idx].len = 0U;
    }
    s_nv.fill_total = total;
    s_nv.fill_gap = 0U;
    /* 期望总长超过缓冲: 直接判死, 避免收满一半才发现 */
    if ((total > 0U) && (total > (sv_uint32_t)NV_FRAME_MAX))
    {
        SV_LOG_INFO("NV: frame %u B > buf %u B, 请调大 NV_FRAME_MAX",
                    (unsigned int)total, (unsigned int)NV_FRAME_MAX);
        ble_nv_fill_abort();
        s_nv.st_frame_drop++;
    }
}

/* ======================================================================
 * 调试: dump 59 包头 (仅前若干包, 用于确认 12B 切分)
 * ====================================================================== */

/**
 * @brief 打印一包 CMD 59 的包头字段 (字段由中间件解析好)
 * @param[in] pkt 中间件解析结果
 */
static void ble_nv_dump_pkt(const sv_cast_screen_pkt_t *pkt)
{
    SV_LOG_INFO("NV: 59 hdr{len=%u idx=%u dlen=%u type=%u}"
                " rsp=%u newpkt=%u data=%u}",
                (unsigned int)pkt->total_len, (unsigned int)pkt->index,
                (unsigned int)pkt->hdr_data_len, (unsigned int)pkt->pkt_type,
                (unsigned int)pkt->need_rsp, (unsigned int)pkt->err_new_pkt,
                (unsigned int)pkt->data_bytes);
}

/* ======================================================================
 * 调试: dump 组装好的帧头 (识别数据格式用, 每帧一次)
 * ====================================================================== */

/** 打印 16 字节(一行), tag 用于区分起始偏移 */
static void ble_nv_log16(const char *tag, const sv_uint8_t *p)
{
    SV_LOG_INFO("NV: %s %02X %02X %02X %02X %02X %02X %02X %02X"
                " %02X %02X %02X %02X %02X %02X %02X %02X",
                tag,
                (int)p[0], (int)p[1], (int)p[2], (int)p[3],
                (int)p[4], (int)p[5], (int)p[6], (int)p[7],
                (int)p[8], (int)p[9], (int)p[10], (int)p[11],
                (int)p[12], (int)p[13], (int)p[14], (int)p[15]);
}

/**
 * @brief 扫描 2 字节魔数在帧内出现的位置(最多报前 8 处)
 * @note 用途: 判定负载是"分块容器"(同一魔数按固定周期重复)还是
 *       "缺 SOI 的 JPEG"(能找到 SOS/SOF/DHT 却找不到 SOI)
 */
static void ble_nv_scan_magic(const sv_uint8_t *d, sv_uint32_t len,
                          sv_uint8_t m0, sv_uint8_t m1, const char *tag)
{
    char        buf[80];
    sv_uint32_t n = 0U;
    sv_uint32_t cnt = 0U;
    sv_uint32_t i;

    buf[0] = '\0';
    for (i = 0U; ((i + 1U) < len) && (cnt < 8U); i++)
    {
        if ((d[i] == m0) && (d[i + 1U] == m1))
        {
            int w = snprintf(&buf[n], sizeof(buf) - n, "%s%u",
                             (cnt == 0U) ? "" : ",", (unsigned int)i);
            if (w <= 0)
            {
                break;
            }
            n += (sv_uint32_t)w;
            cnt++;
            if (n >= (sizeof(buf) - 8U))
            {
                break;
            }
        }
    }

    if (cnt == 0U)
    {
        SV_LOG_INFO("NV: scan %s : none", tag);
    }
    else
    {
        SV_LOG_INFO("NV: scan %s : %s%s", tag, buf, (cnt >= 8U) ? ",..." : "");
    }
}

/** 前向声明: JPEG 头解析(定义在本文件后部, 供帧诊断与"帧内找 JPEG"复用) */
static int ble_nv_jpeg_get_dimension(const sv_uint8_t *data, sv_uint32_t len,
                                 sv_uint32_t *out_w, sv_uint32_t *out_h);

/**
 * @brief 帧内 FF D8 命中处探查: 打前后 16B + 用 JPEG 解析器验证是否真起点
 * @note 有些私有容器会把真正的 JPEG 放在中间(前面是块表/元数据)。
 *       只有 ble_nv_jpeg_get_dimension() 能解析出 SOF 宽高, 才算"真起点"
 */
static void ble_nv_probe_jpeg(const sv_uint8_t *d, sv_uint32_t len)
{
    sv_uint32_t i;
    sv_uint32_t cnt = 0U;

    for (i = 0U; ((i + 1U) < len) && (cnt < 4U); i++)
    {
        sv_uint32_t w = 0U;
        sv_uint32_t h = 0U;

        if ((d[i] != 0xFFU) || (d[i + 1U] != 0xD8U))
        {
            continue;
        }
        if (i >= 16U)
        {
            ble_nv_log16("soi-16", d + i - 16U);    /* 若前 4B 是长度, 这里能看出来 */
        }
        ble_nv_log16("soi+00", d + i);
        if ((len - i) >= 32U)
        {
            ble_nv_log16("soi+16", d + i + 16U);
        }
        if (ble_nv_jpeg_get_dimension(&d[i], len - i, &w, &h) == 0)
        {
            SV_LOG_INFO("NV: @%u 是可用 JPEG 起点: %ux%u, 之后 %u B",
                        (unsigned int)i, (int)w, (int)h, (unsigned int)(len - i));
        }
        else
        {
            SV_LOG_INFO("NV: @%u 有 FF D8 但解析不出宽高(疑似巧合)",
                        (unsigned int)i);
        }
        cnt++;
    }

    if (cnt == 0U)
    {
        SV_LOG_INFO("NV: 帧内无 FF D8");
    }
}

/**
 * @brief 按 2 字节魔数切分, 打印前 N 个"记录块"的偏移 + 后续 16 字节
 * @note 用途: 手机侧私有容器(如 ezip/自有压缩流)多为 [魔数][长度/参数][数据]
 *       的**变长记录**; 打印每个块的头部就能反推字段含义与块长
 */
static void ble_nv_dump_blocks(const sv_uint8_t *d, sv_uint32_t len,
                           sv_uint8_t m0, sv_uint8_t m1,
                           sv_uint32_t max_cnt, const char *tag)
{
    sv_uint32_t i;
    sv_uint32_t cnt = 0U;

    for (i = 0U; ((i + 1U) < len) && (cnt < max_cnt); i++)
    {
        if ((d[i] != m0) || (d[i + 1U] != m1))
        {
            continue;
        }
        if ((len - i) >= 16U)
        {
            SV_LOG_INFO("NV: %s[%u] @%u  %02X %02X %02X %02X %02X %02X %02X %02X"
                        " %02X %02X %02X %02X %02X %02X %02X %02X",
                        tag, (unsigned int)cnt, (unsigned int)i,
                        (int)d[i], (int)d[i + 1U], (int)d[i + 2U], (int)d[i + 3U],
                        (int)d[i + 4U], (int)d[i + 5U], (int)d[i + 6U], (int)d[i + 7U],
                        (int)d[i + 8U], (int)d[i + 9U], (int)d[i + 10U], (int)d[i + 11U],
                        (int)d[i + 12U], (int)d[i + 13U], (int)d[i + 14U], (int)d[i + 15U]);
        }
        else
        {
            SV_LOG_INFO("NV: %s[%u] @%u (剩余不足 16B)",
                        tag, (unsigned int)cnt, (unsigned int)i);
        }
        cnt++;
    }

    if (cnt == 0U)
    {
        SV_LOG_INFO("NV: %s : none", tag);
    }
}

static void ble_nv_dump_frame(const sv_uint8_t *d, sv_uint32_t len)
{
    sv_uint32_t nz = len;
    sv_uint32_t i;
    sv_uint32_t base;

    /* 前 4B 视为魔数; 找它之后第一个非 0 字节, 用来判断"头部到底多长" */
    for (i = 4U; i < len; i++)
    {
        if (d[i] != 0U)
        {
            nz = i;
            break;
        }
    }

    if (nz >= len)
    {
        SV_LOG_INFO("NV: frame len=%u, 魔数后到帧尾全为 0", (unsigned int)len);
    }
    else
    {
        SV_LOG_INFO("NV: frame len=%u, 首个非 0 字节偏移=%u",
                    (unsigned int)len, (unsigned int)nz);
    }

    if (len >= 16U) { ble_nv_log16("f+000", d); }
    if (len >= 32U) { ble_nv_log16("f+016", d + 16U); }
    if (len >= 48U) { ble_nv_log16("f+032", d + 32U); }

    /* 首个非 0 字节所在的对齐块(若不在上面已打印的前 48B 内);
       它的偏移就是上一行日志里的 "首个非 0 字节偏移" */
    base = nz & ~15U;
    if ((nz < len) && (base >= 48U) && ((base + 16U) <= len))
    {
        ble_nv_log16("f+nz ", d + base);
    }

    /* 288B 周期: 若 288/576/864 处都出现同一个 2 字节魔数, 就是"分块容器";
       若只有 0 和 288 两处, 则是"4B 魔数 + 288B 定长头"的单一容器 */
    if ((len > 288U) && ((len - 288U) >= 16U)) { ble_nv_log16("f+288", d + 288U); }
    if ((len > 576U) && ((len - 576U) >= 16U)) { ble_nv_log16("f+576", d + 576U); }
    if ((len > 864U) && ((len - 864U) >= 16U)) { ble_nv_log16("f+864", d + 864U); }
    if (len >= 16U)                            { ble_nv_log16("f+end", d + len - 16U); }

    /* 魔数分布: 判定"JPEG 标记是否只是缺了 SOI"(实测: 全 none → 不是 JPEG) */
    ble_nv_scan_magic(d, len, 0xFFU, 0xD8U, "FF D8(SOI)  ");
    ble_nv_scan_magic(d, len, 0xFFU, 0xC0U, "FF C0(SOF)  ");
    ble_nv_scan_magic(d, len, 0xFFU, 0xDAU, "FF DA(SOS)  ");
    ble_nv_scan_magic(d, len, 0xFFU, 0xD9U, "FF D9(EOI)  ");

    /* 记录块: 前 16 个 FF F3 块的 偏移+后续16B —— 用来反推私有容器结构
       (看相邻块的间距规律: 本次实测 blk[3]~[6] 间距恒为 144B) */
    ble_nv_dump_blocks(d, len, 0xFFU, 0xF3U, 16U, "blk");

    /* FF D8 命中处探查: 判定"帧中间是否藏了一张真 JPEG"(真起点可直接上屏) */
    ble_nv_probe_jpeg(d, len);

    /* 尾部 0x55 填充长度(帧常被填充到对齐边界, 见文档 §6.1 "对齐时含填充") */
    {
        sv_uint32_t pad = len;

        while ((pad > 0U) && (d[pad - 1U] == 0x55U))
        {
            pad--;
        }
        SV_LOG_INFO("NV: 尾部 0x55 填充 %u 字节 (数据止于偏移 %u)",
                    (unsigned int)(len - pad), (unsigned int)pad);
    }
}

/* ======================================================================
 * 生产者: 收到一包 CMD 59 (包头字段由投屏中间件解析后交来)
 * ====================================================================== */

/**
 * @brief 处理一包 CMD 59 数据: 数据段按序拼接成完整一帧
 * @param[in]  pkt           中间件解析结果(包头字段 + 本包数据段指针/长度)
 * @param[out] out_new_index 漏包重传起点下标(仅返回 SV_CAST_RESULT_LOST 时有效; 可传 SV_NULL)
 * @return CMD 50 的 Result: SV_CAST_RESULT_OK 正常 / _LOST 漏包 / _ERR 错包
 * @note 运行在 BLE 协议栈回调上下文(中间件数据回调): 只拷贝 + 轻量日志, 禁止阻塞
 * @note 包头字段合法性(负载不足 12B 等)已由中间件校验, 本函数只判数据段是否可用
 */
sv_uint8_t app_ble_nv_on_data_pkt(const sv_cast_screen_pkt_t *pkt,
                                 sv_uint32_t *out_new_index)
{
    sv_uint32_t length;
    sv_uint32_t index;
    sv_uint32_t data_bytes;
    sv_uint32_t expect;
    sv_uint16_t data_len;
    sv_uint8_t  pkt_type;
    sv_uint8_t  do_begin;
    sv_uint8_t  gap;

    if (out_new_index != SV_NULL)
    {
        *out_new_index = 0U;
    }

    if ((pkt == SV_NULL) || (pkt->data == SV_NULL))
    {
        SV_LOG_INFO("NV: 59 drop: pkt or data is NULL");
        return SV_CAST_RESULT_ERR;          /* 包本身不可用 */
    }
    if (s_nv.inited == 0U)
    {
        return SV_CAST_RESULT_OK;           /* 模块未启用: 不报错, 免得手机中止传输 */
    }

    length     = pkt->total_len;
    index      = pkt->index;
    data_len   = pkt->hdr_data_len;
    pkt_type   = pkt->pkt_type;
    data_bytes = (sv_uint32_t)pkt->data_bytes;   /* 以实收字节数为准(中间件已按实收裁剪) */

    if (s_nv.dump_left > 0U)
    {
        ble_nv_dump_pkt(pkt);
        s_nv.dump_left--;
    }

    /* 空数据包(只有 12B 包头): 只需 ACK, 不改动组装状态 */
    if (data_bytes == 0U)
    {
        return SV_CAST_RESULT_OK;
    }

    rt_mutex_take(&s_nv.lock, RT_WAITING_FOREVER);

    s_nv.st_pkt++;
    s_nv.st_bytes += data_bytes;

    /* 1) 先判是否要"重开一帧": 首包 / 序号回到 1 / 当前没在组装且不是中间包 */
    do_begin = SV_FALSE;
    if ((pkt_type == SV_CAST_PKT_FIRST) || (index == 1U))
    {
        do_begin = SV_TRUE;
    }
    else if ((s_nv.fill_idx < 0) && (pkt_type != SV_CAST_PKT_MIDDLE))
    {
        /* 没在组装中却收到整包/尾包: 宽容处理, 从本包重新起帧 */
        do_begin = SV_TRUE;
    }

    /* 2) 跳号检测: 只在"接着上一包继续写"时才判漏包。
       必须排在 do_begin 之后 —— 新帧首包(idx==1)天然不连续,
       若先判跳号会把它误判成漏包, 导致后续所有帧被拒收(实测踩过)。
       真漏包时本包不回填, 回 Result=13 + 期望下标, 由手机从该下标重传;
       已组装的前缀保留, 重传包接上即可 */
    gap = SV_FALSE;
    expect = 0U;
    if ((do_begin == SV_FALSE) && (s_nv.fill_idx >= 0)
        && (s_nv.fill_last_idx != 0U)
        && (index != (s_nv.fill_last_idx + 1U)))
    {
        gap = SV_TRUE;
        expect = s_nv.fill_last_idx + 1U;
        s_nv.st_gap++;
        s_nv.fill_gap = 1U;
    }
    if (gap != SV_FALSE)
    {
        rt_mutex_release(&s_nv.lock);
        if (out_new_index != SV_NULL)
        {
            *out_new_index = expect;
        }
        SV_LOG_INFO("NV: 漏包 idx=%u (期望 %u), 回 Result=13 请手机重传",
                    (unsigned int)index, (unsigned int)expect);
        return SV_CAST_RESULT_LOST;
    }

    /* 3) 重开一帧 */
    if (do_begin != SV_FALSE)
    {
        if (s_nv.fill_idx >= 0)
        {
            s_nv.st_frame_drop++;   /* 上一帧没收完就被新帧顶掉 */
        }
        ble_nv_fill_begin(length);
    }

    if (s_nv.fill_idx < 0)
    {
        /* 无槽可用(组装中+显示中互相顶住): 如实回报错包, 不静默丢数据 */
        rt_mutex_release(&s_nv.lock);
        SV_LOG_INFO("NV: no slot, drop pkt idx=%u", (unsigned int)index);
        return SV_CAST_RESULT_ERR;
    }

    s_nv.fill_last_idx = index;

    if ((s_nv.fill_len + data_bytes) > (sv_uint32_t)NV_FRAME_MAX)
    {
        SV_LOG_INFO("NV: 帧超缓冲(%u + %u > %u), 丢弃",
                    (unsigned int)s_nv.fill_len, (unsigned int)data_bytes,
                    (unsigned int)NV_FRAME_MAX);
        ble_nv_fill_abort();
        s_nv.st_frame_drop++;
        rt_mutex_release(&s_nv.lock);
        return SV_CAST_RESULT_ERR;
    }

    /* 数据段直接取自中间件交来的缓冲(仅本次回调内有效, 故必须当场拷入槽) */
    rt_memcpy(&s_nv.slot[s_nv.fill_idx].data[s_nv.fill_len],
              pkt->data, data_bytes);
    s_nv.fill_len += data_bytes;

    /* 完成判定: 整包 / 尾包 / 已达期望总长 */
    if ((pkt_type == SV_CAST_PKT_WHOLE) || (pkt_type == SV_CAST_PKT_ENDING)
        || ((s_nv.fill_total > 0U) && (s_nv.fill_len >= s_nv.fill_total)))
    {
        SV_LOG_INFO("NV: frame ready %u B (pkt=%u%s)",
                    (unsigned int)s_nv.fill_len, (unsigned int)index,
                    (s_nv.fill_gap != 0U) ? ", 有漏包" : "");

        s_nv.slot[s_nv.fill_idx].len = s_nv.fill_len;
        s_nv.slot[s_nv.fill_idx].state = NV_SLOT_READY;
        s_nv.st_frame_ok++;

        /* 关键: 收满一帧必须复位组装状态。否则残留的 fill_last_idx 会让
           下一帧的首包(idx=1)命中跳号判定, 被误判成"漏包"而整帧拒收 */
        s_nv.fill_idx = -1;
        s_nv.fill_len = 0U;
        s_nv.fill_total = 0U;
        s_nv.fill_last_idx = 0U;
    }

    rt_mutex_release(&s_nv.lock);
    return SV_CAST_RESULT_OK;
}

/* ======================================================================
 * JPEG 尺寸解析 (纯软件扫 SOF 段; 与 app_screen_casting.c 同思路)
 * ====================================================================== */

static int ble_nv_jpeg_get_dimension(const sv_uint8_t *data, sv_uint32_t len,
                                 sv_uint32_t *out_w, sv_uint32_t *out_h)
{
    sv_uint32_t pos = 2U;
    sv_uint16_t seg_len;
    sv_uint8_t  marker;

    if ((data == SV_NULL) || (len < 4U) || (out_w == SV_NULL) || (out_h == SV_NULL))
    {
        return -1;
    }
    if ((data[0] != 0xFFU) || (data[1] != 0xD8U))
    {
        return -1;
    }

    while ((pos + 9U) < len)
    {
        if (data[pos] != 0xFFU)
        {
            pos++;
            continue;
        }
        marker = data[pos + 1U];
        /* 无长度字段的标记: SOI / TEM / RSTn */
        if ((marker == 0xD8U) || (marker == 0x01U)
            || ((marker >= 0xD0U) && (marker <= 0xD7U)))
        {
            pos += 2U;
            continue;
        }
        seg_len = ble_nv_rd_u16(&data[pos + 2U]);
        /* SOF 段: C0~CF 去掉 C4(DHT) / C8(JPG) / CC(DAC) */
        if ((marker >= 0xC0U) && (marker <= 0xCFU)
            && (marker != 0xC4U) && (marker != 0xC8U) && (marker != 0xCCU))
        {
            /* SOF: [FF xx][len 2][精度 1][高 2][宽 2] */
            *out_h = (sv_uint32_t)(((sv_uint32_t)data[pos + 5U] << 8U)
                                   | (sv_uint32_t)data[pos + 6U]);
            *out_w = (sv_uint32_t)(((sv_uint32_t)data[pos + 7U] << 8U)
                                   | (sv_uint32_t)data[pos + 8U]);
            return 0;
        }
        if (seg_len < 2U)
        {
            return -1;
        }
        pos += 2U + (sv_uint32_t)seg_len;
    }
    return -1;
}

/* ======================================================================
 * 导航模式(NAV) 一: JSON 字段提取
 *   本工程未启用 cJSON(rtconfig.h 无 PKG_USING_CJSON), 故自行做最小解析:
 *   定位 "key" → 跳 ':' → 去空白 → 取值。字符串取到闭合引号, 数字取到非数字。
 *   字段名与参考实现 ota_window.c 的 ota_handle_nav_info() 一致。
 * ====================================================================== */

/**
 * @brief 定位 "key" 的值首地址
 * @return 值首地址(字符串时指向引号内首字节); SV_NULL = 未找到
 */
static const char *ble_nv_json_find(const char *json, sv_uint32_t json_len,
                                const char *key, sv_uint8_t *out_is_str)
{
    sv_uint32_t klen = (sv_uint32_t)rt_strlen(key);
    sv_uint32_t i;

    if ((json == SV_NULL) || (json_len <= (klen + 2U)))
    {
        return SV_NULL;
    }

    for (i = 0U; (i + klen + 2U) < json_len; i++)
    {
        if (json[i] != '"')
        {
            continue;
        }
        if (rt_strncmp(&json[i + 1U], key, (rt_size_t)klen) != 0)
        {
            continue;
        }
        /* 必须紧接 " 与 : , 否则是子串误命中(如 turnIconName 里的 IconName) */
        if ((json[i + 1U + klen] != '"') || (json[i + 2U + klen] != ':'))
        {
            continue;
        }
        i += (klen + 3U);                   /* 挪到 ':' 之后 */
        while ((i < json_len) && ((json[i] == ' ') || (json[i] == '\t')))
        {
            i++;
        }
        if (i >= json_len)
        {
            return SV_NULL;
        }
        if (out_is_str != SV_NULL)
        {
            *out_is_str = (json[i] == '"') ? 1U : 0U;
        }
        return (json[i] == '"') ? &json[i + 1U] : &json[i];
    }
    return SV_NULL;
}

/** @brief 取字符串字段; SV_TRUE = 取到且非空 */
static sv_uint8_t ble_nv_json_get_str(const char *json, sv_uint32_t json_len,
                                  const char *key, char *out, sv_uint32_t out_sz)
{
    const char *p;
    sv_uint32_t n = 0U;

    if ((out == SV_NULL) || (out_sz == 0U))
    {
        return SV_FALSE;
    }
    out[0] = '\0';
    p = ble_nv_json_find(json, json_len, key, SV_NULL);
    if (p == SV_NULL)
    {
        return SV_FALSE;
    }
    while (((n + 1U) < out_sz)
           && (((sv_uint32_t)(p - json) + n) < json_len)
           && (p[n] != '"') && (p[n] != '\0') && (p[n] != ','))
    {
        out[n] = p[n];
        n++;
    }
    out[n] = '\0';
    return (n > 0U) ? SV_TRUE : SV_FALSE;
}

/** @brief 取整数字段; 未找到返回 def */
static sv_int32_t ble_nv_json_get_int(const char *json, sv_uint32_t json_len,
                                  const char *key, sv_int32_t def)
{
    const char *p = ble_nv_json_find(json, json_len, key, SV_NULL);
    sv_int32_t  v = 0;
    sv_uint8_t  neg = 0U;

    if (p == SV_NULL)
    {
        return def;
    }
    if (*p == '-')
    {
        neg = 1U;
        p++;
    }
    if ((*p < '0') || (*p > '9'))
    {
        return def;
    }
    while ((*p >= '0') && (*p <= '9') && (((sv_uint32_t)(p - json)) < json_len))
    {
        v = (v * 10) + (sv_int32_t)(*p - '0');
        p++;
    }
    return (neg != 0U) ? (-v) : v;
}

/** @brief 取布尔字段; 未找到返回 def
 *  @note 手机侧用 Gson 序列化, 布尔输出为 true/false(不是 0/1),
 *        因此不能复用 ble_nv_json_get_int(它见到 't' 会直接返回 def) */
static sv_uint8_t ble_nv_json_get_bool(const char *json, sv_uint32_t json_len,
                                   const char *key, sv_uint8_t def)
{
    const char *p = ble_nv_json_find(json, json_len, key, SV_NULL);

    if (p == SV_NULL)
    {
        return def;
    }
    if ((*p == 't') || (*p == 'T') || (*p == '1'))
    {
        return SV_TRUE;
    }
    if ((*p == 'f') || (*p == 'F') || (*p == '0'))
    {
        return SV_FALSE;
    }
    return def;
}

/* ======================================================================
 * 导航模式(NAV) 二: 上屏
 *   帧布局(参考 ota_window.c 的 ota_handle_nav_info):
 *     [json_len u32][json 文本][pic_len u32][pic(自带 lv_img_header_t)]
 * ====================================================================== */

/** @brief 按需创建导航界面(图标 + 上下两条文字); 返回 SV_TRUE = 可用 */
static sv_uint8_t ble_nv_nav_ensure_ui(void)
{
    if (s_nv.nav_cont != SV_NULL)
    {
        return SV_TRUE;
    }

    s_nv.nav_cont = lv_obj_create(lv_scr_act());
    if (s_nv.nav_cont == SV_NULL)
    {
        SV_LOG_INFO("NV: WARN nav_cont 创建失败");
        return SV_FALSE;
    }
    lv_obj_remove_style_all(s_nv.nav_cont);
    lv_obj_set_style_bg_color(s_nv.nav_cont, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s_nv.nav_cont, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_size(s_nv.nav_cont, LV_PCT(100), LV_PCT(100));
    lv_obj_clear_flag(s_nv.nav_cont, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_center(s_nv.nav_cont);

    s_nv.nav_icon = lv_img_create(s_nv.nav_cont);

    s_nv.nav_road = lv_label_create(s_nv.nav_cont);
    lv_obj_set_style_text_color(s_nv.nav_road, lv_color_white(), LV_PART_MAIN);
    lv_label_set_long_mode(s_nv.nav_road, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(s_nv.nav_road, LV_PCT(90));
    lv_obj_align(s_nv.nav_road, LV_ALIGN_TOP_MID, 0, 16);

    s_nv.nav_other = lv_label_create(s_nv.nav_cont);
    lv_obj_set_style_text_color(s_nv.nav_other, lv_color_white(), LV_PART_MAIN);
    lv_label_set_long_mode(s_nv.nav_other, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(s_nv.nav_other, LV_PCT(90));
    lv_obj_align(s_nv.nav_other, LV_ALIGN_BOTTOM_MID, 0, -16);

    return SV_TRUE;
}

/**
 * @brief 把转向图标数据拷进本模块自持缓冲, 并填好自持描述符
 * @param[in] pic     图标数据(带内嵌 lv_img_header_t)
 * @param[in] pic_len 图标数据字节数
 * @param[in] hdr     解码器解析出的头(调用方已做过尺寸校验)
 * @return SV_TRUE: 已存好; SV_FALSE: 分配失败(调用方应保留上一张图标)
 * @note 必须拷贝, 理由见 app_ble_nv_ctx_t.icon_buf 处注释:
 *       直接引用槽缓冲会让"描述符与数据"在槽复用后错位, 绘制时崩在 epic 任务提交
 */
static sv_uint8_t ble_nv_icon_store(const sv_uint8_t *pic, sv_uint32_t pic_len,
                                const lv_img_header_t *hdr)
{
    if (pic_len > s_nv.icon_buf_sz)
    {
        if (s_nv.icon_buf != SV_NULL)
        {
            rt_free_align(s_nv.icon_buf);
            s_nv.icon_buf = SV_NULL;
            s_nv.icon_buf_sz = 0U;
        }
        s_nv.icon_buf = (sv_uint8_t *)rt_malloc_align((rt_size_t)pic_len, 64);
        if (s_nv.icon_buf == SV_NULL)
        {
            SV_LOG_INFO("NV: WARN 图标缓冲 %u B 分配失败", (unsigned int)pic_len);
            return SV_FALSE;
        }
        s_nv.icon_buf_sz = pic_len;
    }

    rt_memcpy(s_nv.icon_buf, pic, pic_len);

    /* 描述符固定用自身这一份: 地址不变, 但数据变了 → 调用方需先让缓存失效 */
    rt_memset(&s_nv.icon_dsc, 0, sizeof(s_nv.icon_dsc));
    s_nv.icon_dsc.data = (const void *)(s_nv.icon_buf + sizeof(lv_img_header_t));
    s_nv.icon_dsc.data_size = pic_len - (sv_uint32_t)sizeof(lv_img_header_t);
    s_nv.icon_dsc.header.cf = hdr->cf;
    s_nv.icon_dsc.header.w = hdr->w;
    s_nv.icon_dsc.header.h = hdr->h;
    return SV_TRUE;
}

/**
 * @brief 导航模式上屏: 解析帧 → 图标 + 文字
 * @param[in] d   帧首(已剥离 10B 业务头)
 * @param[in] len 帧长
 * @return SV_TRUE: 已上屏(或已更新文字); SV_FALSE: 数据不符已知布局, 未上屏
 * @note 图标数据会拷进本模块自持缓冲, 不引用槽缓冲/槽描述符
 */
static sv_uint8_t ble_nv_nav_show(const sv_uint8_t *d, sv_uint32_t len)
{
    sv_uint32_t json_len;
    sv_uint32_t pic_len;
    const sv_uint8_t *pic;
    const char *json;
    char        road[64];
    char        icon_name[48];
    char        time_str[24];
    char        dis_str[24];
    sv_int32_t  distance;
    sv_int32_t  speed;
    sv_int32_t  remain_sec;
    sv_int32_t  remain_dis;
    sv_int32_t  remain_lights;
    sv_int32_t  icon_changed;
    sv_uint8_t  got_pic = SV_FALSE;
    lv_img_header_t hdr;

    if ((d == SV_NULL) || (len <= 4U))
    {
        SV_LOG_INFO("NV: NAV 帧过短 len=%u", (unsigned int)len);
        return SV_FALSE;
    }

    json_len = ble_nv_rd_u32(d);
    if ((json_len == 0U) || (json_len > (sv_uint32_t)NV_NAV_JSON_MAX)
        || ((json_len + 4U) > len))
    {
        /* 与已知布局不符: 打印原始字节供反推(规格之外的新格式) */
        SV_LOG_INFO("NV: NAV 帧布局不符 json_len=%u frame=%u",
                    (unsigned int)json_len, (unsigned int)len);
        if (len >= 16U)
        {
            ble_nv_log16("nav+000", d);
        }
        return SV_FALSE;
    }

    /* 手机侧 SFPreviewNavContent.mashal() 的真实布局:
         [json_len u32][json][pic_len u32][pic]
       —— 后半段(转向图标)是**可选**的: 手机只在 turnIconChanged=true 时才发
       (MiniMapViewController.sendNavInfo(): turnIconEZip 为 null 时 mashal()
        只拼前面一段), 所以"帧长恰为 4 + json_len"是正常的纯文字帧,
       不能判成格式错误(docx 只定义了外层 59 包头, 这里以手机实现为准)。 */
    json = (const char *)&d[4];
    if ((json_len + 8U) <= len)
    {
        pic_len = ble_nv_rd_u32(&d[4U + json_len]);
        pic = &d[4U + json_len + 4U];
        if ((pic_len == 0U) || ((4U + json_len + 4U + pic_len) > len))
        {
            /* 长度字段自相矛盾: 当"无图标"处理, 文字照常显示 */
            SV_LOG_INFO("NV: NAV 图标段长度异常 pic_len=%u frame=%u, 仅显示文字",
                        (unsigned int)pic_len, (unsigned int)len);
            pic_len = 0U;
            pic = SV_NULL;
        }
    }
    else
    {
        pic_len = 0U;
        pic = SV_NULL;              /* turnIconChanged=false: 本帧不带图标 */
    }

    /* ---- 1) 打印 json 摘要(导航数据的本体, 便于无界面时也能核对) ----
       json 不以 '\0' 结尾且后面可能紧跟 pic 数据, 必须先按 json_len 截断到
       本地缓冲再打印, 否则 %s 会一路读到 pic 数据(帧可上万字节)把日志刷爆 */
    {
        char jsn[NV_NAV_JSON_LOG_MAX + 1U];
        sv_uint32_t log_len = (json_len < (sv_uint32_t)NV_NAV_JSON_LOG_MAX)
                              ? json_len : (sv_uint32_t)NV_NAV_JSON_LOG_MAX;

        rt_memcpy(jsn, json, log_len);
        jsn[log_len] = '\0';
        SV_LOG_INFO("NV: NAV json %u B%s>%s%s",
                    (unsigned int)json_len,
                    (log_len < json_len) ? "(截断" : "",
                    jsn,
                    (log_len < json_len) ? ")" : "");
    }

    if (ble_nv_nav_ensure_ui() == SV_FALSE)
    {
        return SV_FALSE;
    }

    /* 切到导航界面: 两种模式的界面互斥(参考 ota_window.c 的 bg_cont/nav_cont 切换) */
    if (s_nv.disp_mode != (sv_uint8_t)NV_MODE_NAV)
    {
        if (s_nv.img != SV_NULL)
        {
            lv_obj_add_flag(s_nv.img, LV_OBJ_FLAG_HIDDEN);
        }
        lv_obj_clear_flag(s_nv.nav_cont, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(s_nv.nav_cont);
    }

    /* ---- 2) 文字: 字段与 ota_window.c 一致 ---- */
    road[0] = '\0';
    (void)ble_nv_json_get_str(json, json_len, "roadName", road, sizeof(road));
    distance      = ble_nv_json_get_int(json, json_len, "distance", 0);
    speed         = ble_nv_json_get_int(json, json_len, "speed", 0);
    remain_sec    = ble_nv_json_get_int(json, json_len, "remainTime", 0);
    remain_dis    = ble_nv_json_get_int(json, json_len, "remainDistance", 0);
    remain_lights = ble_nv_json_get_int(json, json_len, "remainLights", 0);
    icon_changed  = (sv_int32_t)ble_nv_json_get_bool(json, json_len, "turnIconChanged", 1U);
    icon_name[0]  = '\0';
    (void)ble_nv_json_get_str(json, json_len, "turnIconName", icon_name, sizeof(icon_name));

    lv_label_set_text_fmt(s_nv.nav_road, "%d米进入%s, 速度:%dkm/h",
                          (int)distance, (road[0] != '\0') ? road : "未知道路",
                          (int)speed);

    if (remain_sec > 3600)
    {
        (void)snprintf(time_str, sizeof(time_str), "%d小时%d分钟",
                       (int)(remain_sec / 3600), (int)(remain_sec % 3600 / 60));
    }
    else
    {
        (void)snprintf(time_str, sizeof(time_str), "%d分钟", (int)(remain_sec / 60));
    }
    if (remain_dis > 1000)
    {
        (void)snprintf(dis_str, sizeof(dis_str), "%d.%d公里",
                       (int)(remain_dis / 1000), (int)((remain_dis % 1000) / 100));
    }
    else
    {
        (void)snprintf(dis_str, sizeof(dis_str), "%d米", (int)remain_dis);
    }
    /* 第二行: 剩余时间 + 剩余距离 + 红绿灯个数
       (手机 SFPreviewNavInfo 就这些字段; 参考实现的"预计到达时间"要时间源,
        本模块不做, 免得显示错误时间) */
    lv_label_set_text_fmt(s_nv.nav_other, "剩余 %s %s, 红绿灯:%d个",
                          time_str, dis_str, (int)remain_lights);

    /* ---- 3) 转向图标(可选): pic 自带 LVGL 图像头(ezip), 与 ota_window.c 同一做法 ----
       手机只在 turnIconChanged=true 的帧里带图标; 没带就沿用上一张(画面不闪空) */
    if ((pic != SV_NULL) && (pic_len > (sv_uint32_t)sizeof(lv_img_header_t)))
    {
        if (lv_img_decoder_get_info((const void *)pic, &hdr) != LV_RES_OK)
        {
            SV_LOG_INFO("NV: NAV 图标解码器不识别 pic_len=%u, 头部:",
                        (unsigned int)pic_len);
            ble_nv_log16("ezip+000", pic);
        }
        else if ((hdr.w < (lv_coord_t)NV_MIN_DIM) || (hdr.h < (lv_coord_t)NV_MIN_DIM)
                 || (hdr.w > (lv_coord_t)NV_MAX_DIM) || (hdr.h > (lv_coord_t)NV_MAX_DIM)
                 || (((sv_uint32_t)hdr.w * (sv_uint32_t)hdr.h)
                     > (pic_len * (sv_uint32_t)NV_MAX_BITS_PER_BYTE)))
        {
            SV_LOG_INFO("NV: NAV 图标尺寸异常 cf=%u %dx%d pic_len=%u, 忽略",
                        (unsigned int)hdr.cf, (int)hdr.w, (int)hdr.h,
                        (unsigned int)pic_len);
        }
        else if (ble_nv_icon_store(pic, pic_len, &hdr) != SV_FALSE)
        {
            /* 先让缓存失效(描述符地址不变、内容已换), 再交给 LVGL */
            lv_img_cache_invalidate_src(&s_nv.icon_dsc);
            lv_img_set_src(s_nv.nav_icon, &s_nv.icon_dsc);
            lv_obj_center(s_nv.nav_icon);
            got_pic = SV_TRUE;
            SV_LOG_INFO("NV: NAV 图标 cf=%u %dx%d pic_len=%u (已拷入自持缓冲)",
                        (unsigned int)hdr.cf, (int)hdr.w, (int)hdr.h,
                        (unsigned int)pic_len);
        }
        else
        {
            /* 分配失败: 保留上一张图标 */
        }
    }

    SV_LOG_INFO("NV: NAV 显示 %s(distance=%d speed=%d remain=%d/%d lights=%d"
                " icon=%s changed=%d pic=%u B%s)",
                (got_pic != SV_FALSE) ? "图标+" : "",
                (int)distance, (int)speed, (int)remain_sec, (int)remain_dis,
                (int)remain_lights, icon_name, (int)icon_changed,
                (unsigned int)pic_len,
                (pic == SV_NULL) ? "(本帧无图标段)"
                                 : ((got_pic != SV_FALSE) ? ""
                                                          : "(图标未识别, 只显示文字)"));
    return SV_TRUE;
}

/* ======================================================================
 * 整屏显示(共用): JPEG 与"解码器识别的整图(ezip 等)"都走这里
 * ====================================================================== */

/** @brief 用槽描述符整屏显示一张已填好的图; SV_TRUE = 已上屏 */
static sv_uint8_t ble_nv_full_show(app_ble_nv_slot_t *slot, const char *tag)
{
    if (s_nv.img == SV_NULL)
    {
        s_nv.img = lv_img_create(lv_scr_act());
        if (s_nv.img != SV_NULL)
        {
            lv_obj_set_style_bg_opa(s_nv.img, LV_OPA_TRANSP, LV_PART_MAIN);
        }
    }
    if (s_nv.img == SV_NULL)
    {
        SV_LOG_INFO("NV: WARN lv_img_create 失败, 无法上屏");
        return SV_FALSE;
    }

    lv_img_cache_invalidate_src(&slot->dsc);
    if ((slot->dsc.header.w > 0) && (slot->dsc.header.h > 0))
    {
        lv_obj_set_size(s_nv.img, slot->dsc.header.w, slot->dsc.header.h);
    }
    /* 两种界面互斥(参考 ota_window.c 的 bg_cont/nav_cont 切换) */
    if (s_nv.nav_cont != SV_NULL)
    {
        lv_obj_add_flag(s_nv.nav_cont, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_clear_flag(s_nv.img, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(s_nv.img);
    lv_img_set_src(s_nv.img, &slot->dsc);
    lv_obj_center(s_nv.img);
    lv_obj_invalidate(s_nv.img);
    s_nv.disp_mode = (sv_uint8_t)NV_MODE_FULL;
    s_nv.st_disp_ok++;

    SV_LOG_INFO("NV: disp %s data=%u B cf=%u %dx%d",
                tag, (unsigned int)slot->dsc.data_size,
                (unsigned int)slot->dsc.header.cf,
                (int)slot->dsc.header.w, (int)slot->dsc.header.h);
    return SV_TRUE;
}

/**
 * @brief 请 LVGL 解码器识别并整屏显示(ezip 等)
 * @note 车机 LV_USE_EZIP=1, 手机端的"整图/图标 ezip"就是走这条路:
 *       参考 ota_window.c —— 先 lv_img_decoder_get_info 取 cf/w/h,
 *       再取 data = 图首 + sizeof(lv_img_header_t)(头内嵌在数据里)
 * @return SV_TRUE: 已识别并填好 slot->dsc(是否上屏由调用方决定)
 */
static sv_uint8_t ble_nv_decoded_prepare(app_ble_nv_slot_t *slot,
                                     const sv_uint8_t *d, sv_uint32_t len)
{
    lv_img_header_t hdr;

    if ((d == SV_NULL) || (len <= (sv_uint32_t)sizeof(lv_img_header_t)))
    {
        return SV_FALSE;
    }
    if (lv_img_decoder_get_info((const void *)d, &hdr) != LV_RES_OK)
    {
        return SV_FALSE;
    }
    /* 尺寸/数据量自洽性校验: 解码器对垃圾数据也可能返回"成功" */
    if ((hdr.w < (lv_coord_t)NV_MIN_DIM) || (hdr.h < (lv_coord_t)NV_MIN_DIM)
        || (hdr.w > (lv_coord_t)NV_MAX_DIM) || (hdr.h > (lv_coord_t)NV_MAX_DIM)
        || (((sv_uint32_t)hdr.w * (sv_uint32_t)hdr.h)
            > (len * (sv_uint32_t)NV_MAX_BITS_PER_BYTE)))
    {
        SV_LOG_INFO("NV: 解码器尺寸不可信 cf=%u %dx%d len=%u",
                    (unsigned int)hdr.cf, (int)hdr.w, (int)hdr.h, (unsigned int)len);
        return SV_FALSE;
    }

    slot->dsc.data = (const void *)(d + sizeof(lv_img_header_t));
    slot->dsc.data_size = len - (sv_uint32_t)sizeof(lv_img_header_t);
    slot->dsc.header.cf = hdr.cf;
    slot->dsc.header.w = hdr.w;
    slot->dsc.header.h = hdr.h;
    return SV_TRUE;
}

/**
 * @brief 帧内查找合法 JPEG 起点并整屏显示(最后一道兜底)
 * @note 有些私有容器会把真正的 JPEG 放在中间(前面是块表/元数据)。
 *       只有能解析出 SOF 宽高且尺寸合理时才认, 避免把压缩数据里的巧合字节
 *       当成 JPEG; data 指向帧内该偏移, 生命周期由槽缓冲保证
 * @return SV_TRUE: 找到并已上屏
 */
static sv_uint8_t ble_nv_jpeg_embed_show(app_ble_nv_slot_t *slot,
                                     const sv_uint8_t *d, sv_uint32_t len)
{
    sv_uint32_t i;

    for (i = 0U; (i + 1U) < len; i++)
    {
        sv_uint32_t w = 0U;
        sv_uint32_t h = 0U;

        if ((d[i] != 0xFFU) || (d[i + 1U] != 0xD8U))
        {
            continue;
        }
        if ((len - i) < 64U)        /* 太短不可能是能看的整图 */
        {
            continue;
        }
        if (ble_nv_jpeg_get_dimension(&d[i], len - i, &w, &h) != 0)
        {
            continue;               /* 没有 SOF: 不是真 JPEG 起点 */
        }
        if ((w < (sv_uint32_t)NV_MIN_DIM) || (h < (sv_uint32_t)NV_MIN_DIM)
            || (w > (sv_uint32_t)NV_MAX_DIM) || (h > (sv_uint32_t)NV_MAX_DIM))
        {
            continue;
        }

        slot->dsc.data = (const void *)&d[i];
        slot->dsc.data_size = len - i;
        slot->dsc.header.cf = LV_IMG_CF_JPG;
        slot->dsc.header.w = (lv_coord_t)w;
        slot->dsc.header.h = (lv_coord_t)h;
        SV_LOG_INFO("NV: 帧内 JPEG @%u %ux%u (%u B), 按整屏上屏",
                    (unsigned int)i, (int)w, (int)h, (unsigned int)(len - i));
        return ble_nv_full_show(slot, "JPEG(embedded)");
    }
    return SV_FALSE;
}

/** @brief 10B 业务头 type 的可读名(仅日志用); 其他值 = 无业务头 */
static const char *ble_nv_biz_type_name(sv_uint32_t t)
{
    if (t == (sv_uint32_t)NV_BIZ_TYPE_JPEG)
    {
        return "JPEG(投屏画面)";
    }
    if (t == (sv_uint32_t)NV_BIZ_TYPE_MP3)
    {
        return "MP3(音频)";
    }
    if (t == (sv_uint32_t)NV_BIZ_TYPE_EZIP)
    {
        return "EZIP(投屏画面)";
    }
    if (t == (sv_uint32_t)NV_BIZ_TYPE_NAV_INFO)
    {
        return "NAV_INFO(简易导航)";
    }
    if (t == (sv_uint32_t)NV_BIZ_TYPE_CAMERA_INFO)
    {
        return "CAMERA_INFO";
    }
    return "NONE(无业务头)";
}

/* ======================================================================
 * 消费者: 把一帧组装好的数据上屏 (HMI/LVGL 线程)
 * ====================================================================== */

sv_uint8_t app_ble_nv_display_update(void)
{
    sv_int32_t   new_idx = -1;
    sv_int32_t   old_idx = -1;
    sv_int32_t   i;
    sv_uint8_t  *frame;
    sv_uint32_t  frame_len;
    sv_uint8_t  *jpg;
    sv_uint32_t  jpg_len;
    sv_uint32_t  w = 0U;
    sv_uint32_t  h = 0U;
    sv_uint8_t   stripped = SV_FALSE;
    sv_uint8_t   is_jpeg = SV_FALSE;
    sv_uint32_t  biz_type = 0xFFU;      /* 10B 业务头 type; 0xFF = 无业务头 */
    app_ble_nv_slot_t *slot;

    if (s_nv.inited == 0U)
    {
        return SV_FALSE;
    }

    /* 复位请求(断连等): 在此(LVGL 线程)收起画面, 保证不在 BLE 回调里碰 LVGL */
    if (s_nv.hide_req != 0U)
    {
        s_nv.hide_req = 0U;
        if (s_nv.img != SV_NULL)
        {
            lv_obj_add_flag(s_nv.img, LV_OBJ_FLAG_HIDDEN);
        }
        if (s_nv.nav_cont != SV_NULL)
        {
            lv_obj_add_flag(s_nv.nav_cont, LV_OBJ_FLAG_HIDDEN);
        }
        s_nv.disp_mode = (sv_uint8_t)NV_MODE_NONE;
        SV_LOG_INFO("NV: 画面已收起(BLE 会话结束)");
    }

    rt_mutex_take(&s_nv.lock, RT_WAITING_FOREVER);
    for (i = 0; i < (sv_int32_t)NV_SLOT_NUM; i++)
    {
        if (s_nv.slot[i].state == NV_SLOT_READY)
        {
            new_idx = i;            /* 生产者保证最多一个 READY */
        }
        else if (s_nv.slot[i].state == NV_SLOT_DISPLAYING)
        {
            old_idx = i;            /* 上一帧正在显示的槽 */
        }
    }
    if (new_idx >= 0)
    {
        s_nv.slot[new_idx].state = NV_SLOT_DISPLAYING;
    }
    rt_mutex_release(&s_nv.lock);

    if (new_idx < 0)
    {
        return SV_FALSE;
    }

    slot = &s_nv.slot[new_idx];
    frame = slot->data;
    frame_len = slot->len;

    /* 帧头诊断: 只对会话开头几帧打(每帧 ~40 行 hex, 会拖慢 LVGL 线程的上屏节奏);
       之后每帧只保留下面"帧分流"那一行摘要 */
    if (s_nv.dump_frame_left > 0U)
    {
        ble_nv_dump_frame(frame, frame_len);
        s_nv.dump_frame_left--;
    }

    /* ---- 1) 剥离 10B 业务头 [type u16][timestamp u32][total_len u32] ----
       依据: dox/投屏协议/数据协议流程.md §6.2 —— 协议模式下每帧第一包(index==1)
       开头带业务头, 其 type 直接声明帧内容类型:
         type: 0=JPEG 1=MP3 2=EZIP 3=NAV_INFO 4=CAMERA_INFO
       用两条长度公式判定它是否存在(与参考实现 judge_protocol 等价):
         非对齐: total_len + 10 == file_length
         对齐  : (total_len + 14 + 3) / 4 * 4 == file_length   (14 = 10 头 + 4 CRC)
       两条都不满足, 或 type 不在 0~4 → 视为裸数据(老手机无业务头), 不剥离 */
    jpg = frame;
    jpg_len = frame_len;
    if (frame_len > (sv_uint32_t)(NV_BIZ_HDR_LEN + 4U))
    {
        sv_uint32_t type_raw  = ble_nv_rd_u16(&frame[0]);
        sv_uint32_t biz_total = ble_nv_rd_u32(&frame[6]);
        sv_uint32_t biz_align = ((biz_total + (sv_uint32_t)NV_BIZ_HDR_LEN + 4U + 3U)
                                 / 4U) * 4U;

        if ((type_raw <= (sv_uint32_t)NV_BIZ_TYPE_MAX)
            && (((biz_total + (sv_uint32_t)NV_BIZ_HDR_LEN) == frame_len)
                || (biz_align == frame_len)))
        {
            biz_type = type_raw;
            SV_LOG_INFO("NV: 剥离 10B 业务头(type=%u ts=%u total_len=%u)",
                        (unsigned int)biz_type,
                        (unsigned int)ble_nv_rd_u32(&frame[2]),
                        (unsigned int)biz_total);
            jpg = &frame[NV_BIZ_HDR_LEN];
            jpg_len = frame_len - (sv_uint32_t)NV_BIZ_HDR_LEN;
            stripped = SV_TRUE;
        }
    }

    /* ---- 2) 帧类型判定: 注意有**两个**都叫 "type" 的字段, 别混 ----
       a) CMD 59 包头 offset 10 的 Type(上层已解析, 本处不用):
            0整包 / 1首包 / 2中间包 / 3尾包  —— 只管"帧怎么分片", 与内容无关;
       b) 帧内 10B 业务头的 type(即本处的 biz_type):
            0=JPEG  1=MP3  2=EZIP  3=NAV_INFO(简易导航)  4=CAMERA_INFO
          —— 这才是"投屏画面 vs 简易导航"的区分依据, 对应参考实现的
             ota_photoview_proc.c: buffer_get_type() → MAP_TYPE_FULL_MODE / NAV_MODE

       两条业务都走 CMD 59, 靠上面的 type 分流:
         投屏导航 / 模拟导航 (SFNaviOption.NAV_MODE_IMAGE) → 画面: type=EZIP(2) 或 JPEG(0)
         简易导航           (SFNaviOption.NAV_MODE_INFO)  → 导航: type=NAV_INFO(3),
             内容 = SFPreviewNavContent.mashal() 的 [jsonLen][json][iconLen][icon]

       规则: 有业务头 → 按手机声明走(不猜); 老手机无业务头 → 按内容判
             (FF D8 → 画面; 否则先试解码器, 再试导航)。
       每个分支都留了"另一类"的兜底, 避免声明与内容不符时整帧丢弃。 */
    is_jpeg = ((jpg_len >= 3U) && (jpg[0] == 0xFFU) && (jpg[1] == 0xD8U));
    SV_LOG_INFO("NV: 帧分流 biz_type=%u(%s) is_jpeg=%u len=%u",
                (unsigned int)biz_type, ble_nv_biz_type_name(biz_type),
                (unsigned int)((is_jpeg != SV_FALSE) ? 1U : 0U),
                (unsigned int)jpg_len);

    if ((is_jpeg != SV_FALSE) || (biz_type == (sv_uint32_t)NV_BIZ_TYPE_JPEG)
        || (biz_type == (sv_uint32_t)NV_BIZ_TYPE_CAMERA_INFO))
    {
        /* ---- 3a) 全屏页: JPEG 或 CAMERA_INFO ---- */
        sv_uint8_t ok = SV_FALSE;

        if (is_jpeg != SV_FALSE)
        {
            /* JPEG: 手工描述符(同 app_screen_casting.c) */
            slot->dsc.data = jpg;
            slot->dsc.data_size = jpg_len;
            slot->dsc.header.cf = LV_IMG_CF_JPG;
            slot->dsc.header.w = 0;
            slot->dsc.header.h = 0;
            if ((ble_nv_jpeg_get_dimension(jpg, jpg_len, &w, &h) == 0)
                && (w > 0U) && (h > 0U))
            {
                slot->dsc.header.w = (lv_coord_t)w;
                slot->dsc.header.h = (lv_coord_t)h;
            }
            ok = SV_TRUE;
        }
        else if (ble_nv_decoded_prepare(slot, jpg, jpg_len) != SV_FALSE)
        {
            /* 业务头声明 JPEG/CAMERA 但内容不是 FF D8: 交给解码器识别(ezip 等) */
            ok = SV_TRUE;
        }

        if (ok != SV_FALSE)
        {
            (void)ble_nv_full_show(slot, "full(JPEG/CAMERA)");
        }
        else if (ble_nv_nav_show(jpg, jpg_len) != SV_FALSE)
        {
            /* 声明是画面、内容却是导航帧: 按导航显示, 不丢帧 */
            s_nv.disp_mode = (sv_uint8_t)NV_MODE_NAV;
            s_nv.st_disp_ok++;
        }
        else if (ble_nv_jpeg_embed_show(slot, jpg, jpg_len) != SV_FALSE)
        {
            /* 帧内找到合法 JPEG 起点: 内部已完成整屏上屏 */
        }
        else
        {
            SV_LOG_INFO("NV: 整屏帧无法识别 len=%u head=%02X %02X %02X %02X",
                        (unsigned int)jpg_len,
                        (int)jpg[0], (int)jpg[1], (int)jpg[2], (int)jpg[3]);
        }
    }
    else if (biz_type == (sv_uint32_t)NV_BIZ_TYPE_MP3)
    {
        /* 音频帧: 本模块只管画面, 不消费 */
        SV_LOG_INFO("NV: 帧类型 MP3, 本模块不消费 (%u B)", (unsigned int)jpg_len);
    }
    else if (biz_type == (sv_uint32_t)NV_BIZ_TYPE_NAV_INFO)
    {
        /* ---- 3b) 简易导航(手机声明 NAV_INFO): [json_len][json][icon_len][icon] ----
           与 ota_window.c 的 ota_handle_nav_info() 一致 */
        if (ble_nv_nav_show(jpg, jpg_len) != SV_FALSE)
        {
            s_nv.disp_mode = (sv_uint8_t)NV_MODE_NAV;
            s_nv.st_disp_ok++;
        }
        else if (ble_nv_decoded_prepare(slot, jpg, jpg_len) != SV_FALSE)
        {
            /* 声明是导航、内容却是图(个别版本混发): 当整屏图显示, 不丢帧 */
            (void)ble_nv_full_show(slot, "full(NAV_INFO 含图)");
        }
        else if (ble_nv_jpeg_embed_show(slot, jpg, jpg_len) != SV_FALSE)
        {
            /* 帧内找到合法 JPEG 起点: 内部已完成整屏上屏 */
        }
        else
        {
            SV_LOG_INFO("NV: NAV_INFO 帧未上屏 len=%u head=%02X %02X %02X %02X",
                        (unsigned int)jpg_len,
                        (int)jpg[0], (int)jpg[1], (int)jpg[2], (int)jpg[3]);
        }
    }
    else
    {
        /* ---- 3c) EZIP 声明 / 老手机无业务头 ----
           先请 LVGL 解码器识别(车机 LV_USE_EZIP=1, 投屏的 ezip 画面走这条);
           不成再按导航解析(简易导航可能不带业务头); 最后搜帧内 JPEG 起点 */
        if (ble_nv_decoded_prepare(slot, jpg, jpg_len) != SV_FALSE)
        {
            (void)ble_nv_full_show(slot, "img(decoder)");
        }
        else if (ble_nv_nav_show(jpg, jpg_len) != SV_FALSE)
        {
            s_nv.disp_mode = (sv_uint8_t)NV_MODE_NAV;
            s_nv.st_disp_ok++;
        }
        else if (ble_nv_jpeg_embed_show(slot, jpg, jpg_len) != SV_FALSE)
        {
            /* 帧内找到合法 JPEG 起点: ble_nv_jpeg_embed_show 内部已完成整屏上屏 */
        }
        else
        {
            SV_LOG_INFO("NV: 未上屏 len=%u head=%02X %02X %02X %02X (biz=%s type=%u)",
                        (unsigned int)frame_len,
                        (int)frame[0], (int)frame[1], (int)frame[2], (int)frame[3],
                        (stripped != 0U) ? "yes" : "none",
                        (unsigned int)biz_type);
        }
    }

    /* ---- 4) 归还上一帧的显示槽 ---- */
    if (old_idx >= 0)
    {
        rt_mutex_take(&s_nv.lock, RT_WAITING_FOREVER);
        s_nv.slot[old_idx].state = NV_SLOT_FREE;
        s_nv.slot[old_idx].len = 0U;
        rt_mutex_release(&s_nv.lock);
    }

    return SV_TRUE;
}

/* ======================================================================
 * 复位 / 初始化 / 统计
 * ====================================================================== */

void app_ble_nv_reset(void)
{
    sv_int32_t i;

    if (s_nv.inited == 0U)
    {
        return;
    }

    rt_mutex_take(&s_nv.lock, RT_WAITING_FOREVER);
    ble_nv_fill_abort();
    for (i = 0; i < (sv_int32_t)NV_SLOT_NUM; i++)
    {
        s_nv.slot[i].state = NV_SLOT_FREE;
        s_nv.slot[i].len = 0U;
    }
    s_nv.dump_left = (sv_uint8_t)NV_DUMP_PKT_MAX;
    s_nv.dump_frame_left = (sv_uint8_t)NV_DUMP_FRAME_MAX;
    /* 请求收起画面: 本函数可能在 BLE 回调上下文, 不能直接碰 LVGL,
       置位后由 app_ble_nv_display_update() 在 LVGL 线程执行 */
    s_nv.hide_req = 1U;
    rt_mutex_release(&s_nv.lock);

    SV_LOG_INFO("NV: reset");
}

void app_ble_nv_init(void)
{
    sv_int32_t i;
    sv_uint32_t ok_cnt = 0U;

    if (s_nv.inited != 0U)
    {
        return;     /* 幂等 */
    }

    rt_memset(&s_nv, 0, sizeof(s_nv));
    s_nv.fill_idx = -1;
    s_nv.dump_left = (sv_uint8_t)NV_DUMP_PKT_MAX;
    s_nv.dump_frame_left = (sv_uint8_t)NV_DUMP_FRAME_MAX;

    (void)rt_mutex_init(&s_nv.lock, "btnvlk", RT_IPC_FLAG_FIFO);

    for (i = 0; i < (sv_int32_t)NV_SLOT_NUM; i++)
    {
        s_nv.slot[i].data = (sv_uint8_t *)rt_malloc_align((rt_size_t)NV_FRAME_MAX, 64);
        if (s_nv.slot[i].data == SV_NULL)
        {
            SV_LOG_INFO("NV: slot %d alloc %u B failed",
                        (int)i, (unsigned int)NV_FRAME_MAX);
        }
        else
        {
            s_nv.slot[i].len = 0U;
            s_nv.slot[i].state = NV_SLOT_FREE;
            ok_cnt++;
        }
    }

    if (ok_cnt == 0U)
    {
        SV_LOG_INFO("NV: init failed (no buffer), module disabled");
        s_nv.inited = 0U;
        return;
    }

    s_nv.inited = 1U;
    SV_LOG_INFO("NV: init ok, slot=%u x %u B (59 包头由投屏中间件解析)",
                (unsigned int)NV_SLOT_NUM, (unsigned int)NV_FRAME_MAX);
}

void app_ble_nv_get_stat(sv_uint32_t *pkt, sv_uint32_t *frame_ok,
                        sv_uint32_t *frame_drop, sv_uint32_t *disp_ok,
                        sv_uint32_t *bytes)
{
    if (pkt != SV_NULL)        { *pkt = s_nv.st_pkt; }
    if (frame_ok != SV_NULL)   { *frame_ok = s_nv.st_frame_ok; }
    if (frame_drop != SV_NULL) { *frame_drop = s_nv.st_frame_drop; }
    if (disp_ok != SV_NULL)    { *disp_ok = s_nv.st_disp_ok; }
    if (bytes != SV_NULL)      { *bytes = s_nv.st_bytes; }
}
