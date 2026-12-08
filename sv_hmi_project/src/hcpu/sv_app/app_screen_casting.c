/**
 * @file app_screen_casting.c
 * @brief BLE 投屏模块实现
 *
 * 参考: sifli-sdk/example/ble/screen_cast/src/main.c 架构
 *   - 使用 BLE_SERIAL_TRAN_EXPORT 直接接收 JPEG 帧（不走 watchface 分片）
 *   - 3槽缓冲 + FREE/READY/DISPLAYING 状态机，自动丢旧帧
 *   - 内存直解显示（LV_IMG_CF_JPG），不经过文件系统 I/O
 *   - 生产消费分离：接收回调只写 buffer，显示线程只取 READY 显示
 *
 * ============================================================================
 * BLE 串行传输分片协议 (SDK 底层自动处理, 应用层透明)
 * ============================================================================
 *
 * 每包格式:
 *   [cate_id 1B] [frag_flag 1B] [total_len 2B(可选)] [payload 变长]
 *
 *   frag_flag:
 *     0 = 完整帧 (不分片): total_len 存在, 头部 4 字节
 *     1 = 首包分片:       total_len 存在, 头部 4 字节, 包含整帧总长
 *     2 = 中间分片:       total_len 不存在, 头部 2 字节
 *     3 = 尾包分片:       total_len 不存在, 头部 2 字节
 *
 *   限制: total_len 为 uint16_t, 单帧最大 65535 字节
 *
 * ============================================================================
 * 投屏数据格式 (cate_id=0x20)
 * ============================================================================
 *
 * 支持两种帧格式:
 *
 *   格式A - 带帧头 (推荐, 可扩展):
 *     [magic 2B=0x53C1] [type 1B=0] [reserved 1B] [JPEG数据 变长]
 *     头部共 4 字节, 魔数 0x53C1 用于区分格式
 *
 *   格式B - 裸 JPEG (兼容模式):
 *     [JPEG数据 变长]
 *     无帧头, 直接为 JPEG 二进制数据
 *
 *   自动识别: 若前 2 字节 == 0x53C1 则按格式A解析, 否则按格式B
 *
 * ============================================================================
 * 架构流程
 * ============================================================================
 *
 *   手机端 (Python bleak / Android BLE)
 *     │  BLE_SERIAL_TRAN write
 *     ▼
 *   SDK 底层: 自动分片/重组 → BLE_SERIAL_TRAN_DATA 回调
 *     │
 *     ▼
 *   sc_serial_tran_callback(cate_id=0x20)
 *     │
 *     ▼
 *   sc_on_frame() → 帧头解析 → 找 FREE 槽 → 拷入 PSRAM → 标记 READY
 *     │
 *     ▼  (25ms 周期)
 *   sc_display_update() → 找 READY 槽 → lv_img_set_src(LV_IMG_CF_JPG)
 *     │                    → 硬件 JPEG 解码 → 全屏显示
 *     ▼
 *   LVGL 屏幕刷新
 */
#include <rtthread.h>
#include <rtdevice.h>

/* BLE SDK headers */
#include "bf0_ble_gap.h"
#include "bf0_sibles.h"
#include "bf0_sibles_advertising.h"
#include "ble_connection_manager.h"
#include "bf0_sibles_serial_trans_service.h"

/* 项目内部模块 */
#include "app_screen_casting.h"
#include "common_typedefs.h"
#include "common_log.h"

/* LVGL */
#include "lvgl.h"

/* ======================================================================
 * 配置常量
 * ====================================================================== */

/** BLE 串行传输通道 ID (手机端需使用同一 cate_id) */
#define SC_CATE_ID                      0x20

/** 帧头魔数 (与手机端协商一致) */
#define SC_FRAME_MAGIC                  0x53C1

/** JPEG 帧类型 */
#define SC_FRAME_TYPE_JPEG              0

/** 单帧缓冲区最大大小 (PSRAM, 64KB) */
#define SC_FRAME_BUF_MAX                (64 * 1024)

/** 缓冲槽数量 (3槽: 一个接收、一个显示、一个空闲) */
#define SC_FRAME_SLOT_NUM               3

/** 广播设备名称 */
#define SCREEN_CAST_LOCAL_NAME          "SV_SCREEN_CAST"

/** BLE 连接间隔 (单位 1.25ms, 12*1.25=15ms, 高速模式) */
#define SCREEN_CAST_CONN_INTERVAL       12

/** 广播间隔 (单位 0.625ms, 0x30*0.625=30ms) */
#define SCREEN_CAST_ADV_INTERVAL        0x30

/* ======================================================================
 * 帧头结构体 (与手机端协商一致，支持带头/不带头两种帧)
 * ====================================================================== */

#pragma pack(push, 1)
typedef struct
{
    sv_uint16_t magic;      /* SC_FRAME_MAGIC = 0x53C1 */
    sv_uint8_t  type;       /* SC_FRAME_TYPE_JPEG = 0 */
    sv_uint8_t  reserved;   /* 保留 */
} sc_frame_hdr_t;
#pragma pack(pop)

/* ======================================================================
 * 缓冲槽状态机
 * ====================================================================== */

