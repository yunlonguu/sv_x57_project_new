/**
 * @file sv_bsp_io_in.c
 * @brief IO输入BSP层驱动实现（完全通过HAL抽象层，平台无关）
 * @date 2026-03-23
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bsp_common_cfg.h"
#include "sv_bsp_io_in.h"
#include "sv_bsp_io_in_cfg.h"
#include "hal_gpio.h"           /* HAL层统一GPIO抽象，内部按平台分发 */
#include <stdio.h>
#include <string.h>

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief IO输入板载默认配置表项个数 */
#define IO_IN_DEFAULT_CFG_COUNT  (sizeof(s_bsp_io_in_default_cfg) / sizeof(s_bsp_io_in_default_cfg[0]))

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP层IO输入通道配置信息结构体(配置后缓存, 避免后续接口反复查表)
 */
typedef struct {
    sv_bool_t      is_used;      /* 通道是否已配置 */
    sv_uint32_t    logical_ch;   /* 逻辑通道号 */
    sv_uint32_t    physical_pin; /* 物理GPIO引脚号(取自板级映射表) */
    sv_gpio_pull_t gpio_pull;    /* 上下拉配置 */
} sv_bsp_io_in_config_info_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief 配置IO的总个数
 */
static sv_uint32_t s_used_count = 0;

/** @brief IO输入通道配置信息缓存(下标=逻辑通道号, channel_init 成功后填充)
 *  @note  配置一次即缓存, 读电平/反初始化直接读缓存, 不再反复查板级映射表 */
static sv_bsp_io_in_config_info_t s_io_in_config_info[BSP_IO_IN_PHYSICAL_MAX];

/**
 * @brief IO输入板载默认配置（每通道独立）
 * @note 供上层获取默认参数, 用户修改后再调用 sv_bsp_io_in_channel_init
 */
