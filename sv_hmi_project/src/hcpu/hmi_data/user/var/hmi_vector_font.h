/* hmi_vector_font.h - 矢量字库运行时加载 (自动生成, 规范4) */
#ifndef HMI_VECTOR_FONT_H
#define HMI_VECTOR_FONT_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 创建全部矢量字体 (tiny_ttf / freetype), 必须在页面创建前调用, 幂等可重入 */
void hmi_vector_font_init(void);

#ifdef __cplusplus
}
#endif

#endif /* HMI_VECTOR_FONT_H */