enum sc_slot_state
{
    SC_SLOT_FREE        = 0,    /* 空闲，可以写 */
    SC_SLOT_READY       = 1,    /* 就绪，写了数据，等待显示 */
    SC_SLOT_DISPLAYING  = 2,    /* 显示中 */
};

typedef struct
{
    sv_uint8_t *data;           /* PSRAM 缓冲区, SC_FRAME_BUF_MAX 字节 */
    sv_uint32_t len;            /* 有效 JPEG 数据长度 */
    sv_uint8_t  state;          /* enum sc_slot_state */
    lv_img_dsc_t dsc;           /* 每槽独立描述符, 保证每帧 src 地址不同, 强制重新解码 */
} sc_frame_slot_t;

/* ======================================================================
 * 环境结构体
 * ====================================================================== */

typedef struct
{
    sv_uint8_t      is_power_on;        /* BLE 是否已上电 */
    sv_uint8_t      conn_idx;           /* 当前连接索引 */
    sv_uint8_t      is_active;          /* 投屏服务是否激活 */
    sv_uint8_t      is_connected;       /* 是否有手机连接 */
    sv_uint16_t     mtu;                /* 协商后的 MTU */

    /* 3槽缓冲 */
    sc_frame_slot_t slot[SC_FRAME_SLOT_NUM];
    struct rt_mutex lock;               /* 保护 slot 并发访问 */

    /* LVGL 显示对象 */
    lv_obj_t       *img;                /* 全屏图片对象 */

    /* 简易导航数据 (由 app_screen_navi.c 写入, hmi_var_loop 读取) */
    sv_uint8_t      navi_has_data;      /* 是否有新导航数据 */
    sv_uint32_t     navi_total_dist;    /* 总距离 (米) */
    sv_uint32_t     navi_total_time;    /* 总时间 (秒) */
    sv_uint32_t     navi_cur_dist;      /* 当前剩余距离 (米) */
    sv_uint32_t     navi_cur_time;      /* 当前剩余时间 (秒) */
    sv_uint8_t      navi_dest[32];      /* 目标地址名称 */
    sv_uint8_t      navi_cur_name[32];  /* 当前地址名称 */
    sv_uint8_t      navi_instruction[32]; /* 行驶指令 */
    sv_uint8_t      navi_road[32];      /* 道路名称 */
    sv_uint32_t     navi_seg_dist;      /* 该段距离 (米) */
    sv_uint32_t     navi_seg_dur;       /* 该段时间 (秒) */
    sv_uint8_t      navi_mode;          /* 当前显示模式: 0=仪表, 1=投屏, 2=简易导航 */
    sv_uint8_t      need_restore;       /* 需要恢复仪表界面标志 */

    /* RT-Thread 同步 */
    rt_mailbox_t    mb_handle;          /* 消息邮箱 (接收 BLE 事件) */
} sc_env_t;

/* ======================================================================
 * 静态变量
 * ====================================================================== */

static sc_env_t g_sc_env;

/* ======================================================================
 * 内部辅助函数
 * ====================================================================== */

static sc_env_t *sc_get_env(void)
{
    return &g_sc_env;
}

static void sc_env_init(sc_env_t *env)
{
    if (env == NULL) return;
    rt_memset(env, 0, sizeof(sc_env_t));
    env->conn_idx = 0xFF;
    env->mtu = 23;
}

/**
 * @brief 纯软件解析 JPEG 头中的宽高 (遍历标记段, 找到 SOF 段)
 * @param data  JPEG 数据起始地址
 * @param len   数据长度
 * @param out_w 输出宽度
 * @param out_h 输出高度
 * @return 0 成功, 非 0 失败
 *
 * JPEG 结构: FF D8 (SOI) → 若干标记段 → SOF 段 (含宽高) → ... → FF D9 (EOI)
 * SOF 段标记: FF C0(S0), C1, C2, C3, C5, C6, C7, C9, CA, CB, CD, CE, CF
 * SOF 段结构: [FF xx] [段长 2B] [精度 1B] [高度 2B 大端] [宽度 2B 大端] [分量数 1B] ...
 */
