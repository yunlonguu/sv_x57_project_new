/**
 * @file sv_tp2860_lib.c
 * @brief TP2860视频解码器驱动实现 (协议层)
 * @date 2026-07-08
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_tp2860_lib.h"
#include "common_typedefs.h"
#include "common_log.h"
#include <string.h>

/* ======================================================================
 * 内部状态 (Internal State)
 * ====================================================================== */

/**
 * @brief TP2860驱动上下文数组 (每通道独立)
 * @note 支持多芯片场景, 每路通道各自维护 write/read 回调和 I2C 地址
 */
static sv_tp2860_ctx_t s_tp2860_ctx[SV_TP2860_CH_MAX] = {
    {
        .write            = SV_NULL,
        .read             = SV_NULL,
        .dev_addr         = 0x00,
        .physical_channel = 0,
    },
    {
        .write            = SV_NULL,
        .read             = SV_NULL,
        .dev_addr         = 0x00,
        .physical_channel = 0,
    },
};

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

sv_int32_t sv_tp2860_lib_init(sv_uint8_t ch, const sv_tp2860_init_cfg_t *cfg)
{
    if (ch >= SV_TP2860_CH_MAX) {
        SV_LOG_INFO("[TP2860] init failed: ch=%u out of range\r\n",
                    (unsigned int)ch);
        return SV_LCD_ERROR_PARAM;
    }

    if (cfg == SV_NULL) {
        SV_LOG_INFO("[TP2860][CH%u] init failed: cfg is NULL\r\n",
                    (unsigned int)ch);
        return SV_LCD_ERROR_PARAM;
    }

    if (cfg->write_fn == SV_NULL || cfg->read_fn == SV_NULL) {
        SV_LOG_INFO("[TP2860][CH%u] init failed: write/read callback is NULL\r\n",
                    (unsigned int)ch);
        return SV_LCD_ERROR_PARAM;
    }

    s_tp2860_ctx[ch].write            = cfg->write_fn;
    s_tp2860_ctx[ch].read             = cfg->read_fn;
    s_tp2860_ctx[ch].dev_addr         = cfg->dev_addr;
    s_tp2860_ctx[ch].physical_channel = cfg->physical_channel;

    SV_LOG_INFO("[TP2860][CH%u] init OK, dev_addr=0x%02X ch=%u\r\n",
                (unsigned int)ch, (unsigned int)s_tp2860_ctx[ch].dev_addr,
                (unsigned int)s_tp2860_ctx[ch].physical_channel);
    return SV_LCD_OK;
}

sv_int32_t sv_tp2860_lib_deinit(sv_uint8_t ch)
{
    if (ch >= SV_TP2860_CH_MAX) {
        SV_LOG_INFO("[TP2860] deinit failed: ch=%u out of range\r\n",
                    (unsigned int)ch);
        return SV_LCD_ERROR_PARAM;
    }

    s_tp2860_ctx[ch].write            = SV_NULL;
    s_tp2860_ctx[ch].read             = SV_NULL;
    s_tp2860_ctx[ch].dev_addr         = 0x00;
    s_tp2860_ctx[ch].physical_channel = 0;

    SV_LOG_INFO("[TP2860][CH%u] deinit OK\r\n", (unsigned int)ch);
    return SV_LCD_OK;
}

const sv_tp2860_ctx_t *sv_tp2860_lib_get_ctx(sv_uint8_t ch)
{
    if (ch >= SV_TP2860_CH_MAX) {
        SV_LOG_INFO("[TP2860] get_ctx failed: ch=%u out of range\r\n",
                    (unsigned int)ch);
        return SV_NULL;
    }
    return &s_tp2860_ctx[ch];
}

sv_int32_t sv_tp2860_lib_write(sv_uint8_t ch, sv_uint16_t reg_addr, sv_uint8_t reg_len,
                               const sv_uint8_t *data, sv_uint32_t len)
{
    if (ch >= SV_TP2860_CH_MAX) {
        SV_LOG_INFO("[TP2860] write failed: ch=%u out of range\r\n",
                    (unsigned int)ch);
        return SV_LCD_ERROR_PARAM;
    }

    /* --- 参数校验 --- */
    if (data == SV_NULL || len == 0U) {
        SV_LOG_INFO("[TP2860][CH%u] write failed: data is NULL or len=0\r\n",
                    (unsigned int)ch);
        return SV_LCD_ERROR_PARAM;
    }

    if (reg_len > SV_HAL_I2C_REG_ADDR_MAX_LEN) {
        SV_LOG_INFO("[TP2860][CH%u] write failed: reg_len=%u out of range\r\n",
                    (unsigned int)ch, (unsigned int)reg_len);
        return SV_LCD_ERROR_PARAM;
    }

    if (s_tp2860_ctx[ch].write == SV_NULL) {
        SV_LOG_INFO("[TP2860][CH%u] write failed: not inited (write callback NULL)\r\n",
                    (unsigned int)ch);
        return SV_LCD_ERROR_NOT_INITIALIZED;
    }

    /* --- 通过 HAL I2C 发送: reg_len>0 由 HAL 拼 [寄存器地址][数据]; reg_len=0 为原始字节流 --- */
    return s_tp2860_ctx[ch].write(s_tp2860_ctx[ch].physical_channel,
                                  s_tp2860_ctx[ch].dev_addr,
                                  reg_addr, reg_len,
                                  data, len);
}

sv_int32_t sv_tp2860_lib_read(sv_uint8_t ch, sv_uint16_t reg_addr, sv_uint8_t reg_len,
                              sv_uint8_t *data, sv_uint32_t len)
{
    if (ch >= SV_TP2860_CH_MAX) {
        SV_LOG_INFO("[TP2860] read failed: ch=%u out of range\r\n",
                    (unsigned int)ch);
        return SV_LCD_ERROR_PARAM;
    }

    /* --- 参数校验 --- */
    if (data == SV_NULL || len == 0U) {
        SV_LOG_INFO("[TP2860][CH%u] read failed: data is NULL or len=0\r\n",
                    (unsigned int)ch);
        return SV_LCD_ERROR_PARAM;
    }

    if (reg_len > SV_HAL_I2C_REG_ADDR_MAX_LEN) {
        SV_LOG_INFO("[TP2860][CH%u] read failed: reg_len=%u out of range\r\n",
                    (unsigned int)ch, (unsigned int)reg_len);
        return SV_LCD_ERROR_PARAM;
    }

    if (s_tp2860_ctx[ch].read == SV_NULL) {
        SV_LOG_INFO("[TP2860][CH%u] read failed: not inited (read callback NULL)\r\n",
                    (unsigned int)ch);
        return SV_LCD_ERROR_NOT_INITIALIZED;
    }

    /* --- 通过 HAL I2C 读取: reg_len>0 为"写地址 + 重复起始读"(原子); reg_len=0 为顺序读 --- */
    return s_tp2860_ctx[ch].read(s_tp2860_ctx[ch].physical_channel,
                                 s_tp2860_ctx[ch].dev_addr,
                                 reg_addr, reg_len,
                                 data, len);
}
