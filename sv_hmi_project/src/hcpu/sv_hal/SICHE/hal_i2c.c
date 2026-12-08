/**
 * @file hal_i2c.c
 * @brief I2C硬件抽象层实现
 * @date 2026-07-08
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_log.h"
#include "hal_i2c.h"
#include "common_typedefs.h"
#include "common_i2c.h"
#include "sv_os.h"            /* sv_malloc / sv_free */
#include "bf0_hal.h"
#include "bf0_hal_rcc.h"

#include <stddef.h>
#include <string.h>
#include <rtthread.h>
#include <rtdevice.h>

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief 拼接"寄存器地址+数据"时使用的栈缓冲上限(字节), 超出部分改用堆分配 */
#define SV_HAL_I2C_REG_BUF_STACK_SIZE   32U

/* ======================================================================
 * 思澈 SF32LB5X 平台实现 - 基于 RT-Thread I2C 设备驱动
 * ====================================================================== */

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief I2C通道资源结构体 (含硬件资源和运行状态)
 */
typedef struct {
    sv_hal_i2c_channel_t       physical_channel;   /* 物理通道号            */
    const char                *device_name;        /* RT-Thread I2C总线设备名 */
    RCC_MODULE_TYPE            clock_id;           /* I2C时钟模块 (RCC_MOD_I2Cx) */
    struct rt_i2c_bus_device  *bus;                /* 缓存的I2C总线句柄     */
    sv_bool_t                  initialized;        /* 初始化标记            */
} sv_hal_i2c_resource_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief I2C通道硬件资源映射表 (含运行状态), 数组下标=物理通道号
 *  @note 通道号与芯片I2C硬件编号一一对应: 通道N → I2C N → "i2cN" → RCC_MOD_I2CN
 *  @note 通道0 在 SF32LB58X HCPU 上无对应硬件 (RT-Thread 注册 i2c1 ~ i2c6),
 *        故 clock_id 置为 RCC_MOD_INVALID, 初始化时跳过时钟使能
 *  @note 通道4~6 实际可用与否取决于板级 rtconfig.h 中的 BSP_USING_I2C4/5/6 配置,
 *        未启用的通道 rt_i2c_bus_device_find() 会返回 SV_NULL
 *  @warning 不可用 0 作为"无效模块"标记: RCC_MOD_DMAC1 的枚举值为 0, 会被误开启
 */
static sv_hal_i2c_resource_t s_i2c_resource[SV_HAL_I2C_CHANNEL_MAX] = {
    { .physical_channel = 0, .device_name = "i2c0", .clock_id = RCC_MOD_INVALID },
    { .physical_channel = 1, .device_name = "i2c1", .clock_id = RCC_MOD_I2C1    },
    { .physical_channel = 2, .device_name = "i2c2", .clock_id = RCC_MOD_I2C2    },
    { .physical_channel = 3, .device_name = "i2c3", .clock_id = RCC_MOD_I2C3    },
    { .physical_channel = 4, .device_name = "i2c4", .clock_id = RCC_MOD_I2C4    },
#if defined(SV_BSP_SOC_SF32LB58X)
    { .physical_channel = 5, .device_name = "i2c5", .clock_id = RCC_MOD_I2C5    },
    { .physical_channel = 6, .device_name = "i2c6", .clock_id = RCC_MOD_I2C6    },
#else
    { .physical_channel = 5, .device_name = "i2c5", .clock_id = RCC_MOD_INVALID }, /* 57x 无 I2C5 */
    { .physical_channel = 6, .device_name = "i2c6", .clock_id = RCC_MOD_INVALID }, /* 57x 无 I2C6 */
#endif
};

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/**
 * @brief 速度模式 → 实际频率(Hz)
 * @param mode 速度模式
 * @return 频率值(Hz), 非法返回 0
 */
static sv_uint32_t sv_hal_i2c_speed_to_hz(sv_i2c_speed_mode_t mode);

/**
 * @brief 寻址模式 → RT-Thread addr 字段
 * @param addressing 寻址模式
 * @return RT-Thread i2c configuration 的 addr 值
 */
static sv_uint16_t sv_hal_i2c_addr_to_flag(sv_i2c_addressing_t addressing);

/**
 * @brief 将寄存器地址打包为大端字节序列 (供"写寄存器地址"阶段发送)
 * @param[in]  reg_addr 寄存器地址
 * @param[in]  reg_len  地址长度(字节): 1=8位, 2=16位(高字节在前)
 * @param[out] buf      输出缓冲, 需 >= reg_len 字节
 */
static void sv_hal_i2c_pack_reg_addr(sv_uint16_t reg_addr, sv_uint8_t reg_len, rt_uint8_t *buf);

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化I2C模块
 * @retval SV_I2C_OK 成功
 * @details 复位模块内部软件状态(各通道总线句柄/初始化标记), 应在通道初始化前调用一次;
 *          I2C 时钟与总线配置由 hal_i2c_channel_init 按通道完成
 */
sv_i2c_err_t hal_i2c_init(void)
{
    sv_uint8_t ch;

    /* 复位资源表软状态 (总线句柄按需在通道初始化时打开) */
    for (ch = 0U; ch < (sv_uint8_t)SV_HAL_I2C_CHANNEL_MAX; ch++) {
        s_i2c_resource[ch].bus         = RT_NULL;
        s_i2c_resource[ch].initialized = SV_FALSE;
    }

    SV_LOG_INFO("[HAL I2C] module init OK, channel_max=%d", (int)SV_HAL_I2C_CHANNEL_MAX);
    return SV_I2C_OK;
}

/**
 * @brief 配置并使能单个I2C通道（思澈平台）
 * @param[in] cfg I2C通道配置参数 (通道在cfg中指定)
 * @return SV_I2C_OK:成功, 其他:失败
 * @note 完成 使能时钟 → 查找总线 → 打开设备 → 配置速率/寻址/超时
 */
sv_i2c_err_t hal_i2c_channel_init(const sv_hal_i2c_config_t *cfg)
{
    sv_hal_i2c_resource_t     *res;
    struct rt_i2c_bus_device  *dev;
    struct rt_i2c_configuration bus_cfg;

    /* ① 参数校验 */
    if (cfg == SV_NULL) {
        SV_LOG_INFO("[HAL I2C] hal_i2c_channel_init: cfg is NULL");
        return SV_I2C_ERROR_PARAM;
    }

    if (cfg->physical_channel >= SV_HAL_I2C_CHANNEL_MAX) {
        SV_LOG_INFO("[HAL I2C] hal_i2c_channel_init: channel %d invalid",
                    cfg->physical_channel);
        return SV_I2C_ERROR_PARAM;
    }

    /* ② 直接按下标取资源表元素 */
    res = &s_i2c_resource[cfg->physical_channel];

    /* ③ 已初始化则直接返回成功 (幂等) */
    if (res->initialized == SV_TRUE) {
        return SV_I2C_OK;
    }

    /* ④ 使能I2C模块时钟 (必须在访问/打开设备之前, 否则寄存器访问异常)
     *    clock_id 为 RCC_MOD_INVALID 表示该通道无对应硬件, 直接判定失败
     */
    if (res->clock_id == RCC_MOD_INVALID) {
        SV_LOG_INFO("[HAL I2C] hal_i2c_channel_init: ch%d no hardware module",
                    res->physical_channel);
        return SV_I2C_ERROR_PARAM;
    }

    if (!HAL_RCC_IsModuleEnabled(res->clock_id)) {
        HAL_RCC_EnableModule(res->clock_id);
    }

    /* ⑤ 查找 RT-Thread I2C 总线设备 */
    dev = rt_i2c_bus_device_find(res->device_name);
    if (dev == RT_NULL) {
        SV_LOG_INFO("[HAL I2C] hal_i2c_channel_init: find %s failed", res->device_name);
        return SV_I2C_ERROR_NOT_INIT;
    }
    res->bus = dev;

    /* ⑥ 打开设备 (i2c_bus_device 内嵌 parent, 取父类设备句柄) */
    if (rt_device_open((rt_device_t)dev, RT_DEVICE_OFLAG_RDWR) != RT_EOK) {
        SV_LOG_INFO("[HAL I2C] hal_i2c_channel_init: open %s failed", res->device_name);
        res->bus = RT_NULL;
        return SV_I2C_ERROR;
    }

    /* ⑦ 配置速率/寻址/超时 */
    (void)memset(&bus_cfg, 0, sizeof(bus_cfg));
    bus_cfg.addr     = sv_hal_i2c_addr_to_flag(cfg->addressing);
    bus_cfg.max_hz   = sv_hal_i2c_speed_to_hz(cfg->speed_mode);
    bus_cfg.timeout  = cfg->timeout_ms;

    if (bus_cfg.max_hz == 0U) {
        SV_LOG_INFO("[HAL I2C] hal_i2c_channel_init: speed mode %d invalid",
                    cfg->speed_mode);
        (void)rt_device_close((rt_device_t)dev);
        res->bus = RT_NULL;
        return SV_I2C_ERROR_PARAM;
    }

    if (rt_i2c_configure(res->bus, &bus_cfg) != RT_EOK) {
        SV_LOG_INFO("[HAL I2C] hal_i2c_channel_init: configure %s failed", res->device_name);
        (void)rt_device_close((rt_device_t)dev);
        res->bus = RT_NULL;
        return SV_I2C_ERROR;
    }

    /* ⑧ 标记初始化完成 */
    res->initialized = SV_TRUE;

    SV_LOG_INFO("[HAL I2C] hal_i2c_channel_init: %s OK (hz=%d addr=%d timeout=%d)",
                res->device_name, bus_cfg.max_hz, bus_cfg.addr, bus_cfg.timeout);

    return SV_I2C_OK;
}

