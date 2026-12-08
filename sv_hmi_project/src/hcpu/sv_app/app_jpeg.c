#include "app_jpeg.h"
#include "common_typedefs.h"   /* 用户规范: 打印 log 必须包含 */
#include "common_log.h"
#include <string.h>
#include <dfs_posix.h>

#include "jpeg_dec.h"          /* SiFli 硬件 JPEG Codec API */

/* 初始化 JPEG 解码器。
 * 硬件解码路径:
 *   proj.conf: CONFIG_LVSF_USING_SJPG=y + CONFIG_USING_JPEG_DEC=y
 *   → lvsf_sjpg.c 自动通过 INIT_APP_EXPORT 注册 LVGL 自定义解码器
 *   → lv_img_set_src(img, "xxx.jpg") 自动路由到 jpeg_decode2() 硬件加速
 *
 * 不再注册 tjpgd 软件解码器, 避免与 lvsf_sjpg 冲突。
 */
void app_jpeg_init(void)
{
    SV_LOG_INFO("app_jpeg_init: SiFli hardware JPEG decoder ready");
}

/* 显示 JPEG: 直接把文件名交给 LVGL, 内部由 lvsf_sjpg 硬件解码 + lvsf 文件系统驱动读取。
 * 要求:
 *   1) proj.conf 中 CONFIG_LVSF_USING_SJPG=y, CONFIG_USING_JPEG_DEC=y
 *   2) jpg 文件已位于 LVGL 文件系统可访问的分区 (本项目即 DFS 挂载的 "/" 闪存区)
 *   3) 已调用 app_jpeg_init()
 *
 * 设备端不需要盘符: 与 ezip 例子同样写裸文件名 "test.jpg" 即可 (lvsf 桥接默认驱动)。
 * PC 模拟器才需盘符, 按 lv_conf.h 的 LV_FS_STDIO_LETTER 'A', 写 "A:test.jpg",
 * 且文件放在 LV_FS_STDIO_PATH ("../src/user") 下。
 */
lv_obj_t *app_jpeg_show(const char *filename, lv_obj_t *parent)
{
    if (filename == NULL) {
        SV_LOG_INFO("app_jpeg_show: invalid param");
        return NULL;
    }

    lv_obj_t *scr = (parent != NULL) ? parent : lv_scr_act();

    lv_obj_t *img = lv_img_create(scr);
    if (img == NULL) {
        SV_LOG_INFO("app_jpeg_show: lv_img_create fail");
        return NULL;
    }

    /* 标准 LVGL 接口: 传文件名, lvsf_sjpg 硬件解码器自动解码并显示 */
    lv_img_set_src(img, filename);
    lv_obj_center(img);

    SV_LOG_INFO("app_jpeg_show: show %s", filename);
    return img;
}

/* 硬件解码: 直接调用 jpeg_decode2, 返回解码后的 img_dsc 指针。
 * 适用于需要直接获取解码后像素数据的场景 (如投屏帧处理)。
 *
 * 注意: 返回的 img_dsc 由 rt_malloc 分配, 调用方需自行 rt_free。
 *
 * filename : 文件系统内的 jpg 路径
 * out_dsc  : 输出, 解码后的图像描述符 (数据指针在 out_dsc->data, 大小在 out_dsc->data_size)
 * 返回: 0 成功, 非 0 失败
 */
