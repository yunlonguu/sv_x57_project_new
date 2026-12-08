/**
 * @file sv_server_pwm_out.c
 * @brief PWM输出服务层实现，提供PWM输出的频率和占空比设置服务
 * @date 2026-03-20
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */

#include "sv_server_pwm_out.h"
#include "sv_bsp_pwm_out.h"

#include "common_log.h"

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief PWM输出服务层全局变量集合 (统一收纳本文件所有文件级变量, 便于管理查看)
 */
typedef struct {
    sv_bool_t s_channel_initialized[BSP_PWM_OUT_CHANNEL_MAX]; /* PWM通道初始化状态标志(下标=通道号) */
} s_pwm_out_var_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief PWM输出服务层全局变量 */
static s_pwm_out_var_t s_pwm_out_var = {
    .s_channel_initialized = {SV_FALSE},
};

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化PWM输出服务
 * @return 0:成功，其他:失败
 *
 * @details 此函数执行以下操作：
 *   1. 初始化服务层内部数据结构
 *   2. 调用BSP层初始化接口
 *
 * @note 初始化完成后，需调用 sv_server_pwm_out_channel_init 配置具体通道
 */
sv_pwm_err_t sv_server_pwm_out_init(void)
{
    sv_pwm_err_t ret;

    /* 调用BSP层初始化PWM输出模块数据结构 */
    ret = sv_bsp_pwm_out_init();
    if (ret != SV_PWM_OK) {
        SV_LOG_INFO("PWM服务初始化失败，BSP层返回: %d", ret);
        return ret;
    }

    return SV_PWM_OK;
}

/**
 * @brief 配置PWM输出通道
 * @param cfg PWM通道配置结构体指针，包含通道号、频率、占空比
 * @return 0:成功，其他:失败
 *
 * @details 此函数执行以下操作：
 *   1. 参数校验（cfg非空、通道号范围、频率上限、占空比上限）
 *   2. 调用BSP层配置通道硬件
 *   3. 设置初始频率和占空比
 *
 * @note 需先调用 sv_server_pwm_out_init 完成服务初始化
 */
sv_pwm_err_t sv_server_pwm_out_channel_init(const sv_server_pwm_out_default_cfg_t *cfg)
{
    sv_pwm_err_t ret;

    /* 参数校验：cfg非空 */
    if (cfg == NULL) {
        SV_LOG_INFO("PWM通道配置失败：cfg为空指针");
        return SV_PWM_ERROR_PARAM;
    }

    /* 参数校验：通道号范围 */
    if (cfg->parm.channel >= BSP_PWM_OUT_CHANNEL_MAX) {
        SV_LOG_INFO("PWM通道配置失败：通道号 %d 超出范围(0~%d)",
               cfg->parm.channel, BSP_PWM_OUT_CHANNEL_MAX - 1);
        return SV_PWM_ERROR_PARAM;
    }

    /* 检查是否已初始化 */
    if (s_pwm_out_var.s_channel_initialized[cfg->parm.channel]) {
        return SV_PWM_OK;
    }

    /* 参数校验：频率上限 */
    if (cfg->parm.frequency_hz > SV_PWM_OUT_FREQUENCY_MAX) {
        SV_LOG_INFO("PWM通道配置失败：频率 %d Hz 超出最大允许值 %d Hz",
               (int)cfg->parm.frequency_hz, SV_PWM_OUT_FREQUENCY_MAX);
        return SV_PWM_ERROR_FREQUENCY;
    }

    /* 参数校验：占空比上限 */
    if (cfg->parm.duty_cycle > SV_PWM_OUT_DUTY_MAX) {
        SV_LOG_INFO("PWM通道配置失败：占空比 %d 超出范围(0~%d)",
               cfg->parm.duty_cycle, SV_PWM_OUT_DUTY_MAX);
        return SV_PWM_ERROR_PARAM;
    }

    /* 调用BSP层配置通道硬件（GPIO复用 + HAL层PWM初始化，通用配置整体下传） */
    sv_bsp_pwm_out_default_cfg_t bsp_cfg = {
        .parm = cfg->parm
    };
    ret = sv_bsp_pwm_out_channel_init(&bsp_cfg);
    if (ret != SV_PWM_OK) {
        SV_LOG_INFO("PWM通道配置失败：BSP层返回 %d", ret);
        return ret;
    }

    s_pwm_out_var.s_channel_initialized[cfg->parm.channel] = SV_TRUE;

    return SV_PWM_OK;
}

/**
 * @brief 启动所有PWM输出通道
 * @return 0:成功，其他:失败
 *
 * @details 遍历所有已配置通道并调用BSP层启动PWM输出
 * @note 需先调用 sv_server_pwm_out_channel_init 完成通道配置
 */
sv_pwm_err_t sv_server_pwm_out_start(void)
{
    sv_uint8_t i;
    sv_pwm_err_t ret;

    for (i = 0U; i < BSP_PWM_OUT_CHANNEL_MAX; i++) {
        if (!s_pwm_out_var.s_channel_initialized[i]) {
            continue;
        }

        ret = sv_bsp_pwm_out_start(i);
        if (ret != SV_PWM_OK) {
            SV_LOG_INFO("[ERROR] [PWM] sv_server_pwm_out_start: BSP start failed (err: %d, channel: %d)",
                     ret, i);
            return ret;
        }
    }

    return SV_PWM_OK;
}