static int sc_jpeg_get_dimension(const sv_uint8_t *data, sv_uint32_t len,
                                 sv_uint32_t *out_w, sv_uint32_t *out_h)
{
    sv_uint32_t pos = 0;

    if (data == NULL || len < 4 || out_w == NULL || out_h == NULL)
    {
        return -1;
    }

    /* 校验 SOI 标记: FF D8 */
    if (data[0] != 0xFF || data[1] != 0xD8)
    {
        return -1;
    }
    pos = 2;

    while (pos + 4 <= len)
    {
        /* 跳过填充字节 (0xFF 之间可能有多个) */
        if (data[pos] != 0xFF)
        {
            pos++;
            continue;
        }

        sv_uint8_t marker = data[pos + 1];

        /* 跳过填充 FF 或 RST 标记 (FF D0~D7) */
        if (marker == 0xFF || (marker >= 0xD0 && marker <= 0xD7))
        {
            pos += 2;
            continue;
        }

        /* 独立标记 (无长度字段): SOI/D8, EOI/D9, TEM/01 */
        if (marker == 0xD9 || marker == 0x01)
        {
            break;   /* 到达 EOI 仍未找到 SOF, 失败 */
        }

        /* 检查是否是 SOF 标记 */
        if ((marker >= 0xC0 && marker <= 0xC3) ||
            (marker >= 0xC5 && marker <= 0xC7) ||
            (marker >= 0xC9 && marker <= 0xCB) ||
            (marker >= 0xCD && marker <= 0xCF))
        {
            /* SOF 段: pos 指向 FF, pos+2 是段长高字节 */
            if (pos + 9 <= len)
            {
                /* [FF xx] [段长2B] [精度1B] [高度2B] [宽度2B] */
                *out_h = ((sv_uint32_t)data[pos + 5] << 8) | data[pos + 6];
                *out_w = ((sv_uint32_t)data[pos + 7] << 8) | data[pos + 8];
                if (*out_w > 0 && *out_h > 0)
                {
                    return 0;
                }
            }
            return -1;
        }

        /* 其它标记段: 读段长, 跳过 */
        if (pos + 4 > len)
        {
            return -1;
        }
        sv_uint32_t seg_len = ((sv_uint32_t)data[pos + 2] << 8) | data[pos + 3];
        pos += 2 + seg_len;   /* 段头 2B(FF xx) + 段长 */
    }

    return -1;
}

/* ======================================================================
 * 数据帧接收处理函数 — 生产者
 *
 * 把接收到的 JPEG 数据放入空闲缓冲槽，标记为 READY 供消费者取用。
 * 当所有槽都被占用时，覆盖最早的一个 READY 槽（丢旧帧策略）。
 * ====================================================================== */

static void sc_on_frame(sv_uint8_t *payload, sv_uint16_t len)
{
    sc_env_t *env = sc_get_env();
    sv_uint8_t *jpg = payload;
    sv_uint32_t jpg_len = len;

    /* 兼容"带头"和"裸 JPEG"两种帧格式 */
    if (len >= sizeof(sc_frame_hdr_t))
    {
        sc_frame_hdr_t *hdr = (sc_frame_hdr_t *)payload;
        if (hdr->magic == SC_FRAME_MAGIC)
        {
            if (hdr->type != SC_FRAME_TYPE_JPEG)
            {
                SV_LOG_INFO("SC: unsupported frame type %d, drop", (int)hdr->type);
                return;
            }
            jpg = payload + sizeof(sc_frame_hdr_t);
            jpg_len = len - sizeof(sc_frame_hdr_t);
        }
    }

    if (jpg_len == 0 || jpg_len > SC_FRAME_BUF_MAX)
    {
        SV_LOG_INFO("SC: bad frame len %d, drop", (int)jpg_len);
        return;
    }

    /* 查找空闲槽 */
    rt_mutex_take(&env->lock, RT_WAITING_FOREVER);
    sv_int32_t widx = -1;
    sv_uint32_t i;
    for (i = 0; i < SC_FRAME_SLOT_NUM; i++)
    {
        if (env->slot[i].state == SC_SLOT_FREE)
        {
            widx = (sv_int32_t)i;
            break;
        }
    }
    if (widx < 0)
    {
        /* 无空闲槽: 覆盖一个 READY 槽 (丢旧帧) */
        for (i = 0; i < SC_FRAME_SLOT_NUM; i++)
        {
            if (env->slot[i].state == SC_SLOT_READY)
            {
                widx = (sv_int32_t)i;
                break;
            }
        }
    }
    if (widx >= 0)
    {
        env->slot[widx].state = SC_SLOT_FREE;   /* 标记为写入中 */
    }
    rt_mutex_release(&env->lock);

    if (widx < 0)
    {
        SV_LOG_INFO("SC: no slot available, drop frame");
        return;
    }

    /* 拷贝数据到槽 */
    sc_frame_slot_t *slot = &env->slot[widx];
    rt_memcpy(slot->data, jpg, jpg_len);
    slot->len = jpg_len;

    /* 发布当前槽为最新就绪帧, 并将所有旧的 READY 槽置为 FREE (只保留最新一帧) */
    rt_mutex_take(&env->lock, RT_WAITING_FOREVER);
    for (i = 0; i < SC_FRAME_SLOT_NUM; i++)
    {
        if ((sv_int32_t)i != widx && env->slot[i].state == SC_SLOT_READY)
        {
            env->slot[i].state = SC_SLOT_FREE;
        }
    }
    slot->state = SC_SLOT_READY;
    rt_mutex_release(&env->lock);

    SV_LOG_INFO("SC: frame received, jpeg %d bytes (slot %d)", (int)jpg_len, (int)widx);
}

/* ======================================================================
 * BLE 串行传输回调
 * ====================================================================== */