int app_jpeg_decode_hw(const char *filename, lv_img_dsc_t *out_dsc)
{
    if (filename == NULL || out_dsc == NULL) {
        SV_LOG_INFO("app_jpeg_decode_hw: invalid param");
        return -1;
    }

    memset(out_dsc, 0, sizeof(lv_img_dsc_t));

    /* 1. 读取文件到内存 */
    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        SV_LOG_INFO("app_jpeg_decode_hw: open %s fail", filename);
        return -1;
    }

    int file_size = lseek(fd, 0, SEEK_END);
    if (file_size <= 0) {
        SV_LOG_INFO("app_jpeg_decode_hw: file size error");
        close(fd);
        return -1;
    }
    lseek(fd, 0, SEEK_SET);

    uint8_t *jpeg_data = rt_malloc(file_size);
    if (jpeg_data == NULL) {
        SV_LOG_INFO("app_jpeg_decode_hw: malloc jpeg data fail, size=%d", file_size);
        close(fd);
        return -1;
    }
    int read_len = read(fd, jpeg_data, file_size);
    close(fd);
    if (read_len != file_size) {
        SV_LOG_INFO("app_jpeg_decode_hw: read incomplete");
        rt_free(jpeg_data);
        return -1;
    }

    /* 2. 获取图片尺寸 */
    uint32_t width = 0, height = 0;
    jpeg_decode_init();
    int ret = jpeg_decode_get_dimension(jpeg_data, file_size, &width, &height);
    if (ret != 0 || width == 0 || height == 0) {
        SV_LOG_INFO("app_jpeg_decode_hw: get dim fail, ret=%d, w=%d, h=%d",
                     (int)ret, (int)width, (int)height);
        jpeg_decode_deinit();
        rt_free(jpeg_data);
        return -1;
    }

    /* 3. 分配输出缓冲区 (硬件要求 64 字节对齐) */
#if (24 == LV_COLOR_DEPTH)
    const char *fmt = "ARGB8888";
    uint32_t pixel_size = 4;
    lv_img_cf_t cf = LV_IMG_CF_RGBA8888;
#else
    const char *fmt = "RGB565";
    uint32_t pixel_size = 2;
    lv_img_cf_t cf = LV_IMG_CF_RGB565;
#endif
    uint32_t buf_size = width * height * pixel_size;
    uint8_t *decode_buf = rt_malloc_align(buf_size, 64);

    if (decode_buf == NULL) {
        SV_LOG_INFO("app_jpeg_decode_hw: malloc decode buf fail, size=%d", (int)buf_size);
        jpeg_decode_deinit();
        rt_free(jpeg_data);
        return -1;
    }

    /* 4. 硬件解码 */
    ret = jpeg_decode2(jpeg_data, file_size, fmt, decode_buf, buf_size);
    jpeg_decode_deinit();
    rt_free(jpeg_data);

    if ((uint32_t)ret != file_size) {
        SV_LOG_INFO("app_jpeg_decode_hw: decode fail, ret=%d, expect=%d", (int)ret, file_size);
        rt_free(decode_buf);
        return -1;
    }

    /* 5. 填充输出描述符 */
    out_dsc->header.w    = width;
    out_dsc->header.h    = height;
    out_dsc->header.cf   = cf;
    out_dsc->data        = decode_buf;
    out_dsc->data_size   = buf_size;

    SV_LOG_INFO("app_jpeg_decode_hw: decoded %dx%d, buf=%d bytes",
                 (int)width, (int)height, (int)buf_size);
    return 0;
}

/* 硬件解码 + 创建 LVGL image 对象 (便捷接口)。
 * filename: 文件系统内的 jpg 路径
 * parent  : 父对象, 传 NULL 则挂到当前活动屏幕
 * 返回: 成功返回 image 对象, 失败返回 NULL
 */
lv_obj_t *app_jpeg_show_hw(const char *filename, lv_obj_t *parent)
{
    #if 0
    lv_img_dsc_t img_dsc;
    if (app_jpeg_decode_hw(filename, &img_dsc) != 0) {
        return NULL;
    }

    lv_obj_t *scr = (parent != NULL) ? parent : lv_scr_act();
    lv_obj_t *img = lv_img_create(scr);
    if (img == NULL) {
        SV_LOG_INFO("app_jpeg_show_hw: lv_img_create fail");
        rt_free((void *)img_dsc.data);
        return NULL;
    }

    /* 注意: lv_img_set_src 会内部拷贝 img_dsc, 所以 decode_buf 需要保持有效,
     * 这里使用静态 img_dsc 方式传入, LVGL 会在渲染时引用 data 指针。
     * 调用方需确保在 img 对象生命周期内 data 不被释放。 */
    lv_img_set_src(img, &img_dsc);
    lv_obj_center(img);

    SV_LOG_INFO("app_jpeg_show_hw: show %s", filename);
    return img;
    #endif
}
