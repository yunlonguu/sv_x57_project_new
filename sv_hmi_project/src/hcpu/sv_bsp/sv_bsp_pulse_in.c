/**
 * @file sv_bsp_pulse_in.c
 * @brief 脉冲输入BSP层实现 (纯转发层，不持有运行时状态)
 * @date 2026-07-20
 *
 * 设计原则:
 *   1. BSP 不做数据管理, 所有状态和数据由 HAL 层维护
 *   2. BSP 仅做参数校验 + logical_ch→physical_ch 转换 + 调用 HAL 接口
 *   3. ISR 由 HAL 内部自行注册和派发，BSP 不参与
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "hal_pulse_in.h"
#include "sv_bsp_pulse_in.h"
#include "sv_bsp_pulse_in_cfg.h"
#include "common_typedefs.h"
#include "sv_bsp_common_cfg.h"   /* 引入 SV_PULSE_IN_DEFAULT_*_CFG 板级配置宏 */
#include <string.h>

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP层脉冲输入通道配置信息结构体(配置后缓存, 避免后续接口反复查表)
 */
typedef struct {
    sv_bool_t  is_used;      /* 通道是否已配置 */
    sv_uint8_t logical_ch;   /* 逻辑通道号 */
    sv_uint8_t physical_ch;  /* 统一物理通道号 (0~31), O(1)资源表索引 */
} sv_bsp_pulse_in_config_info_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief 脉冲输入通道配置信息缓存(下标=逻辑通道号, channel_init 成功后填充)
 *  @note  配置一次即缓存, 启动/停止/读数据/反初始化直接读缓存, 不再持有裸映射数组 */
static sv_bsp_pulse_in_config_info_t s_pulse_in_config_info[BSP_PULSE_IN_CHANNEL_MAX];

/** @brief 脉冲输入各通道默认配置表 (板级下发, 只读)
 *  @note 仅承载采集参数, 可直接作为 sv_bsp_pulse_in_channel_init 的入参;
 *        硬件映射(引脚/物理通道)由板级映射表 sv_bsp_pulse_in_cfg.c 提供, 按 logical_ch 匹配;
 *        板级目前只定义了 CH0 一套宏, CH1~CH3 尚未接线: 采集参数暂与 CH0 共用,
 *        且未在映射表中登记(channel_init 会因查不到映射而拒绝),
 *        待确认原理图后补 SV_PULSE_IN_CHn_*_CFG 并同步登记映射表 */