static void sc_serial_tran_callback(ble_serial_tran_event_t event, sv_uint8_t *data)
{
    switch (event)
    {
    case BLE_SERIAL_TRAN_OPEN:
    {
        ble_serial_open_t *chan = (ble_serial_open_t *)data;
        SV_LOG_INFO("SC: serial tran channel open, handle %d", (int)chan->handle);
        break;
    }

    case BLE_SERIAL_TRAN_DATA:
    {
        ble_serial_tran_data_t *d = (ble_serial_tran_data_t *)data;
        if (d->cate_id == SC_CATE_ID)
        {
            sc_on_frame(d->data, d->len);
        }
        break;
    }

    case BLE_SERIAL_TRAN_CLOSE:
        SV_LOG_INFO("SC: serial tran channel close");
        break;

    case BLE_SERIAL_TRAN_ERROR:
    {
        ble_serial_tran_error_t *e = (ble_serial_tran_error_t *)data;
        SV_LOG_INFO("SC: serial tran error %d", (int)e->error);
        break;
    }

    default:
        break;
    }
}

/* 注册 sc_serial_tran_callback 到串行传输调度表 */
//BLE_SERIAL_TRAN_EXPORT(SC_CATE_ID, sc_serial_tran_callback);

/* ======================================================================
 * 显示初始化 — 全屏显示
 * ====================================================================== */

static void sc_display_init(void)
{
    sc_env_t *env = sc_get_env();

    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN);

    env->img = lv_img_create(scr);
    /* img 尺寸由每帧 JPEG 实际分辨率决定, 在 sc_display_update 中设置 */
    lv_obj_center(env->img);
}

/* ======================================================================
 * 显示更新 — 消费者
 *
 * 查找 READY 状态的槽，通过 LV_IMG_CF_JPG 内存直解显示，
 * 释放旧的 DISPLAYING 槽回到 FREE。
 *
 * 此函数在 HMI 主循环 (hmi_var_loop) 中周期性调用。
 * ====================================================================== */

sv_uint8_t sc_display_update(void)
{
    sc_env_t *env = sc_get_env();

    if (!env->is_active)
    {
        return SV_FALSE;
    }

    /* img 对象不存在时(如 stop 后未 start)直接返回, 避免空指针 */
    if (env->img == NULL)
    {
        return SV_FALSE;
    }

    sv_int32_t new_idx = -1;
    sv_int32_t old_idx = -1;
    sv_uint32_t i;

    rt_mutex_take(&env->lock, RT_WAITING_FOREVER);
    for (i = 0; i < SC_FRAME_SLOT_NUM; i++)
    {
        if (env->slot[i].state == SC_SLOT_READY)
        {
            new_idx = (sv_int32_t)i;    /* writer 确保最多只有一个 READY */
        }
        else if (env->slot[i].state == SC_SLOT_DISPLAYING)
        {
            old_idx = (sv_int32_t)i;    /* 上一帧正在显示的槽 */
        }
    }
    if (new_idx >= 0)
    {
        env->slot[new_idx].state = SC_SLOT_DISPLAYING;
    }
    rt_mutex_release(&env->lock);

    if (new_idx < 0)
    {
        return SV_FALSE;                /* 没有新帧 */
    }

    /* 切换到投屏模式 */
    env->navi_mode = SC_MODE_CASTING;

    sc_frame_slot_t *slot = &env->slot[new_idx];

    /* 刷新缓存, 强制 LVGL 每帧重新解码 */
    lv_img_cache_invalidate_src(&slot->dsc);

    slot->dsc.data = slot->data;
    slot->dsc.data_size = slot->len;
    slot->dsc.header.cf = LV_IMG_CF_JPG;
    slot->dsc.header.w = 0;             /* 由解码器从 JPEG 头读取宽高 */
    slot->dsc.header.h = 0;

    /* 纯软件解析 JPEG 头 (SOF 段) 获取实际宽高, 并设置 img 尺寸 */
    {
        sv_uint32_t jpg_w = 0, jpg_h = 0;
        if (sc_jpeg_get_dimension(slot->data, slot->len, &jpg_w, &jpg_h) == 0 &&
            jpg_w > 0 && jpg_h > 0)
        {
            slot->dsc.header.w = (lv_coord_t)jpg_w;
            slot->dsc.header.h = (lv_coord_t)jpg_h;
            lv_obj_set_size(env->img, (lv_coord_t)jpg_w, (lv_coord_t)jpg_h);
        }
    }

    /* 调试: 打印帧数据前 16 字节, 确认 JPEG 魔数 FF D8 FF 是否完整 */
    {
        sv_uint8_t *dbg = (sv_uint8_t *)slot->data;
        SV_LOG_INFO("SC: jpeg head %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X",
                    (int)dbg[0], (int)dbg[1], (int)dbg[2], (int)dbg[3],
                    (int)dbg[4], (int)dbg[5], (int)dbg[6], (int)dbg[7],
                    (int)dbg[8], (int)dbg[9], (int)dbg[10], (int)dbg[11],
                    (int)dbg[12], (int)dbg[13], (int)dbg[14], (int)dbg[15]);
    }

    lv_img_set_src(env->img, &slot->dsc);

    /* img 尺寸已按 JPEG 实际分辨率设置, 居中显示 */
    lv_obj_center(env->img);
    lv_obj_invalidate(env->img);

    /* 释放旧帧槽 */
    if (old_idx >= 0)
    {
        rt_mutex_take(&env->lock, RT_WAITING_FOREVER);
        env->slot[old_idx].state = SC_SLOT_FREE;
        rt_mutex_release(&env->lock);
    }

    SV_LOG_INFO("SC: display update, jpeg %d bytes (slot %d)", (int)slot->len, (int)new_idx);
    return SV_TRUE;
}

