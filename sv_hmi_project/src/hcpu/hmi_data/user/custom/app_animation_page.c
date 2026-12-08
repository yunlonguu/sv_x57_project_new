/**
 * @file app_animation_page.c
 * @brief 开机动画：用 SiFli 自研 lv_seqimg 组件播放 JPG 序列（对齐旧项目 sv_project 写法）
 *
 * 流程:
 *   INIT  → 创建 lv_seqimg + 绑定 JPG 数组 + play
 *   BOOT  → 计时到序列播完, pause + select 最后一帧
 *   MAIN  → 动画结束, 交回 custom 状态机切主界面
 *
 * 新项目无 s_screen, 故只用 INIT/BOOT/MAIN 三阶段 (旧项目 STEP1~3 依赖
 * image_1/container_5 等具体控件, 新项目不存在, 跳过)。
 */
#include "app_animation_page.h"
#include "lvgl.h"
#include "lv_seqimg.h"
#include "lv_img_cache.h"
#include "../page/log_page.h"
#include "../page/hmi_page_manager.h"   /* hmi_page_find_by_name / hmi_page_load */
#include "../var/hmi_widgets.h"         /* g_widgets_log_page */
#include "app_ui_perf.h"                /* app_ui_perf_show */
#include "common_log.h"

/* ======================================================================
 * 阶段时长 / 帧参数
 * ====================================================================== */
#define APP_ANIM_BOOT_FRAME_PERIOD_MS   25U     /* 每帧 25ms (同旧项目) */

/* 开机动画 JPG 序列 (文件系统根路径, 与 log_page 轮播帧一致) */
static const char * s_boot_frames[LOG_PAGE_ANIM_FRAME_CNT] = {
    "/RES/img_ui_97_800x300.jpg",  "/RES/img_ui_98_800x300.jpg",  "/RES/img_ui_99_800x300.jpg",
    "/RES/img_ui_100_800x300.jpg", "/RES/img_ui_101_800x300.jpg", "/RES/img_ui_103_800x300.jpg",
    "/RES/img_ui_105_800x300.jpg", "/RES/img_ui_108_800x300.jpg", "/RES/img_ui_110_800x300.jpg",
    "/RES/img_ui_114_800x300.jpg", "/RES/img_ui_118_800x300.jpg", "/RES/img_ui_120_800x300.jpg",
    "/RES/img_ui_123_800x300.jpg", "/RES/img_ui_125_800x300.jpg", "/RES/img_ui_127_800x300.jpg",
    "/RES/img_ui_129_800x300.jpg", "/RES/img_ui_131_800x300.jpg", "/RES/img_ui_133_800x300.jpg",
    "/RES/img_ui_135_800x300.jpg", "/RES/img_ui_138_800x300.jpg", "/RES/img_ui_140_800x300.jpg",
    "/RES/img_ui_141_800x300.jpg", "/RES/img_ui_142_800x300.jpg", "/RES/img_ui_143_800x300.jpg",
    "/RES/img_ui_144_800x300.jpg", "/RES/img_ui_146_800x300.jpg", "/RES/img_ui_150_800x300.jpg",
    "/RES/img_ui_153_800x300.jpg", "/RES/img_ui_155_800x300.jpg", "/RES/img_ui_157_800x300.jpg",
    "/RES/img_ui_161_800x300.jpg", "/RES/img_ui_163_800x300.jpg", "/RES/img_ui_165_800x300.jpg",
    "/RES/img_ui_168_800x300.jpg", "/RES/img_ui_172_800x300.jpg", "/RES/img_ui_173_800x300.jpg",
    "/RES/img_ui_174_800x300.jpg", "/RES/img_ui_176_800x300.jpg", "/RES/img_ui_178_800x300.jpg",
};

/* 模块状态: 结构体封装 */
typedef struct {
    app_anim_state_t state;
    lv_obj_t       *seqimg;         /* lv_seqimg 组件对象 */
    uint32_t        tick_ms;        /* BOOT 阶段累计时间 */
    uint32_t        perf_accum_ms;  /* FPS/CPU 显示累加器 */
    uint8_t         preloaded_two_point; /* 是否已预加载双指针页 */
    uint8_t         inited;
} app_anim_ctx_t;

static app_anim_ctx_t s_anim = {
    .state = APP_ANIM_STATE_INIT,
};

/* ======================================================================
 * 显示/预加载辅助
 * ====================================================================== */
static void app_anim_perf_show(uint32_t delta_ms)
{
    s_anim.perf_accum_ms += delta_ms;
    if (s_anim.perf_accum_ms < 1000U) {
        return;
    }
    s_anim.perf_accum_ms %= 1000U;

    app_ui_perf_show(g_widgets_log_page.ui_fps_text,
                     g_widgets_log_page.ui_cpu_text);
}