static const sv_bsp_pulse_in_default_cfg_t s_bsp_pulse_in_default_cfg[BSP_PULSE_IN_CHANNEL_MAX] = {
    {                                                           /* CH0 */
        .parm = {
            .logical_ch      = BSP_PULSE_IN_CHANNEL0,               /* 逻辑通道: 通道0 */
            .mode            = SV_PULSE_IN_CH0_MODE_CFG,            /* 工作模式: 频率测量 */
            .edge            = SV_PULSE_IN_CH0_EDGE_CFG,            /* 边沿触发: 上升沿(相邻两次=完整周期) */
            .polarity        = SV_PULSE_IN_CH0_POLARITY_CFG,        /* 输入极性: 高电平有效 */
            .filter_mode     = SV_PULSE_IN_CH0_FILTER_MODE_CFG,     /* 滤波模式: 数字滤波 */
            .filter_time_us  = SV_PULSE_IN_CH0_FILTER_TIME_US_CFG,  /* 滤波时间(us): 0=关闭 */
            .max_count       = SV_PULSE_IN_CH0_MAX_COUNT_CFG,       /* 最大计数值: 0=无限计数 */
            .auto_reload     = SV_PULSE_IN_CH0_AUTO_RELOAD_CFG,     /* 自动重载: 禁用 */
        },
    },
    {                                                           /* CH1 (未接线) */
        .parm = {
            .logical_ch      = BSP_PULSE_IN_CHANNEL1,               /* 逻辑通道: 通道1(未接线) */
            .mode            = SV_PULSE_IN_CH0_MODE_CFG,            /* 工作模式: 频率测量(与CH0共用) */
            .edge            = SV_PULSE_IN_CH0_EDGE_CFG,            /* 边沿触发: 上升沿(与CH0共用) */
            .polarity        = SV_PULSE_IN_CH0_POLARITY_CFG,        /* 输入极性: 高电平有效(与CH0共用) */
            .filter_mode     = SV_PULSE_IN_CH0_FILTER_MODE_CFG,     /* 滤波模式: 数字滤波(与CH0共用) */
            .filter_time_us  = SV_PULSE_IN_CH0_FILTER_TIME_US_CFG,  /* 滤波时间(us): 0=关闭(与CH0共用) */
            .max_count       = SV_PULSE_IN_CH0_MAX_COUNT_CFG,       /* 最大计数值: 0=无限计数(与CH0共用) */
            .auto_reload     = SV_PULSE_IN_CH0_AUTO_RELOAD_CFG,     /* 自动重载: 禁用(与CH0共用) */
        },
    },
    {                                                           /* CH2 (未接线) */
        .parm = {
            .logical_ch      = BSP_PULSE_IN_CHANNEL2,               /* 逻辑通道: 通道2(未接线) */
            .mode            = SV_PULSE_IN_CH0_MODE_CFG,            /* 工作模式: 频率测量(与CH0共用) */
            .edge            = SV_PULSE_IN_CH0_EDGE_CFG,            /* 边沿触发: 上升沿(与CH0共用) */
            .polarity        = SV_PULSE_IN_CH0_POLARITY_CFG,        /* 输入极性: 高电平有效(与CH0共用) */
            .filter_mode     = SV_PULSE_IN_CH0_FILTER_MODE_CFG,     /* 滤波模式: 数字滤波(与CH0共用) */
            .filter_time_us  = SV_PULSE_IN_CH0_FILTER_TIME_US_CFG,  /* 滤波时间(us): 0=关闭(与CH0共用) */
            .max_count       = SV_PULSE_IN_CH0_MAX_COUNT_CFG,       /* 最大计数值: 0=无限计数(与CH0共用) */
            .auto_reload     = SV_PULSE_IN_CH0_AUTO_RELOAD_CFG,     /* 自动重载: 禁用(与CH0共用) */
        },
    },
    {                                                           /* CH3 (未接线) */
        .parm = {
            .logical_ch      = BSP_PULSE_IN_CHANNEL3,               /* 逻辑通道: 通道3(未接线) */
            .mode            = SV_PULSE_IN_CH0_MODE_CFG,            /* 工作模式: 频率测量(与CH0共用) */
            .edge            = SV_PULSE_IN_CH0_EDGE_CFG,            /* 边沿触发: 上升沿(与CH0共用) */
            .polarity        = SV_PULSE_IN_CH0_POLARITY_CFG,        /* 输入极性: 高电平有效(与CH0共用) */
            .filter_mode     = SV_PULSE_IN_CH0_FILTER_MODE_CFG,     /* 滤波模式: 数字滤波(与CH0共用) */
            .filter_time_us  = SV_PULSE_IN_CH0_FILTER_TIME_US_CFG,  /* 滤波时间(us): 0=关闭(与CH0共用) */
            .max_count       = SV_PULSE_IN_CH0_MAX_COUNT_CFG,       /* 最大计数值: 0=无限计数(与CH0共用) */
            .auto_reload     = SV_PULSE_IN_CH0_AUTO_RELOAD_CFG,     /* 自动重载: 禁用(与CH0共用) */
        },
    },
};

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化脉冲输入模块（全局，无参）
 */
sv_pulse_in_err_t sv_bsp_pulse_in_init(void)
{
    return hal_pulse_in_init();
}

/**
 * @brief 获取指定通道的默认配置
 * @note  默认配置是 BSP 层的决策职责, HAL 不提供,
 *        所以 BSP 内部维护这个静态值
 */
const sv_bsp_pulse_in_default_cfg_t *sv_bsp_pulse_in_get_default_cfg(sv_uint8_t channel)
{
    if (channel >= BSP_PULSE_IN_CHANNEL_MAX) {
        return SV_NULL;
    }

    return &s_bsp_pulse_in_default_cfg[channel];
}

/**
 * @brief 初始化指定脉冲输入通道
 * @note  参数校验 + 从板级映射表取硬件映射(引脚/物理通道) + 保存通道配置信息 + 转发给 HAL
 */