/**
 * @brief 停止所有PWM输出通道
 * @return 0:成功，其他:失败
 *
 * @details 遍历所有已配置通道并调用BSP层停止PWM输出
 */
sv_pwm_err_t sv_server_pwm_out_stop(void)
{
    sv_uint8_t i;

    for (i = 0U; i < BSP_PWM_OUT_CHANNEL_MAX; i++) {
        if (s_pwm_out_var.s_channel_initialized[i]) {
            sv_bsp_pwm_out_stop(i);
        }
    }

    return SV_PWM_OK;
}

/**
 * @brief 设置PWM输出频率
 * @param pwm_channel PWM通道号
 * @param frequency 频率值（Hz）
 * @return 0:成功，-1:失败（频率超出最大允许值）
 * 
 * @details 此函数执行以下操作：
 *   1. 检查频率是否超出最大允许值
 *   2. 调用BSP层设置PWM频率
 * 
 * @note 频率范围：0 ~ SV_PWM_OUT_FREQUENCY_MAX
 */
sv_pwm_err_t sv_server_pwm_out_set_frequency(sv_uint8_t pwm_channel, sv_uint32_t frequency)
{
    sv_pwm_err_t ret;

    /* 参数校验 */
    if (frequency > SV_PWM_OUT_FREQUENCY_MAX) {
        SV_LOG_INFO("设置的PWM频率超出最大允许频率");
        return SV_PWM_ERROR_FREQUENCY;
    }

    /* 调用BSP层设置频率 */
    ret = sv_bsp_pwm_out_set_frequency(pwm_channel, frequency);
    if (ret != SV_PWM_OK) {
        SV_LOG_INFO("PWM频率设置失败：BSP层返回 %d", ret);
        return ret;
    }

    return SV_PWM_OK;
}

/**
 * @brief 设置PWM输出占空比
 * @param pwm_channel PWM通道号
 * @param duty 占空比值（0~100，表示0%~100%）
 * @return 0:成功
 * 
 * @details 此函数执行以下操作：
 *   1. 限制占空比范围（最大100）
 *   2. 调用BSP层设置PWM占空比
 * 
 * @note 占空比范围：0 ~ 100，对应 0% ~ 100%
 * @note 例如：duty=50 表示50%占空比
 */
sv_pwm_err_t sv_server_pwm_out_set_duty(sv_uint8_t pwm_channel, sv_uint16_t duty)
{
    sv_pwm_err_t ret;

    /* 限制占空比范围 */
    if (duty > SV_PWM_OUT_DUTY_MAX) {
        duty = SV_PWM_OUT_DUTY_MAX;
    }

    /* 调用BSP层设置占空比 */
    ret = sv_bsp_pwm_out_set_duty(pwm_channel, duty);
    if (ret != SV_PWM_OK) {
        SV_LOG_INFO("PWM占空比设置失败：BSP层返回 %d", ret);
        return ret;
    }

    return SV_PWM_OK;
}

/**
 * @brief 反初始化PWM输出通道
 * @param pwm_channel PWM通道号
 * @return 0:成功，其他:失败
 * @details 调用BSP层反初始化，释放指定通道的硬件资源
 */
sv_pwm_err_t sv_server_pwm_out_channel_deinit(sv_uint8_t pwm_channel)
{
    sv_pwm_err_t ret;

    /* 参数校验：通道号有效性 */
    if (pwm_channel >= BSP_PWM_OUT_CHANNEL_MAX) {
        SV_LOG_INFO("PWM反初始化失败：通道号 %d 超出范围", pwm_channel);
        return SV_PWM_ERROR_PARAM;
    }

    ret = sv_bsp_pwm_out_channel_deinit(pwm_channel);
    if (ret != SV_PWM_OK) {
        SV_LOG_INFO("PWM通道反初始化失败：BSP层返回 %d", ret);
        return ret;
    }

    s_pwm_out_var.s_channel_initialized[pwm_channel] = SV_FALSE;

    return SV_PWM_OK;
}

/**
 * @brief 获取PWM输出板载默认配置
 * @param channel PWM通道号
 * @return 默认配置指针，NULL表示通道号无效
 * @note 从BSP层读取默认值并赋值到Server层结构体，类型完全解耦
 * @warning 使用 static 局部缓冲区返回指针，非线程安全，仅限单线程调用
 */
const sv_server_pwm_out_default_cfg_t *sv_server_pwm_out_get_default_cfg(sv_uint8_t channel)
{
    static sv_server_pwm_out_default_cfg_t s_cfg;
    const sv_bsp_pwm_out_default_cfg_t *bsp_cfg = sv_bsp_pwm_out_get_default_cfg(channel);

    if (bsp_cfg == NULL) {
        return NULL;
    }

    /* 通用配置参数整体取自BSP板级默认值 (含通道号/频率/占空比/极性等) */
    s_cfg.parm = bsp_cfg->parm;

    return &s_cfg;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */
