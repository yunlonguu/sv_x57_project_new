#include "hmi_widgets.h"
#include <string.h>

hmi_page_log_page_widgets_t g_widgets_log_page;

void hmi_widgets_log_page_clear(void)
{
    memset(&g_widgets_log_page, 0, sizeof(g_widgets_log_page));
}

hmi_page_two_point_page_widgets_t g_widgets_two_point_page;

void hmi_widgets_two_point_page_clear(void)
{
    memset(&g_widgets_two_point_page, 0, sizeof(g_widgets_two_point_page));
}

hmi_page_one_point_page_widgets_t g_widgets_one_point_page;

void hmi_widgets_one_point_page_clear(void)
{
    memset(&g_widgets_one_point_page, 0, sizeof(g_widgets_one_point_page));
}

hmi_page_ar_page_widgets_t g_widgets_ar_page;

void hmi_widgets_ar_page_clear(void)
{
    memset(&g_widgets_ar_page, 0, sizeof(g_widgets_ar_page));
}

hmi_page_oat_page_widgets_t g_widgets_oat_page;

void hmi_widgets_oat_page_clear(void)
{
    memset(&g_widgets_oat_page, 0, sizeof(g_widgets_oat_page));
}

hmi_page_nv_page_widgets_t g_widgets_nv_page;

void hmi_widgets_nv_page_clear(void)
{
    memset(&g_widgets_nv_page, 0, sizeof(g_widgets_nv_page));
}