static const sv_bsp_io_in_default_cfg_t s_bsp_io_in_default_cfg[] = {
    {                                                   /* IO输入 通道0 */
        .parm = {
            .channel     = SV_BSP_IO_IN_CHANNEL0,       /* 逻辑通道: 通道0 */
            .pull_config = SV_GPIO_PULL_NONE,           /* 上下拉: 无 */
        },
    },
    {                                                   /* IO输入 通道1 */
        .parm = {
            .channel     = SV_BSP_IO_IN_CHANNEL1,       /* 逻辑通道: 通道1 */
            .pull_config = SV_GPIO_PULL_NONE,           /* 上下拉: 无 */
        },
    },
    {                                                   /* IO输入 通道2 */
        .parm = {
            .channel     = SV_BSP_IO_IN_CHANNEL2,       /* 逻辑通道: 通道2 */
            .pull_config = SV_GPIO_PULL_NONE,           /* 上下拉: 无 */
        },
    },
    {                                                   /* IO输入 通道3 */
        .parm = {
            .channel     = SV_BSP_IO_IN_CHANNEL3,       /* 逻辑通道: 通道3 */
            .pull_config = SV_GPIO_PULL_NONE,           /* 上下拉: 无 */
        },
    },
    {                                                   /* IO输入 通道4 */
        .parm = {
            .channel     = SV_BSP_IO_IN_CHANNEL4,       /* 逻辑通道: 通道4 */
            .pull_config = SV_GPIO_PULL_NONE,           /* 上下拉: 无 */
        },
    },
    {                                                   /* IO输入 通道5 */
        .parm = {
            .channel     = SV_BSP_IO_IN_CHANNEL5,       /* 逻辑通道: 通道5 */
            .pull_config = SV_GPIO_PULL_NONE,           /* 上下拉: 无 */
        },
    },
    {                                                   /* IO输入 通道6 */
        .parm = {
            .channel     = SV_BSP_IO_IN_CHANNEL6,       /* 逻辑通道: 通道6 */
            .pull_config = SV_GPIO_PULL_NONE,           /* 上下拉: 无 */
        },
    },
    {                                                   /* IO输入 通道7 */
        .parm = {
            .channel     = SV_BSP_IO_IN_CHANNEL7,       /* 逻辑通道: 通道7 */
            .pull_config = SV_GPIO_PULL_NONE,           /* 上下拉: 无 */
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
 * @brief 初始化IO输入模块
 * @retval SV_IO_IN_OK 成功
 * @details 清空通道配置信息缓存, 不自动配置任何IO引脚
 */
sv_io_in_err_t sv_bsp_io_in_init(void)
{
    /* 清空通道配置信息缓存 */
    memset(s_io_in_config_info, 0, sizeof(s_io_in_config_info));

    return SV_IO_IN_OK;
}

/**
 * @brief 反初始化IO输入模块
 * @retval SV_IO_IN_OK 成功
 * @details 清除所有已配置通道的配置信息
 */
sv_io_in_err_t sv_bsp_io_in_deinit(void)
{
    sv_uint8_t i;

    /* 清除所有已配置通道的配置信息 */
    for (i = 0; i < BSP_IO_IN_PHYSICAL_MAX; i++) {
        if (s_io_in_config_info[i].is_used) {
            s_io_in_config_info[i].is_used = SV_FALSE;
        }
    }

    s_used_count = 0;
    return SV_IO_IN_OK;
}

/**
 * @brief 获取IO输入板载默认配置
 * @param[in] channel IO输入逻辑通道号
 * @return 默认配置指针，NULL表示该通道无默认配置
 * @details 按通道号在板级默认配置表中查找, 未配置的通道返回 NULL
 */
const sv_bsp_io_in_default_cfg_t *sv_bsp_io_in_get_default_cfg(sv_uint8_t channel)
{
    sv_uint32_t i;

    for (i = 0; i < IO_IN_DEFAULT_CFG_COUNT; i++) {
        if (s_bsp_io_in_default_cfg[i].parm.channel == channel) {
            return &s_bsp_io_in_default_cfg[i];
        }
    }

    return NULL;
}

/**
 * @brief 配置IO输入引脚
 * @param[in] cfg 通道默认配置 (channel 指定逻辑通道)
 * @retval SV_IO_IN_OK             成功
 * @retval SV_IO_IN_ERROR_PARAM    参数为空
 * @retval SV_IO_IN_ERROR_NOT_FOUND 未找到映射信息
 * @retval SV_IO_IN_ERROR_HAL_FAIL HAL层操作失败
 * @details 物理引脚号取自板级映射表, 上下拉取 cfg->parm.pull_config
 */
sv_io_in_err_t sv_bsp_io_in_channel_init(const sv_bsp_io_in_default_cfg_t *cfg)
{
    if (cfg == NULL) {
        return SV_IO_IN_ERROR_PARAM;
    }

    /* 获取GPIO映射信息 */
    const sv_bsp_io_in_map_t *pin_map = sv_bsp_io_in_cfg_get_pin_map(cfg->parm.channel);
    if (pin_map == NULL) {
        return SV_IO_IN_ERROR_NOT_FOUND;
    }

    /* 构造GPIO配置（平台无关） */
    sv_hal_gpio_config_t gpio_cfg;
    gpio_cfg.gpio_pin = pin_map->physical_pin;
    gpio_cfg.gpio_mode = SV_GPIO_MODE_INPUT;
    gpio_cfg.gpio_pull = cfg->parm.pull_config;      /* 上下拉配置 */
    gpio_cfg.gpio_alternate_func = SV_GPIO_AF_GPIO;

    /* 调用HAL层配置GPIO —— HAL内部按平台分发 */
    if (hal_gpio_init(&gpio_cfg) != SV_IO_IN_OK) {
        SV_LOG_INFO("[ERROR] [IO_IN] sv_bsp_io_in_channel_init: HAL init failed");
        return SV_IO_IN_ERROR_HAL_FAIL;
    }

    /* 保存通道配置信息 */
    s_io_in_config_info[cfg->parm.channel].logical_ch   = cfg->parm.channel;
    s_io_in_config_info[cfg->parm.channel].physical_pin = pin_map->physical_pin;
    s_io_in_config_info[cfg->parm.channel].gpio_pull    = gpio_cfg.gpio_pull;
    s_io_in_config_info[cfg->parm.channel].is_used      = SV_TRUE;

    s_used_count++;
    return SV_IO_IN_OK;
}

/**
 * @brief 读取IO输入引脚状态
 * @param[in] logical_ch 逻辑通道号
 * @param[out] gpio_level 电平输出指针
 * @retval SV_IO_IN_OK             成功
 * @retval SV_IO_IN_ERROR_PARAM    参数为空
 * @retval SV_IO_IN_ERROR_CHANNEL_INVALID 通道号无效
 * @retval SV_IO_IN_ERR_NOT_CONFIG 通道未配置
 * @retval SV_IO_IN_ERROR_HAL_FAIL HAL层读取失败
 * @note  引脚号取自配置信息缓存, 不再查板级映射表
 */
sv_io_in_err_t sv_bsp_io_in_read_level(sv_uint32_t logical_ch, sv_gpio_level_t *gpio_level)
{
    sv_uint32_t level;

    if (gpio_level == NULL) {
        return SV_IO_IN_ERROR_PARAM;
    }

    if (logical_ch >= BSP_IO_IN_PHYSICAL_MAX) {
        return SV_IO_IN_ERROR_CHANNEL_INVALID;
    }

    /* 检查通道是否已配置 */
    if (s_io_in_config_info[logical_ch].is_used == SV_FALSE) {
        return SV_IO_IN_ERR_NOT_CONFIG;
    }

    /* 调用HAL层读取电平 (引脚号取自缓存) —— HAL内部按平台分发 */
    level = hal_gpio_get_level(&s_io_in_config_info[logical_ch].physical_pin);
    if (level < 0) {
        return SV_IO_IN_ERROR_HAL_FAIL;
    }

    *gpio_level = (level == SV_GPIO_LEVEL_HIGH) ? SV_GPIO_LEVEL_HIGH : SV_GPIO_LEVEL_LOW;

    return SV_IO_IN_OK;
}

/**
 * @brief 读取所有IO输入引脚电平状态
 * @param[out] gpio_level 输出状态数组
 * @param[in] count 数组大小
 * @retval SV_IO_IN_OK             成功
 * @retval SV_IO_IN_ERROR_PARAM    参数无效
 * @retval SV_IO_IN_ERR_OVER_NUM   数组大小不足
 * @retval SV_IO_IN_ERROR_HAL_FAIL HAL层读取失败
 */
sv_io_in_err_t sv_bsp_io_in_read_all_states(sv_gpio_level_t *gpio_level, sv_uint32_t count)
{
    sv_uint8_t  i;
    sv_uint32_t level;

    if (gpio_level == NULL || count == 0U) {
        return SV_IO_IN_ERROR_PARAM;
    }

    if (count < s_used_count) {
        return SV_IO_IN_ERR_OVER_NUM;
    }

    for (i = 0U; i < BSP_IO_IN_PHYSICAL_MAX; i++) {
        if (s_io_in_config_info[i].is_used == SV_FALSE) {
            continue;
        }

        level = hal_gpio_get_level(&s_io_in_config_info[i].physical_pin);
        if (level < 0U) {
            return SV_IO_IN_ERROR_HAL_FAIL;
        }

        gpio_level[i] = (level == SV_GPIO_LEVEL_HIGH) ? SV_GPIO_LEVEL_HIGH : SV_GPIO_LEVEL_LOW;
    }

    return SV_IO_IN_OK;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */
/* 无 */
