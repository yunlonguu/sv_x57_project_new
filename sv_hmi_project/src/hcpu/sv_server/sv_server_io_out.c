/**
 * @file sv_server_io_out.c
 * @brief IO输出服务层实现，提供IO输出的配置信息获取服务
 * @date 2026-03-20
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_server_io_out.h"
#include "sv_bsp_io_out.h"

#include "common_log.h"

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief IO输出服务层全局变量集合 (统一收纳本文件所有文件级变量, 便于管理查看)
 */
typedef struct {
    sv_bool_t io_out_run_enable;                            /* 数字输出运行使能标志 */
    sv_bool_t s_channel_initialized[SERVER_IO_OUT_PIN_MAX]; /* 通道初始化标志(下标=通道号) */
} s_io_out_var_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief IO输出服务层全局变量 */
static s_io_out_var_t s_io_out_var = {
    .io_out_run_enable     = SV_FALSE,
    .s_channel_initialized = {SV_FALSE},
};

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化IO输出服务模块
 * @retval SV_IO_IN_OK:成功, 其他:失败
 * @details 级联调用 BSP 层初始化，加载引脚配置表并初始化所有 IO 输出引脚
 */
sv_io_in_err_t sv_server_io_out_init(void)
{
    sv_io_in_err_t ret = sv_bsp_io_out_init();
    if (ret != SV_IO_IN_OK) {
        SV_LOG_INFO("[ERROR] [IO_OUT] sv_server_io_out_init: BSP init failed (err: %d)", ret);
        return ret;
    }

    SV_LOG_INFO("[INFO] [IO_OUT] sv_server_io_out_init: OK");
    return SV_IO_IN_OK;
}

/**
 * @brief 配置数字输出引脚
 * @param cfg 引脚配置参数指针
 * @retval SV_IO_IN_OK             成功
 * @retval SV_IO_IN_ERROR_PARAM    参数错误
 * @retval SV_IO_IN_ERROR_CHANNEL_INVALID IO序号超出范围
 * @retval SV_IO_IN_ERROR_BSP_FAIL BSP层配置失败
 *
 * @details 此函数执行以下操作：
 *   1. 参数校验
 *   2. 将server层配置转换为BSP层配置
 *   3. 调用BSP层配置引脚
 *   4. 设置初始电平
 */
sv_io_in_err_t sv_server_io_out_channel_init(sv_server_io_out_default_cfg_t *cfg)
{
    sv_io_in_err_t status;
    sv_bsp_io_out_default_cfg_t pin_out_cfg = {0};
    sv_uint32_t channel;

    if (cfg == NULL) {
        SV_LOG_INFO("[ERROR] [IO_OUT] sv_server_io_out_channel_init: cfg is NULL");
        return SV_IO_IN_ERROR_PARAM;
    }

    channel = cfg->parm.channel;
    if (channel >= SERVER_IO_OUT_PIN_MAX) {
        SV_LOG_INFO("[ERROR] [IO_OUT] sv_server_io_out_channel_init: channel %d exceeds max %d",
                    channel, SERVER_IO_OUT_PIN_MAX);
        return SV_IO_IN_ERROR_CHANNEL_INVALID;
    }

    if (s_io_out_var.s_channel_initialized[channel]) {
        return SV_IO_IN_OK;
    }

    /* 通用配置整体下传 (物理引脚号由BSP层板级映射表提供) */
    pin_out_cfg.parm = cfg->parm;

    status = sv_bsp_io_out_channel_init(&pin_out_cfg);
    if (status != SV_IO_IN_OK) {
        SV_LOG_INFO("[ERROR] [IO_OUT] sv_server_io_out_channel_init: BSP config failed (err: %d)", status);
        return status;
    }

    /* 设置初始电平 */
    if (cfg->parm.gpio_init_level == SV_GPIO_LEVEL_HIGH ||
        cfg->parm.gpio_init_level == SV_GPIO_LEVEL_LOW) {
        (void)sv_bsp_io_out_write_level((sv_bsp_io_out_channel_t)channel,
                                        cfg->parm.gpio_init_level);
    }

    s_io_out_var.s_channel_initialized[channel] = SV_TRUE;

    return SV_IO_IN_OK;
}

/**
 * @brief 获取IO输出板载默认配置
 * @param channel IO输出逻辑通道号
 * @return 默认配置指针, NULL表示通道号无效
 * @note 通用配置参数取自BSP板级默认值; 返回指向内部static缓冲区的指针, 非线程安全
 */
const sv_server_io_out_default_cfg_t *sv_server_io_out_get_default_cfg(sv_uint8_t channel)
{
    static sv_server_io_out_default_cfg_t s_cfg;
    const sv_bsp_io_out_default_cfg_t *bsp_cfg = sv_bsp_io_out_get_default_cfg(channel);

    if (bsp_cfg == SV_NULL) {
        return SV_NULL;
    }

    /* 通用配置参数整体取自BSP板级默认值 (含通道号/初始电平/上下拉/输出类型) */
    s_cfg.parm         = bsp_cfg->parm;
    s_cfg.parm.channel = channel;

    return &s_cfg;
}