/**
 * @brief 反初始化I2C外设
 * @param[in] physical_channel I2C物理通道
 * @return SV_I2C_OK:成功, 其他:失败
 */
sv_i2c_err_t hal_i2c_deinit(sv_hal_i2c_channel_t physical_channel)
{
    sv_hal_i2c_resource_t *res;

    if (physical_channel >= SV_HAL_I2C_CHANNEL_MAX) {
        return SV_I2C_ERROR_PARAM;
    }

    /* 直接按下标取资源表元素 */
    res = &s_i2c_resource[physical_channel];

    if (res->initialized != SV_TRUE) {
        return SV_I2C_OK;
    }

    if (res->bus != RT_NULL) {
        (void)rt_device_close((rt_device_t)res->bus);
        res->bus = RT_NULL;
    }

    res->initialized = SV_FALSE;

    SV_LOG_INFO("[HAL I2C] hal_i2c_deinit: %s done", res->device_name);

    return SV_I2C_OK;
}

/**
 * @brief I2C读取数据
 * @param[in]  physical_channel I2C物理通道
 * @param[in]  dev_addr         从机设备地址
 * @param[in]  reg_addr         寄存器地址 (reg_len=0 时忽略)
 * @param[in]  reg_len          寄存器地址长度: 0=顺序读, 1=8位, 2=16位(大端)
 * @param[out] data             接收数据缓冲区指针
 * @param[in]  len              期望读取的数据长度
 * @return 实际读取的字节数(等于len), 负数表示失败
 */
