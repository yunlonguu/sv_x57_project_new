/**
 * @file sv_bsp_rtc.c
 * @brief BSP层 RTC 实现 (设备配置表 + 内置外置路由)
 * @date 2026-09-02
 * @note 切换内置/外置的两种方式:
 *       1) 编译期: 修改下方 s_rtc_def_cfg 默认配置表的 source 字段
 *       2) 运行期: 调用 sv_bsp_rtc_init(cfg) 传入自定义配置
 *       路由: INTERNAL → hal_rtc_*; EXTERNAL → sv_lib_rtc_ext_* (库内注册 i2c/spi HAL)
 * @note 本文件当前仅提供接口骨架, 路由外的具体硬件操作由 HAL / Lib 层实现 (TODO)
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_log.h"
#include "sv_bsp_rtc.h"
#include "common_typedefs.h"
#include "common_rtc.h"
#include "sv_bsp_common_cfg.h"   /* 引入 SV_RTC_*_CFG 板级配置宏 */

#include <stddef.h>

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/* 以下 RTC 默认配置宏已集中到 sv_bsp_common_cfg.h (SV_RTC_*_CFG) */

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP层RTC配置信息结构体(单实例: 当前生效配置 + 运行状态)
 * @note  RTC 为单实例设备, 无通道概念; 配置在 init 时一次性缓存, 后续接口直接读缓存
 */
typedef struct {
    sv_bsp_rtc_default_cfg_t    cfg;             /* 当前生效配置            */
    sv_bool_t                   initialized;     /* 初始化标记              */
    sv_bool_t                   running;         /* 走时标记 (start/stop)   */
} sv_bsp_rtc_config_info_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief RTC 默认配置表 (设备配置表)
 * @note ╔═══════════════════════════════════════════════════╗
 *       ║ 修改 source 字段即可切换内置 / 外置 RTC              ║
 *       ╚═══════════════════════════════════════════════════╝
 *       - SV_RTC_SOURCE_INTERNAL → 走 hal_rtc_* (内置 HAL)
 *       - SV_RTC_SOURCE_EXTERNAL → 走 sv_lib_rtc_ext_* (第三方库)
 */
static sv_bsp_rtc_default_cfg_t s_rtc_def_cfg = {
    .source      = SV_RTC_DEFAULT_SOURCE_CFG,       /* 默认来源: 内置RTC */
    .comm        = SV_RTC_DEFAULT_COMM_CFG,         /* 默认通信总线: 无(内置) */
    .chip_type   = SV_RTC_DEFAULT_CHIP_TYPE_CFG,    /* 默认外置芯片: 无 */
    /* 内置 RTC 固定 24 小时制 (hour_format 枚举 0 = 24h, rtc_cfg 全零即为 24h):
       12/24 与 AM/PM 由展示层(HMI/App)处理, 故 rtc_cfg 不再由业务配置 */
    /* 外置总线配置: 共用体只能初始化一个成员, 这里预置 I2C 一组
       (默认 comm=NONE 走内置, 切到外置 I2C 时直接生效);
       若板级改用 SPI, 把下面 .i2c 换成 .spi 并按下表填上对应板级宏:
           .spi = {
               .physical_channel = SV_RTC_SPI_PHYSICAL_CHANNEL_CFG,
               .mode             = SV_RTC_SPI_MODE_CFG,
               .bit_order        = SV_RTC_SPI_BIT_ORDER_CFG,
               .role             = SV_RTC_SPI_ROLE_CFG,
               .max_hz           = SV_RTC_SPI_MAX_HZ_CFG,
               .data_width       = SV_RTC_SPI_DATA_WIDTH_CFG,
           }, */
    .bus_cfg     = {
        .i2c = {
            .physical_channel = SV_RTC_I2C_PHYSICAL_CHANNEL_CFG,  /* 外置RTC I2C 物理通道: I2C1 */
            .speed_mode       = SV_RTC_I2C_SPEED_CFG,            /* I2C 速率: 标准模式 */
            .addressing       = SV_RTC_I2C_ADDR_MODE_CFG,        /* I2C 寻址: 7位地址 */
            .timeout_ms       = SV_RTC_I2C_TIMEOUT_MS_CFG        /* I2C 超时(ms): 100 */
        },
    },
    /* 注: 外置 RTC 器件地址不随本结构体配置, 走 I2C 时由 build_ext_cfg
       直取板级宏 SV_RTC_DEV_ADDR_CFG (与 NVM 取 SV_NVM_DEFAULT_DEV_ADDR_CFG 同款) */
};

/** @brief RTC 配置信息实例 */
static sv_bsp_rtc_config_info_t s_rtc_config_info = {
    .initialized = SV_FALSE,
    .running     = SV_FALSE
};

/* ======================================================================
 * 全局函数声明 (Global Function Declarations)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/**
 * @brief 校验BSP层是否已初始化
 * @return SV_RTC_OK:已初始化, SV_RTC_ERROR_NOT_INIT:未初始化
 */
static sv_rtc_err_t sv_bsp_rtc_check_ready(void);

/**
 * @brief 组装外置 RTC 库配置
 * @param[in]  cfg      当前生效的BSP配置
 * @param[out] ext_cfg  待填充的外置库配置 (调用方需先清零)
 * @note 外置库配置仍为并列字段, 按 comm 只填生效的那一组总线;
 *       未生效的一组保持调用方清零值;
 *       I2C 器件地址不随 BSP 配置结构体下发, 此处直取板级宏 SV_RTC_DEV_ADDR_CFG
 */
static void sv_bsp_rtc_build_ext_cfg(const sv_bsp_rtc_default_cfg_t *cfg,
                                     sv_lib_rtc_ext_config_t *ext_cfg);

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 获取 RTC 默认配置表
 * @warning 返回指向模块内部 static 变量的指针, 多调用者并发访问时
 *          后一次调用会覆盖前一次数据; 单线程环境可安全使用
 */
const sv_bsp_rtc_default_cfg_t *sv_bsp_rtc_get_default_cfg(void)
{
    return &s_rtc_def_cfg;
}

/**
 * @brief BSP层RTC初始化 (按配置表项的 source 字段路由)
 */
sv_rtc_err_t sv_bsp_rtc_init(const sv_bsp_rtc_default_cfg_t *cfg)
{
    sv_rtc_err_t err;

    /* 已初始化则直接返回成功 (幂等) */
    if (s_rtc_config_info.initialized == SV_TRUE) {
        return SV_RTC_OK;
    }

    /* 入参为空时使用内部默认配置表 */
    if (cfg != SV_NULL) {
        s_rtc_config_info.cfg = *cfg;             /* 拷贝到模块内部保存 */
    } else {
        s_rtc_config_info.cfg = s_rtc_def_cfg;
    }

    if (s_rtc_config_info.cfg.source == SV_RTC_SOURCE_INTERNAL) {
        /* 内置: 直接走 HAL 层 (rtc_cfg 全零 = 固定 24 小时制, 不再由业务下发) */
        err = hal_rtc_init(&s_rtc_config_info.cfg.rtc_cfg);
        if (err != SV_RTC_OK) {
            SV_LOG_INFO("[BSP RTC] sv_bsp_rtc_init: hal_rtc_init failed (%d)", err);
            return err;
        }
    } else {
        sv_lib_rtc_ext_config_t ext_cfg = { 0 };   /* 清零: 非生效总线字段保持0 */

        /* 外置: 走第三方库, 库内注册 hal_i2c_* / hal_spi_* 函数指针 */
        sv_bsp_rtc_build_ext_cfg(&s_rtc_config_info.cfg, &ext_cfg);

        err = sv_lib_rtc_ext_init(&ext_cfg);
        if (err != SV_RTC_OK) {
            SV_LOG_INFO("[BSP RTC] sv_bsp_rtc_init: sv_lib_rtc_ext_init failed (%d)", err);
            return err;
        }
    }

    s_rtc_config_info.initialized = SV_TRUE;
    s_rtc_config_info.running     = SV_TRUE;        /* 初始化成功后自动开始走时 */

    SV_LOG_INFO("[BSP RTC] sv_bsp_rtc_init: OK (source: %d)",
                s_rtc_config_info.cfg.source);

    return SV_RTC_OK;
}

/**
 * @brief BSP层RTC反初始化 (按 source 字段路由)
 */
sv_rtc_err_t sv_bsp_rtc_deinit(void)
{
    sv_rtc_err_t err;

    /* 未初始化则直接返回成功 (幂等) */
    if (s_rtc_config_info.initialized != SV_TRUE) {
        return SV_RTC_OK;
    }

    if (s_rtc_config_info.cfg.source == SV_RTC_SOURCE_INTERNAL) {
        err = hal_rtc_deinit();
    } else {
        err = sv_lib_rtc_ext_deinit();
    }

    if (err != SV_RTC_OK) {
        SV_LOG_INFO("[BSP RTC] sv_bsp_rtc_deinit: failed (%d)", err);
        return err;
    }

    s_rtc_config_info.initialized = SV_FALSE;
    s_rtc_config_info.running     = SV_FALSE;

    return SV_RTC_OK;
}

