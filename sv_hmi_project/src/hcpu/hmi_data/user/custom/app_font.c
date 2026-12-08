/**
 * @file app_font.c
 * @brief 字库初始化实现（参考旧项目 page1.c:hmi_page_load_fonts）
 *
 * 加载 font/freetype 目录下的全部矢量字体 (ttf):
 *   tiny55_full / montserratMedium / HuaWenHuPo / FontAwesome5 / Poppins_Medium
 * 流程:
 *   1. lv_freetype_open_font(true) 启动引擎
 *   2. lvsf_font_load_ex("A:./font/xxx.ttf", sizes) 逐个加载
 *   3. 主字库 tiny55_full 设为默认 + 禁用内置 ReaderSourceHanSansCN_Normal
 */
#include "app_font.h"
#include "../../../sv_app/app_fs.h"     /* app_fs_init: 挂载 Flash FS 到 "/", 字库/JPG 依赖 */
#include "common_typedefs.h"
#include <dfs_posix.h>                  /* open: 资源文件存在性探测 */
#include "common_log.h"
#include "lvsf_font.h"
#include "lvsf/lv_freetype.h"

#if LV_USING_FREETYPE_ENGINE

/** @brief 待加载字库数量 (font/freetype 目录下的 ttf) */
#define APP_FONT_CNT                5U
/** @brief 字号列表结束标记 (lvsf_font_load_ex 依赖 0 结尾) */
#define APP_FONT_SIZE_END           0U

/* 字号列表: 覆盖工程用到的所有字号, 必须以 0 结尾 */
static sv_uint16_t s_font_sizes[] = {
    14U, 16U, 20U, 24U, 28U, 32U, 36U, 56U, 96U, 128U,
    APP_FONT_SIZE_END
};

/* 待加载的字体文件 (FAT 的 /RES/ 子目录, 名字由 basename 自动推出)
   注: sv_img_pack_tool.bat 把资源 stage 到 res/ 子目录(规避 mkfatimg 根目录
   160 条目限制), 故运行期路径是 /RES/xxx.ttf。 */
static const char *s_font_paths[APP_FONT_CNT] = {
    "/RES/tiny55_full.ttf",       /* 主字库, 设为默认 */
    "/RES/montserratMedium.ttf",
    "/RES/HuaWenHuPo.ttf",
    "/RES/FontAwesome5.ttf",      /* 图标字体 */
    "/RES/Poppins_Medium.ttf",
};

/* 模块状态: 结构体封装 */
typedef struct {
    app_font_state_t state;
    sv_uint8_t       loaded_cnt;      /* 成功加载的 ttf 数量 */
} app_font_ctx_t;

static app_font_ctx_t s_font = {
    .state = APP_FONT_STATE_IDLE,
};

static void app_font_load_all(void)
{
    sv_uint8_t loaded = 0U;
    sv_uint32_t i;

    /* 1) 启动 freetype 引擎 */
    lv_freetype_open_font(true);

    /* 2) 逐个加载 font/freetype 下的矢量字库 */
    for (i = 0U; i < APP_FONT_CNT; i++) {
        if (lvsf_font_load_ex((char *)s_font_paths[i], s_font_sizes) == 1) {
            loaded++;
            SV_LOG_INFO("[APP_FONT] load %s ok", s_font_paths[i]);

            /* 主字库: 禁用内置字体 + 设为默认 */
            if (i == 0U) {
                lvsf_font_set_enable("ReaderSourceHanSansCN_Normal", 0);
                lvsf_font_set_default("tiny55_full");
            }
        } else {
            SV_LOG_INFO("[APP_FONT] load %s FAILED", s_font_paths[i]);
        }
    }

    s_font.loaded_cnt = loaded;
    s_font.state = (loaded == APP_FONT_CNT) ? APP_FONT_STATE_READY
                                            : APP_FONT_STATE_FAILED;
    SV_LOG_INFO("[APP_FONT] load_fonts: %u/%u ok",
                (unsigned int)loaded, (unsigned int)APP_FONT_CNT);
}

#endif /* LV_USING_FREETYPE_ENGINE */

void app_font_init(void)
{
    if (s_font.state != APP_FONT_STATE_IDLE) {
        return;                                 /* 幂等 */
    }

    /* 先挂载文件系统: 字库 ttf / 开机动画 JPG 都在 Flash FS 分区的 "/" 下。
       旧项目由 page1.c:hmi_page_prepare_fs() 调用, 新项目无 page1.c 故在此补齐。
       必须早于下面的 lvsf_font_load_ex("/xxx.ttf")。 */
    app_fs_init();

    /* [诊断] 探测关键资源文件是否真的在 Flash FS 里:
       挂载成功 ≠ 文件存在。若这里打印 MISSING, 说明资源没打包进镜像,
       字库和开机动画 JPG 都会读不到 → 无画面。 */
    {
        const char *probe[] = {
            "/RES/tiny55_full.ttf",
            "/RES/img_ui_97_800x300.jpg",
            "/RES/img_ui_34_800x384.ezip",
        };
        sv_uint32_t i;
        for (i = 0U; i < sizeof(probe) / sizeof(probe[0]); i++) {
            int fd = open(probe[i], 0, 0);
            SV_LOG_INFO("[APP_FONT] probe %s: %s", probe[i], (fd >= 0) ? "OK" : "MISSING");
            if (fd >= 0) close(fd);
        }
    }

#if LV_USING_FREETYPE_ENGINE
    app_font_load_all();
#else
    s_font.state = APP_FONT_STATE_READY;        /* 无 freetype 时视为就绪 */
#endif
}

app_font_state_t app_font_get_state(void)
{
    return s_font.state;
}
