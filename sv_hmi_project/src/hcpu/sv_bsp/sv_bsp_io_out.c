/**
 * @file sv_bsp_io_out.c
 * @brief IO输出BSP层驱动实现
 * @date 2025-03-20
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_log.h"
#include <string.h>
#include "hal_gpio.h"
#include "sv_bsp_common_cfg.h"   /* 引入 SV_IO_OUT_PIN0_*_CFG 板级默认配置宏 */
#include "sv_bsp_io_out.h"
#include "sv_bsp_io_out_cfg.h"

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief IO输出板载默认配置表项个数 */
#define IO_OUT_DEFAULT_CFG_COUNT  (sizeof(s_bsp_io_out_default_cfg) / sizeof(s_bsp_io_out_default_cfg[0]))

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP层IO输出通道配置信息结构体(配置后缓存, 避免后续接口反复查表)
 */
typedef struct {
    sv_bool_t       is_used;      /* 通道是否已配置 */
    sv_uint32_t     logical_ch;   /* 逻辑通道号 */
    sv_uint32_t     physical_pin; /* 物理GPIO引脚号(取自板级映射表) */
    sv_gpio_pull_t  gpio_pull;    /* 上下拉配置 */
    sv_gpio_level_t gpio_level;   /* 当前输出电平状态 */
} sv_bsp_io_out_config_info_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */
/**
 * @brief IO输出模块初始化标志
 */
static sv_bool_t s_io_out_initialized = SV_FALSE;

/** @brief IO输出通道配置信息缓存(下标=逻辑通道号, channel_init 成功后填充)
 *  @note  配置一次即缓存, 写电平/翻转/读电平/反初始化直接读缓存, 不再反复查板级映射表 */
static sv_bsp_io_out_config_info_t s_io_out_config_info[SV_BSP_IO_OUT_CHANNEL_MAX];

/**
 * @brief IO输出板载默认配置（每通道独立）
 * @note 供上层获取默认参数, 用户修改后再调用 sv_bsp_io_out_channel_init
 */
