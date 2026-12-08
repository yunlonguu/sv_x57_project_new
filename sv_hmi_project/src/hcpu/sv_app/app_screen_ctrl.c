/**
 * @file app_screen_ctrl.c
 * @brief BLE 控制指令接收模块 (cate_id=0x22)
 *
 * 二进制协议 (2 字节):
 *   [type 1B] [module 1B]
 *
 *   type:
 *     0x00 = STOP  (退出)
 *     0x01 = START (启动)
 *
 *   module:
 *     0x01 = MIRROR (投屏)
 *     0x02 = NAVI   (简易导航)
 */
#include <rtthread.h>
#include <string.h>

#include "bf0_sibles.h"
#include "bf0_sibles_serial_trans_service.h"
#include "common_typedefs.h"
#include "common_log.h"
#include "app_screen_casting.h"

/** 控制指令 cate_id */
#define SC_CTRL_CATE_ID                 0x22

/** 控制指令类型 */
#define SC_CTRL_TYPE_STOP               0x00
#define SC_CTRL_TYPE_START              0x01

/** 控制指令模块 */
#define SC_CTRL_MODULE_MIRROR           0x01    /**< 镜像/投屏 */
#define SC_CTRL_MODULE_NAVI             0x02    /**< 简易导航 */
#define SC_CTRL_MODULE_IMAGES           0x03    /**< 传图 */
#define SC_CTRL_MODULE_CAST             0x04    /**< 投屏 */

/* 外部接口 */
extern void sc_stop_cast(void);
extern void sc_start_cast(void);
extern void sc_set_display_mode(sv_uint8_t mode);

/**
 * @brief 解析二进制控制指令
 * @param data  payload 数据 (至少 2 字节)
 * @param len   payload 长度
 */
static void sc_ctrl_parse(const sv_uint8_t *data, sv_uint16_t len)
{
    if (len < 2)
    {
        SV_LOG_INFO("SC_CTRL: bad len %d", (int)len);
        return;
    }

    sv_uint8_t type   = data[0];
    sv_uint8_t module = data[1];

    SV_LOG_INFO("SC_CTRL: recv type=0x%02X module=0x%02X", (int)type, (int)module);

    /* 先按 module 分派，再按 type 执行对应动作 */
    switch (module)
    {
    case SC_CTRL_MODULE_MIRROR:
        if (type == SC_CTRL_TYPE_START)
        {
            SV_LOG_INFO("SC_CTRL: start mirror");
            sc_start_cast();
        }
        else if (type == SC_CTRL_TYPE_STOP)
        {
            SV_LOG_INFO("SC_CTRL: stop mirror");
            sc_stop_cast();
        }
        break;

    case SC_CTRL_MODULE_NAVI:
        if (type == SC_CTRL_TYPE_START)
        {
            SV_LOG_INFO("SC_CTRL: start navi");
            sc_set_display_mode(SC_MODE_NAVI);
        }
        else if (type == SC_CTRL_TYPE_STOP)
        {
            SV_LOG_INFO("SC_CTRL: stop navi");
            sc_set_display_mode(SC_MODE_DASHBOARD);
        }
        break;

    case SC_CTRL_MODULE_IMAGES:
        if (type == SC_CTRL_TYPE_START)
        {
            SV_LOG_INFO("SC_CTRL: start images");
            sc_start_cast();
        }
        else if (type == SC_CTRL_TYPE_STOP)
        {
            SV_LOG_INFO("SC_CTRL: stop images");
            sc_stop_cast();
        }
        break;

    case SC_CTRL_MODULE_CAST:
        if (type == SC_CTRL_TYPE_START)
        {
            SV_LOG_INFO("SC_CTRL: start cast");
            sc_start_cast();
        }
        else if (type == SC_CTRL_TYPE_STOP)
        {
            SV_LOG_INFO("SC_CTRL: stop cast");
            sc_stop_cast();
        }
        break;

    default:
        SV_LOG_INFO("SC_CTRL: unknown module 0x%02X", (int)module);
        break;
    }
}

/**
 * @brief 控制指令 BLE 串行传输回调
 */
static void sc_ctrl_tran_callback(ble_serial_tran_event_t event, sv_uint8_t *data)
{
    switch (event)
    {
    case BLE_SERIAL_TRAN_DATA:
    {
        ble_serial_tran_data_t *d = (ble_serial_tran_data_t *)data;
        sc_ctrl_parse(d->data, d->len);
        break;
    }
    default:
        break;
    }
}

/* 0x22 通道已由 HAL 统一注册(hal_bluetooth.c), 此处停用避免重复注册;
 * 注: 本文件回调 sc_ctrl_tran_callback / sc_ctrl_parse 随之暂时无人引用 */
//BLE_SERIAL_TRAN_EXPORT(SC_CTRL_CATE_ID, sc_ctrl_tran_callback);
