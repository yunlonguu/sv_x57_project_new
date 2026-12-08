#include "app_fs.h"
#include "app_mem.h"
#include "common_typedefs.h"   /* 用户规范: 打印 log 必须包含 */
#include "common_log.h"
#include <stdio.h>   /* FILE / fopen / fread / fseek / ftell / fclose (DFS 会重定向到文件系统) */

#include "drv_flash.h"          /* register_mtd_device / register_mtd_dhara_device */
#include "dfs_fs.h"             /* dfs_mount / dfs_mkfs */
#include "dfs_posix.h"          /* FILE / fopen / fread / fseek / ftell */

#ifndef FS_ROOT
#define FS_ROOT "root"
#endif

/* 构建期保护: 缺失这些宏说明分区表未配 fs 分区 (需带 FS_REGION tag) */
#if !defined(RT_USING_DFS) || !defined(FS_REGION_START_ADDR) || !defined(FS_REGION_SIZE)
#error "app_fs: require RT_USING_DFS and FS_REGION_START_ADDR/SIZE (from partition table)"
#endif

#ifdef RT_USING_MTD_DHARA
#ifndef FS_REGION_OFFSET
#error "app_fs: RT_USING_MTD_DHARA requires FS_REGION_OFFSET"
#endif
#ifndef FS_ROOT_NAND
#define FS_ROOT_NAND "root_n"
#endif
#endif

lv_img_dsc_t *app_fs_img_load(const char *path, app_cache_region_t cache_region)
{
    /* app 层枚举 -> 底层 SDK image_cache_t (解耦, 不对外暴露库枚举值) */
    image_cache_t sdk_cache_type;
    switch (cache_region) {
        case APP_CACHE_REGION_SRAM:
            sdk_cache_type = IMAGE_CACHE_SRAM;
            break;
        case APP_CACHE_REGION_PSRAM:
        default:
            sdk_cache_type = IMAGE_CACHE_PSRAM;
            break;
    }

    if (path == NULL) {
        SV_LOG_INFO("app_fs_img_load: invalid path");
        return NULL;
    }

    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        SV_LOG_INFO("app_fs_img_load: open fail %s", path);
        return NULL;
    }

    lv_img_header_t hdr;
    if (fread(&hdr, sizeof(lv_img_header_t), 1, fp) != 1) {
        SV_LOG_INFO("app_fs_img_load: read header fail %s", path);
        fclose(fp);
        return NULL;
    }

    if ((hdr.always_zero != 0) ||
        ((hdr.cf != LV_IMG_CF_TRUE_COLOR) &&
         (hdr.cf != LV_IMG_CF_TRUE_COLOR_ALPHA) &&
         (hdr.cf != LV_IMG_CF_RAW) &&
         (hdr.cf != LV_IMG_CF_RAW_ALPHA)) ||
        (hdr.w == 0) || (hdr.w > APP_FS_IMG_MAX_W) ||
        (hdr.h == 0) || (hdr.h > APP_FS_IMG_MAX_H)) {
        SV_LOG_INFO("app_fs_img_load: invalid header cf=%u w=%u h=%u",
                    (unsigned)hdr.cf, (unsigned)hdr.w, (unsigned)hdr.h);
        fclose(fp);
        return NULL;
    }

    if (fseek(fp, 0, SEEK_END) != 0) {
        SV_LOG_INFO("app_fs_img_load: seek end fail %s", path);
        fclose(fp);
        return NULL;
    }
    long file_size = ftell(fp);
    if (file_size <= (long)sizeof(lv_img_header_t)) {
        SV_LOG_INFO("app_fs_img_load: file too small %s (%ld)", path, file_size);
        fclose(fp);
        return NULL;
    }
    if (fseek(fp, (long)sizeof(lv_img_header_t), SEEK_SET) != 0) {
        SV_LOG_INFO("app_fs_img_load: seek data fail %s", path);
        fclose(fp);
        return NULL;
    }

    uint32_t data_size = (uint32_t)file_size - (uint32_t)sizeof(lv_img_header_t);
    lv_img_dsc_t *dsc = app_cache_img_alloc(hdr.w, hdr.h, hdr.cf,
                                             data_size, sdk_cache_type);
    if (dsc == NULL) {
        SV_LOG_INFO("app_fs_img_load: alloc fail size=%u", (unsigned)data_size);
        fclose(fp);
        return NULL;
    }

    if (fread((void *)dsc->data, 1, data_size, fp) != data_size) {
        SV_LOG_INFO("app_fs_img_load: read data fail %s", path);
        app_cache_img_free(dsc);
        fclose(fp);
        return NULL;
    }
    fclose(fp);

    SV_LOG_INFO("app_fs_img_load: ok %s cf=%u w=%u h=%u data_size=%u",
                path, (unsigned)hdr.cf, (unsigned)hdr.w, (unsigned)hdr.h, (unsigned)data_size);
    return dsc;
}

/* 初始化文件系统: 把 NOR Flash 上的 FS 分区注册为 MTD 块设备, 并以 Elm FAT 格式挂载到根目录 "/"。
 *
 * 挂载链路 (从代码到物理 Flash):
 *   app_fs_init
 *     └─ register_mtd_device(0x18588000, 6MB, "root")   物理地址区间注册为 MTD 块设备, 名 "root"
 *     └─ dfs_mount("root", "/", "elm", ...)             MTD 设备 "root" 以 Elm FAT 文件系统挂载到根目录 "/"
 *          ↓
 *   fopen("main_bg.bin") / open("/main_bg.bin")         DFS 工作目录默认 "/", 文件落在 Flash FS 分区
 *          ↓
 *   DFS → Elm FAT(f_open) → FatFs → MTD NOR → SiFli Flash 物理地址 0x18588000 起的 6MB 区域
 *
 * 注: 物理地址/大小来自分区表 FS_REGION 标签 (sv_board_58x: 0x18588000, 6MB)。
 *     与 Example 的 POSIX 驱动 LV_FS_POSIX_PATH="/" 指向的是同一块 Flash。
 */
void app_fs_init(void)
{
    /* NOR 平台: 0x18588000 起的 6MB 物理区间直接注册为名为 "root" 的 MTD 块设备 */
    register_mtd_device(FS_REGION_START_ADDR, FS_REGION_SIZE, FS_ROOT);

    /* 把 "root" 设备以 Elm FAT 格式挂载到根目录 "/" — 之后 fopen("xxx") 即等价于打开 "/xxx" */
    if (dfs_mount(FS_ROOT, "/", "elm", 0, 0) == 0)
    {
        SV_LOG_INFO("app_fs: mount flash fs to / success");
    }
    else
    {
        /* 首次上电分区未格式化, 自动 mkfs 后重试一次 */
        SV_LOG_INFO("app_fs: mount fail, try mkfs elm");
        if (dfs_mkfs("elm", FS_ROOT) == 0)
        {
            if (dfs_mount(FS_ROOT, "/", "elm", 0, 0) == 0)
                SV_LOG_INFO("app_fs: mount after mkfs success");
            else
                SV_LOG_INFO("app_fs: mount after mkfs fail");
        }
        else
        {
            SV_LOG_INFO("app_fs: mkfs elm fail");
        }
    }
}
