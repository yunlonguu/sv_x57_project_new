/**
 * @file sv_bsp_pwm_out.c
 * @brief PWM输出BSP层驱动实现
 * @date 2025-03-20
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include <stdio.h>
#include <string.h>
#include "hal_pwm.h"
#include "hal_gpio.h"
#include "sv_bsp_pwm_out.h"
#include "sv_bsp_pwm_out_cfg.h"
#include "sv_bsp_common_cfg.h"   /* 引入 SV_PWM_DEFAULT_*_CFG 板级配置宏 */

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP层PWM输出通道配置信息结构体(配置后缓存, 避免后续接口反复查表)
 */
typedef struct {
    sv_bool_t   is_used;      /* 通道是否已配置 */
    sv_uint8_t  logical_ch;   /* 逻辑通道号 */
    sv_uint8_t  physical_ch;  /* 统一物理通道号 = SV_PWM_PHYSICAL_CH(timer, comp), O(1)资源表索引 */
    sv_uint32_t frequency_hz; /* 当前频率(Hz) */
    sv_uint16_t duty_cycle;   /* 当前占空比(0~100) */
} sv_bsp_pwm_out_config_info_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */
/**
 * @brief PWM输出初始化标志
 */
static sv_bool_t s_pwm_out_initialized = SV_FALSE;

/** @brief PWM输出通道配置信息缓存(下标=逻辑通道号, channel_init 成功后填充)
 *  @note  配置一次即缓存, 启动/停止/改参数/读信息/反初始化直接读缓存 */
static sv_bsp_pwm_out_config_info_t s_pwm_out_config_info[BSP_PWM_OUT_CHANNEL_MAX];

/**
 * @brief BSP层PWM板载默认配置（每通道独立）
 * @note 每个通道可拥有独立的默认频率和占空比，供上层获取默认参数
 */
static sv_bsp_pwm_out_default_cfg_t s_bsp_pwm_default_cfg[] = {
    {   /* PWM通道0 */
        .parm = {
            .channel      = 0,                              /* PWM通道号: 0 */
            .frequency_hz = SV_PWM_DEFAULT_FREQ_CFG,   /* 默认频率(Hz): 1000 */
            .duty_cycle   = SV_PWM_DEFAULT_DUTY_CFG,   /* 默认占空比(0-100): 50 */
            .polarity     = SV_PWM_CH0_POLARITY_CFG,   /* 输出极性: 正常 */
            .align_mode   = SV_PWM_CH0_ALIGN_MODE_CFG, /* 对齐模式: 边沿对齐 */
            .work_mode    = SV_PWM_CH0_WORK_MODE_CFG,  /* 工作模式: 独立模式 */
        },
    },
    {   /* PWM通道1 */
        .parm = {
            .channel      = 1,                              /* PWM通道号: 1 */
            .frequency_hz = SV_PWM_DEFAULT_FREQ_CFG,
            .duty_cycle   = SV_PWM_DEFAULT_DUTY_CFG,
            .polarity     = SV_PWM_CH1_POLARITY_CFG,
            .align_mode   = SV_PWM_CH1_ALIGN_MODE_CFG,
            .work_mode    = SV_PWM_CH1_WORK_MODE_CFG,
        },
    },
    {   /* PWM通道2 */
        .parm = {
            .channel      = 2,                              /* PWM通道号: 2 */
            .frequency_hz = SV_PWM_DEFAULT_FREQ_CFG,
            .duty_cycle   = SV_PWM_DEFAULT_DUTY_CFG,
            .polarity     = SV_PWM_CH2_POLARITY_CFG,
            .align_mode   = SV_PWM_CH2_ALIGN_MODE_CFG,
            .work_mode    = SV_PWM_CH2_WORK_MODE_CFG,
        },
    },
    {   /* PWM通道3 */
        .parm = {
            .channel      = 3,                              /* PWM通道号: 3 */
            .frequency_hz = SV_PWM_DEFAULT_FREQ_CFG,   /* 默认频率(Hz): 1000 */
            .duty_cycle   = SV_PWM_DEFAULT_DUTY_CFG,   /* 默认占空比(0-100): 50 */
            .polarity     = SV_PWM_CH0_POLARITY_CFG,   /* 输出极性: 正常 */
            .align_mode   = SV_PWM_CH0_ALIGN_MODE_CFG, /* 对齐模式: 边沿对齐 */
            .work_mode    = SV_PWM_CH0_WORK_MODE_CFG,  /* 工作模式: 独立模式 */
        },
    },
    {   /* PWM通道4 */
        .parm = {
            .channel      = 4,                              /* PWM通道号: 4 */
            .frequency_hz = SV_PWM_DEFAULT_FREQ_CFG,   /* 默认频率(Hz): 1000 */
            .duty_cycle   = SV_PWM_DEFAULT_DUTY_CFG,   /* 默认占空比(0-100): 50 */
            .polarity     = SV_PWM_CH0_POLARITY_CFG,   /* 输出极性: 正常 */
            .align_mode   = SV_PWM_CH0_ALIGN_MODE_CFG, /* 对齐模式: 边沿对齐 */
            .work_mode    = SV_PWM_CH0_WORK_MODE_CFG,  /* 工作模式: 独立模式 */
        },
    },
    {   /* PWM通道5 */
        .parm = {
            .channel      = 5,                              /* PWM通道号: 5 */
            .frequency_hz = SV_PWM_DEFAULT_FREQ_CFG,   /* 默认频率(Hz): 1000 */
            .duty_cycle   = SV_PWM_DEFAULT_DUTY_CFG,   /* 默认占空比(0-100): 50 */
            .polarity     = SV_PWM_CH0_POLARITY_CFG,   /* 输出极性: 正常 */
            .align_mode   = SV_PWM_CH0_ALIGN_MODE_CFG, /* 对齐模式: 边沿对齐 */
            .work_mode    = SV_PWM_CH0_WORK_MODE_CFG,  /* 工作模式: 独立模式 */
        },
    },
    {   /* PWM通道6 */
        .parm = {
            .channel      = 6,                              /* PWM通道号: 6 */
            .frequency_hz = SV_PWM_DEFAULT_FREQ_CFG,   /* 默认频率(Hz): 1000 */
            .duty_cycle   = SV_PWM_DEFAULT_DUTY_CFG,   /* 默认占空比(0-100): 50 */
            .polarity     = SV_PWM_CH0_POLARITY_CFG,   /* 输出极性: 正常 */
            .align_mode   = SV_PWM_CH0_ALIGN_MODE_CFG, /* 对齐模式: 边沿对齐 */
            .work_mode    = SV_PWM_CH0_WORK_MODE_CFG,  /* 工作模式: 独立模式 */
        },
    },
    {   /* PWM通道7 */
        .parm = {
            .channel      = 7,                              /* PWM通道号: 7 */
            .frequency_hz = SV_PWM_DEFAULT_FREQ_CFG,   /* 默认频率(Hz): 1000 */
            .duty_cycle   = SV_PWM_DEFAULT_DUTY_CFG,   /* 默认占空比(0-100): 50 */
            .polarity     = SV_PWM_CH0_POLARITY_CFG,   /* 输出极性: 正常 */
            .align_mode   = SV_PWM_CH0_ALIGN_MODE_CFG, /* 对齐模式: 边沿对齐 */
            .work_mode    = SV_PWM_CH0_WORK_MODE_CFG,  /* 工作模式: 独立模式 */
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
 * @brief 初始化PWM输出模块数据结构
 * @retval 0 成功
 * @details 初始化PWM输出模块的数据结构，清空缓存和状态标志
 * @note 此函数只初始化数据，不配置硬件。硬件配置需调用sv_bsp_pwm_out_channel_init
 */
sv_pwm_err_t sv_bsp_pwm_out_init(void)
{
    if (s_pwm_out_initialized) {
        return SV_PWM_OK;  /* 已初始化 */
    }

    /* 清空通道配置信息缓存 */
    memset(s_pwm_out_config_info, 0, sizeof(s_pwm_out_config_info));

    s_pwm_out_initialized = SV_TRUE;
    return SV_PWM_OK;
}

/**
 * @brief 配置PWM输出通道（按需初始化）
 * @param[in] config PWM配置信息指针，包含通道号、频率、占空比
 * @retval 0 成功
 * @retval -1 config为空指针
 * @retval -2 通道号超出范围
 * @retval -3 未找到映射信息
 * @retval -4 HAL层初始化失败
 * @details 根据配置信息初始化单个PWM通道，已初始化的通道自动跳过
 */
sv_pwm_err_t sv_bsp_pwm_out_channel_init(const sv_bsp_pwm_out_default_cfg_t *config)
{
    /* 检查config是否为空 */
    if (config == NULL) {
        return SV_PWM_ERROR_PARAM;  /* config为空指针 */
    }

    /* 检查通道号是否有效 */
    if (config->parm.channel >= BSP_PWM_OUT_CHANNEL_MAX) {
        return SV_PWM_ERROR_PARAM;  /* 通道号超出范围 */
    }

    /* 检查该通道是否已初始化 */
    if (s_pwm_out_config_info[config->parm.channel].is_used) {
        return SV_PWM_OK;  /* 该通道已初始化 */
    }

    /* 获取PWM通道完整配置信息 */
    const sv_bsp_pwm_out_channel_map_t *pwm_channel_map = sv_bsp_pwm_out_cfg_get_channel_map(config->parm.channel);
    if (pwm_channel_map == NULL) {
        return SV_PWM_ERROR;  /* 未找到映射信息 */
    }

    /* 配置GPIO引脚为PWM复用功能 */
    sv_hal_gpio_config_t gpio_config;
    gpio_config.gpio_pin = pwm_channel_map->gpio_pin;
    gpio_config.gpio_mode = SV_GPIO_MODE_ALTERNATE;
    gpio_config.gpio_alternate_func = pwm_channel_map->gpio_func;
    if (hal_gpio_init(&gpio_config) != SV_IO_IN_OK) {
        SV_LOG_INFO("[ERROR] [PWM] sv_bsp_pwm_out_config: GPIO init failed (pin=%d)", pwm_channel_map->gpio_pin);
        return SV_PWM_ERROR;
    }

    /* 构造HAL层配置，频率和占空比使用结构体传入的参数 */
    sv_hal_pwm_config_t hal_config;
    hal_config.logical_channel = config->parm.channel;
    hal_config.physical_ch = pwm_channel_map->physical_ch;
    hal_config.frequency_hz = config->parm.frequency_hz;
    hal_config.duty_cycle = config->parm.duty_cycle;
    hal_config.polarity = pwm_channel_map->polarity;
    hal_config.gpio_pin = pwm_channel_map->gpio_pin;

    /* 调用HAL层单通道初始化（O(1)物理通道直接索引资源表） */
    if (hal_pwm_channel_init(&hal_config) != SV_PWM_OK) {
        return SV_PWM_ERROR;  /* HAL层初始化失败 */
    }

    /* 保存通道配置信息 (后续接口直接读缓存, 不再查映射表) */
    s_pwm_out_config_info[config->parm.channel].is_used      = SV_TRUE;
    s_pwm_out_config_info[config->parm.channel].logical_ch   = pwm_channel_map->logical_ch;
    s_pwm_out_config_info[config->parm.channel].physical_ch  = pwm_channel_map->physical_ch;
    s_pwm_out_config_info[config->parm.channel].frequency_hz = config->parm.frequency_hz;
    s_pwm_out_config_info[config->parm.channel].duty_cycle   = config->parm.duty_cycle;

    return SV_PWM_OK;
}

/**
 * @brief 反初始化PWM输出通道
 * @param[in] channel PWM输出通道号
 * @retval SV_PWM_OK 成功
 * @retval SV_PWM_ERROR_PARAM 通道号超出范围或未初始化
 * @details 停止指定通道的PWM输出并调用HAL层deinit，清空该通道软件状态
 */
sv_pwm_err_t sv_bsp_pwm_out_channel_deinit(sv_uint8_t channel)
{
    if (channel >= BSP_PWM_OUT_CHANNEL_MAX) {
        return SV_PWM_ERROR_PARAM;  /* 通道号超出范围 */
    }

    if (!s_pwm_out_config_info[channel].is_used) {
        return SV_PWM_OK;  /* 该通道未初始化 */
    }

    /* 停止PWM输出并调用HAL层deinit (物理通道号取自缓存) */
    (void)hal_pwm_stop(s_pwm_out_config_info[channel].physical_ch);
    (void)hal_pwm_deinit(s_pwm_out_config_info[channel].physical_ch);

    /* 清空该通道配置信息缓存 */
    (void)memset(&s_pwm_out_config_info[channel], 0, sizeof(s_pwm_out_config_info[channel]));

    return SV_PWM_OK;
}

/**
 * @brief 启动PWM输出
 * @param[in] channel PWM输出通道号
 * @retval SV_PWM_OK 成功
 * @retval SV_PWM_ERROR_PARAM 通道号超出范围或未初始化
 * @details 通过HAL层启动指定通道的PWM定时器计数器
 */
sv_pwm_err_t sv_bsp_pwm_out_start(sv_uint8_t channel)
{
    sv_pwm_err_t ret;

    if (channel >= BSP_PWM_OUT_CHANNEL_MAX) {
        return SV_PWM_ERROR_PARAM;  /* 通道号超出范围 */
    }

    if (!s_pwm_out_config_info[channel].is_used) {
        return SV_PWM_ERROR_PARAM;  /* 通道未初始化 */
    }

    /* 调用HAL层启动PWM输出 (物理通道号取自缓存) */
    ret = hal_pwm_start(s_pwm_out_config_info[channel].physical_ch);
    if (ret != SV_PWM_OK) {
        SV_LOG_INFO("[PWM] sv_bsp_pwm_out_start: ch=%d start failed, ret=%d", channel, ret);
        return ret;
    }

    return SV_PWM_OK;
}

/**
 * @brief 停止PWM输出
 * @param[in] channel PWM输出通道号
 * @retval SV_PWM_OK 成功
 * @retval SV_PWM_ERROR_PARAM 通道号超出范围或未初始化
 * @details 通过HAL层停止指定通道的PWM定时器计数器
 */
sv_pwm_err_t sv_bsp_pwm_out_stop(sv_uint8_t channel)
{
    sv_pwm_err_t ret;

    if (channel >= BSP_PWM_OUT_CHANNEL_MAX) {
        return SV_PWM_ERROR_PARAM;  /* 通道号超出范围 */
    }

    if (!s_pwm_out_config_info[channel].is_used) {
        return SV_PWM_ERROR_PARAM;  /* 通道未初始化 */
    }

    /* 调用HAL层停止PWM输出 (物理通道号取自缓存) */
    ret = hal_pwm_stop(s_pwm_out_config_info[channel].physical_ch);
    if (ret != SV_PWM_OK) {
        SV_LOG_INFO("[PWM] sv_bsp_pwm_out_stop: ch=%d stop failed, ret=%d", channel, ret);
        return ret;
    }

    return SV_PWM_OK;
}

/**
 * @brief 设置PWM输出频率
 * @param[in] channel PWM输出通道号
 * @param[in] freq 目标频率（Hz）
 * @retval 0 成功
 * @retval -1 通道号超出范围或未初始化
 * @details 设置指定通道的PWM输出频率，并更新本地缓存
 */
sv_pwm_err_t sv_bsp_pwm_out_set_frequency(sv_uint8_t channel, sv_uint32_t freq)
{
    sv_pwm_err_t ret;

    if (channel >= BSP_PWM_OUT_CHANNEL_MAX) {
        return SV_PWM_ERROR_PARAM;  /* 通道号超出范围 */
    }

    if (!s_pwm_out_config_info[channel].is_used) {
        return SV_PWM_ERROR_PARAM;  /* 通道未初始化 */
    }

    /* 调用HAL层设置频率 (物理通道号取自缓存) */
    ret = hal_pwm_out_set_frequency(s_pwm_out_config_info[channel].physical_ch, freq);
    if (ret != SV_PWM_OK) {
        SV_LOG_INFO("[PWM] sv_bsp_pwm_out_set_frequency: ch=%d set freq failed, ret=%d", channel, ret);
        return ret;
    }

    /* 更新本地缓存 */
    s_pwm_out_config_info[channel].frequency_hz = freq;

    return SV_PWM_OK;
}

/**
 * @brief 设置PWM输出占空比
 * @param[in] channel PWM输出通道号
 * @param[in] duty 占空比（0-100，表示0%-100%）
 * @retval 0 成功
 * @retval -1 通道号超出范围或未初始化
 * @details 设置指定通道的PWM输出占空比，并更新本地缓存
 */
sv_pwm_err_t sv_bsp_pwm_out_set_duty(sv_uint8_t channel, sv_uint16_t duty)
{
    sv_pwm_err_t ret;

    if (channel >= BSP_PWM_OUT_CHANNEL_MAX) {
        return SV_PWM_ERROR_PARAM;  /* 通道号超出范围 */
    }

    if (!s_pwm_out_config_info[channel].is_used) {
        return SV_PWM_ERROR_PARAM;  /* 通道未初始化 */
    }

    /* 调用HAL层设置占空比 (物理通道号取自缓存) */
    ret = hal_pwm_out_set_duty(s_pwm_out_config_info[channel].physical_ch, duty);
    if (ret != SV_PWM_OK) {
        SV_LOG_INFO("[PWM] sv_bsp_pwm_out_set_duty: ch=%d set duty failed, ret=%d", channel, ret);
        return ret;
    }

    /* 更新本地缓存 */
    s_pwm_out_config_info[channel].duty_cycle = duty;

    return SV_PWM_OK;
}

/**
 * @brief 获取PWM输出信息
 * @param[in] channel PWM输出通道号
 * @param[out] pwm_info PWM输出信息结构体指针
 * @retval 1 成功
 * @details 获取指定通道的PWM输出信息，包括频率和占空比
 */
sv_pwm_err_t sv_bsp_pwm_out_get_info(sv_uint8_t channel, sv_bsp_pwm_out_info_t *pwm_info)
{
    if (channel >= BSP_PWM_OUT_CHANNEL_MAX) {
        return SV_PWM_ERROR_PARAM;
    }

    if (pwm_info == NULL) {
        return SV_PWM_ERROR_PARAM;
    }

    /* 从配置信息缓存组装出参 */
    pwm_info->channel      = s_pwm_out_config_info[channel].logical_ch;
    pwm_info->frequency_hz = s_pwm_out_config_info[channel].frequency_hz;
    pwm_info->duty_cycle   = s_pwm_out_config_info[channel].duty_cycle;

    return SV_PWM_OK;
}

/**
 * @brief 获取PWM输出板载默认配置
 * @param channel PWM通道号
 * @return 默认配置指针，NULL表示通道号无效
 */
const sv_bsp_pwm_out_default_cfg_t *sv_bsp_pwm_out_get_default_cfg(sv_uint8_t channel)
{
    if (channel >= BSP_PWM_OUT_CHANNEL_MAX) {
        return NULL;
    }
    return &s_bsp_pwm_default_cfg[channel];
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */
/* 无 */


