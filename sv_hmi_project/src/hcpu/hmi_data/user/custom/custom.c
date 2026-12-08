/**
 * @file custom.c
 * @brief 用户业务总入口：各模块 init 集中管理 + 6 态界面状态机
 *
 * 分层：
 *   hmi_var_loop() → custom_loop()  本文件唯一的界面状态机
 *     ├─ ANIM       → app_animation_loop()
 *     ├─ ONE_POINT  → app_one_point_loop()
 *     ├─ TWO_POINT  → app_two_point_loop()
 *     ├─ NV         → app_nv_loop()
 *     ├─ QRCODE     → app_qrcode_loop()
 *     └─ OTA        → app_ota_loop()
 *
 * 切换来源: 按键事件 / 手机 App 投屏事件 → custom_set_page(),
 *           在下一拍 custom_loop() 统一执行 enter/exit, 避免回调上下文碰 LVGL。
 */
#include "custom.h"
#include "lv_img_cache.h"           /* lv_img_cache_set_size */
#include "common_log.h"             /* SV_LOG_INFO */
#include "app_font.h"               /* 字库初始化 (必须在 UI 创建前) */
#include "app_animation_page.h"
#include "app_one_point_page.h"
#include "app_two_point_page.h"
#include "app_nv_page.h"
#include "app_qrcode_page.h"
#include "app_ota_page.h"
#include "app_key_ui.h"
#include "app_ui_perf.h"
#include "app_menu_page.h"          /* 子界面事件消费 (触摸/按键 → 浮层跳转) */
#include "../../../sv_app/app_wifi_nv.h"    /* app_wifi_nv_has_pending_frame: 投屏帧到自动跳 NV */

/* ======================================================================
 * 状态机上下文 (所有变量集中到结构体)
 * ====================================================================== */
typedef struct {
    custom_page_t current;          /* 当前界面 */
    custom_page_t pending;          /* 请求切换的目标 (CUSTOM_PAGE_MAX=无请求) */
    uint32_t      loop_cnt;
    uint32_t      anim_done_delay;  /* 动画结束后的切页延时(ms), 等 seqimg timer 清理完 */
    uint8_t       restore_img_cache; /* 从 ANIM/NV 切走后需恢复默认图片 cache */
    uint8_t       restore_delay;     /* 延迟拍数, 避免切换当拍 invalidate 正在绘制的图源 */
} custom_ctx_t;

static custom_ctx_t s_custom = {
    .current = CUSTOM_PAGE_ANIM,
    .pending = CUSTOM_PAGE_MAX,
};

/* ======================================================================
 * 内部: 统一 enter/exit 分发
 * ====================================================================== */
static void custom_enter_page(custom_page_t page)
{
    switch (page) {
    case CUSTOM_PAGE_ANIM:      /* 动画无 enter 接口, init 即进入 */
        break;
    case CUSTOM_PAGE_ONE_POINT: app_one_point_enter();  break;
    case CUSTOM_PAGE_TWO_POINT: app_two_point_enter();  break;
    case CUSTOM_PAGE_NV:        app_nv_enter();         break;
    case CUSTOM_PAGE_QRCODE:    app_qrcode_enter();     break;
    case CUSTOM_PAGE_OTA:       app_ota_enter();        break;
    default: break;
    }
}

static void custom_exit_page(custom_page_t page)
{
    switch (page) {
    case CUSTOM_PAGE_ANIM:      /* 动画无 exit 接口 */
        break;
    case CUSTOM_PAGE_ONE_POINT: app_one_point_exit();   break;
    case CUSTOM_PAGE_TWO_POINT: app_two_point_exit();   break;
    case CUSTOM_PAGE_NV:        app_nv_exit();          break;
    case CUSTOM_PAGE_QRCODE:    app_qrcode_exit();      break;
    case CUSTOM_PAGE_OTA:       app_ota_exit();         break;
    default: break;
    }
}

/* ======================================================================
 * 对外入口
 * ====================================================================== */
void custom_init(void)
{
    /* 集中初始化所有业务模块
       顺序: 字库(必须在 UI 前) → 按键桥 → 动画 → 各界面 */
    app_font_init();
    app_key_ui_init();
    app_ui_perf_init();
    app_menu_ui_init();         /* 子界面切换模块 (菜单浮层) */
    app_animation_init();
    app_one_point_init();
    app_two_point_init();
    app_nv_init();
    app_qrcode_init();
    app_ota_init();

    s_custom.current = CUSTOM_PAGE_ANIM;
    s_custom.pending = CUSTOM_PAGE_MAX;
}

void custom_set_page(custom_page_t page)
{
    if (page >= CUSTOM_PAGE_MAX) return;
    s_custom.pending = page;        /* 只置请求, 下一拍统一切换 */
}

custom_page_t custom_get_page(void)
{
    return s_custom.current;
}

/** @brief 从 ANIM/NV 切到普通界面后, 恢复 LVGL 默认图片 cache */
static void custom_restore_img_cache_after_switch(custom_page_t old_page, custom_page_t new_page)
{
    if (new_page == old_page) return;

    if (old_page == CUSTOM_PAGE_ANIM && new_page != CUSTOM_PAGE_ANIM) {
        s_custom.restore_img_cache = 1U;
        s_custom.restore_delay     = 2U;
        return;
    }

    if (old_page == CUSTOM_PAGE_NV && new_page != CUSTOM_PAGE_NV) {
        s_custom.restore_img_cache = 1U;
        s_custom.restore_delay     = 2U;
    }
}

