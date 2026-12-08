#ifndef __APP_JPEG_H__
#define __APP_JPEG_H__

#include <stdint.h>
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 初始化 JPEG 解码器 (lvsf_sjpg 硬件解码器自动注册, 仅需调用一次) */
void app_jpeg_init(void);

/* 用 LVGL 标准接口显示一张 JPEG 文件 (传文件名, 走 lvsf_sjpg 硬件解码)。
 * filename: 文件系统内的 jpg 路径, 例如 "test.jpg"
 * parent  : 父对象, 传 NULL 则挂到当前活动屏幕
 * 返回: 成功返回 image 对象, 失败返回 NULL
 */
lv_obj_t *app_jpeg_show(const char *filename, lv_obj_t *parent);

/* 硬件解码: 直接调用 jpeg_decode2, 返回解码后的 img_dsc 指针。
 * 返回的 img_dsc->data 由 rt_malloc_align 分配, 调用方需自行 rt_free。
 * 返回: 0 成功, 非 0 失败
 */
int app_jpeg_decode_hw(const char *filename, lv_img_dsc_t *out_dsc);

/* 硬件解码 + 创建 LVGL image 对象 (便捷接口)。
 * 适用于需要直接控制解码缓冲区生命周期的场景 (如投屏帧处理)。
 * 返回: 成功返回 image 对象, 失败返回 NULL
 */
lv_obj_t *app_jpeg_show_hw(const char *filename, lv_obj_t *parent);

#ifdef __cplusplus
}
#endif

#endif /* __APP_JPEG_H__ */