static const sv_bsp_io_out_default_cfg_t s_bsp_io_out_default_cfg[] = {
    {                                                        /* IO输出 通道0 */
        .parm = {
            .channel         = SV_BSP_IO_OUT_CHANNEL0,           /* 逻辑通道: 通道0 */
            .gpio_init_level = SV_IO_OUT_PIN0_INIT_LEVEL_CFG,    /* 初始电平: 高 */
            .pull_config     = SV_IO_OUT_PIN0_PULL_CFG,          /* 上下拉: 无 */
            .out_type        = SV_IO_OUT_PIN0_OUT_TYPE_CFG,      /* 输出类型: 推挽 */
        },
    },
    {                                                        /* IO输出 通道1 */
        .parm = {
            .channel         = SV_BSP_IO_OUT_CHANNEL1,           /* 逻辑通道: 通道1 */
            .gpio_init_level = SV_IO_OUT_PIN1_INIT_LEVEL_CFG,    /* 初始电平: 低(待确认) */
            .pull_config     = SV_IO_OUT_PIN1_PULL_CFG,          /* 上下拉: 无 */
            .out_type        = SV_IO_OUT_PIN1_OUT_TYPE_CFG,      /* 输出类型: 推挽 */
        },
    },
    {                                                        /* IO输出 通道2 */
        .parm = {
            .channel         = SV_BSP_IO_OUT_CHANNEL2,           /* 逻辑通道: 通道2 */
            .gpio_init_level = SV_IO_OUT_PIN2_INIT_LEVEL_CFG,    /* 初始电平: 低(待确认) */
            .pull_config     = SV_IO_OUT_PIN2_PULL_CFG,          /* 上下拉: 无 */
            .out_type        = SV_IO_OUT_PIN2_OUT_TYPE_CFG,      /* 输出类型: 推挽 */
        },
    },
    {                                                        /* IO输出 通道3 */
        .parm = {
            .channel         = SV_BSP_IO_OUT_CHANNEL3,           /* 逻辑通道: 通道3 */
            .gpio_init_level = SV_IO_OUT_PIN3_INIT_LEVEL_CFG,    /* 初始电平: 低(待确认) */
            .pull_config     = SV_IO_OUT_PIN3_PULL_CFG,          /* 上下拉: 无 */
            .out_type        = SV_IO_OUT_PIN3_OUT_TYPE_CFG,      /* 输出类型: 推挽 */
        },
    },
    {                                                        /* IO输出 通道4 */
        .parm = {
            .channel         = SV_BSP_IO_OUT_CHANNEL4,           /* 逻辑通道: 通道4 */
            .gpio_init_level = SV_IO_OUT_PIN4_INIT_LEVEL_CFG,    /* 初始电平: 低(待确认) */
            .pull_config     = SV_IO_OUT_PIN4_PULL_CFG,          /* 上下拉: 无 */
            .out_type        = SV_IO_OUT_PIN4_OUT_TYPE_CFG,      /* 输出类型: 推挽 */
        },
    },
    {                                                        /* IO输出 通道5 */
        .parm = {
            .channel         = SV_BSP_IO_OUT_CHANNEL5,           /* 逻辑通道: 通道5 */
            .gpio_init_level = SV_IO_OUT_PIN5_INIT_LEVEL_CFG,    /* 初始电平: 低(待确认) */
            .pull_config     = SV_IO_OUT_PIN5_PULL_CFG,          /* 上下拉: 无 */
            .out_type        = SV_IO_OUT_PIN5_OUT_TYPE_CFG,      /* 输出类型: 推挽 */
        },
    },
    {                                                        /* IO输出 通道6 */
        .parm = {
            .channel         = SV_BSP_IO_OUT_CHANNEL6,           /* 逻辑通道: 通道6 */
            .gpio_init_level = SV_IO_OUT_PIN6_INIT_LEVEL_CFG,    /* 初始电平: 低(待确认) */
            .pull_config     = SV_IO_OUT_PIN6_PULL_CFG,          /* 上下拉: 无 */
            .out_type        = SV_IO_OUT_PIN6_OUT_TYPE_CFG,      /* 输出类型: 推挽 */
        },
    },
    {                                                        /* IO输出 通道7 */
        .parm = {
            .channel         = SV_BSP_IO_OUT_CHANNEL7,           /* 逻辑通道: 通道7 */
            .gpio_init_level = SV_IO_OUT_PIN7_INIT_LEVEL_CFG,    /* 初始电平: 低(待确认) */
            .pull_config     = SV_IO_OUT_PIN7_PULL_CFG,          /* 上下拉: 无 */
            .out_type        = SV_IO_OUT_PIN7_OUT_TYPE_CFG,      /* 输出类型: 推挽 */
        },
    },
    {                                                        /* IO输出 通道8 (电源控制: PWR_CTR) */
        .parm = {
            .channel         = SV_BSP_IO_OUT_CHANNEL8,           /* 逻辑通道: 通道8 */
            .gpio_init_level = SV_IO_OUT_PIN8_INIT_LEVEL_CFG,    /* 初始电平: 高(上电即保持主电源使能) */
            .pull_config     = SV_IO_OUT_PIN8_PULL_CFG,          /* 上下拉: 无 */
            .out_type        = SV_IO_OUT_PIN8_OUT_TYPE_CFG,      /* 输出类型: 推挽 */
        },
    },
    {                                                        /* IO输出 通道9 (电源控制: VCC_3V3_EN) */
        .parm = {
            .channel         = SV_BSP_IO_OUT_CHANNEL9,           /* 逻辑通道: 通道9 */
            .gpio_init_level = SV_IO_OUT_PIN9_INIT_LEVEL_CFG,    /* 初始电平: 高(上电即使能3.3V) */
            .pull_config     = SV_IO_OUT_PIN9_PULL_CFG,          /* 上下拉: 无 */
            .out_type        = SV_IO_OUT_PIN9_OUT_TYPE_CFG,      /* 输出类型: 推挽 */
        },
    },
    {                                                        /* IO输出 通道10 (电源控制: VCC_1V2_EN) */
        .parm = {
            .channel         = SV_BSP_IO_OUT_CHANNEL10,          /* 逻辑通道: 通道10 */
            .gpio_init_level = SV_IO_OUT_PIN10_INIT_LEVEL_CFG,   /* 初始电平: 高(上电即使能1.2V) */
            .pull_config     = SV_IO_OUT_PIN10_PULL_CFG,         /* 上下拉: 无 */
            .out_type        = SV_IO_OUT_PIN10_OUT_TYPE_CFG,     /* 输出类型: 推挽 */
        },
    },
    {                                                        /* IO输出 通道11 (电源控制: USB_PWR_EN) */
        .parm = {
            .channel         = SV_BSP_IO_OUT_CHANNEL11,          /* 逻辑通道: 通道11 */
            .gpio_init_level = SV_IO_OUT_PIN11_INIT_LEVEL_CFG,   /* 初始电平: 高(USB口常供电) */
            .pull_config     = SV_IO_OUT_PIN11_PULL_CFG,         /* 上下拉: 无 */
            .out_type        = SV_IO_OUT_PIN11_OUT_TYPE_CFG,     /* 输出类型: 推挽 */
        },
    },
};

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化IO输出模块
 * @retval SV_IO_IN_OK 成功
 * @details 初始化资源池，不自动配置任何IO引脚
 * @note 如果已初始化则直接返回成功
 */
sv_io_in_err_t sv_bsp_io_out_init(void)
{
    if (s_io_out_initialized) {
        return SV_IO_IN_OK;  /* 已初始化 */
    }

    /* 清空通道配置信息(含电平状态) */
    memset(s_io_out_config_info, 0, sizeof(s_io_out_config_info));

    s_io_out_initialized = SV_TRUE;
    return SV_IO_IN_OK;
}

/**
 * @brief 反初始化IO输出模块
 * @retval SV_IO_IN_OK 成功
 * @details 释放所有IO输出引脚资源，清空缓存
 * @note 如果未初始化则直接返回成功
 */
sv_io_in_err_t sv_bsp_io_out_deinit(void)
{
    if (!s_io_out_initialized) {
        return SV_IO_IN_OK;  /* 未初始化 */
    }

    /* 反初始化所有已配置的GPIO引脚 (引脚号取自配置缓存) */
    for (sv_uint32_t i = 0; i < SV_BSP_IO_OUT_CHANNEL_MAX; i++) {
        if (s_io_out_config_info[i].is_used != 0) {
            (void)hal_gpio_deinit_pin(s_io_out_config_info[i].physical_pin);
        }
    }

    /* 清空缓存 */
    memset(s_io_out_config_info, 0, sizeof(s_io_out_config_info));
    s_io_out_initialized = SV_FALSE;

    return SV_IO_IN_OK;
}

/**
 * @brief 获取IO输出板载默认配置
 * @param[in] channel IO输出逻辑通道号
 * @return 默认配置指针，NULL表示该通道无默认配置
 * @details 按通道号在板级默认配置表中查找, 未配置的通道返回 NULL
 */
const sv_bsp_io_out_default_cfg_t *sv_bsp_io_out_get_default_cfg(sv_uint8_t channel)
{
    sv_uint32_t i;

    for (i = 0; i < IO_OUT_DEFAULT_CFG_COUNT; i++) {
        if (s_bsp_io_out_default_cfg[i].parm.channel == channel) {
            return &s_bsp_io_out_default_cfg[i];
        }
    }

    return NULL;
}

/**
 * @brief 配置IO输出引脚
 * @param[in] cfg 通道默认配置 (channel 指定逻辑通道)
 * @retval SV_IO_IN_OK             成功
 * @retval SV_IO_IN_ERROR_PARAM    参数为空
 * @retval SV_IO_IN_ERROR_CHANNEL_INVALID 通道号无效或未找到映射信息
 * @retval SV_IO_IN_ERROR_HAL_FAIL HAL层初始化失败
 * @details 芯片引脚号取自板级映射表, 初始电平/上下拉/输出类型取自 cfg
 */
sv_io_in_err_t sv_bsp_io_out_channel_init(const sv_bsp_io_out_default_cfg_t *cfg)
{
    if (cfg == NULL) {
        return SV_IO_IN_ERROR_PARAM;
    }

    if (cfg->parm.channel >= SV_BSP_IO_OUT_CHANNEL_MAX) {
        return SV_IO_IN_ERROR_CHANNEL_INVALID;
    }

    /* 获取GPIO映射信息 */
    const sv_bsp_io_out_pin_map_t *pin_map = sv_bsp_io_out_cfg_get_pin_map(cfg->parm.channel);
    if (pin_map == NULL) {
        return SV_IO_IN_ERROR_CHANNEL_INVALID;  /* 未找到映射信息 */
    }

    /* 构造GPIO配置 (引脚号取自板级映射表, 其余取自入参 cfg) */
    sv_hal_gpio_config_t gpio_cfg;
    gpio_cfg.gpio_pin = pin_map->physical_pin;  /* 芯片引脚号 */
    gpio_cfg.gpio_mode = SV_GPIO_MODE_OUTPUT;  /* 输出模式 */
    gpio_cfg.gpio_level = (cfg->parm.gpio_init_level == SV_GPIO_LEVEL_HIGH) ?
                          SV_GPIO_LEVEL_HIGH : SV_GPIO_LEVEL_LOW;  /* 初始电平 */
    gpio_cfg.gpio_pull = cfg->parm.pull_config;  /* 上下拉配置 */
    gpio_cfg.gpio_out_type = cfg->parm.out_type;  /* 输出类型 */

    /* 设置复用功能为默认值 */
    gpio_cfg.gpio_alternate_func = SV_GPIO_AF_GPIO;

    /* 调用HAL层初始化 */
    if (hal_gpio_init(&gpio_cfg) != SV_IO_IN_OK) {
        return SV_IO_IN_ERROR_HAL_FAIL;
    }

    /* 保存配置信息 (引脚号/上下拉缓存下来, 后续接口不再查映射表) */
    s_io_out_config_info[cfg->parm.channel].is_used      = SV_TRUE;
    s_io_out_config_info[cfg->parm.channel].logical_ch   = cfg->parm.channel;
    s_io_out_config_info[cfg->parm.channel].physical_pin = pin_map->physical_pin;
    s_io_out_config_info[cfg->parm.channel].gpio_pull    = gpio_cfg.gpio_pull;

    /* 保存初始电平状态 */
    s_io_out_config_info[cfg->parm.channel].gpio_level = gpio_cfg.gpio_level;

    return SV_IO_IN_OK;
}

/**
 * @brief 设置IO输出引脚电平
 * @param[in] pin_id 引脚ID
 * @param[in] gpio_level 目标电平（高/低）
 * @retval SV_IO_IN_OK                 成功
 * @retval SV_IO_IN_ERROR_NOT_INITIALIZED 模块未初始化
 * @retval SV_IO_IN_ERROR_CHANNEL_INVALID 引脚ID无效
 * @retval SV_IO_IN_ERR_NOT_CONFIG     引脚未配置
 * @retval SV_IO_IN_ERROR_HAL_FAIL     HAL层设置失败
 * @details 设置指定引脚的输出电平，并更新本地缓存
 */
sv_io_in_err_t sv_bsp_io_out_write_level(sv_bsp_io_out_channel_t pin_id, sv_gpio_level_t gpio_level)
{
    if (!s_io_out_initialized) {
        return SV_IO_IN_ERROR_NOT_INITIALIZED;
    }

    if (pin_id >= SV_BSP_IO_OUT_CHANNEL_MAX) {
        return SV_IO_IN_ERROR_CHANNEL_INVALID;
    }

    /* 检查引脚是否已配置 */
    if (s_io_out_config_info[pin_id].is_used == 0) {
        return SV_IO_IN_ERR_NOT_CONFIG;  /* 引脚未配置 */
    }

    /* 转换状态为GPIO电平 */
    sv_gpio_level_t level = (gpio_level == SV_GPIO_LEVEL_HIGH) ?
                            SV_GPIO_LEVEL_HIGH : SV_GPIO_LEVEL_LOW;

    /* 调用HAL层设置电平 (引脚号取自缓存) */
    if (hal_gpio_set_level(&s_io_out_config_info[pin_id].physical_pin, level) != SV_IO_IN_OK) {
        return SV_IO_IN_ERROR_HAL_FAIL;
    }

    /* 保存电平状态(与实际下发给HAL的电平保持一致) */
    s_io_out_config_info[pin_id].gpio_level = level;

    return SV_IO_IN_OK;
}

