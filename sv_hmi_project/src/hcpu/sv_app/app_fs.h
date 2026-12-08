#ifndef __APP_FS_H__
#define __APP_FS_H__

#include <stdint.h>
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 图片缓存区域枚举 (app 层自定义, 与底层 SDK image_cache_t 解耦)
 *   - APP_CACHE_REGION_SRAM  片上 SRAM
 *   - APP_CACHE_REGION_PSRAM 片外 PSRAM
 */
typedef enum {
    APP_CACHE_REGION_SRAM  = 0,  /**< 片上 SRAM */
    APP_CACHE_REGION_PSRAM = 1,  /**< 片外 PSRAM */
} app_cache_region_t;

/**
 * @brief 挂载片上 flash 文件系统 (elm/FAT) 到根目录 "/"
 *   - 受 SV_MODULE_FS_ENABLE 控制
 *   - 需构建系统根据分区表 (FS_REGION tag) 生成 FS_REGION_START_ADDR / FS_REGION_SIZE
 *   - mount 失败会自动 mkfs 后重试一次
 *   - 必须在 sv_ui_init() 之前同步调用 (见 sv_user_app.c 的 sv_app_init)
 */
void app_fs_init(void);

/* 将一个 LVGL .bin/.ezip 图片从文件系统加载到指定缓存区域。
 * @param path        文件系统路径 (相对 "/")
 * @param cache_region 目标缓存区域, 取值 app_cache_region_t:
 *                      - APP_CACHE_REGION_SRAM  片上 SRAM
 *                      - APP_CACHE_REGION_PSRAM 片外 PSRAM
 */
lv_img_dsc_t *app_fs_img_load(const char *path, app_cache_region_t cache_region);

#ifndef APP_FS_IMG_MAX_W
#define APP_FS_IMG_MAX_W  2048
#endif
#ifndef APP_FS_IMG_MAX_H
#define APP_FS_IMG_MAX_H  2048
#endif

#ifdef __cplusplus
}
#endif

#endif /* __APP_FS_H__ */