/* ======================================================================
 * 广播回调 (已停用: 广播统一由 HAL 负责, 见 hal_bluetooth.c)
 * ====================================================================== */
#if 0
//SIBLES_ADVERTISING_CONTEXT_DECLAR(g_sc_advertising_context);

static sv_uint8_t sc_advertising_event(sv_uint8_t event, void *context, void *data)
{
    (void)context;
    switch (event)
    {
    case SIBLES_ADV_EVT_ADV_STARTED:
    {
        sibles_adv_evt_startted_t *evt = (sibles_adv_evt_startted_t *)data;
        SV_LOG_INFO("SC: ADV start result=%d, mode=%d", (int)evt->status, (int)evt->adv_mode);
        break;
    }
    case SIBLES_ADV_EVT_ADV_STOPPED:
    {
        sibles_adv_evt_stopped_t *evt = (sibles_adv_evt_stopped_t *)data;
        SV_LOG_INFO("SC: ADV stopped reason=%d, mode=%d", (int)evt->reason, (int)evt->adv_mode);
        break;
    }
    default:
        break;
    }
    return 0;
}

/* ======================================================================
 * 广播启动
 * ====================================================================== */

static void sc_advertising_start(void)
{
    sibles_advertising_para_t para;
    sv_uint8_t ret;

    rt_memset(&para, 0, sizeof(para));

    /* 设置设备名称 */
    {
        ble_gap_dev_name_t *dev_name = (ble_gap_dev_name_t *)rt_malloc(sizeof(ble_gap_dev_name_t) + rt_strlen(SCREEN_CAST_LOCAL_NAME));
        if (dev_name != NULL)
        {
            dev_name->len = rt_strlen(SCREEN_CAST_LOCAL_NAME);
            rt_memcpy(dev_name->name, SCREEN_CAST_LOCAL_NAME, dev_name->len);
            ble_gap_set_dev_name(dev_name);
            rt_free(dev_name);
        }
    }

    para.own_addr_type = GAPM_STATIC_ADDR;
    para.config.adv_mode = SIBLES_ADV_CONNECT_MODE;
    para.config.mode_config.conn_config.duration = 0x0;
    para.config.mode_config.conn_config.interval = SCREEN_CAST_ADV_INTERVAL;
    para.config.max_tx_pwr = 0x7F;
    para.config.is_auto_restart = 1;

    /* 广播数据: 设备名称 */
    para.adv_data.completed_name = rt_malloc(rt_strlen(SCREEN_CAST_LOCAL_NAME) + sizeof(sibles_adv_type_name_t));
    if (para.adv_data.completed_name != NULL)
    {
        para.adv_data.completed_name->name_len = rt_strlen(SCREEN_CAST_LOCAL_NAME);
        rt_memcpy(para.adv_data.completed_name->name, SCREEN_CAST_LOCAL_NAME, para.adv_data.completed_name->name_len);
    }

    para.evt_handler = sc_advertising_event;

    ret = sibles_advertising_init(g_sc_advertising_context, &para);
    if (ret == SIBLES_ADV_NO_ERR)
    {
        sibles_advertising_start(g_sc_advertising_context);
        SV_LOG_INFO("SC: advertising started");
    }
    else
    {
        SV_LOG_INFO("SC: advertising init failed, ret=%d", (int)ret);
    }

    if (para.adv_data.completed_name != NULL)
        rt_free(para.adv_data.completed_name);
}

/**
 * @brief 停止广播
 */
static void sc_advertising_stop(void)
{
    sibles_advertising_stop(g_sc_advertising_context);
    SV_LOG_INFO("SC: advertising stopped");
}
#endif /* 0: App 侧广播实现已停用(广播统一由 HAL 负责) */

/* ======================================================================
 * BLE 事件处理
 * ====================================================================== */

/**
 * @brief BLE 事件回调 — 由 sibles 框架在 BLE 任务中调用
 */
