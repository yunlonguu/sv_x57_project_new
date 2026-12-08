#include "hmi_user.h"
#include "var/hmi_language.h"
#include "var/hmi_vector_font.h"
#include "var/hmi_var.h"

/* HMI初始化: 注册页面, 加载并显示首页 */
void hmi_user_init(void)
{
    /* 初始化 BIN 字体资源 (必须在页面创建前调用) */
    hmi_font_init();

    /* 初始化矢量字库 (tiny_ttf/freetype, 必须在页面创建前调用) */
    hmi_vector_font_init();

    /* 初始化多语言词条 (初始语言 = currentLanguage 对应项) */
    lv_i18n_init();

    /* 初始化变量: 同步 _old, 必须在页面创建和首次 loop 之前 */
    hmi_var_init();

    /* 初始化页面管理器 */
    hmi_page_mgr_init();

    /* 注册所有页面 */
    hmi_page_register("log_page", log_page_create, NULL, log_page_event_create, log_page_event_destroy);
    hmi_page_register("two_point_page", two_point_page_create, NULL, two_point_page_event_create, two_point_page_event_destroy);
    hmi_page_register("one_point_page", one_point_page_create, NULL, one_point_page_event_create, one_point_page_event_destroy);
    hmi_page_register("ar_page", ar_page_create, NULL, ar_page_event_create, ar_page_event_destroy);
    hmi_page_register("oat_page", oat_page_create, NULL, oat_page_event_create, oat_page_event_destroy);
    hmi_page_register("nv_page", nv_page_create, NULL, nv_page_event_create, nv_page_event_destroy);

    /* 加载并显示首页 */
    hmi_page_navigate_to(hmi_page_find_by_name("log_page"));

    /* 注: custom_init() 已由 hmi_var_init() 内部调用, 此处不再重复调用 */
}

/* 用户周期调度接口, 由主循环周期调用(如每帧/每定时器周期) */
/* delta_ms: 距上次调用的毫秒数, 用于帧率无关的动画/计时计算 */
void hmi_user_loop(uint32_t delta_ms)
{
    /* 变量轮询: 检测变化并更新关联控件 */
    hmi_var_loop(delta_ms);
}
