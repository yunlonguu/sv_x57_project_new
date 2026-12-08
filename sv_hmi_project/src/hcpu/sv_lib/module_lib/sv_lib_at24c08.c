/**
 * @file sv_lib_at24c08.c
 * @brief AT24C08 EEPROM 芯片驱动实现 (协议层, 页边界处理)
 * @date 2026-09-28
 * @note 独立库, 不与 AT24C16 共享底层
 *       库只做芯片自身协议:
 *       - 片内地址 -> 总线事务编码 (片内地址高2位合入器件地址 A1~A0)
 *       - 页拆分 (16字节/页) 与容量越界防御
 *       I2C 外设初始化由 BSP/上层负责 (库不调用 hal_i2c_channel_init);
 *       本库为单实例 (一块板通常只挂一片 EEPROM)
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_lib_at24c08.h"
#include "common_log.h"
#include <string.h>

/* ======================================================================
 * 内部状态 (Internal State)
 * ====================================================================== */

/**
 * @brief AT24C08驱动上下文 (静态单实例)
 * @note write/read 为 NULL 表示未初始化
 */
static sv_at24c08_ctx_t s_at24c08_ctx = {
    .write            = SV_NULL,
    .read             = SV_NULL,
    .dev_addr         = 0x00,
    .physical_channel = SV_HAL_I2C_CHANNEL_0,
};

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

static sv_uint8_t s_at24c08_bus_dev_addr(sv_uint16_t reg_addr);
static sv_bool_t  s_at24c08_check_range(sv_uint16_t reg_addr, sv_uint32_t len);

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

sv_int32_t sv_lib_at24c08_init(const sv_at24c08_init_cfg_t *cfg)
{
    if (cfg == SV_NULL) {
        SV_LOG_INFO("[AT24C08] init failed: cfg is NULL\r\n");
        return SV_NVM_ERROR_PARAM;
    }

    if (cfg->write_fn == SV_NULL || cfg->read_fn == SV_NULL) {
        SV_LOG_INFO("[AT24C08] init failed: write/read callback is NULL\r\n");
        return SV_NVM_ERROR_PARAM;
    }

    if ((sv_uint32_t)cfg->physical_channel >= (sv_uint32_t)SV_HAL_I2C_CHANNEL_MAX) {
        SV_LOG_INFO("[AT24C08] init failed: i2c channel %d invalid\r\n",
                    (int)cfg->physical_channel);
        return SV_NVM_ERROR_PARAM;
    }

    s_at24c08_ctx.write            = cfg->write_fn;
    s_at24c08_ctx.read             = cfg->read_fn;
    s_at24c08_ctx.dev_addr         = cfg->dev_addr;
    s_at24c08_ctx.physical_channel = cfg->physical_channel;

    SV_LOG_INFO("[AT24C08] init OK, dev_addr=0x%02X ch=%d\r\n",
                (unsigned int)s_at24c08_ctx.dev_addr,
                (int)s_at24c08_ctx.physical_channel);
    return SV_NVM_OK;
}

sv_int32_t sv_lib_at24c08_deinit(void)
{
    s_at24c08_ctx.write            = SV_NULL;
    s_at24c08_ctx.read             = SV_NULL;
    s_at24c08_ctx.dev_addr         = 0x00;
    s_at24c08_ctx.physical_channel = SV_HAL_I2C_CHANNEL_0;

    SV_LOG_INFO("[AT24C08] deinit OK\r\n");
    return SV_NVM_OK;
}

const sv_at24c08_ctx_t *sv_lib_at24c08_get_ctx(void)
{
    return &s_at24c08_ctx;
}