static int sc_ble_event_handler(uint16_t event_id, uint8_t *data, uint16_t len, uint32_t context)
{
    sc_env_t *env = sc_get_env();
    (void)context;
    (void)len;

    switch (event_id)
    {
    case BLE_POWER_ON_IND:
    {
        /* 通过邮箱转发到投屏线程处理 */
        if (env->mb_handle)
        {
            rt_mb_send(env->mb_handle, BLE_POWER_ON_IND);
        }
        break;
    }

    case BLE_GAP_CONNECTED_IND:
    {
        ble_gap_connect_ind_t *ind = (ble_gap_connect_ind_t *)data;
        env->conn_idx = ind->conn_idx;
        env->is_connected = SV_TRUE;
        env->is_active    = SV_TRUE;

        SV_LOG_INFO("SC: device connected, conn_idx=%d, interval=%d",
                    (int)ind->conn_idx, (int)ind->con_interval);

        /* 连接后显示投屏画面 */
        if (env->img)
        {
            lv_obj_clear_flag(env->img, LV_OBJ_FLAG_HIDDEN);
        }

        /* 请求高速连接参数 (15ms) */
        ble_gap_update_conn_param(BLE_GAP_CREATE_UPDATE_CONN_PARA(
            ind->conn_idx,
            SCREEN_CAST_CONN_INTERVAL,
            SCREEN_CAST_CONN_INTERVAL,
            0,
            500));
        break;
    }

    case BLE_GAP_DISCONNECTED_IND:
    {
        ble_gap_disconnected_ind_t *ind = (ble_gap_disconnected_ind_t *)data;
        env->is_connected = SV_FALSE;
        env->is_active    = SV_FALSE;
        env->navi_mode    = SC_MODE_DASHBOARD;
        env->navi_has_data = SV_FALSE;
        env->conn_idx = 0xFF;
        SV_LOG_INFO("SC: device disconnected, reason=%d", (int)ind->reason);

        /* 断开后隐藏投屏图片, 恢复显示主界面 */
        if (env->img)
        {
            lv_obj_add_flag(env->img, LV_OBJ_FLAG_HIDDEN);
        }
        break;
    }

    case BLE_GAP_UPDATE_CONN_PARAM_IND:
    {
        ble_gap_update_conn_param_ind_t *ind = (ble_gap_update_conn_param_ind_t *)data;
        SV_LOG_INFO("SC: conn param updated, interval=%d", (int)ind->con_interval);
        break;
    }

    case SIBLES_MTU_EXCHANGE_IND:
    {
        sibles_mtu_exchange_ind_t *ind = (sibles_mtu_exchange_ind_t *)data;
        env->mtu = ind->mtu;
        SV_LOG_INFO("SC: MTU exchanged, mtu=%d", (int)ind->mtu);
        break;
    }

    default:
        break;
    }

    return 0;
}
#if 0
/* 注册 BLE 事件处理回调 */
BLE_EVENT_REGISTER(sc_ble_event_handler, NULL);
#endif
/* ======================================================================
 * 投屏主线程
 * ====================================================================== */

/**
 * @brief 投屏工作线程 — 处理 BLE 上电后的初始化
 */
static void sc_thread_entry(void *parameter)
{
    sc_env_t *env = sc_get_env();
    (void)parameter;

    SV_LOG_INFO("SC: thread started");

    /* BLE 上电已由 app_screen_casting_init 中的 sifli_ble_enable() 触发,
     * 等待 BLE_POWER_ON_IND 后初始化串行传输和广播 */
    while (1)
    {
        sv_uint32_t value;
        rt_mb_recv(env->mb_handle, (rt_ubase_t *)&value, RT_WAITING_FOREVER);

        if (value == BLE_POWER_ON_IND)
        {
            env->is_power_on = 1;
            env->is_active  = SV_TRUE;
            env->mtu = 23;

            SV_LOG_INFO("SC: BLE power on, initializing services...");

            /* 串行传输服务初始化与广播已由 HAL 统一负责(hal_bluetooth.c), 此处不再重复 */
            //ble_serial_tran_init();
            //sc_advertising_start();

            /* 初始化全屏显示 */
            sc_display_init();

            SV_LOG_INFO("SC: BLE services ready, waiting for connection...");
        }
    }
}

/* ======================================================================
 * Public API
 * ====================================================================== */

void app_screen_casting_init(void)
{
    sc_env_t *env = sc_get_env();
    sv_uint32_t i;

    if (env->mb_handle != NULL)
    {
        SV_LOG_INFO("SC: already initialized");
        return;
    }

    sc_env_init(env);

    /* 初始化互斥锁 */
    rt_mutex_init(&env->lock, "scastlk", RT_IPC_FLAG_FIFO);

    /* 分配 3 槽缓冲区 (PSRAM, 64字节对齐) */
    for (i = 0; i < SC_FRAME_SLOT_NUM; i++)
    {
        env->slot[i].data = (sv_uint8_t *)rt_malloc_align(SC_FRAME_BUF_MAX, 64);
        if (env->slot[i].data == NULL)
        {
            SV_LOG_INFO("SC: slot %d buffer alloc failed", (int)i);
            /* 已分配的槽在 deinit 时统一释放，这里继续初始化剩余槽 */
        }
        env->slot[i].len = 0;
        env->slot[i].state = SC_SLOT_FREE;
    }

    /* 创建消息邮箱 */
    env->mb_handle = rt_mb_create("scastmb", 8, RT_IPC_FLAG_FIFO);
    if (env->mb_handle == NULL)
    {
        SV_LOG_INFO("SC: mailbox create failed");
        return;
    }

    /* 创建工作线程 */
    rt_thread_t tid = rt_thread_create("scastth", sc_thread_entry, NULL, 4096, RT_THREAD_PRIORITY_LOW, 10);
    if (tid != NULL)
    {
        rt_thread_startup(tid);
        SV_LOG_INFO("SC: init done, thread started");
    }
    else
    {
        SV_LOG_INFO("SC: thread create failed");
        return;
    }
}