static void custom_img_cache_process(void)
{
    if (s_custom.restore_img_cache == 0U) return;
    if (s_custom.current == CUSTOM_PAGE_ANIM || s_custom.current == CUSTOM_PAGE_NV) {
        s_custom.restore_img_cache = 0U;
        return;
    }

    if (s_custom.restore_delay > 0U) {
        s_custom.restore_delay--;
        return;
    }

    lv_img_cache_set_size(LV_IMG_CACHE_DEF_SIZE);
    s_custom.restore_img_cache = 0U;
    SV_LOG_INFO("[CUSTOM] restore image cache size to %d", (int)LV_IMG_CACHE_DEF_SIZE);
}

/* ============================================================
 * 界面轮询切换 (触摸 mai_car / 长按上键 共用的唯一循环表)
 * ============================================================ */
static const custom_page_t s_page_cycle[] = {
    CUSTOM_PAGE_TWO_POINT,    /* 双指针 */
    CUSTOM_PAGE_ONE_POINT,    /* 单指针 */
    CUSTOM_PAGE_NV,           /* 导航 */
    CUSTOM_PAGE_OTA,          /* 升级 */
    CUSTOM_PAGE_QRCODE,       /* 二维码 */
};
#define PAGE_CYCLE_CNT  (sizeof(s_page_cycle) / sizeof(s_page_cycle[0]))

void custom_page_cycle_next(void)
{
    custom_page_t cur = custom_get_page();
    custom_page_t next = s_page_cycle[0];
    uint8_t i;

    for (i = 0U; i < (uint8_t)PAGE_CYCLE_CNT; i++) {
        if (s_page_cycle[i] == cur) {
            next = s_page_cycle[(i + 1U) % (uint8_t)PAGE_CYCLE_CNT];
            break;
        }
    }
    /* 当前页不在表中(如动画页/菜单态): 从双指针开始 */
    SV_LOG_INFO("[CUSTOM] page cycle %d -> %d", (int)cur, (int)next);
    custom_set_page(next);
}

void custom_loop(uint32_t delta_ms)
{
    /* 0) 先消费按键请求 (App 线程只置标志, 这里在 LVGL 线程统一切页) */
    app_key_ui_process();

    /* 性能计算: FPS/CPU 每秒更新缓存 (各界面自行取值显示) */
    app_ui_perf_loop(delta_ms);

    /* 0.5) 导航投屏帧到达自动跳 NV 界面:
       收到一帧完整 JPG(has_pending_frame=1)才切 NV, 单纯 TCP 连接不跳;
       与手动长按上键切 NV 互不冲突; 动画播放期间不打断(开机动画优先)。 */
    if ((s_custom.current != CUSTOM_PAGE_ANIM) &&
        (s_custom.current != CUSTOM_PAGE_NV) &&
        (s_custom.pending == CUSTOM_PAGE_MAX) &&
        (app_wifi_nv_has_pending_frame() != SV_FALSE)) {
        custom_set_page(CUSTOM_PAGE_NV);
    }

    /* 1) 先处理挂起的切换请求 (exit 旧 → enter 新) */
    if (s_custom.pending != CUSTOM_PAGE_MAX) {
        custom_page_t next = s_custom.pending;
        s_custom.pending = CUSTOM_PAGE_MAX;
        if (next != s_custom.current) {
            custom_page_t old_page = s_custom.current;

            custom_exit_page(old_page);
            s_custom.current = next;
            custom_enter_page(next);
            custom_restore_img_cache_after_switch(old_page, next);
        }
    }

    /* 1.5) 从 ANIM/NV 切走后, 延迟恢复默认图片 cache */
    custom_img_cache_process();

    /* 2) 只跑当前界面的 loop, 保证同一时刻只有一个界面在刷新 */
    s_custom.loop_cnt++;
    switch (s_custom.current) {
    case CUSTOM_PAGE_ANIM:
        if (app_animation_loop(delta_ms) == APP_ANIM_STATE_MAIN) {
            /* [死机修复] 动画结束不立即切页:
               seqimg 的 lv_timer 在 BOOT 期间每 25ms 切帧, 结束时虽 pause 但 timer
               仍在 LVGL timer 链表里。立即 hmi_page_navigate_to() 会卸载 log_page
               并删除 seqimg 对象, 而 timer 回调下一拍仍访问已删除对象(0xdeadbeef)
               → lv_obj_get_disp() HardFault。
               延迟 1000ms 保持最后一帧画面, 同时给 LVGL 充分时间清理 timer/cache。 */
            s_custom.anim_done_delay += delta_ms;
            if (s_custom.anim_done_delay >= 2000U) {
                custom_set_page(CUSTOM_PAGE_TWO_POINT);   /* 动画结束 → 默认双指针仪表 */
            }
        }
        break;
    case CUSTOM_PAGE_ONE_POINT:
        app_one_point_loop(delta_ms);
        break;
    case CUSTOM_PAGE_TWO_POINT:
        app_two_point_loop(delta_ms);
        break;
    case CUSTOM_PAGE_NV:
        app_nv_loop();
        break;
    case CUSTOM_PAGE_QRCODE:
        app_qrcode_loop(delta_ms);
        break;
    case CUSTOM_PAGE_OTA:
        app_ota_loop(delta_ms);
        break;
    default:
        s_custom.current = CUSTOM_PAGE_ANIM;
        break;
    }
}
