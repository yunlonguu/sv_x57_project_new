/**
 * @file hal_rtc.h
 * @brief RTC硬件抽象层接口声明 (SF32LB58X 内置RTC)
 * @date 2026-09-02
 * @note 本文件为**内置 RTC** 的 HAL 接口
 * @note 外置 RTC 不走本层, 走 sv_lib 第三方库 (sv_lib_rtc_ext),
 *       该库内部注册 hal_i2c_* / hal_spi_* 函数指针
 */

#ifndef HAL_RTC_H
#define HAL_RTC_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "hal_common_rtc.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */

#define EXTERN_SV_HAL_RTC extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: HAL 层类型 (sv_hal_rtc_config_t) 已上移至 hal_common_rtc.h,
 *     本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化内置RTC
 * @param[in] cfg RTC配置参数指针
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 流程: 使能时钟 → 初始化RTC外设 → 配置小时制与分频参数
 * @note 分频参数由本层内部提供, 入参只需指定小时制
 * @note 前置条件: 板级需开启 BSP_USING_RTC (当前 rtconfig.h 未定义)
 */
EXTERN_SV_HAL_RTC sv_rtc_err_t hal_rtc_init(const sv_hal_rtc_config_t *cfg);

/**
 * @brief 反初始化内置RTC
 * @return SV_RTC_OK:成功, 其他:失败
 */
EXTERN_SV_HAL_RTC sv_rtc_err_t hal_rtc_deinit(void);

/**
 * @brief 启动内置RTC计数 (恢复走时)
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 停止状态下时间不再前进, 但时间值保留, 读写寄存器仍可用
 * @note 典型用法: 校时时先 stop 停止走时 → set_datetime 写入 → start 恢复,
 *       避免写入过程中秒进位导致的时间偏差
 */
EXTERN_SV_HAL_RTC sv_rtc_err_t hal_rtc_start(void);

/**
 * @brief 停止内置RTC计数 (暂停走时)
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 停止后时间值保留且不前进, 读取仍返回停止时刻的时间
 * @note 停止状态下允许读写时间寄存器, 以便安全校时
 */
EXTERN_SV_HAL_RTC sv_rtc_err_t hal_rtc_stop(void);

/**
 * @brief 读取RTC数据
 * @param[out] datetime 日期时间结构体指针 (扁平结构, 含时分秒 + 年月日星期)
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 必须一次性突发读取全部时间寄存器后再拆分填充,
 *       避免分次读导致跨秒/跨天数据不一致
 */
EXTERN_SV_HAL_RTC sv_rtc_err_t hal_rtc_read_data(sv_rtc_datetime_t *datetime);

/**
 * @brief 写入RTC数据
 * @param[in] datetime 日期时间结构体指针 (扁平结构, 含时分秒 + 年月日星期)
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 入参会做范围校验 (时 0~23 / 分秒 0~59 / 月 1~12 / 日 1~31 / 年 2000~2099)
 * @note 年份用完整年(如2026), 底层负责与SDK的1900偏移换算
 * @note 建议先写 date 再写 time, 一次性突发写入以保证一致性
 */
EXTERN_SV_HAL_RTC sv_rtc_err_t hal_rtc_write_data(const sv_rtc_datetime_t *datetime);

#ifdef __cplusplus
}
#endif

#endif /* HAL_RTC_H */