/**
 * @brief 启动数字输出服务
 * @retval SV_IO_IN_OK:成功
 */
sv_io_in_err_t sv_server_io_out_start(void)
{
    s_io_out_var.io_out_run_enable = SV_TRUE;
    return SV_IO_IN_OK;
}

/**
 * @brief 停止数字输出服务
 * @retval SV_IO_IN_OK:成功
 */
sv_io_in_err_t sv_server_io_out_stop(void)
{
    s_io_out_var.io_out_run_enable = SV_FALSE;
    return SV_IO_IN_OK;
}

/**
 * @brief 设置IO输出引脚电平
 * @param number IO序号
 * @param level  目标电平
 * @retval SV_IO_IN_OK                 成功
 * @retval SV_IO_IN_ERROR_CHANNEL_INVALID IO序号超出范围
 * @retval SV_IO_IN_ERROR_PARAM        无效的电平值
 * @retval SV_IO_IN_ERROR_BSP_FAIL     BSP层写入失败
 *
 * @details 校验参数后透传调用BSP层写电平接口
 */
sv_io_in_err_t sv_server_io_out_write_level(sv_uint32_t number, sv_gpio_level_t level)
{
    sv_io_in_err_t status;

    if (number >= SERVER_IO_OUT_PIN_MAX) {
        SV_LOG_INFO("[ERROR] [IO_OUT] sv_server_io_out_write_level: number %d exceeds max", number);
        return SV_IO_IN_ERROR_CHANNEL_INVALID;
    }

    if (level != SV_GPIO_LEVEL_LOW && level != SV_GPIO_LEVEL_HIGH) {
        SV_LOG_INFO("[ERROR] [IO_OUT] sv_server_io_out_write_level: invalid level");
        return SV_IO_IN_ERROR_PARAM;
    }

    status = sv_bsp_io_out_write_level((sv_bsp_io_out_channel_t)number, level);
    if (status != SV_IO_IN_OK) {
        SV_LOG_INFO("[ERROR] [IO_OUT] sv_server_io_out_write_level: BSP write failed (err: %d)", status);
        return status;
    }

    return SV_IO_IN_OK;
}

/**
 * @brief 翻转IO输出引脚电平
 * @param number IO序号
 * @retval SV_IO_IN_OK                 成功
 * @retval SV_IO_IN_ERROR_CHANNEL_INVALID IO序号超出范围
 * @retval SV_IO_IN_ERROR_BSP_FAIL     BSP层翻转失败
 *
 * @details 校验参数后透传调用BSP层翻转电平接口
 */
sv_io_in_err_t sv_server_io_out_toggle_level(sv_uint32_t number)
{
    sv_io_in_err_t status;

    if (number >= SERVER_IO_OUT_PIN_MAX) {
        SV_LOG_INFO("[ERROR] [IO_OUT] sv_server_io_out_toggle_level: number %d exceeds max", number);
        return SV_IO_IN_ERROR_CHANNEL_INVALID;
    }

    status = sv_bsp_io_out_toggle_level((sv_bsp_io_out_channel_t)number);
    if (status != SV_IO_IN_OK) {
        SV_LOG_INFO("[ERROR] [IO_OUT] sv_server_io_out_toggle_level: BSP toggle failed (err: %d)", status);
        return status;
    }

    return SV_IO_IN_OK;
}

/**
 * @brief 读取IO输出引脚电平
 * @param number IO序号
 * @param level  输出电平(出参)
 * @retval SV_IO_IN_OK                 成功
 * @retval SV_IO_IN_ERROR_PARAM        参数错误
 * @retval SV_IO_IN_ERROR_CHANNEL_INVALID IO序号超出范围
 * @retval SV_IO_IN_ERROR_BSP_FAIL     BSP层读取失败
 *
 * @details 校验参数后透传调用BSP层读电平接口
 */
sv_io_in_err_t sv_server_io_out_read_level(sv_uint32_t number, sv_gpio_level_t *level)
{
    sv_io_in_err_t status;

    if (level == NULL) {
        SV_LOG_INFO("[ERROR] [IO_OUT] sv_server_io_out_read_level: level ptr is NULL");
        return SV_IO_IN_ERROR_PARAM;
    }

    if (number >= SERVER_IO_OUT_PIN_MAX) {
        SV_LOG_INFO("[ERROR] [IO_OUT] sv_server_io_out_read_level: number %d exceeds max", number);
        return SV_IO_IN_ERROR_CHANNEL_INVALID;
    }

    status = sv_bsp_io_out_read_level((sv_bsp_io_out_channel_t)number, level);
    if (status != SV_IO_IN_OK) {
        SV_LOG_INFO("[ERROR] [IO_OUT] sv_server_io_out_read_level: BSP read failed (err: %d)", status);
        return status;
    }

    return SV_IO_IN_OK;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */
