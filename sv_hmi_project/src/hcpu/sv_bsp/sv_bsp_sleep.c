/**
 * @file sv_bsp_sleep.c
 * @brief 休眠板级支持包实现
 * @date 2026-08-24
 */

#include "sv_bsp_sleep.h"
#include "hal_sleep.h"
#include "sv_bsp_common_cfg.h"   /* 引入 SV_SLEEP_CHx_*_CFG 板级配置宏 */
#include <string.h>

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP层休眠配置信息结构体(单实例: 当前生效配置 + 运行状态)
 * @note  休眠为单实例设备; init 时把逻辑通道解析为物理通道并缓存,
 *        后续接口直接读缓存, 不再查板级唤醒映射表
 */
typedef struct {
    sv_bsp_sleep_default_cfg_t cfg;         /* 当前生效配置 */
    sv_bool_t                  is_used;     /* 初始化标记   */
    sv_uint8_t                 logical_ch;  /* 逻辑通道号   */
    sv_uint8_t                 physical_ch; /* 统一物理通道号(取自板级唤醒映射表) */
} sv_bsp_sleep_config_info_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief 休眠配置信息实例 */
static sv_bsp_sleep_config_info_t s_sleep_config_info;

/**
 * @brief 休眠功能默认配置表 (按唤醒通道索引)
 * @note 板载所有休眠唤醒通道的功能默认参数
 */
static const sv_bsp_sleep_default_cfg_t s_sleep_default_cfg_table[SV_BSP_SLEEP_WAKEUP_CH_MAX] = {

    /* 唤醒通道0 - PB59 */
    {
        .channel     = SV_BSP_SLEEP_WAKEUP_CH0,      /* 唤醒通道0 */
        .mode        = SV_SLEEP_CH0_MODE_CFG,        /* 默认深度休眠 */
        .wakeup_src  = SV_SLEEP_CH0_WAKEUP_SRC_CFG,  /* 默认唤醒源: IO */
        .wakeup_mode = SV_SLEEP_CH0_WAKEUP_MODE_CFG, /* 默认唤醒模式: 上升沿 */
    },

    /* 唤醒通道1 - PB57 */
    {
        .channel     = SV_BSP_SLEEP_WAKEUP_CH1,      /* 唤醒通道1 */
        .mode        = SV_SLEEP_CH1_MODE_CFG,        /* 默认关机休眠 */
        .wakeup_src  = SV_SLEEP_CH1_WAKEUP_SRC_CFG,  /* 默认唤醒源: IO */
        .wakeup_mode = SV_SLEEP_CH1_WAKEUP_MODE_CFG, /* 默认唤醒模式: 上升沿 */
    },
};

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 获取休眠板载默认配置
 * @param ch 休眠唤醒通道ID (输入)
 * @return 默认配置指针，NULL表示通道号无效
 * @note 不同唤醒通道可拥有独立的默认配置
 */
const sv_bsp_sleep_default_cfg_t* sv_bsp_sleep_get_default_cfg(sv_uint8_t ch)
{
    if (ch >= SV_BSP_SLEEP_WAKEUP_CH_MAX) {
        return SV_NULL;
    }

    return &s_sleep_default_cfg_table[ch];
}

/**
 * @brief 初始化休眠模块
 * @param config 休眠配置参数 (输入)
 * @return SV_SLEEP_OK:成功，其他:失败
 * @note TODO: 校验配置参数, 保存配置, 初始化休眠/关机所需的硬件资源
 */
sv_sleep_err_t sv_bsp_sleep_init(const sv_bsp_sleep_default_cfg_t *config)
{
    sv_hal_sleep_config_t hal_cfg;
    const sv_bsp_sleep_wakeup_map_t *map;
    sv_sleep_err_t ret;

    if (config == SV_NULL) {
        return SV_SLEEP_ERROR_PARAM;
    }
    if (config->mode >= SV_SLEEP_MODE_MAX) {
        return SV_SLEEP_ERROR_PARAM;
    }

    /* 通过逻辑通道查唤醒映射表, 获取物理通道号 */
    map = sv_bsp_sleep_cfg_get_wakeup_map(config->channel);
    if (map == SV_NULL) {
        return SV_SLEEP_ERROR_PARAM;
    }

    /* 构造 HAL 配置并下传 (physical_channel 为映射表中的物理通道号) */
    hal_cfg.physical_channel = map->physical_ch;
    hal_cfg.mode             = config->mode;
    hal_cfg.wakeup_src       = config->wakeup_src;
    hal_cfg.wakeup_mode      = config->wakeup_mode;

    ret = hal_sleep_init(&hal_cfg);
    if (ret != SV_SLEEP_OK) {
        return ret;
    }

    /* 初始化成功后保存配置信息 (后续接口直接读缓存) */
    s_sleep_config_info.cfg         = *config;
    s_sleep_config_info.logical_ch  = config->channel;
    s_sleep_config_info.physical_ch = map->physical_ch;
    s_sleep_config_info.is_used     = SV_TRUE;

    return SV_SLEEP_OK;
}

/**
 * @brief 进入休眠 (按配置进入深度休眠或关机)
 * @return SV_SLEEP_OK:成功，其他:失败
 * @note TODO: 根据 s_sleep_config_info.cfg.mode 执行实际的休眠/关机流程
 *       - DEEP: 注册深度休眠策略, 让系统进入深度休眠
 *       - SHUTDOWN: 配置唤醒脚, 调用 HAL_PMU_EnterShutdown 关机
 */
sv_sleep_err_t sv_bsp_sleep_enter(void)
{
    if (!s_sleep_config_info.is_used) {
        return SV_SLEEP_ERROR_NOT_INIT;
    }

    /* 调用 HAL 层进入低功耗 (含唤醒管脚/唤醒源配置) */
    return hal_sleep_enter();
}

/**
 * @brief 启动休眠 (按配置进入深度休眠或关机)
 * @return SV_SLEEP_OK:成功，其他:失败
 * @note TODO: 根据 s_sleep_config_info.cfg.mode 执行实际的休眠/关机流程
 *       - DEEP: 注册深度休眠策略, 让系统进入深度休眠
 *       - SHUTDOWN: 配置唤醒脚, 调用 HAL_PMU_EnterShutdown 关机
 */
sv_sleep_err_t sv_bsp_sleep_start(void)
{
    if (!s_sleep_config_info.is_used) {
        return SV_SLEEP_ERROR_NOT_INIT;
    }

    /* 调用 HAL 层启动休眠 */
    return hal_sleep_start();
}

/**
 * @brief 停止休眠 (退出休眠状态/阻止休眠)
 * @return SV_SLEEP_OK:成功，其他:失败
 * @note TODO: 取消休眠策略/唤醒源, 阻止系统进入休眠
 */
sv_sleep_err_t sv_bsp_sleep_stop(void)
{
    if (!s_sleep_config_info.is_used) {
        return SV_SLEEP_ERROR_NOT_INIT;
    }

    /* 调用 HAL 层停止休眠 */
    return hal_sleep_stop();
}

/**
 * @brief 退出低功耗 (从休眠/关机中唤醒恢复)
 * @return SV_SLEEP_OK:成功，其他:失败
 * @note TODO: 恢复时钟/电源/外设, 退出低功耗状态
 */
sv_sleep_err_t sv_bsp_sleep_exit(void)
{
    if (!s_sleep_config_info.is_used) {
        return SV_SLEEP_ERROR_NOT_INIT;
    }

    /* 调用 HAL 层退出低功耗 */
    return hal_sleep_exit();
}

/**
 * @brief 反初始化休眠模块
 * @return SV_SLEEP_OK:成功，其他:失败
 * @note TODO: 释放休眠模块占用的硬件资源, 复位初始化标志
 */
sv_sleep_err_t sv_bsp_sleep_deinit(void)
{
    sv_sleep_err_t ret;

    if (!s_sleep_config_info.is_used) {
        return SV_SLEEP_OK;
    }

    /* 调用 HAL 层反初始化 */
    ret = hal_sleep_deinit();

    /* 清空配置信息缓存 */
    (void)memset(&s_sleep_config_info, 0, sizeof(s_sleep_config_info));

    return ret;
}
