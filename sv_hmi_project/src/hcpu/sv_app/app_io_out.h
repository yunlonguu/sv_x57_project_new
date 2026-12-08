/**
 * @file app_io_out.h
 * @brief IO 输出应用层 — 接口声明
 * @date 2026-11-19
 *
 * @note 调用链: App → Server → BSP → HAL, App 层禁止直接调用 BSP 层
 */

#ifndef APP_IO_OUT_H
#define APP_IO_OUT_H

#include "common_typedefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EXTERN_APP_IO_OUT extern

/* ======================================================================
 * IO输出 (io_out)
 * ====================================================================== */

/**
 * @brief IO输出应用初始化
 * @return 0:成功, <0:失败
 *
 * @details 配置系统电源控制脚(通道8~11: PWR_CTR/VCC_3V3_EN/VCC_1V2_EN/USB_PWR_EN)
 *          与 LCD 控制脚(通道1~2: STBYB/BL_EN): 推挽输出, 无上下拉, 初始高电平
 */
EXTERN_APP_IO_OUT sv_int8_t app_io_out_init(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_IO_OUT_H */
