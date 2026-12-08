#ifndef HAL_PWM_H
#define HAL_PWM_H
#include "common_log.h"
#include "common_typedefs.h"
#include "hal_common_pwm.h"
#include "common_gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */

#define EXTERN_SV_HAL_PWM extern

/** @brief PWM逻辑通道最大数 (BSP层最多8通道) */
#define SV_HAL_PWM_CHANNEL_MAX     32

/** @brief PWM硬件资源表条目数 (7个定时器 × 4通道) */
#define SV_HAL_PWM_RESOURCE_MAX    28

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: HAL 层类型 (sv_hal_pwm_config_t) 已上移至 hal_common_pwm.h,
 *     本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化PWM模块
 * @retval SV_PWM_OK 成功
 * @details 复位模块内部软件状态(各通道运行字段 + 定时器Base初始化守卫),
 *          应在通道初始化前调用一次;
 *          定时器时钟/Base 配置由 hal_pwm_channel_init 按通道完成
 */
EXTERN_SV_HAL_PWM sv_pwm_err_t hal_pwm_init(void);

/**
 * @brief 配置并使能单个PWM通道(定时器时钟/Base + 通道极性 + 周期占空比)
 * @param[in] cfg PWM通道配置参数指针 (内含 logical_channel + physical_ch)
 * @retval SV_PWM_OK 成功
 * @retval SV_PWM_ERROR_PARAM 参数错误
 * @retval SV_PWM_ERROR 定时器Base/时钟源/通道配置失败
 * @retval SV_PWM_ERROR_FREQUENCY 频率为0
 */
EXTERN_SV_HAL_PWM sv_pwm_err_t hal_pwm_channel_init(const sv_hal_pwm_config_t *cfg);

/**
 * @brief 反初始化PWM模块
 * @param[in] physical_ch 统一物理通道号 (0~27)
 * @retval 0 成功
 * @retval -1 参数错误(physical_ch越界)
 * @note 禁用PWM输出并清除运行时状态, 设备句柄保留以便下次复用
 */
EXTERN_SV_HAL_PWM sv_pwm_err_t hal_pwm_deinit(sv_uint8_t physical_ch);

/**
 * @brief 设置PWM输出频率
 * @param[in] physical_ch 统一物理通道号 (0~27)
 * @param[in] freq 目标频率(Hz), 范围 1~1000000
 * @retval SV_PWM_OK 成功
 * @retval SV_PWM_ERROR_PARAM 参数错误或未初始化
 * @note 更新频率的同时按当前占空比重新计算脉宽, 频率为0时返回错误
 */
EXTERN_SV_HAL_PWM sv_pwm_err_t hal_pwm_out_set_frequency(sv_uint8_t physical_ch, sv_uint32_t freq);

/**
 * @brief 设置PWM输出占空比
 * @param[in] physical_ch 统一物理通道号 (0~27)
 * @param[in] duty 占空比(0-100, 表示0%-100%), 超出上限自动钳位到100
 * @retval SV_PWM_OK 成功
 * @retval SV_PWM_ERROR_PARAM 参数错误或未初始化
 */
EXTERN_SV_HAL_PWM sv_pwm_err_t hal_pwm_out_set_duty(sv_uint8_t physical_ch, sv_uint16_t duty);

/**
 * @brief 启动PWM输出
 * @param[in] physical_ch 统一物理通道号 (0~27)
 * @retval SV_PWM_OK 成功
 * @retval SV_PWM_ERROR_PARAM 参数错误或未初始化
 * @note O(1)直接索引资源表, 未初始化时返回错误
 */
EXTERN_SV_HAL_PWM sv_pwm_err_t hal_pwm_start(sv_uint8_t physical_ch);

/**
 * @brief 停止PWM输出
 * @param[in] physical_ch 统一物理通道号 (0~27)
 * @retval SV_PWM_OK 成功
 * @retval SV_PWM_ERROR_PARAM 参数错误或未初始化
 * @note O(1)直接索引资源表, 未初始化时返回错误
 */
EXTERN_SV_HAL_PWM sv_pwm_err_t hal_pwm_stop(sv_uint8_t physical_ch);

#ifdef __cplusplus
}
#endif

#endif /* HAL_PWM_H */
