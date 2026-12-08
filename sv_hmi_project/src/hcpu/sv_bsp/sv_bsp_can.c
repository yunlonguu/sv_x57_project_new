/**
 * @file sv_bsp_can.c
 * @brief CAN板级支持包驱动实现
 * @date 2026-04-21
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sever_common_can.h"
#include "common_typedefs.h"
#include "sv_bsp_can.h"
#include "sv_bsp_can_cfg.h"
#include "sv_bsp_common_cfg.h"   /* 引入 SV_CAN_CHx_*_CFG 板级配置宏 */
#include "hal_can.h"
#include "hal_gpio.h"
#include <string.h>

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP层CAN配置信息结构体(配置后缓存, 避免后续接口反复查表)
 */
typedef struct {
    sv_uint8_t  is_initialized;    /* 通道是否已初始化: 0=未初始化, 1=已初始化 */
    sv_uint8_t  logical_channel;   /* BSP逻辑通道号 */
    sv_uint8_t  physical_channel;  /* HAL物理通道号 */
    sv_uint32_t tx_pin;            /* TX引脚 */
    sv_uint32_t rx_pin;            /* RX引脚 */
    sv_uint32_t stby_pin;          /* STBY引脚 */
} sv_bsp_can_config_info_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief BSP层CAN板载默认配置（每通道独立）
 * @note parm: 每通道独立的默认波特率、CANFD使能和工作模式，供上层获取默认参数
 *       rx_*: 本结构体兼作 sv_bsp_can_channel_init() 入参, 板载默认不预设 RX 滤波,
 *             显式置 NULL/0 —— 实际 RX ID 表由上层(Server)按帧格式分类 App 配置表
 *             (app_can.c: s_can_rx_config_items[]) 后填充
 */
static sv_bsp_can_default_cfg_t s_bsp_can_default_cfg[] = {
    {                                            /* CAN 通道0 */
        .parm = {
            .channel  = SV_BSP_CAN_CHANNEL0,
            .baudrate = SV_CAN_CH0_BAUDRATE_CFG,     /* 默认波特率: 500Kbps */
            .canfd_en = SV_CAN_CH0_CANFD_EN_CFG,     /* CANFD 使能: 关闭 */
            .mode     = SV_CAN_CH0_MODE_CFG,         /* 工作模式: 正常模式 */
        },
        .rx_std_id_list = SV_NULL,               /* 板载预设标准帧 RX ID 表: 无 */
        .rx_std_count   = 0U,
        .rx_ext_id_list = SV_NULL,               /* 板载预设扩展帧 RX ID 表: 无 */
        .rx_ext_count   = 0U,
    },
    {                                            /* CAN 通道1 */
        .parm = {
            .channel  = SV_BSP_CAN_CHANNEL1,
            .baudrate = SV_CAN_CH1_BAUDRATE_CFG,
            .canfd_en = SV_CAN_CH1_CANFD_EN_CFG,
            .mode     = SV_CAN_CH1_MODE_CFG,
        },
        .rx_std_id_list = SV_NULL,
        .rx_std_count   = 0U,
        .rx_ext_id_list = SV_NULL,
        .rx_ext_count   = 0U,
    },
};

/** @brief CAN配置信息数组 (以logical_channel为索引) */
static sv_bsp_can_config_info_t s_can_config_info[SV_BSP_CAN_CHANNEL_MAX];

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化CAN通道(引脚+调用HAL init + 创建接收队列)
 * @param cfg 板载默认配置 + 本次初始化入参指针 (输入)
 *            parm 为通道参数; rx_*_id_list/count 已由上层(Server)按帧格式分类后填充
 * @return SV_CAN_OK=成功, 其他=失败
 */