/**
 * @brief 翻转IO输出引脚电平
 * @param[in] pin_id 引脚ID
 * @retval SV_IO_IN_OK                 成功
 * @retval SV_IO_IN_ERROR_NOT_INITIALIZED 模块未初始化
 * @retval SV_IO_IN_ERROR_CHANNEL_INVALID 引脚ID无效
 * @retval SV_IO_IN_ERROR              翻转失败
 * @details 翻转指定引脚的输出电平
 */
sv_io_in_err_t sv_bsp_io_out_toggle_level(sv_bsp_io_out_channel_t pin_id)
{
    if (!s_io_out_initialized) {
        SV_LOG_INFO("BSP_IO_OUT toggle: module not initialized, pin_id=%d", (int)pin_id);
        return SV_IO_IN_ERROR_NOT_INITIALIZED;
    }

    if (pin_id >= SV_BSP_IO_OUT_CHANNEL_MAX) {
        SV_LOG_INFO("BSP_IO_OUT toggle: pin_id=%d exceeds max=%d",
                    (int)pin_id, SV_BSP_IO_OUT_CHANNEL_MAX);
        return SV_IO_IN_ERROR_CHANNEL_INVALID;
    }

    /* 检查引脚是否已配置 */
    if (s_io_out_config_info[pin_id].is_used == 0) {
        SV_LOG_INFO("BSP_IO_OUT toggle: pin_id=%d not configured (is_used=0)", (int)pin_id);
        return SV_IO_IN_ERR_NOT_CONFIG;
    }

    /* 调用HAL层翻转电平 (由 HAL 层读取当前电平并翻转, 引脚号取自缓存) */
    if (hal_gpio_toggle_level(&s_io_out_config_info[pin_id].physical_pin) != SV_IO_IN_OK) {
        SV_LOG_INFO("BSP_IO_OUT toggle: hal toggle failed, pin_id=%d", (int)pin_id);
        return SV_IO_IN_ERROR_HAL_FAIL;
    }

    /* 同步缓存电平, 否则 read_level 会读到翻转前的旧值 */
    s_io_out_config_info[pin_id].gpio_level =
        (s_io_out_config_info[pin_id].gpio_level == SV_GPIO_LEVEL_HIGH)
            ? SV_GPIO_LEVEL_LOW : SV_GPIO_LEVEL_HIGH;

    return SV_IO_IN_OK;
}

/**
 * @brief 读取IO输出引脚电平
 * @param[in] pin_id 引脚ID
 * @param[out] gpio_level 电平输出指针
 * @retval SV_IO_IN_OK                 成功
 * @retval SV_IO_IN_ERROR_NOT_INITIALIZED 模块未初始化
 * @retval SV_IO_IN_ERROR_PARAM        参数为空
 * @retval SV_IO_IN_ERROR_CHANNEL_INVALID 引脚ID无效
 * @details 读取本地缓存的引脚输出电平状态
 */
sv_io_in_err_t sv_bsp_io_out_read_level(sv_bsp_io_out_channel_t pin_id, sv_gpio_level_t *gpio_level)
{
    if (!s_io_out_initialized) {
        SV_LOG_INFO("BSP_IO_OUT read: module not initialized, pin_id=%d", (int)pin_id);
        return SV_IO_IN_ERROR_NOT_INITIALIZED;
    }

    if (gpio_level == NULL) {
        SV_LOG_INFO("BSP_IO_OUT read: level pointer is NULL, pin_id=%d", (int)pin_id);
        return SV_IO_IN_ERROR_PARAM;
    }

    if (pin_id >= SV_BSP_IO_OUT_CHANNEL_MAX) {
        SV_LOG_INFO("BSP_IO_OUT read: pin_id=%d exceeds max=%d",
                    (int)pin_id, SV_BSP_IO_OUT_CHANNEL_MAX);
        return SV_IO_IN_ERROR_CHANNEL_INVALID;
    }

    /* 直接返回本地缓存的电平状态 */
    *gpio_level = s_io_out_config_info[pin_id].gpio_level;

    return SV_IO_IN_OK;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */
/* 无 */