sv_int32_t sv_lib_at24c08_write(sv_uint16_t reg_addr, sv_uint8_t reg_len,
                                const sv_uint8_t *data, sv_uint32_t len)
{
    sv_uint32_t cur;
    sv_uint32_t end;
    sv_uint32_t chunk;
    sv_int32_t  ret;
    sv_int32_t  total = 0;

    /* --- 参数校验 --- */
    if (data == SV_NULL || len == 0U) {
        SV_LOG_INFO("[AT24C08] write failed: data is NULL or len=0\r\n");
        return SV_NVM_ERROR_PARAM;
    }

    if (reg_len != 1U) {                    /* 页对齐依赖 1 字节地址字节 */
        SV_LOG_INFO("[AT24C08] write failed: reg_len=%u not supported\r\n",
                    (unsigned int)reg_len);
        return SV_NVM_ERROR_PARAM;
    }

    if (s_at24c08_ctx.write == SV_NULL) {
        SV_LOG_INFO("[AT24C08] write failed: not inited (write callback NULL)\r\n");
        return SV_NVM_ERROR_NOT_INIT;
    }

    if (s_at24c08_check_range(reg_addr, len) != SV_TRUE) {
        SV_LOG_INFO("[AT24C08] write failed: addr=%u len=%u out of range\r\n",
                    (unsigned int)reg_addr, (unsigned int)len);
        return SV_NVM_ERROR_ADDR_OUT_RANGE;
    }

    /* --- 按16字节页边界拆分, 每页重算总线器件地址与地址字节 --- */
    cur = (sv_uint32_t)reg_addr;
    end = cur + len;

    while (cur < end) {
        chunk = (sv_uint32_t)SV_LIB_AT24C08_PAGE_SIZE
                - (cur % (sv_uint32_t)SV_LIB_AT24C08_PAGE_SIZE);
        if (chunk > (end - cur)) {
            chunk = end - cur;
        }

        /* [地址字节][数据] 的拼帧由 HAL 完成(单次事务, 中间无停止位) */
        ret = s_at24c08_ctx.write(s_at24c08_ctx.physical_channel,
                                  s_at24c08_bus_dev_addr((sv_uint16_t)cur),
                                  (sv_uint16_t)(cur & 0xFFU), reg_len,
                                  data, chunk);
        if (ret <= 0) {
            SV_LOG_INFO("[AT24C08] write failed: page cur=%u chunk=%u ret=%d\r\n",
                        (unsigned int)cur, (unsigned int)chunk, (int)ret);
            return (ret < 0) ? ret : SV_NVM_ERROR_WRITE_FAILED;
        }

        total += ret;
        cur   += chunk;
        data  += chunk;
    }

    return total;
}

sv_int32_t sv_lib_at24c08_read(sv_uint16_t reg_addr, sv_uint8_t reg_len,
                               sv_uint8_t *data, sv_uint32_t len)
{
    /* --- 参数校验 --- */
    if (data == SV_NULL || len == 0U) {
        SV_LOG_INFO("[AT24C08] read failed: data is NULL or len=0\r\n");
        return SV_NVM_ERROR_PARAM;
    }

    if (reg_len > 1U) {                     /* 本芯片只支持 8 位地址(0=顺序读) */
        SV_LOG_INFO("[AT24C08] read failed: reg_len=%u not supported\r\n",
                    (unsigned int)reg_len);
        return SV_NVM_ERROR_PARAM;
    }

    if (s_at24c08_ctx.read == SV_NULL) {
        SV_LOG_INFO("[AT24C08] read failed: not inited (read callback NULL)\r\n");
        return SV_NVM_ERROR_NOT_INIT;
    }

    if (s_at24c08_check_range(reg_addr, len) != SV_TRUE) {
        SV_LOG_INFO("[AT24C08] read failed: addr=%u len=%u out of range\r\n",
                    (unsigned int)reg_addr, (unsigned int)len);
        return SV_NVM_ERROR_ADDR_OUT_RANGE;
    }

    /* --- 一次复合事务: HAL 内部先写地址字节, 再重复起始读数据(原子) --- */
    return s_at24c08_ctx.read(s_at24c08_ctx.physical_channel,
                              s_at24c08_bus_dev_addr(reg_addr),
                              (sv_uint16_t)(reg_addr & 0xFFU), reg_len,
                              data, len);
}

/* ======================================================================
 * 私有函数实现 (Private Functions)
 * ====================================================================== */

/**
 * @brief 由器件地址基址 + 片内地址高2位组装总线器件地址
 * @param reg_addr 片内地址(偏移)
 * @return 总线实际器件地址
 */
static sv_uint8_t s_at24c08_bus_dev_addr(sv_uint16_t reg_addr)
{
    return (sv_uint8_t)(s_at24c08_ctx.dev_addr
                        | (sv_uint8_t)((reg_addr >> 8)
                                       & (sv_uint16_t)SV_LIB_AT24C08_DEV_ADDR_MASK));
}

/**
 * @brief 片内地址 + 长度 越界校验
 * @param reg_addr 片内起始地址(偏移)
 * @param len      长度(字节)
 * @return SV_TRUE:合法, SV_FALSE:越界
 */
static sv_bool_t s_at24c08_check_range(sv_uint16_t reg_addr, sv_uint32_t len)
{
    if ((sv_uint32_t)reg_addr >= SV_LIB_AT24C08_TOTAL_SIZE) {
        return SV_FALSE;
    }
    if (((sv_uint32_t)reg_addr + len) > SV_LIB_AT24C08_TOTAL_SIZE) {
        return SV_FALSE;
    }
    return SV_TRUE;
}
