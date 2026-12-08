/**
 * @file hal_gpio.c
 * @brief SF32LB57X GPIO 抽象层实现
 * @date 2026-12-04
 * @note 57x 独立实现：仅 GPIOA / PA00~PA57 / hwp_gpio1。
 *       内部通过 hal_gpio_cfg.c 的静态映射表完成 BSP 引脚号、PAD、GPIO 控制器、
 *       组内编号和复用功能号的转换，不再使用 58x 的 GPIOB/PB 偏移路径。
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "bsp_board.h"
#include "hal_gpio.h"
#include "hal_gpio_cfg.h"
#include "common_gpio.h"
#include <stddef.h>

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */
/** @brief 57x SDK 板级 pinmux 统一使用 HCPU 通道 */
#define SV_HAL_GPIO_HCPU_CH          (1)

/** @brief 复用功能查表无效值 */
#define SV_HAL_GPIO_ALT_INVALID      (0xFFFFU)

/* ======================================================================
 * 私有函数前向声明 (Forward Declarations)
 * ====================================================================== */
static sv_bool_t sv_hal_gpio_find_index(sv_uint32_t pin_id, sv_uint8_t *index);
static int sv_hal_gpio_pin_flags(sv_gpio_pull_t pull);
static uint32_t sv_hal_gpio_init_mode(sv_gpio_mode_t mode, sv_gpio_out_type_t out_type);
static sv_io_in_err_t sv_hal_gpio_get_alt(sv_uint32_t index,
                                          sv_gpio_alternate_func_t func,
                                          sv_uint16_t *alt);

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief 根据 BSP 引脚号查找映射表索引
 */
static sv_bool_t sv_hal_gpio_find_index(sv_uint32_t pin_id, sv_uint8_t *index)
{
    sv_uint8_t i;

    if (index == NULL) {
        return SV_FALSE;
    }

    for (i = 0U; i < hal_gpio_get_pin_max(); ++i) {
        if (hal_gpio_get_pin_number(i) == (sv_uint8_t)pin_id) {
            *index = i;
            return SV_TRUE;
        }
    }

    return SV_FALSE;
}

/**
 * @brief 将工程上下拉枚举转换为 HAL_PIN_Set 的 flags
 */
static int sv_hal_gpio_pin_flags(sv_gpio_pull_t pull)
{
    int flags;

    switch (pull) {
        case SV_GPIO_PULL_UP:   flags = PIN_PULLUP;   break;
        case SV_GPIO_PULL_DOWN: flags = PIN_PULLDOWN; break;
        default:                flags = PIN_NOPULL;   break;
    }

    return flags;
}

/**
 * @brief 将工程 GPIO 模式转换为 HAL_GPIO_Init 的 Mode
 */
static uint32_t sv_hal_gpio_init_mode(sv_gpio_mode_t mode, sv_gpio_out_type_t out_type)
{
    uint32_t hal_mode;

    switch (mode) {
        case SV_GPIO_MODE_INPUT:
            hal_mode = GPIO_MODE_INPUT;
            break;

        case SV_GPIO_MODE_OUTPUT:
            hal_mode = (out_type == SV_GPIO_OUT_TYPE_OD)
                       ? GPIO_MODE_OUTPUT_OD : GPIO_MODE_OUTPUT;
            break;

        default:
            hal_mode = GPIO_MODE_INPUT;
            break;
    }

    return hal_mode;
}

/**
 * @brief 查找引脚的 pin_function 复用值
 */
static sv_io_in_err_t sv_hal_gpio_get_alt(sv_uint32_t index,
                                          sv_gpio_alternate_func_t func,
                                          sv_uint16_t *alt)
{
    sv_uint16_t alt_value = SV_HAL_GPIO_ALT_INVALID;
    sv_uint32_t pin_index = index;

    if (alt == NULL) {
        return SV_IO_IN_ERROR_PARAM;
    }

    (void)hal_gpio_get_fun_ctl_config(&pin_index, func, &alt_value);
    if (alt_value == SV_HAL_GPIO_ALT_INVALID) {
        return SV_IO_IN_ERROR;
    }

    *alt = alt_value;
    return SV_IO_IN_OK;
}

/* ======================================================================
 * 对外函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化 GPIO 引脚 (SF32LB57X)
 */
