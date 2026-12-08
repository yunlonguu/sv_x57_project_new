/**
 * @file sv_bsp_adc.c
 * @brief ADC模数转换BSP层驱动实现
 * @date 2026-03-20
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bsp_adc.h"
#include "hal_adc.h"
#include "hal_gpio.h"
#include "sv_bsp_common_cfg.h"   /* 引入 SV_ADC_CHx_RESOLUTION_CFG 板级配置宏 */
#include <string.h>

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP层ADC通道配置信息结构体(配置后缓存, 避免后续接口反复查表)
 */
typedef struct {
    sv_uint8_t  is_used;          /* 通道是否已配置 */
    sv_uint8_t  logical_channel;  /* 逻辑通道号 */
    sv_uint8_t  physical_channel; /* 统一物理通道号 */
    sv_uint32_t gpio_pin;         /* 复用GPIO引脚号 */
} sv_bsp_adc_config_info_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */
/**
 * @brief ADC通道默认配置表（BSP_ADC_CHANNEL_MAX 项, 下标等于通道号）
 * @note 分辨率逐通道独立, 取本通道的板级宏 SV_ADC_CHn_RESOLUTION_CFG(CH0~CH15 均已定义);
 *       其余转换参数板级目前只定义了 CH0/CH1 两套宏, CH2~CH7 暂共用 CH0 的转换参数,
 *       若后续这些通道需要独立配置, 需在 sv_bsp_common_cfg.h 补 SV_ADC_CHn_*_CFG 宏
 */