sv_int32_t hal_i2c_read(sv_hal_i2c_channel_t physical_channel,
                        sv_uint8_t dev_addr,
                        sv_uint16_t reg_addr,
                        sv_uint8_t reg_len,
                        sv_uint8_t *data,
                        sv_uint32_t len)
{
    sv_hal_i2c_resource_t *res;
    struct rt_i2c_msg      msgs[2];
    rt_uint8_t             reg_buf[SV_HAL_I2C_REG_ADDR_MAX_LEN];
    rt_size_t              ret;

    if (physical_channel >= SV_HAL_I2C_CHANNEL_MAX) {
        return SV_I2C_ERROR_PARAM;
    }

    /* 直接按下标取资源表元素 */
    res = &s_i2c_resource[physical_channel];

    if ((res->initialized != SV_TRUE) || (res->bus == RT_NULL)) {
        return SV_I2C_ERROR_NOT_INIT;
    }

    if ((data == SV_NULL) || (len == 0U) || (reg_len > SV_HAL_I2C_REG_ADDR_MAX_LEN)) {
        SV_LOG_INFO("[HAL I2C] hal_i2c_read: param invalid (data=%p len=%d reg_len=%d)",
                    (void *)data, (int)len, (int)reg_len);
        return SV_I2C_ERROR_PARAM;
    }

    /* ① 不带寄存器地址: 顺序读(器件当前地址指针) */
    if (reg_len == 0U) {
        ret = rt_i2c_master_recv(res->bus, (rt_uint16_t)dev_addr, RT_I2C_RD,
                                 (rt_uint8_t *)data, (rt_size_t)len);
        if (ret != len) {
            SV_LOG_INFO("[HAL I2C] hal_i2c_read: %s recv want=%d got=%d",
                        res->device_name, (int)len, (int)ret);
            return SV_I2C_ERROR;
        }
        return (sv_int32_t)len;
    }

    /* ② 带寄存器地址: 写地址阶段 + 重复起始读阶段(同一总线会话, 原子) */
    sv_hal_i2c_pack_reg_addr(reg_addr, reg_len, reg_buf);

    (void)memset(msgs, 0, sizeof(msgs));
    msgs[0].addr  = (rt_uint16_t)dev_addr;
    msgs[0].flags = RT_I2C_WR;
    msgs[0].buf   = reg_buf;
    msgs[0].len   = (rt_uint16_t)reg_len;

    msgs[1].addr  = (rt_uint16_t)dev_addr;
    msgs[1].flags = RT_I2C_RD;
    msgs[1].buf   = data;
    msgs[1].len   = (rt_uint16_t)len;

    if (rt_i2c_transfer(res->bus, msgs, 2) != 2) {
        SV_LOG_INFO("[HAL I2C] hal_i2c_read: %s reg read failed (reg=0x%X len=%d)",
                    res->device_name, (unsigned int)reg_addr, (int)len);
        return SV_I2C_ERROR;
    }

    return (sv_int32_t)len;
}

/**
 * @brief I2C写入数据
 * @param[in] physical_channel I2C物理通道
 * @param[in] dev_addr         从机设备地址
 * @param[in] reg_addr         寄存器地址 (reg_len=0 时忽略)
 * @param[in] reg_len          寄存器地址长度: 0=纯字节流写, 1=8位, 2=16位(大端)
 * @param[in] data             待发送数据缓冲区指针
 * @param[in] len              数据长度
 * @return 实际写入的数据字节数(不含寄存器地址), 负数表示失败
 */
