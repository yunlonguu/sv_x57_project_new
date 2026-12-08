/**
 * @file common_rtc.h
 * @brief RTC(实时时钟) 通用层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 * @note 本文件定义 RTC 模块跨平台通用类型, 不含任何硬件相关字段
 * @note 内置 RTC 与外置 RTC 共用本文件的类型定义
 */

#ifndef COMMON_RTC_H
#define COMMON_RTC_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_COMMON_RTC extern

/** @brief RTC 年份基准 (外置芯片多为2位年, 需补世纪; 内置SDK为1900偏移) */
#define SV_RTC_YEAR_BASE            2000

/** @brief RTC 最小有效年份 (含) */
#define SV_RTC_YEAR_MIN             2000

/** @brief RTC 最大有效年份 (含) */
#define SV_RTC_YEAR_MAX             2099

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief RTC模块错误码 (范围: -140 ~ -149)
 * @note 状态类函数统一返回本枚举, 调用方用 != SV_RTC_OK 判断
 */
typedef enum {
    SV_RTC_OK                     = 0,       /* 操作成功                 */
    SV_RTC_ERROR                  = -100,    /* 通用错误                 */
    SV_RTC_ERROR_TIMEOUT          = -101,    /* 超时错误                 */
    SV_RTC_ERROR_PARAM            = -102,    /* 参数错误                 */
    SV_RTC_ERROR_NOT_INIT         = -103,    /* 未初始化                 */
    SV_RTC_ERROR_NOT_SUPPORTED    = -104,    /* 不支持的设备/操作        */
    SV_RTC_ERROR_BUSY             = -105,    /* 设备忙                   */
    SV_RTC_ERROR_NO_DEVICE        = -106,    /* 外置芯片未应答           */
    SV_RTC_ERROR_NOT_IMPL         = -107,    /* 功能未实现(桩函数返回)   */
    SV_RTC_ERROR_TIME_INVALID     = -108,    /* 时间/日期参数非法        */
    SV_RTC_ERROR_CONFIG_INVALID   = -109     /* 配置无效(型号不支持)     */
} sv_rtc_err_t;

/**
 * @brief RTC 来源枚举 (内置 / 外置)
 * @note 切换内置外置只需修改 BSP 配置表中的 source 字段
 */
typedef enum {
    SV_RTC_SOURCE_INTERNAL        = 0,       /* 内置 RTC (MCU片内)       */
    SV_RTC_SOURCE_EXTERNAL        = 1        /* 外置 RTC (I2C/SPI芯片)    */
} sv_rtc_source_t;

/**
 * @brief RTC 通信总线枚举 (外置 RTC 有效)
 */
typedef enum {
    SV_RTC_COMM_I2C               = 0,       /* I2C 通信                 */
    SV_RTC_COMM_SPI               = 1,       /* SPI 通信                 */
    SV_RTC_COMM_NONE              = 2        /* 无通信(内置RTC)          */
} sv_rtc_comm_t;

/**
 * @brief 外置 RTC 芯片型号枚举
 * @note 芯片型号待定, 后续确定后在此扩展; 库内按本枚举分发具体实现
 */
typedef enum {
    SV_RTC_CHIP_NONE              = 0,       /* 无外置芯片 (内置RTC)     */
    SV_RTC_CHIP_PCF8563           = 1,       /* PCF8563  (I2C, 带闹钟)   */
    SV_RTC_CHIP_DS3231            = 2,       /* DS3231   (I2C, 带温补)   */
    SV_RTC_CHIP_DS1307            = 3,       /* DS1307   (I2C, 带RAM)    */
    SV_RTC_CHIP_MAX
} sv_rtc_chip_type_t;

/**
 * @brief RTC 小时制枚举
 */
typedef enum {
    SV_RTC_HOUR_FORMAT_24         = 0,       /* 24小时制                 */
    SV_RTC_HOUR_FORMAT_12         = 1        /* 12小时制                 */
} sv_rtc_hour_format_t;

/**
 * @brief RTC 星期枚举
 */
typedef enum {
    SV_RTC_WEEKDAY_MONDAY         = 1,       /* 星期一                   */
    SV_RTC_WEEKDAY_TUESDAY        = 2,       /* 星期二                   */
    SV_RTC_WEEKDAY_WEDNESDAY      = 3,       /* 星期三                   */
    SV_RTC_WEEKDAY_THURSDAY       = 4,       /* 星期四                   */
    SV_RTC_WEEKDAY_FRIDAY         = 5,       /* 星期五                   */
    SV_RTC_WEEKDAY_SATURDAY       = 6,       /* 星期六                   */
    SV_RTC_WEEKDAY_SUNDAY         = 7        /* 星期日                   */
} sv_rtc_weekday_t;

/**
 * @brief RTC 日期时间结构体 (扁平结构, 时间 + 日期)
 * @note 所有对外读写接口统一使用本结构体, 各层读/写函数均只保留一个
 * @note 小时制统一为 24 小时制: hours 恒 0~23;
 *       12 小时制显示与 AM/PM(上午/下午)属于展示层(HMI/App)的职责,
 *       RTC 各层不感知、不存储、不做换算
 * @note year 使用完整年份(如 2026), 底层负责与芯片的2位年/世纪位换算
 * @note 硬件上时分秒与年月日是分离寄存器, 底层实现必须一次性突发读写
 *       全部时间寄存器以保证跨秒/跨天一致性, 该细节由各层实现内部封装
 */
typedef struct {
    sv_uint8_t              hours;           /* 小时 (0~23)              */
    sv_uint8_t              minutes;         /* 分钟 (0~59)              */
    sv_uint8_t              seconds;         /* 秒   (0~59)              */
    sv_uint16_t             year;            /* 年 (完整年, 如 2026)     */
    sv_uint8_t              month;           /* 月 (1~12)                */
    sv_uint8_t              day;             /* 日 (1~31)                */
    sv_rtc_weekday_t        weekday;         /* 星期 (1~7)               */
} sv_rtc_datetime_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* COMMON_RTC_H */
