/**
 * @file sv_lib_rtc_ext.h
 * @brief 外置RTC芯片驱动接口声明 (独立Lib, 注册 HAL ops, 处理芯片协议)
 * @date 2026-09-02
 * @note 独立库: 外置 RTC 不走 hal_rtc, 走本库
 * @note 芯片协议与通信总线解耦:
 *       - 库内部按 comm 类型注册 hal_i2c_* 或 hal_spi_* 函数指针
 *       - 芯片协议 (寄存器地址 / BCD转换 / 世纪位) 在本库处理
 * @note 芯片型号待定, 当前为接口骨架; 确定型号后在库内按 chip_type 分发,
 *       或另建 sv_lib_pcf8563.c 等具体芯片文件
 */

#ifndef SV_LIB_RTC_EXT_H
#define SV_LIB_RTC_EXT_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_rtc.h"
#include "common_i2c.h"
#include "common_spi.h"
#include "hal_i2c.h"
#include "hal_spi.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */

#define EXTERN_SV_LIB_RTC_EXT extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief 外置RTC 初始化配置结构体
 * @note comm 决定使用 i2c_cfg 还是 spi_cfg, 另一组字段被忽略
 */
typedef struct {
    sv_rtc_comm_t           comm;            /* 通信总线 (I2C / SPI)     */
    sv_rtc_chip_type_t      chip_type;       /* 外置芯片型号             */
    sv_hal_i2c_config_t     i2c_cfg;         /* I2C 配置 (comm==I2C)     */
    sv_hal_spi_config_t     spi_cfg;         /* SPI 配置 (comm==SPI)     */
    sv_rtc_hour_format_t    hour_format;     /* 小时制 (12 / 24)         */
    sv_uint8_t              dev_addr;        /* 7位从机地址 (SPI时忽略)  */
} sv_lib_rtc_ext_config_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化外置RTC芯片
 * @param[in] config 外置RTC配置参数指针
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 内部按 config->comm 注册 hal_i2c_* 或 hal_spi_* 函数指针,
 *       注册后立即通过函数指针调用 init 完成总线初始化
 * @note 幂等: 已初始化重复调用直接返回 SV_RTC_OK
 */
EXTERN_SV_LIB_RTC_EXT sv_rtc_err_t sv_lib_rtc_ext_init(const sv_lib_rtc_ext_config_t *config);

/**
 * @brief 反初始化外置RTC芯片
 * @return SV_RTC_OK:成功, 其他:失败
 */
EXTERN_SV_LIB_RTC_EXT sv_rtc_err_t sv_lib_rtc_ext_deinit(void);

/**
 * @brief 启动外置RTC计数 (恢复走时)
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 多数外置芯片控制寄存器有 STOP 位, 置 0 恢复走时
 * @note 典型用法: 校时时先 stop → set_datetime → start, 避免写入过程中秒进位
 */
EXTERN_SV_LIB_RTC_EXT sv_rtc_err_t sv_lib_rtc_ext_start(void);

/**
 * @brief 停止外置RTC计数 (暂停走时)
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 多数外置芯片控制寄存器有 STOP 位, 置 1 停止走时
 * @note 停止后时间值保留, 读取仍返回停止时刻的时间
 */
EXTERN_SV_LIB_RTC_EXT sv_rtc_err_t sv_lib_rtc_ext_stop(void);

/**
 * @brief 获取外置RTC日期时间
 * @param[out] datetime 日期时间结构体指针 (扁平结构, 含时分秒 + 年月日星期)
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 外置芯片的时间寄存器通常连续, 必须一次性突发读取全部时间寄存器
 *       后再拆分填充, 避免分次读导致跨秒/跨天数据不一致
 */
EXTERN_SV_LIB_RTC_EXT sv_rtc_err_t sv_lib_rtc_ext_get_datetime(sv_rtc_datetime_t *datetime);

/**
 * @brief 设置外置RTC日期时间
 * @param[in] datetime 日期时间结构体指针 (扁平结构, 含时分秒 + 年月日星期)
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 多数外置芯片年份只有2位 + 世纪位, 底层负责与完整年换算
 * @note 外置芯片的时间寄存器通常连续, 建议一次性突发写入以保证一致性
 */
EXTERN_SV_LIB_RTC_EXT sv_rtc_err_t sv_lib_rtc_ext_set_datetime(const sv_rtc_datetime_t *datetime);

#ifdef __cplusplus
}
#endif

#endif /* SV_LIB_RTC_EXT_H */