sv_can_err_t sv_bsp_can_channel_init(const sv_bsp_can_default_cfg_t *cfg)
{
    const sv_bsp_can_map_t   *channel_map;
    sv_hal_gpio_config_t      gpio_cfg;
    sv_hal_can_config_t       hal_cfg;
    sv_can_err_t              rtn_code;

    /* 参数检查 */
    if (cfg == SV_NULL) {
        return SV_CAN_ERROR_PARAM;
    }
    if (cfg->parm.channel >= SV_BSP_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_CHANNEL;
    }
    if ((cfg->rx_std_id_list == SV_NULL && cfg->rx_std_count != 0U) ||
        (cfg->rx_ext_id_list == SV_NULL && cfg->rx_ext_count != 0U)) {
        return SV_CAN_ERROR_PARAM;
    }
    if ((cfg->rx_std_count > SV_BSP_CAN_MAX_STD_IDS) ||
        (cfg->rx_ext_count > SV_BSP_CAN_MAX_EXT_IDS)) {
        return SV_CAN_ERROR_NO_MEMORY;
    }

    /* 获取通道映射信息 (logical→physical) */
    channel_map = sv_bsp_can_cfg_get_map(cfg->parm.channel);
    if (channel_map == SV_NULL) {
        return SV_CAN_ERROR_CHANNEL;
    }

    /* 配置 TX 引脚 */
    (void)memset(&gpio_cfg, 0, sizeof(gpio_cfg));
    gpio_cfg.gpio_pin            = channel_map->tx_pin;
    gpio_cfg.gpio_mode           = SV_GPIO_MODE_ALTERNATE;
    gpio_cfg.gpio_alternate_func = channel_map->tx_func;
    rtn_code = hal_gpio_init(&gpio_cfg);
    if (rtn_code != SV_IO_IN_OK) {
        return SV_CAN_ERROR_GPIO;
    }

    /* 配置 RX 引脚 */
    gpio_cfg.gpio_pin            = channel_map->rx_pin;
    gpio_cfg.gpio_mode           = SV_GPIO_MODE_ALTERNATE;
    gpio_cfg.gpio_alternate_func = channel_map->rx_func;
    rtn_code = hal_gpio_init(&gpio_cfg);
    if (rtn_code != SV_IO_IN_OK) {
        (void)hal_gpio_deinit_pin(channel_map->tx_pin);
        return SV_CAN_ERROR_GPIO;
    }

    /* 配置 STBY 引脚 (可选，有则配) */
    if (channel_map->stby_pin != 0U) {
        gpio_cfg.gpio_pin            = channel_map->stby_pin;
        gpio_cfg.gpio_mode           = SV_GPIO_MODE_ALTERNATE;
        gpio_cfg.gpio_alternate_func = channel_map->stby_func;
        (void)hal_gpio_init(&gpio_cfg);
    }

    /* 构建 HAL 层配置 */
    (void)memset(&hal_cfg, 0, sizeof(hal_cfg));
    hal_cfg.physical_channel = channel_map->physical_channel;
    hal_cfg.baudrate      = cfg->parm.baudrate;
    hal_cfg.canfd_en      = cfg->parm.canfd_en;
    hal_cfg.mode          = cfg->parm.mode;
    hal_cfg.std_id_list   = cfg->rx_std_id_list;
    hal_cfg.std_count     = cfg->rx_std_count;
    hal_cfg.ext_id_list   = cfg->rx_ext_id_list;
    hal_cfg.ext_count     = cfg->rx_ext_count;

    /* 调用 HAL 层单通道初始化 */
    rtn_code = hal_can_channel_init(&hal_cfg);
    if (rtn_code != SV_CAN_OK) {
        (void)hal_gpio_deinit_pin(channel_map->tx_pin);
        (void)hal_gpio_deinit_pin(channel_map->rx_pin);
        if (channel_map->stby_pin != 0U) {
            (void)hal_gpio_deinit_pin(channel_map->stby_pin);
        }
        return rtn_code;
    }

    /* 保存通道配置信息 */
    s_can_config_info[cfg->parm.channel].is_initialized   = 1;
    s_can_config_info[cfg->parm.channel].logical_channel  = cfg->parm.channel;
    s_can_config_info[cfg->parm.channel].physical_channel = channel_map->physical_channel;
    s_can_config_info[cfg->parm.channel].tx_pin           = channel_map->tx_pin;
    s_can_config_info[cfg->parm.channel].rx_pin           = channel_map->rx_pin;
    s_can_config_info[cfg->parm.channel].stby_pin         = channel_map->stby_pin;

    return SV_CAN_OK;
}

/**
 * @brief 反初始化单个CAN通道
 * @param channel 板载CAN通道号 (输入)
 * @return SV_CAN_OK=成功, 其他=失败
 */
sv_can_err_t sv_bsp_can_channel_deinit(sv_uint8_t channel)
{
    sv_bsp_can_config_info_t *ctx;

    /* 参数检查 */
    if (channel >= SV_BSP_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_CHANNEL;
    }

    ctx = &s_can_config_info[channel];

    /* 检查是否已初始化 */
    if (ctx->is_initialized == 0U) {
        return SV_CAN_OK;
    }

    /* 反初始化 HAL 层 */
    (void)hal_can_deinit(ctx->physical_channel);

    /* 反初始化 GPIO 引脚 */
    if (ctx->tx_pin != 0U) {
        (void)hal_gpio_deinit_pin(ctx->tx_pin);
    }
    if (ctx->rx_pin != 0U) {
        (void)hal_gpio_deinit_pin(ctx->rx_pin);
    }
    if (ctx->stby_pin != 0U) {
        (void)hal_gpio_deinit_pin(ctx->stby_pin);
    }

    /* 清除配置信息缓存 */
    (void)memset(ctx, 0, sizeof(sv_bsp_can_config_info_t));

    return SV_CAN_OK;
}

/**
 * @brief 获取CAN板载默认配置
 * @param channel CAN通道号
 * @return 默认配置指针，NULL表示通道号无效
 */
const sv_bsp_can_default_cfg_t *sv_bsp_can_get_default_cfg(sv_uint8_t channel)
{
    if (channel >= SV_BSP_CAN_CHANNEL_MAX) {
        return SV_NULL;
    }
    return &s_bsp_can_default_cfg[channel];
}

/**
 * @brief 从通道接收队列中读取一帧数据(Server层调用)
 * @param channel CAN通道号 (输入)
 * @param frame   输出帧缓冲区指针 (输出)
 * @return SV_CAN_OK=成功读到帧, SV_CAN_ERROR_FIFO_EMPTY=队列空, 其他=参数错误
 */
sv_can_err_t sv_bsp_can_read_msg(sv_uint8_t channel, sv_can_message_t *frame)
{
    sv_bsp_can_config_info_t *ctx;

    /* 参数检查 */
    if (channel >= SV_BSP_CAN_CHANNEL_MAX || frame == SV_NULL) {
        return SV_CAN_ERROR_PARAM;
    }

    ctx = &s_can_config_info[channel];

    /* 检查通道是否已初始化 */
    if (ctx->is_initialized == 0U) {
        return SV_CAN_ERROR_NOT_INIT;
    }

    /* 调用 HAL 层读取 (内部处理 RX 就绪信号量等待, 不暴露超时参数) */
    return hal_can_read_msg(ctx->physical_channel, frame);
}

/**
 * @brief 发送CAN消息(通道映射+调用HAL写入TX FIFO)
 * @param channel CAN逻辑通道号 (输入)
 * @param frame   待发送的CAN帧指针 (输入)
 * @return SV_CAN_OK=成功, 其他=失败
 */
sv_can_err_t sv_bsp_can_write_msg(sv_uint8_t channel, const sv_can_message_t *frame)
{
    sv_bsp_can_config_info_t *ctx;

    /* 参数检查 */
    if (channel >= SV_BSP_CAN_CHANNEL_MAX || frame == SV_NULL) {
        return SV_CAN_ERROR_PARAM;
    }

    ctx = &s_can_config_info[channel];

    /* 检查通道是否已初始化 */
    if (ctx->is_initialized == 0U) {
        return SV_CAN_ERROR_NOT_INIT;
    }

    /* 调用 HAL 层发送 */
    return hal_can_write_msg(ctx->physical_channel, frame);
}

/**
 * @brief 启动CAN通道(使能中断, 开始接收数据)
 * @param channel CAN通道号 (输入)
 * @return SV_CAN_OK=成功, 其他=失败
 */
sv_can_err_t sv_bsp_can_start(sv_uint8_t channel)
{
    sv_bsp_can_config_info_t *ctx;

    /* 参数检查 */
    if (channel >= SV_BSP_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_CHANNEL;
    }

    ctx = &s_can_config_info[channel];

    /* 检查通道是否已初始化 */
    if (ctx->is_initialized == 0U) {
        return SV_CAN_ERROR_NOT_INIT;
    }

    /* 调用 HAL 层启动 (使能NVIC中断) */
    return hal_can_start(ctx->physical_channel);
}

/**
 * @brief 停止CAN通道(禁用中断, 停止接收数据)
 * @param channel CAN通道号 (输入)
 * @return SV_CAN_OK=成功, 其他=失败
 */
sv_can_err_t sv_bsp_can_stop(sv_uint8_t channel)
{
    sv_bsp_can_config_info_t *ctx;

    /* 参数检查 */
    if (channel >= SV_BSP_CAN_CHANNEL_MAX) {
        return SV_CAN_ERROR_CHANNEL;
    }

    ctx = &s_can_config_info[channel];

    /* 检查通道是否已初始化 */
    if (ctx->is_initialized == 0U) {
        return SV_CAN_ERROR_NOT_INIT;
    }

    /* 调用 HAL 层停止 (禁能NVIC中断) */
    return hal_can_stop(ctx->physical_channel);
}

/**
 * @brief 查询CAN发送邮箱是否空闲(可写入)
 * @param channel CAN逻辑通道号 (输入)
 * @return SV_TRUE: 发送邮箱空闲(可写), SV_FALSE: 邮箱忙/通道未初始化/无效
 *
 * @note 供 Server 层发送前查询: 空闲才调用 sv_bsp_can_write_msg 下发,
 *       避免写时触发 HAL_BUSY; 忙时帧留在 Server TX 队列, 下个周期再试。
 */
sv_bool_t sv_bsp_can_is_tx_idle(sv_uint8_t channel)
{
    sv_bsp_can_config_info_t *ctx;

    /* 参数检查 */
    if (channel >= SV_BSP_CAN_CHANNEL_MAX) {
        return SV_FALSE;
    }

    ctx = &s_can_config_info[channel];

    /* 检查通道是否已初始化 */
    if (ctx->is_initialized == 0U) {
        return SV_FALSE;
    }

    /* 转发 HAL 层查询 */
    return hal_can_is_tx_idle(ctx->physical_channel);
}