sv_int32_t hal_i2c_write(sv_hal_i2c_channel_t physical_channel,
                         sv_uint8_t dev_addr,
                         sv_uint16_t reg_addr,
                         sv_uint8_t reg_len,
                         const sv_uint8_t *data,
                         sv_uint32_t len)
{
    sv_hal_i2c_resource_t *res;
    sv_uint8_t             stack_buf[SV_HAL_I2C_REG_BUF_STACK_SIZE];
    sv_uint8_t            *tx_buf;
    sv_uint32_t            total_len;
    rt_size_t              ret;

    if (physical_channel >= SV_HAL_I2C_CHANNEL_MAX) {
        return SV_I2C_ERROR_PARAM;
    }

    /* 直接按下标取资源表元素 */
    res = &s_i2c_resource[physical_channel];

    if ((res->initialized != SV_TRUE) || (res->bus == RT_NULL)) {
        return SV_I2C_ERROR_NOT_INIT;
    }

    if ((data == SV_NULL) || (len == 0U) || (reg_len > SV_HAL_I2C_REG_ADDR_MAX_LEN)) {
        SV_LOG_INFO("[HAL I2C] hal_i2c_write: param invalid (data=%p len=%d reg_len=%d)",
                    (const void *)data, (int)len, (int)reg_len);
        return SV_I2C_ERROR_PARAM;
    }

    /* ① 不带寄存器地址: 直接发送原始字节流 */
    if (reg_len == 0U) {
        ret = rt_i2c_master_send(res->bus, (rt_uint16_t)dev_addr, RT_I2C_WR,
                                 (const rt_uint8_t *)data, (rt_size_t)len);
        if (ret != len) {
            SV_LOG_INFO("[HAL I2C] hal_i2c_write: %s send want=%d got=%d",
                        res->device_name, (int)len, (int)ret);
            return SV_I2C_ERROR;
        }
        return (sv_int32_t)len;
    }

    /* ② 带寄存器地址: 拼接 [寄存器地址][数据], 单次事务发送(中间无停止位) */
    total_len = (sv_uint32_t)reg_len + len;
    if (total_len <= (sv_uint32_t)sizeof(stack_buf)) {
        tx_buf = stack_buf;
    } else {
        tx_buf = (sv_uint8_t *)sv_malloc(total_len);
        if (tx_buf == SV_NULL) {
            SV_LOG_INFO("[HAL I2C] hal_i2c_write: %s no memory (%d bytes)",
                        res->device_name, (int)total_len);
            return SV_I2C_ERROR;
        }
    }

    sv_hal_i2c_pack_reg_addr(reg_addr, reg_len, tx_buf);
    (void)memcpy(&tx_buf[reg_len], data, len);

    ret = rt_i2c_master_send(res->bus, (rt_uint16_t)dev_addr, RT_I2C_WR,
                             (const rt_uint8_t *)tx_buf, (rt_size_t)total_len);

    if (tx_buf != stack_buf) {
        sv_free(tx_buf);
    }

    if (ret != total_len) {
        SV_LOG_INFO("[HAL I2C] hal_i2c_write: %s reg write failed (reg=0x%X want=%d got=%d)",
                    res->device_name, (unsigned int)reg_addr, (int)total_len, (int)ret);
        return SV_I2C_ERROR;
    }

    return (sv_int32_t)len;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief 速度模式 → 实际频率(Hz)
 */
static sv_uint32_t sv_hal_i2c_speed_to_hz(sv_i2c_speed_mode_t mode)
{
    switch (mode) {
    case SV_I2C_MODE_NORMAL:      /* 100kHz */
        return 100000U;
    case SV_I2C_MODE_FAST:        /* 400kHz */
        return 400000U;
    case SV_I2C_MODE_FAST_PLUS:   /* 1MHz   */
        return 1000000U;
    default:
        return 0U;
    }
}

/**
 * @brief 寻址模式 → RT-Thread addr 字段
 */
static sv_uint16_t sv_hal_i2c_addr_to_flag(sv_i2c_addressing_t addressing)
{
    if (addressing == SV_I2C_ADDR_10BIT) {
        return (sv_uint16_t)RT_I2C_ADDR_10BIT;
    }
    return 0U;   /* 7位地址模式 */
}

/**
 * @brief 将寄存器地址打包为大端字节序列
 * @param[in]  reg_addr 寄存器地址
 * @param[in]  reg_len  地址长度: 1=8位, 2=16位(高字节在前, 多数从机约定)
 * @param[out] buf      输出缓冲, 需 >= reg_len 字节
 * @note 仅 reg_len 为 1/2 时调用, 调用方已完成合法性校验
 */
static void sv_hal_i2c_pack_reg_addr(sv_uint16_t reg_addr, sv_uint8_t reg_len, rt_uint8_t *buf)
{
    if (reg_len == 2U) {
        buf[0] = (rt_uint8_t)(reg_addr >> 8);          /* 高字节在前 */
        buf[1] = (rt_uint8_t)(reg_addr & 0xFFU);
    } else {
        buf[0] = (rt_uint8_t)(reg_addr & 0xFFU);       /* 8位地址 */
    }
}