void app_screen_casting_start(void)
{
    sc_env_t *env = sc_get_env();

    if (env->is_active)
    {
        SV_LOG_INFO("SC: already active");
        return;
    }

    env->is_active = SV_TRUE;

    /* 广播由 HAL 统一负责(hal_bluetooth.c), 此处不再自行起广播 */
    //if (env->is_power_on)
    //{
    //    sc_advertising_start();
    //}

    SV_LOG_INFO("SC: started");
}

void app_screen_casting_stop(void)
{
    sc_env_t *env = sc_get_env();

    if (!env->is_active)
    {
        SV_LOG_INFO("SC: not active");
        return;
    }

    env->is_active = SV_FALSE;

    /* 停止广播: 由 HAL 统一负责(hal_bluetooth.c), 此处不再自行停广播 */
    //sc_advertising_stop();

    /* 清空所有槽 */
    sv_uint32_t i;
    rt_mutex_take(&env->lock, RT_WAITING_FOREVER);
    for (i = 0; i < SC_FRAME_SLOT_NUM; i++)
    {
        env->slot[i].state = SC_SLOT_FREE;
        env->slot[i].len = 0;
    }
    rt_mutex_release(&env->lock);

    /* 删除 LVGL 图片对象 */
    if (env->img != NULL)
    {
        lv_obj_del(env->img);
        env->img = NULL;
    }

    SV_LOG_INFO("SC: stopped");
}

sv_uint8_t app_screen_casting_is_active(void)
{
    sc_env_t *env = sc_get_env();
    return env->is_active;
}

sv_uint8_t sc_get_display_mode(void)
{
    sc_env_t *env = sc_get_env();
    return env->navi_mode;
}

void sc_set_display_mode(sv_uint8_t mode)
{
    sc_env_t *env = sc_get_env();
    env->navi_mode = mode;
    if (mode == SC_MODE_DASHBOARD)
    {
        env->need_restore = SV_TRUE;   /* 通知 HMI 恢复仪表界面 */
    }
    SV_LOG_INFO("SC: display mode set to %d", (int)mode);
}

/**
 * @brief 停止投屏（与 BLE 断开行为一致）
 * @details 设置 is_active=FALSE, navi_mode=DASHBOARD, 隐藏投屏图片,
 *           通过 need_restore 通知 hmi_var_loop 恢复主界面
 */
void sc_stop_cast(void)
{
    sc_env_t *env = sc_get_env();
    sv_uint32_t i;

    env->is_active    = SV_FALSE;
    env->navi_mode    = SC_MODE_DASHBOARD;
    env->need_restore = SV_TRUE;

    /* 清空所有槽 (DISPLAYING → FREE) */
    rt_mutex_take(&env->lock, RT_WAITING_FOREVER);
    for (i = 0; i < SC_FRAME_SLOT_NUM; i++)
    {
        env->slot[i].state = SC_SLOT_FREE;
        env->slot[i].len   = 0;
    }
    rt_mutex_release(&env->lock);

    if (env->img)
    {
        lv_obj_del(env->img);   /* 删除而非隐藏, 让 sc_start_cast 重建干净 img */
        env->img = NULL;
    }
    SV_LOG_INFO("SC: stop cast");
}

/**
 * @brief 启动投屏（与 BLE 连接行为一致）
 * @details 设置 is_active=TRUE, navi_mode=CASTING, 显示投屏图片
 */
void sc_start_cast(void)
{
    sc_env_t *env = sc_get_env();
    env->is_active    = SV_TRUE;
    env->navi_mode    = SC_MODE_CASTING;
    env->need_restore = SV_FALSE;

    /* 重建 img 对象: stop 后 img 的 src 引用已失效,
     * 重新 start 时重建保证干净状态, 避免 lv_img_set_src 跳过解码 */
    if (env->img == NULL)
    {
        sc_display_init();
    }
    else
    {
        lv_obj_clear_flag(env->img, LV_OBJ_FLAG_HIDDEN);
    }
    SV_LOG_INFO("SC: start cast, img=%p", (void *)env->img);
}

lv_obj_t *sc_get_img(void)
{
    sc_env_t *env = sc_get_env();
    return env->img;
}

sv_uint8_t sc_need_restore(void)
{
    sc_env_t *env = sc_get_env();
    return env->need_restore;
}

void sc_clear_restore(void)
{
    sc_env_t *env = sc_get_env();
    env->need_restore = SV_FALSE;
}

void sc_hide_img(void)
{
    sc_env_t *env = sc_get_env();
    SV_LOG_INFO("SC: hide img, img=%p", (void *)env->img);
    if (env->img)
    {
        /* 删除 img 而非隐藏, 与 sc_stop_cast 保持一致,
         * 让下次 sc_start_cast 走 sc_display_init 重建干净的 img,
         * 避免导航/投屏切换时 img src 残留导致无画面 */
        lv_obj_del(env->img);
        env->img = NULL;
        /* 强制整屏刷新清除残留 */
        lv_obj_invalidate(lv_scr_act());
    }
}

void sc_get_navi_data(sv_uint32_t *total_dist, sv_uint32_t *total_time,
                      sv_uint32_t *cur_dist, sv_uint32_t *cur_time)
{
    sc_env_t *env = sc_get_env();
    if (total_dist) *total_dist = env->navi_total_dist;
    if (total_time) *total_time = env->navi_total_time;
    if (cur_dist)   *cur_dist   = env->navi_cur_dist;
    if (cur_time)   *cur_time   = env->navi_cur_time;
}