sv_pulse_in_err_t sv_bsp_pulse_in_channel_init(const sv_bsp_pulse_in_default_cfg_t *cfg)
{
    sv_pulse_in_err_t     status;
    sv_bsp_pulse_in_map_t map[BSP_PULSE_IN_CHANNEL_MAX];
    sv_uint32_t           gpio_pin    = 0U;
    sv_uint8_t            physical_ch = 0xFFU;
    sv_bool_t             mapped      = SV_FALSE;
    int                   map_cnt;
    int                   i;

    if (cfg == NULL || cfg->parm.logical_ch >= BSP_PULSE_IN_CHANNEL_MAX) {
        return SV_PULSE_IN_ERROR_PARAM;
    }

    /* 硬件映射(引脚/物理通道)取自板级映射表, 按逻辑通道匹配; 未登记视为未接线 */
    map_cnt = bsp_pulse_in_cfg_get_table(map, BSP_PULSE_IN_CHANNEL_MAX);
    for (i = 0; i < map_cnt; i++) {
        if (map[i].logical_ch == cfg->parm.logical_ch) {
            gpio_pin    = map[i].gpio_pin;
            physical_ch = map[i].physical_ch;
            mapped      = SV_TRUE;
            break;
        }
    }
    if (mapped == SV_FALSE) {
        return SV_PULSE_IN_ERROR_PARAM;
    }

    {
        sv_hal_pulse_in_config_t hal_cfg = {
            .logical_ch     = cfg->parm.logical_ch,
            .gpio_pin       = gpio_pin,
            .physical_ch    = physical_ch,
            .edge           = cfg->parm.edge,
            .mode           = cfg->parm.mode,
            .polarity       = cfg->parm.polarity,
            .filter_mode    = cfg->parm.filter_mode,
            .filter_time_us = cfg->parm.filter_time_us,
        };

        status = hal_pulse_in_channel_init(&hal_cfg);
    }

    /* 配置成功后保存通道配置信息 (后续接口直接读缓存) */
    if (status == SV_PULSE_IN_OK) {
        s_pulse_in_config_info[cfg->parm.logical_ch].is_used     = SV_TRUE;
        s_pulse_in_config_info[cfg->parm.logical_ch].logical_ch  = (sv_uint8_t)cfg->parm.logical_ch;
        s_pulse_in_config_info[cfg->parm.logical_ch].physical_ch = physical_ch;
    }

    return status;
}

/**
 * @brief 反初始化指定脉冲输入通道
 */
sv_pulse_in_err_t sv_bsp_pulse_in_deinit(sv_uint8_t channel)
{
    sv_pulse_in_err_t ret;

    if (channel >= BSP_PULSE_IN_CHANNEL_MAX) {
        return SV_PULSE_IN_ERROR_PARAM;
    }

    /* 检查通道是否已配置 */
    if (s_pulse_in_config_info[channel].is_used == SV_FALSE) {
        return SV_PULSE_IN_ERROR_NOT_INITIALIZED;
    }

    ret = hal_pulse_in_channel_deinit(s_pulse_in_config_info[channel].physical_ch);
    if (ret == SV_PULSE_IN_OK) {
        /* 清除配置信息缓存 */
        (void)memset(&s_pulse_in_config_info[channel], 0, sizeof(sv_bsp_pulse_in_config_info_t));
    }

    return ret;
}

/**
 * @brief 启动指定通道的输入捕获（中断模式）
 */
sv_pulse_in_err_t sv_bsp_pulse_in_channel_start(sv_uint8_t channel)
{
    if (channel >= BSP_PULSE_IN_CHANNEL_MAX) {
        return SV_PULSE_IN_ERROR_PARAM;
    }

    /* 检查通道是否已配置 */
    if (s_pulse_in_config_info[channel].is_used == SV_FALSE) {
        return SV_PULSE_IN_ERROR_NOT_INITIALIZED;
    }

    return hal_pulse_in_channel_start(s_pulse_in_config_info[channel].physical_ch);
}

/**
 * @brief 停止指定通道的输入捕获
 */
sv_pulse_in_err_t sv_bsp_pulse_in_channel_stop(sv_uint8_t channel)
{
    if (channel >= BSP_PULSE_IN_CHANNEL_MAX) {
        return SV_PULSE_IN_ERROR_PARAM;
    }

    /* 检查通道是否已配置 */
    if (s_pulse_in_config_info[channel].is_used == SV_FALSE) {
        return SV_PULSE_IN_ERROR_NOT_INITIALIZED;
    }

    return hal_pulse_in_channel_stop(s_pulse_in_config_info[channel].physical_ch);
}

/**
 * @brief 读取指定通道的累计脉冲数据（原子操作，读取后内部统计自动清零）
 */
sv_bool_t sv_bsp_pulse_in_read(sv_uint8_t channel, sv_pulse_in_capture_t *data)
{
    if (channel >= BSP_PULSE_IN_CHANNEL_MAX || data == NULL) {
        return SV_FALSE;
    }

    /* 检查通道是否已配置 */
    if (s_pulse_in_config_info[channel].is_used == SV_FALSE) {
        return SV_FALSE;
    }

    return hal_pulse_in_read(s_pulse_in_config_info[channel].physical_ch, data);
}