static sv_bsp_adc_default_cfg_t s_adc_default_cfg[] = {
    {                                                        /* ADC 通道0 */
        .parm = {
            .channel        = BSP_ADC_CHANNEL0,             /* 逻辑通道0 */
            .resolution     = SV_ADC_CH0_RESOLUTION_CFG,    /* 采样精度(12位) */
            .group          = SV_ADC_CH0_GROUP_CFG,         /* ADC组(GROUP0) */
            .mode           = SV_ADC_CH0_MODE_CFG,          /* 转换模式(多通道顺序转换) */
            .clk_div        = SV_ADC_CH0_CLK_DIV_CFG,       /* ADC时钟分频(4分频) */
            .trigger_source = SV_ADC_CH0_TRIGGER_SRC_CFG,   /* 触发源(软件触发) */
            .sample_time    = SV_ADC_CH0_SAMPLE_TIME_CFG,   /* 采样时间(30 ADC时钟) */
            .sample_cycles  = SV_ADC_CH0_SAMPLE_CYCLES_CFG, /* 采样周期(30 ADC时钟) */
        },
    },
    {                                                        /* ADC 通道1 */
        .parm = {
            .channel        = BSP_ADC_CHANNEL1,             /* 逻辑通道1 */
            .resolution     = SV_ADC_CH1_RESOLUTION_CFG,    /* 采样精度(12位) */
            .group          = SV_ADC_CH1_GROUP_CFG,         /* ADC组(GROUP0) */
            .mode           = SV_ADC_CH1_MODE_CFG,          /* 转换模式(多通道顺序转换) */
            .clk_div        = SV_ADC_CH1_CLK_DIV_CFG,       /* ADC时钟分频(4分频) */
            .trigger_source = SV_ADC_CH1_TRIGGER_SRC_CFG,   /* 触发源(软件触发) */
            .sample_time    = SV_ADC_CH1_SAMPLE_TIME_CFG,   /* 采样时间(30 ADC时钟) */
            .sample_cycles  = SV_ADC_CH1_SAMPLE_CYCLES_CFG, /* 采样周期(30 ADC时钟) */
        },
    },
    {                                                        /* ADC 通道2 */
        .parm = {
            .channel        = BSP_ADC_CHANNEL2,             /* 逻辑通道2 */
            .resolution     = SV_ADC_CH2_RESOLUTION_CFG,    /* 采样精度(12位) */
            .group          = SV_ADC_CH0_GROUP_CFG,         /* ADC组(GROUP0), 与CH0共用 */
            .mode           = SV_ADC_CH0_MODE_CFG,          /* 转换模式(多通道顺序转换), 与CH0共用 */
            .clk_div        = SV_ADC_CH0_CLK_DIV_CFG,       /* ADC时钟分频(4分频), 与CH0共用 */
            .trigger_source = SV_ADC_CH0_TRIGGER_SRC_CFG,   /* 触发源(软件触发), 与CH0共用 */
            .sample_time    = SV_ADC_CH0_SAMPLE_TIME_CFG,   /* 采样时间(30 ADC时钟), 与CH0共用 */
            .sample_cycles  = SV_ADC_CH0_SAMPLE_CYCLES_CFG, /* 采样周期(30 ADC时钟), 与CH0共用 */
        },
    },
    {                                                        /* ADC 通道3 */
        .parm = {
            .channel        = BSP_ADC_CHANNEL3,             /* 逻辑通道3 */
            .resolution     = SV_ADC_CH3_RESOLUTION_CFG,    /* 采样精度(12位) */
            .group          = SV_ADC_CH0_GROUP_CFG,         /* ADC组(GROUP0), 与CH0共用 */
            .mode           = SV_ADC_CH0_MODE_CFG,          /* 转换模式(多通道顺序转换), 与CH0共用 */
            .clk_div        = SV_ADC_CH0_CLK_DIV_CFG,       /* ADC时钟分频(4分频), 与CH0共用 */
            .trigger_source = SV_ADC_CH0_TRIGGER_SRC_CFG,   /* 触发源(软件触发), 与CH0共用 */
            .sample_time    = SV_ADC_CH0_SAMPLE_TIME_CFG,   /* 采样时间(30 ADC时钟), 与CH0共用 */
            .sample_cycles  = SV_ADC_CH0_SAMPLE_CYCLES_CFG, /* 采样周期(30 ADC时钟), 与CH0共用 */
        },
    },
    {                                                        /* ADC 通道4 */
        .parm = {
            .channel        = BSP_ADC_CHANNEL4,             /* 逻辑通道4 */
            .resolution     = SV_ADC_CH4_RESOLUTION_CFG,    /* 采样精度(16位) */
            .group          = SV_ADC_CH0_GROUP_CFG,         /* ADC组(GROUP0), 与CH0共用 */
            .mode           = SV_ADC_CH0_MODE_CFG,          /* 转换模式(多通道顺序转换), 与CH0共用 */
            .clk_div        = SV_ADC_CH0_CLK_DIV_CFG,       /* ADC时钟分频(4分频), 与CH0共用 */
            .trigger_source = SV_ADC_CH0_TRIGGER_SRC_CFG,   /* 触发源(软件触发), 与CH0共用 */
            .sample_time    = SV_ADC_CH0_SAMPLE_TIME_CFG,   /* 采样时间(30 ADC时钟), 与CH0共用 */
            .sample_cycles  = SV_ADC_CH0_SAMPLE_CYCLES_CFG, /* 采样周期(30 ADC时钟), 与CH0共用 */
        },
    },
    {                                                        /* ADC 通道5 */
        .parm = {
            .channel        = BSP_ADC_CHANNEL5,             /* 逻辑通道5 */
            .resolution     = SV_ADC_CH5_RESOLUTION_CFG,    /* 采样精度(16位) */
            .group          = SV_ADC_CH0_GROUP_CFG,         /* ADC组(GROUP0), 与CH0共用 */
            .mode           = SV_ADC_CH0_MODE_CFG,          /* 转换模式(多通道顺序转换), 与CH0共用 */
            .clk_div        = SV_ADC_CH0_CLK_DIV_CFG,       /* ADC时钟分频(4分频), 与CH0共用 */
            .trigger_source = SV_ADC_CH0_TRIGGER_SRC_CFG,   /* 触发源(软件触发), 与CH0共用 */
            .sample_time    = SV_ADC_CH0_SAMPLE_TIME_CFG,   /* 采样时间(30 ADC时钟), 与CH0共用 */
            .sample_cycles  = SV_ADC_CH0_SAMPLE_CYCLES_CFG, /* 采样周期(30 ADC时钟), 与CH0共用 */
        },
    },
    {                                                        /* ADC 通道6 */
        .parm = {
            .channel        = BSP_ADC_CHANNEL6,             /* 逻辑通道6 */
            .resolution     = SV_ADC_CH6_RESOLUTION_CFG,    /* 采样精度(16位) */
            .group          = SV_ADC_CH0_GROUP_CFG,         /* ADC组(GROUP0), 与CH0共用 */
            .mode           = SV_ADC_CH0_MODE_CFG,          /* 转换模式(多通道顺序转换), 与CH0共用 */
            .clk_div        = SV_ADC_CH0_CLK_DIV_CFG,       /* ADC时钟分频(4分频), 与CH0共用 */
            .trigger_source = SV_ADC_CH0_TRIGGER_SRC_CFG,   /* 触发源(软件触发), 与CH0共用 */
            .sample_time    = SV_ADC_CH0_SAMPLE_TIME_CFG,   /* 采样时间(30 ADC时钟), 与CH0共用 */
            .sample_cycles  = SV_ADC_CH0_SAMPLE_CYCLES_CFG, /* 采样周期(30 ADC时钟), 与CH0共用 */
        },
    },
    {                                                        /* ADC 通道7 */
        .parm = {
            .channel        = BSP_ADC_CHANNEL7,             /* 逻辑通道7 */
            .resolution     = SV_ADC_CH7_RESOLUTION_CFG,    /* 采样精度(16位) */
            .group          = SV_ADC_CH0_GROUP_CFG,         /* ADC组(GROUP0), 与CH0共用 */
            .mode           = SV_ADC_CH0_MODE_CFG,          /* 转换模式(多通道顺序转换), 与CH0共用 */
            .clk_div        = SV_ADC_CH0_CLK_DIV_CFG,       /* ADC时钟分频(4分频), 与CH0共用 */
            .trigger_source = SV_ADC_CH0_TRIGGER_SRC_CFG,   /* 触发源(软件触发), 与CH0共用 */
            .sample_time    = SV_ADC_CH0_SAMPLE_TIME_CFG,   /* 采样时间(30 ADC时钟), 与CH0共用 */
            .sample_cycles  = SV_ADC_CH0_SAMPLE_CYCLES_CFG, /* 采样周期(30 ADC时钟), 与CH0共用 */
        },
    },
};

