/**
 * @file sv_server_io_out.h
 * @brief 数字输出服务层接口定义
 * @date 2026-01-14
 */

#ifndef SV_SERVER_IO_OUT_H
#define SV_SERVER_IO_OUT_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */

#include "sv_os.h"
#include "common_typedefs.h"
#include "sever_common_io_out.h"
#include "sv_bsp_io_out.h"
#include "common_io_in.h"   /* sv_io_in_err_t: Server IO 接口统一返回码 */

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */

#define EXTERN_SV_SERVER_IO_OUT extern

/** @brief 数字输出引脚最大数量（复用BSP层定义） */
#define SERVER_IO_OUT_PIN_MAX  SV_BSP_IO_OUT_CHANNEL_MAX

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: Server 层类型 (sv_server_io_out_default_cfg_t) 已下移至
 *     sever_common_io_out.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化数字输出服务 (级联初始化 BSP 层)
 * @retval SV_IO_IN_OK:成功, 其他:失败
 */
EXTERN_SV_SERVER_IO_OUT sv_io_in_err_t sv_server_io_out_init(void);

/**
 * @brief 配置数字输出引脚
 * @param cfg 引脚配置参数指针
 * @retval SV_IO_IN_OK:成功, 其他:失败
 */
EXTERN_SV_SERVER_IO_OUT sv_io_in_err_t sv_server_io_out_channel_init(sv_server_io_out_default_cfg_t *cfg);

/**
 * @brief 获取IO输出板载默认配置
 * @param channel IO输出逻辑通道号
 * @return 默认配置指针, NULL表示通道号无效
 * @note 通用配置参数取自BSP板级默认值; 返回指向内部static缓冲区的指针, 非线程安全,
 *       调用者应在下次调用前完成数据拷贝
 */
EXTERN_SV_SERVER_IO_OUT const sv_server_io_out_default_cfg_t *
    sv_server_io_out_get_default_cfg(sv_uint8_t channel);

/**
 * @brief 启动数字输出服务
 * @retval SV_IO_IN_OK:成功, 其他:失败
 */
EXTERN_SV_SERVER_IO_OUT sv_io_in_err_t sv_server_io_out_start(void);

/**
 * @brief 停止数字输出服务
 * @retval SV_IO_IN_OK:成功, 其他:失败
 */
EXTERN_SV_SERVER_IO_OUT sv_io_in_err_t sv_server_io_out_stop(void);

/**
 * @brief 设置IO输出引脚电平
 * @param number IO序号
 * @param level  目标电平
 * @retval SV_IO_IN_OK:成功, 其他:失败
 */
EXTERN_SV_SERVER_IO_OUT sv_io_in_err_t sv_server_io_out_write_level(sv_uint32_t number, sv_gpio_level_t level);

/**
 * @brief 翻转IO输出引脚电平
 * @param number IO序号
 * @retval SV_IO_IN_OK:成功, 其他:失败
 */
EXTERN_SV_SERVER_IO_OUT sv_io_in_err_t sv_server_io_out_toggle_level(sv_uint32_t number);

/**
 * @brief 读取IO输出引脚电平
 * @param number IO序号
 * @param level  输出电平(出参)
 * @retval SV_IO_IN_OK:成功, 其他:失败
 */
EXTERN_SV_SERVER_IO_OUT sv_io_in_err_t sv_server_io_out_read_level(sv_uint32_t number, sv_gpio_level_t *level);

#ifdef __cplusplus
}
#endif

#endif /* SV_SERVER_IO_OUT_H */