/**
 * @brief 启动RTC计数 (内部自动路由)
 */
sv_rtc_err_t sv_bsp_rtc_start(void)
{
    sv_rtc_err_t err;

    err = sv_bsp_rtc_check_ready();
    if (err != SV_RTC_OK) {
        return err;
    }

    if (s_rtc_config_info.cfg.source == SV_RTC_SOURCE_INTERNAL) {
        err = hal_rtc_start();
    } else {
        err = sv_lib_rtc_ext_start();
    }

    if (err != SV_RTC_OK) {
        SV_LOG_INFO("[BSP RTC] sv_bsp_rtc_start: failed (%d)", err);
        return err;
    }

    s_rtc_config_info.running = SV_TRUE;

    return SV_RTC_OK;
}

/**
 * @brief 停止RTC计数 (内部自动路由)
 */
sv_rtc_err_t sv_bsp_rtc_stop(void)
{
    sv_rtc_err_t err;

    err = sv_bsp_rtc_check_ready();
    if (err != SV_RTC_OK) {
        return err;
    }

    if (s_rtc_config_info.cfg.source == SV_RTC_SOURCE_INTERNAL) {
        err = hal_rtc_stop();
    } else {
        err = sv_lib_rtc_ext_stop();
    }

    if (err != SV_RTC_OK) {
        SV_LOG_INFO("[BSP RTC] sv_bsp_rtc_stop: failed (%d)", err);
        return err;
    }

    s_rtc_config_info.running = SV_FALSE;

    return SV_RTC_OK;
}

/**
 * @brief 读取RTC数据 (内部自动路由)
 */
sv_rtc_err_t sv_bsp_rtc_read_data(sv_rtc_datetime_t *datetime)
{
    sv_rtc_err_t err;

    if (datetime == SV_NULL) {
        SV_LOG_INFO("[BSP RTC] sv_bsp_rtc_read_data: datetime is NULL");
        return SV_RTC_ERROR_PARAM;
    }

    err = sv_bsp_rtc_check_ready();
    if (err != SV_RTC_OK) {
        return err;
    }

    if (s_rtc_config_info.cfg.source == SV_RTC_SOURCE_INTERNAL) {
        err = hal_rtc_read_data(datetime);
    } else {
        err = sv_lib_rtc_ext_get_datetime(datetime);
    }

    return err;
}

/**
 * @brief 写入RTC数据 (内部自动路由)
 */
sv_rtc_err_t sv_bsp_rtc_write_data(const sv_rtc_datetime_t *datetime)
{
    sv_rtc_err_t err;

    if (datetime == SV_NULL) {
        SV_LOG_INFO("[BSP RTC] sv_bsp_rtc_write_data: datetime is NULL");
        return SV_RTC_ERROR_PARAM;
    }

    err = sv_bsp_rtc_check_ready();
    if (err != SV_RTC_OK) {
        return err;
    }

    if (s_rtc_config_info.cfg.source == SV_RTC_SOURCE_INTERNAL) {
        err = hal_rtc_write_data(datetime);
    } else {
        err = sv_lib_rtc_ext_set_datetime(datetime);
    }

    return err;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief 校验BSP层是否已初始化
 */
static sv_rtc_err_t sv_bsp_rtc_check_ready(void)
{
    if (s_rtc_config_info.initialized != SV_TRUE) {
        SV_LOG_INFO("[BSP RTC] not initialized");
        return SV_RTC_ERROR_NOT_INIT;
    }

    return SV_RTC_OK;
}

/**
 * @brief 组装外置 RTC 库配置
 */
static void sv_bsp_rtc_build_ext_cfg(const sv_bsp_rtc_default_cfg_t *cfg,
                                     sv_lib_rtc_ext_config_t *ext_cfg)
{
    ext_cfg->comm        = cfg->comm;
    ext_cfg->chip_type   = cfg->chip_type;
    /* hour_format 不拷: ext_cfg 已清零(0 = 24 小时制), 项目固定 24h */

    /* 按 comm 只填生效的那一组总线(共用体两成员互斥, 全拷会把未生效成员的0值带过去);
       I2C 器件地址不随配置结构体下发, 直取板级宏 */
    if (cfg->comm == SV_RTC_COMM_I2C) {
        ext_cfg->i2c_cfg  = cfg->bus_cfg.i2c;
        ext_cfg->dev_addr = (sv_uint8_t)SV_RTC_DEV_ADDR_CFG;   /* 外置RTC 7位从机地址: 0x51 */
    } else if (cfg->comm == SV_RTC_COMM_SPI) {
        ext_cfg->spi_cfg = cfg->bus_cfg.spi;
    }
}