void sc_get_navi_dest(sv_uint8_t *dest, sv_uint32_t max_len)
{
    sc_env_t *env = sc_get_env();
    if (dest && max_len > 0)
    {
        rt_strncpy((char *)dest, (const char *)env->navi_dest, max_len - 1);
        dest[max_len - 1] = '\0';
    }
}

void sc_get_navi_cur_name(sv_uint8_t *cur_name, sv_uint32_t max_len)
{
    sc_env_t *env = sc_get_env();
    if (cur_name && max_len > 0)
    {
        rt_strncpy((char *)cur_name, (const char *)env->navi_cur_name, max_len - 1);
        cur_name[max_len - 1] = '\0';
    }
}

void sc_get_navi_seg(sv_uint8_t *instruction, sv_uint8_t *road,
                     sv_uint32_t *seg_dist, sv_uint32_t *seg_dur)
{
    sc_env_t *env = sc_get_env();
    if (instruction) rt_strncpy((char *)instruction, (const char *)env->navi_instruction, 31);
    if (road)        rt_strncpy((char *)road, (const char *)env->navi_road, 31);
    if (seg_dist)    *seg_dist = env->navi_seg_dist;
    if (seg_dur)     *seg_dur  = env->navi_seg_dur;
}

/**
 * @brief 由 app_screen_navi.c 调用, 写入导航数据并切换显示模式
 */
void sc_set_navi_data(sv_uint32_t total_dist, sv_uint32_t total_time,
                      sv_uint32_t cur_dist, sv_uint32_t cur_time,
                      const sv_uint8_t *dest, const sv_uint8_t *cur_name,
                      const sv_uint8_t *instruction, const sv_uint8_t *road,
                      sv_uint32_t seg_dist, sv_uint32_t seg_dur)
{
    sc_env_t *env = sc_get_env();
    env->navi_total_dist = total_dist;
    env->navi_total_time = total_time;
    env->navi_cur_dist   = cur_dist;
    env->navi_cur_time   = cur_time;
    env->navi_seg_dist   = seg_dist;
    env->navi_seg_dur    = seg_dur;
    env->navi_has_data   = SV_TRUE;
    env->navi_mode       = SC_MODE_NAVI;        /* 收到导航数据即进入导航模式 */
    if (dest)
    {
        rt_strncpy((char *)env->navi_dest, (const char *)dest, sizeof(env->navi_dest) - 1);
        env->navi_dest[sizeof(env->navi_dest) - 1] = '\0';
    }
    else { env->navi_dest[0] = '\0'; }
    if (cur_name)
    {
        rt_strncpy((char *)env->navi_cur_name, (const char *)cur_name, sizeof(env->navi_cur_name) - 1);
        env->navi_cur_name[sizeof(env->navi_cur_name) - 1] = '\0';
    }
    else { env->navi_cur_name[0] = '\0'; }
    if (instruction)
    {
        rt_strncpy((char *)env->navi_instruction, (const char *)instruction, sizeof(env->navi_instruction) - 1);
        env->navi_instruction[sizeof(env->navi_instruction) - 1] = '\0';
    }
    else { env->navi_instruction[0] = '\0'; }
    if (road)
    {
        rt_strncpy((char *)env->navi_road, (const char *)road, sizeof(env->navi_road) - 1);
        env->navi_road[sizeof(env->navi_road) - 1] = '\0';
    }
    else { env->navi_road[0] = '\0'; }
}

/* ======================================================================
 * MSH Shell 命令
 * ====================================================================== */

#ifdef RT_USING_FINSH
#include <finsh.h>

static sv_int32_t cmd_screen_cast(sv_int32_t argc, char *argv[])
{
    if (argc < 2)
    {
        rt_kprintf("Usage:\n");
        rt_kprintf("  screen_cast start  - start screen casting service\n");
        rt_kprintf("  screen_cast stop   - stop screen casting service\n");
        rt_kprintf("  screen_cast status - show current status\n");
        return 0;
    }

    if (rt_strcmp(argv[1], "start") == 0)
    {
        app_screen_casting_start();
    }
    else if (rt_strcmp(argv[1], "stop") == 0)
    {
        app_screen_casting_stop();
    }
    else if (rt_strcmp(argv[1], "status") == 0)
    {
        sc_env_t *env = sc_get_env();
        rt_kprintf("Screen Casting Status:\n");
        rt_kprintf("  Active:    %s\n", env->is_active ? "YES" : "NO");
        rt_kprintf("  Connected: %s\n", env->is_connected ? "YES" : "NO");
        rt_kprintf("  Power On:  %s\n", env->is_power_on ? "YES" : "NO");
        rt_kprintf("  MTU:       %d\n", (int)env->mtu);
    }
    else
    {
        rt_kprintf("Unknown command: %s\n", argv[1]);
        rt_kprintf("Usage: screen_cast start|stop|status\n");
    }

    return 0;
}

MSH_CMD_EXPORT(cmd_screen_cast, Screen casting over BLE);
#endif /* RT_USING_FINSH */
