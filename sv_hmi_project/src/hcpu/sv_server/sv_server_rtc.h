/**
 * @file sv_server_rtc.h
 * @brief RTC服务层接口定义
 * @date 2026-09-02
 * @note 采用"查询-响应"模型: App 按需调用 get_datetime 直接读取当前时间
 * @note 不提供队列/轮询: RTC 为单次寄存器读, 瞬时完成, 队列只会提供过期数据
 *       需要周期性刷新显示(如 UI 时钟)时, 由 App 层用定时器周期性调用本层接口
 * @note 内置/外置由 BSP 层配置表决定, 服务层不感知具体通路
 */

#ifndef SV_SERVER_RTC_H
#define SV_SERVER_RTC_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "sever_common_rtc.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */

#define EXTERN_SV_SERVER_RTC extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: Server 层类型 (sv_server_rtc_default_cfg_t) 已下移至 sever_common_rtc.h,
 *     本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化RTC服务层
 * @param[in] cfg 服务层配置指针 (数据来源: 内置/外置), 为 SV_NULL 时使用默认配置
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 内部以 BSP 默认配置表(板级参数)为基础, 用 cfg 中的字段覆盖后
 *       调用 sv_bsp_rtc_init() 完成初始化
 * @note 板级参数(I2C通道/芯片型号等)不在此处配置, 需修改 sv_bsp_rtc.c 的配置表;
 *       外置 I2C 器件地址为独立板级宏 SV_RTC_DEV_ADDR_CFG (见 sv_bsp_common_cfg.h)
 * @note 应在其他 RTC 服务接口之前调用, 仅需调用一次 (幂等)
 */
EXTERN_SV_SERVER_RTC sv_rtc_err_t sv_server_rtc_init(const sv_server_rtc_default_cfg_t *cfg);

/**
 * @brief 反初始化RTC服务层
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 内部会调用 sv_bsp_rtc_deinit() 完成 BSP 层反初始化
 */
EXTERN_SV_SERVER_RTC sv_rtc_err_t sv_server_rtc_deinit(void);

/**
 * @brief 启动RTC走时
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 停止状态下时间不再前进, 但时间值保留, 读写时间仍可用
 * @note 典型用法: 校时时先 stop → set_datetime → start, 避免写入过程中秒进位
 *       (RTC 上电后默认已在走时, 通常无需调用本接口)
 */
EXTERN_SV_SERVER_RTC sv_rtc_err_t sv_server_rtc_start(void);

/**
 * @brief 停止RTC走时
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 停止后时间值保留且不前进, 读取仍返回停止时刻的时间
 */
EXTERN_SV_SERVER_RTC sv_rtc_err_t sv_server_rtc_stop(void);

/**
 * @brief 读取当前RTC数据
 * @param[out] datetime 日期时间结构体指针 (扁平结构, 含时分秒 + 年月日星期)
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 直接读取硬件当前值, 不经过任何缓存/队列, 结果即为调用时刻的时间
 */
EXTERN_SV_SERVER_RTC sv_rtc_err_t sv_server_rtc_read_data(sv_rtc_datetime_t *datetime);

/**
 * @brief 写入当前RTC数据
 * @param[in] datetime 日期时间结构体指针 (扁平结构, 含时分秒 + 年月日星期)
 * @return SV_RTC_OK:成功, 其他:失败
 */
EXTERN_SV_SERVER_RTC sv_rtc_err_t sv_server_rtc_write_data(const sv_rtc_datetime_t *datetime);

/**
 * @brief 获取RTC服务默认配置
 * @return 默认配置指针
 * @note 内容来自 BSP 层配置表 (小时制 / 内置外置来源)
 * @warning 返回指向模块内部 static 变量的指针, 多调用者并发访问时
 *          后一次调用会覆盖前一次数据; 单线程环境可安全使用
 */
EXTERN_SV_SERVER_RTC const sv_server_rtc_default_cfg_t *
    sv_server_rtc_get_default_cfg(void);

#ifdef __cplusplus
}
#endif

#endif /* SV_SERVER_RTC_H */