sv_io_in_err_t hal_gpio_init(const sv_hal_gpio_config_t *cfg)
{
    sv_uint8_t index;
    sv_uint8_t group;
    sv_uint16_t pin_num;
    sv_uint16_t gpio_reg;
    sv_uint16_t alt_value = SV_HAL_GPIO_ALT_INVALID;
    GPIO_TypeDef *gpio;
    GPIO_InitTypeDef gpio_init;
    sv_io_in_err_t ret;
    int flags;
    int sdk_ret;

    if (cfg == NULL) {
        return SV_IO_IN_ERROR_PARAM;
    }

    if (sv_hal_gpio_find_index(cfg->gpio_pin, &index) != SV_TRUE) {
        return SV_IO_IN_ERROR;
    }

    group = hal_gpio_get_pin_group(index);
    if (group != 0U) {
        /* 57x 仅 GPIOA */
        return SV_IO_IN_ERROR;
    }

    pin_num = hal_gpio_get_gpio_pin_number(index);
    gpio_reg = hal_gpio_get_pin_reg(index);
    gpio = (GPIO_TypeDef *)hal_gpio_get_pin_conter_type(index);
    if (gpio == NULL) {
        return SV_IO_IN_ERROR;
    }

    flags = sv_hal_gpio_pin_flags(cfg->gpio_pull);

    switch (cfg->gpio_mode) {
        case SV_GPIO_MODE_INPUT:
        case SV_GPIO_MODE_OUTPUT:
        {
            /* 普通 GPIO 输入/输出先切回 GPIO 功能 */
            ret = sv_hal_gpio_get_alt(index, SV_GPIO_AF_GPIO, &alt_value);
            if (ret != SV_IO_IN_OK) {
                return ret;
            }

            sdk_ret = HAL_PIN_Set(gpio_reg, (pin_function)alt_value, flags, SV_HAL_GPIO_HCPU_CH);
            if (sdk_ret < 0) {
                SV_LOG_INFO("[HAL_GPIO] HAL_PIN_Set GPIO failed: pin=%u, reg=%u, ret=%d",
                            (unsigned int)cfg->gpio_pin, (unsigned int)gpio_reg, sdk_ret);
                return SV_IO_IN_ERROR;
            }

            gpio_init.Pin  = pin_num;
            gpio_init.Mode = sv_hal_gpio_init_mode(cfg->gpio_mode, cfg->gpio_out_type);
            gpio_init.Pull = GPIO_NOPULL; /* 上下拉已由 HAL_PIN_Set 配置 */
            HAL_GPIO_Init(gpio, &gpio_init);

            if (cfg->gpio_mode == SV_GPIO_MODE_OUTPUT) {
                HAL_GPIO_WritePin(gpio, pin_num,
                                  (cfg->gpio_level == SV_GPIO_LEVEL_HIGH)
                                  ? GPIO_PIN_SET : GPIO_PIN_RESET);
            }

            SV_LOG_INFO("[HAL_GPIO] init pin=%u, mode=%u, reg=%u, gpio_pin=%u, flags=%d",
                        (unsigned int)cfg->gpio_pin, (unsigned int)cfg->gpio_mode,
                        (unsigned int)gpio_reg, (unsigned int)pin_num, flags);
            return SV_IO_IN_OK;
        }

        case SV_GPIO_MODE_ALTERNATE:
        {
            ret = sv_hal_gpio_get_alt(index, cfg->gpio_alternate_func, &alt_value);
            if (ret != SV_IO_IN_OK) {
                SV_LOG_INFO("[HAL_GPIO] alt not found: pin=%u, func=%u",
                            (unsigned int)cfg->gpio_pin, (unsigned int)cfg->gpio_alternate_func);
                return ret;
            }

            sdk_ret = HAL_PIN_Set(gpio_reg, (pin_function)alt_value, flags, SV_HAL_GPIO_HCPU_CH);
            if (sdk_ret < 0) {
                SV_LOG_INFO("[HAL_GPIO] HAL_PIN_Set alternate failed: pin=%u, func=%u, alt=%u, ret=%d",
                            (unsigned int)cfg->gpio_pin, (unsigned int)cfg->gpio_alternate_func,
                            (unsigned int)alt_value, sdk_ret);
                return SV_IO_IN_ERROR;
            }

            SV_LOG_INFO("[HAL_GPIO] init alternate: pin=%u, func=%u, alt=%u, reg=%u, flags=%d",
                        (unsigned int)cfg->gpio_pin, (unsigned int)cfg->gpio_alternate_func,
                        (unsigned int)alt_value, (unsigned int)gpio_reg, flags);
            return SV_IO_IN_OK;
        }

        case SV_GPIO_MODE_ANALOG:
        {
            sdk_ret = HAL_PIN_Set_Analog(gpio_reg, SV_HAL_GPIO_HCPU_CH);
            if (sdk_ret < 0) {
                SV_LOG_INFO("[HAL_GPIO] HAL_PIN_Set_Analog failed: pin=%u, reg=%u, ret=%d",
                            (unsigned int)cfg->gpio_pin, (unsigned int)gpio_reg, sdk_ret);
                return SV_IO_IN_ERROR;
            }

            SV_LOG_INFO("[HAL_GPIO] init analog: pin=%u, reg=%u",
                        (unsigned int)cfg->gpio_pin, (unsigned int)gpio_reg);
            return SV_IO_IN_OK;
        }

        default:
            return SV_IO_IN_OK;
    }
}

/**
 * @brief 反初始化 GPIO 引脚：恢复 GPIO 功能 + 输入模式
 */
sv_io_in_err_t hal_gpio_deinit_pin(const sv_uint32_t pin)
{
    sv_uint8_t index;
    sv_uint16_t pin_num;
    sv_uint16_t gpio_reg;
    sv_uint16_t alt_value = SV_HAL_GPIO_ALT_INVALID;
    GPIO_TypeDef *gpio;
    GPIO_InitTypeDef gpio_init;
    sv_io_in_err_t ret;
    int sdk_ret;

    if (sv_hal_gpio_find_index(pin, &index) != SV_TRUE) {
        return SV_IO_IN_ERROR;
    }

    if (hal_gpio_get_pin_group(index) != 0U) {
        return SV_IO_IN_ERROR;
    }

    pin_num = hal_gpio_get_gpio_pin_number(index);
    gpio_reg = hal_gpio_get_pin_reg(index);
    gpio = (GPIO_TypeDef *)hal_gpio_get_pin_conter_type(index);
    if (gpio == NULL) {
        return SV_IO_IN_ERROR;
    }

    ret = sv_hal_gpio_get_alt(index, SV_GPIO_AF_GPIO, &alt_value);
    if (ret != SV_IO_IN_OK) {
        return ret;
    }

    sdk_ret = HAL_PIN_Set(gpio_reg, (pin_function)alt_value, PIN_NOPULL, SV_HAL_GPIO_HCPU_CH);
    if (sdk_ret < 0) {
        return SV_IO_IN_ERROR;
    }

    gpio_init.Pin  = pin_num;
    gpio_init.Mode = GPIO_MODE_INPUT;
    gpio_init.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(gpio, &gpio_init);

    return SV_IO_IN_OK;
}

/**
 * @brief 设置 GPIO 引脚输出电平
 */
sv_io_in_err_t hal_gpio_set_level(const sv_uint32_t *pin, sv_gpio_level_t level)
{
    sv_uint8_t index;
    sv_uint16_t pin_num;
    GPIO_TypeDef *gpio;

    if (pin == NULL) {
        return SV_IO_IN_ERROR_PARAM;
    }

    if (sv_hal_gpio_find_index(*pin, &index) != SV_TRUE) {
        return SV_IO_IN_ERROR;
    }

    if (hal_gpio_get_pin_group(index) != 0U) {
        return SV_IO_IN_ERROR;
    }

    pin_num = hal_gpio_get_gpio_pin_number(index);
    gpio = (GPIO_TypeDef *)hal_gpio_get_pin_conter_type(index);
    if (gpio == NULL) {
        return SV_IO_IN_ERROR;
    }

    HAL_GPIO_WritePin(gpio, pin_num,
                      (level == SV_GPIO_LEVEL_HIGH) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    return SV_IO_IN_OK;
}

/**
 * @brief 读取 GPIO 引脚输入电平
 */
sv_int8_t hal_gpio_get_level(const sv_uint32_t *pin)
{
    sv_uint8_t index;
    sv_uint16_t pin_num;
    GPIO_TypeDef *gpio;
    GPIO_PinState state;

    if (pin == NULL) {
        return (sv_int8_t)SV_IO_IN_ERROR;
    }

    if (sv_hal_gpio_find_index(*pin, &index) != SV_TRUE) {
        return (sv_int8_t)SV_IO_IN_ERROR;
    }

    if (hal_gpio_get_pin_group(index) != 0U) {
        return (sv_int8_t)SV_IO_IN_ERROR;
    }

    pin_num = hal_gpio_get_gpio_pin_number(index);
    gpio = (GPIO_TypeDef *)hal_gpio_get_pin_conter_type(index);
    if (gpio == NULL) {
        return (sv_int8_t)SV_IO_IN_ERROR;
    }

    state = HAL_GPIO_ReadPin(gpio, pin_num);
    return (state == GPIO_PIN_SET) ? 1 : 0;
}

/**
 * @brief 翻转 GPIO 引脚输出电平
 */
sv_io_in_err_t hal_gpio_toggle_level(const sv_uint32_t *pin)
{
    sv_uint8_t index;
    sv_uint16_t pin_num;
    GPIO_TypeDef *gpio;

    if (pin == NULL) {
        return SV_IO_IN_ERROR_PARAM;
    }

    if (sv_hal_gpio_find_index(*pin, &index) != SV_TRUE) {
        return SV_IO_IN_ERROR;
    }

    if (hal_gpio_get_pin_group(index) != 0U) {
        return SV_IO_IN_ERROR;
    }

    pin_num = hal_gpio_get_gpio_pin_number(index);
    gpio = (GPIO_TypeDef *)hal_gpio_get_pin_conter_type(index);
    if (gpio == NULL) {
        return SV_IO_IN_ERROR;
    }

    HAL_GPIO_TogglePin(gpio, pin_num);
    return SV_IO_IN_OK;
}