/** @brief ADC通道配置信息缓存(下标=逻辑通道号, channel_init 成功后填充)
 *  @note  配置一次即缓存, start/stop/get_value/deinit 直接读缓存, 不再反复查板级映射表 */
static sv_bsp_adc_config_info_t s_adc_config_info[BSP_ADC_CHANNEL_MAX];

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 配置ADC模块
 * @param[in] cfg ADC通道配置指针
 * @retval SV_ADC_OK 成功
 */
sv_adc_err_t sv_bsp_adc_channel_init(const sv_bsp_adc_default_cfg_t *cfg)
{
    const sv_bsp_adc_channel_map_t *map;
    sv_hal_adc_config_t hal_cfg;
    sv_adc_err_t ret;

    /* 参数校验 */
    if (cfg == NULL) {
        return SV_ADC_ERROR_PARAM;
    }

    /* 通过通道号获取ADC通道映射表 */
    map = sv_bsp_adc_cfg_get_channel_map(cfg->parm.channel);
    if (map == NULL) {
        return SV_ADC_ERROR_CHANNEL_INVALID;
    }

    /* 配置GPIO引脚为模拟模式（ADC输入） */
    {
        sv_hal_gpio_config_t gpio_config;
        gpio_config.gpio_pin            = map->gpio_pin;
        gpio_config.gpio_mode           = SV_GPIO_MODE_ANALOG;
        if (hal_gpio_init(&gpio_config) != SV_IO_IN_OK) {
            SV_LOG_INFO("[ERROR] [ADC] sv_bsp_adc_channel_init: GPIO init failed (pin=%d)", map->gpio_pin);
            return SV_ADC_ERROR_HARDWARE;
        }
    }

    /* 构建HAL层配置结构体：通道映射参数取自映射表，转换参数取自入参 cfg */
    hal_cfg.logical_channel = map->logical_ch;
    hal_cfg.physical_ch     = map->physical_ch;
    hal_cfg.gpio_pin        = map->gpio_pin;
    hal_cfg.mode           = cfg->parm.mode;
    hal_cfg.clk_div        = cfg->parm.clk_div;
    hal_cfg.trigger_source = cfg->parm.trigger_source;
    hal_cfg.sample_time    = cfg->parm.sample_time;
    hal_cfg.sample_cycles  = cfg->parm.sample_cycles;
    hal_cfg.resolution     = cfg->parm.resolution;

    /* 调用HAL层单通道初始化 */
    ret = hal_adc_channel_init(&hal_cfg);

    /* 初始化成功后保存通道配置信息(后续接口直接读缓存, 无需再查映射表) */
    if (ret == SV_ADC_OK) {
        s_adc_config_info[cfg->parm.channel].is_used          = 1U;
        s_adc_config_info[cfg->parm.channel].logical_channel  = cfg->parm.channel;
        s_adc_config_info[cfg->parm.channel].physical_channel = map->physical_ch;
        s_adc_config_info[cfg->parm.channel].gpio_pin         = map->gpio_pin;
    }

    return ret;
}

/**
 * @brief 启动ADC指定通道采样
 * @param[in] channel BSP逻辑通道号
 * @retval SV_ADC_OK 成功
 * @retval SV_ADC_ERROR_CHANNEL_INVALID 通道号无效
 * @retval SV_ADC_ERROR_NOT_INITIALIZED 通道未配置
 * @note 物理通道号取自配置缓存, 不再查映射表
 */