static void app_anim_preload_two_point(void)
{
    uint32_t start_ms;
    int page_idx;

    if (s_anim.preloaded_two_point != 0U) return;
    s_anim.preloaded_two_point = 1U;

    page_idx = hmi_page_find_by_name("two_point_page");
    if (page_idx < 0) {
        SV_LOG_INFO("[ANIM] preload two_point: page not found");
        return;
    }

    start_ms = lv_tick_get();
    hmi_page_load(page_idx);           /* 只加载, 不显示 */
    SV_LOG_INFO("[ANIM] preload two_point done: idx=%d cost=%ums",
                page_idx, (unsigned int)(lv_tick_get() - start_ms));
}

/* ======================================================================
 * 阶段处理
 * ====================================================================== */
static void app_anim_state_init(void)
{
    /* [死机修复] 必须把 LVGL image cache 设为 1:
       lv_seqimg 每 25ms 切一张 JPG 路径, 每张路径 LVGL 会建一个 decoder dsc 并缓存。
       默认 cache(4) 会同时保留多个 JPG dsc, 切帧时 decoder_close() 对
       sjpeg->user_data 反复 cleanup → 野指针 (MMAR:FFFFFFFB) → HardFault。
       cache=1 保证同时只有 1 个解码 dsc, 切帧时有序 close。
       注意: 动画结束时不能直接恢复默认, 由 custom.c 在切页完成后延迟恢复。 */
    lv_img_cache_set_size(1U);

    s_anim.seqimg = lv_seqimg_create(lv_scr_act());
    lv_obj_center(s_anim.seqimg);
    lv_seqimg_file_array(s_anim.seqimg, s_boot_frames, LOG_PAGE_ANIM_FRAME_CNT);
    lv_seqimg_set_period(s_anim.seqimg, APP_ANIM_BOOT_FRAME_PERIOD_MS);
    lv_seqimg_play(s_anim.seqimg);

    s_anim.state   = APP_ANIM_STATE_BOOT;
    s_anim.tick_ms = 0U;
    SV_LOG_INFO("[ANIM] init: seqimg %u frames", (unsigned int)LOG_PAGE_ANIM_FRAME_CNT);
}

static void app_anim_state_boot(uint32_t delta_ms)
{
    uint32_t total_ms = LOG_PAGE_ANIM_FRAME_CNT * APP_ANIM_BOOT_FRAME_PERIOD_MS;

    /* 提前一帧停住, 避免回绕到第 0 帧闪一下 (同旧项目) */
    if (total_ms > APP_ANIM_BOOT_FRAME_PERIOD_MS) {
        total_ms -= APP_ANIM_BOOT_FRAME_PERIOD_MS;
    }

    s_anim.tick_ms += delta_ms;
    if (s_anim.tick_ms >= total_ms) {
        if (s_anim.seqimg != NULL) {
            /* 只暂停播放, 保持最后一帧画面显示 1000ms:
               custom.c 收到 MAIN 后会延迟 1000ms 再切页, 那时才删除 log_page
               container(连带删除 seqimg)。timer 已 pause, 不会再触发回调, 安全。 */
            lv_seqimg_pause(s_anim.seqimg);
            s_anim.seqimg = NULL;   /* 交出所有权, 由切页统一销毁, 避免双重删除 */
        }
        /* 动画已暂停在最后一帧, 此时预加载双指针页:
           页面创建/图片 PSRAM 加载成本从首次进入转移到动画收尾阶段。 */
        app_anim_preload_two_point();

        /* [死机修复] cache size 恢复延后到切页完成后(见 custom.c 切页恢复),
           避免此刻释放正在被解码器使用的缓存块。 */
        s_anim.state = APP_ANIM_STATE_MAIN;
        s_anim.tick_ms = 0U;
        SV_LOG_INFO("[ANIM] boot done -> MAIN");
    }
}

/* ======================================================================
 * 对外接口
 * ====================================================================== */
void app_animation_init(void)
{
    if (s_anim.inited != 0U) return;
    s_anim.inited = 1U;
    s_anim.state  = APP_ANIM_STATE_INIT;
    s_anim.seqimg = NULL;
    s_anim.tick_ms = 0U;
    s_anim.perf_accum_ms = 0U;
    s_anim.preloaded_two_point = 0U;
}

app_anim_state_t app_animation_loop(uint32_t delta_ms)
{
    if (s_anim.inited == 0U) return s_anim.state;

    /* 动画页 FPS/CPU 每秒动态更新 */
    app_anim_perf_show(delta_ms);

    if (s_anim.state == APP_ANIM_STATE_MAIN) return s_anim.state;

    switch (s_anim.state) {
    case APP_ANIM_STATE_INIT:
        app_anim_state_init();
        break;
    case APP_ANIM_STATE_BOOT:
        app_anim_state_boot(delta_ms);
        break;
    default:
        s_anim.state = APP_ANIM_STATE_MAIN;   /* STEP1~3 新项目无对应控件, 直接跳过 */
        break;
    }
    return s_anim.state;
}

app_anim_state_t app_animation_get_state(void)
{
    return s_anim.state;
}
