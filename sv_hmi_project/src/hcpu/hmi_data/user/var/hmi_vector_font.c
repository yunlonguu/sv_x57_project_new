#include "hmi_vector_font.h"
#include "hmi_resource.h"
#include <stdlib.h>

#if LV_USE_FREETYPE
static void hmi_vector_font_init_freetype(void)
{
    /* 图标字体 (FontAwesome5.ttf): 按字号去重创建 */
    icon_font_freetype_14 = lv_freetype_font_create("A:./font/FontAwesome5.ttf", LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 14, LV_FREETYPE_FONT_STYLE_NORMAL);
    icon_font_freetype_24 = lv_freetype_font_create("A:./font/FontAwesome5.ttf", LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 24, LV_FREETYPE_FONT_STYLE_NORMAL);
    icon_font_freetype_32 = lv_freetype_font_create("A:./font/FontAwesome5.ttf", LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 32, LV_FREETYPE_FONT_STYLE_NORMAL);
    icon_font_freetype_128 = lv_freetype_font_create("A:./font/FontAwesome5.ttf", LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 128, LV_FREETYPE_FONT_STYLE_NORMAL);
    icon_font_freetype_96 = lv_freetype_font_create("A:./font/FontAwesome5.ttf", LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 96, LV_FREETYPE_FONT_STYLE_NORMAL);
    icon_font_freetype_16 = lv_freetype_font_create("A:./font/FontAwesome5.ttf", LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 16, LV_FREETYPE_FONT_STYLE_NORMAL);
    font_HuaWenHuPo_14 = lv_freetype_font_create("A:./font/HuaWenHuPo.ttf", LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 14, LV_FREETYPE_FONT_STYLE_NORMAL);
    font_HuaWenHuPo_14->fallback = icon_font_freetype_14; /* 图标字形回退 (FontAwesome5.ttf) */
    font_HuaWenHuPo_24 = lv_freetype_font_create("A:./font/HuaWenHuPo.ttf", LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 24, LV_FREETYPE_FONT_STYLE_NORMAL);
    font_HuaWenHuPo_24->fallback = icon_font_freetype_24; /* 图标字形回退 (FontAwesome5.ttf) */
    font_HuaWenHuPo_32 = lv_freetype_font_create("A:./font/HuaWenHuPo.ttf", LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 32, LV_FREETYPE_FONT_STYLE_NORMAL);
    font_HuaWenHuPo_32->fallback = icon_font_freetype_32; /* 图标字形回退 (FontAwesome5.ttf) */
    font_HuaWenHuPo_128 = lv_freetype_font_create("A:./font/HuaWenHuPo.ttf", LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 128, LV_FREETYPE_FONT_STYLE_NORMAL);
    font_HuaWenHuPo_128->fallback = icon_font_freetype_128; /* 图标字形回退 (FontAwesome5.ttf) */
    font_montserratMedium_96 = lv_freetype_font_create("A:./font/montserratMedium.ttf", LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 96, LV_FREETYPE_FONT_STYLE_NORMAL);
    font_montserratMedium_96->fallback = icon_font_freetype_96; /* 图标字形回退 (FontAwesome5.ttf) */
    font_ARIALUNI_14 = lv_freetype_font_create("A:./font/ARIALUNI.TTF", LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 14, LV_FREETYPE_FONT_STYLE_NORMAL);
    font_ARIALUNI_14->fallback = icon_font_freetype_14; /* 图标字形回退 (FontAwesome5.ttf) */
    font_ARIALUNI_16 = lv_freetype_font_create("A:./font/ARIALUNI.TTF", LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 16, LV_FREETYPE_FONT_STYLE_NORMAL);
    font_ARIALUNI_16->fallback = icon_font_freetype_16; /* 图标字形回退 (FontAwesome5.ttf) */
    font_ARIALUNI_24 = lv_freetype_font_create("A:./font/ARIALUNI.TTF", LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 24, LV_FREETYPE_FONT_STYLE_NORMAL);
    font_ARIALUNI_24->fallback = icon_font_freetype_24; /* 图标字形回退 (FontAwesome5.ttf) */
    font_ARIALUNI_32 = lv_freetype_font_create("A:./font/ARIALUNI.TTF", LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 32, LV_FREETYPE_FONT_STYLE_NORMAL);
    font_ARIALUNI_32->fallback = icon_font_freetype_32; /* 图标字形回退 (FontAwesome5.ttf) */
}
#endif

void hmi_vector_font_init(void)
{
#if LV_USE_FREETYPE
    hmi_vector_font_init_freetype();
#endif
}