sv_adc_err_t sv_bsp_adc_start(sv_uint8_t channel)
{
    /* 参数检查 */
    if (channel >= BSP_ADC_CHANNEL_MAX) {
        return SV_ADC_ERROR_CHANNEL_INVALID;
    }

    /* 检查通道是否已配置 */
    if (s_adc_config_info[channel].is_used == 0U) {
        return SV_ADC_ERROR_NOT_INITIALIZED;
    }

    return hal_adc_start(s_adc_config_info[channel].physical_channel);
}

/**
 * @brief 停止ADC指定通道采样
 * @param[in] channel BSP逻辑通道号
 * @retval SV_ADC_OK 成功
 * @retval SV_ADC_ERROR_CHANNEL_INVALID 通道号无效
 * @retval SV_ADC_ERROR_NOT_INITIALIZED 通道未配置
 * @note 物理通道号取自配置缓存, 不再查映射表
 */
sv_adc_err_t sv_bsp_adc_stop(sv_uint8_t channel)
{
    /* 参数检查 */
    if (channel >= BSP_ADC_CHANNEL_MAX) {
        return SV_ADC_ERROR_CHANNEL_INVALID;
    }

    /* 检查通道是否已配置 */
    if (s_adc_config_info[channel].is_used == 0U) {
        return SV_ADC_ERROR_NOT_INITIALIZED;
    }

    return hal_adc_stop(s_adc_config_info[channel].physical_channel);
}

/**
 * @brief 获取ADC转换值
 * @param[in] channel BSP逻辑通道号
 * @param[out] value ADC转换值输出指针
 * @retval SV_ADC_OK 成功
 * @retval SV_ADC_ERROR_PARAM 出参为空
 * @retval SV_ADC_ERROR_CHANNEL_INVALID 通道号无效
 * @retval SV_ADC_ERROR_NOT_INITIALIZED 通道未配置
 * @note 物理通道号取自配置缓存, 不再查映射表
 */
sv_adc_err_t sv_bsp_adc_get_value(sv_uint8_t channel, sv_uint32_t *value)
{
    /* 参数校验 */
    if (value == NULL) {
        return SV_ADC_ERROR_PARAM;
    }

    /* 通道有效性检查 */
    if (channel >= BSP_ADC_CHANNEL_MAX) {
        return SV_ADC_ERROR_CHANNEL_INVALID;
    }

    /* 检查通道是否已配置 */
    if (s_adc_config_info[channel].is_used == 0U) {
        return SV_ADC_ERROR_NOT_INITIALIZED;
    }

    /* 统一物理通道号取自缓存 → HAL层 O(1) 获取ADC值 */
    return hal_adc_get_value(s_adc_config_info[channel].physical_channel, value);
}

/**
 * @brief 反初始化ADC模块
 * @param[in] channel BSP逻辑通道号
 * @retval SV_ADC_OK 成功
 * @retval SV_ADC_ERROR_CHANNEL_INVALID 通道号无效
 * @note 物理通道号/GPIO引脚均取自配置缓存; 通道未配置时直接返回成功
 */
sv_adc_err_t sv_bsp_adc_deinit(sv_uint8_t channel)
{
    sv_adc_err_t ret;

    /* 参数检查 */
    if (channel >= BSP_ADC_CHANNEL_MAX) {
        return SV_ADC_ERROR_CHANNEL_INVALID;
    }

    /* 未配置的通道无需反初始化 */
    if (s_adc_config_info[channel].is_used == 0U) {
        return SV_ADC_OK;
    }

    /* 调用HAL层反初始化 */
    ret = hal_adc_deinit(s_adc_config_info[channel].physical_channel);

    /* 释放配置时占用的GPIO引脚 */
    if (s_adc_config_info[channel].gpio_pin != 0U) {
        (void)hal_gpio_deinit_pin(s_adc_config_info[channel].gpio_pin);
    }

    /* 清除配置信息缓存 */
    (void)memset(&s_adc_config_info[channel], 0, sizeof(sv_bsp_adc_config_info_t));

    return ret;
}

/**
 * @brief 获取指定通道的ADC板载默认配置
 * @param[in] channel BSP层通道ID
 * @return 默认配置指针，NULL表示通道号无效
 */
const sv_bsp_adc_default_cfg_t *sv_bsp_adc_cfg_get_default_cfg(sv_uint8_t channel)
{
    if (channel >= (sizeof(s_adc_default_cfg) / sizeof(s_adc_default_cfg[0]))) {
        return NULL;
    }
    return &s_adc_default_cfg[channel];
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */
/* 无 */
