/**
 * @file app_screen_navi.c
 * @brief 简易导航 BLE 数据接收模块 (cate_id=0x21)
 *
 * 数据格式 (216字节, 小端序):
 *   total_distance  uint32      (总距离, 米)
 *   total_time      uint32      (总时间, 秒)
 *   cur_distance    uint32      (当前剩余距离, 米)
 *   cur_time        uint32      (当前剩余时间, 秒)
 *   dest_name       uint8_t[32] (目标地址名称, UTF-8)
 *   cur_name        uint8_t[32] (当前地址名称, UTF-8)
 *   instruction     uint8_t[32] (行驶指令: 右转/直行/向左前方行驶, UTF-8)
 *   road            uint8_t[32] (道路名称, UTF-8)
 *   seg_distance    uint32      (该段距离, 米)
 *   seg_duration    uint32      (该段时间, 秒)
 */
#include <rtthread.h>

#include "bf0_sibles.h"
#include "bf0_sibles_serial_trans_service.h"
#include "common_typedefs.h"
#include "common_log.h"

/* 写入投屏模块的导航数据缓存 */
extern void sc_set_navi_data(sv_uint32_t total_dist, sv_uint32_t total_time,
                             sv_uint32_t cur_dist, sv_uint32_t cur_time,
                             const sv_uint8_t *dest, const sv_uint8_t *cur_name,
                             const sv_uint8_t *instruction, const sv_uint8_t *road,
                             sv_uint32_t seg_dist, sv_uint32_t seg_dur);

/** 导航数据 cate_id */
#define SC_NAVI_CATE_ID                 0x21

#pragma pack(push, 1)
typedef struct
{
    sv_uint32_t total_distance;     /* 总距离 (单位: 米) */
    sv_uint32_t total_time;         /* 总预计时间 (单位: 秒) */
    sv_uint32_t cur_distance;       /* 当前剩余距离 (单位: 米) */
    sv_uint32_t cur_time;           /* 当前剩余时间 (单位: 秒) */
    sv_uint8_t  dest_name[32];      /* 目标地址名称 (UTF-8, 最多31字符 + '\0') */
    sv_uint8_t  cur_name[32];       /* 当前地址名称 (UTF-8, 最多31字符 + '\0') */
    sv_uint8_t  instruction[32];    /* 行驶指令 (UTF-8: 右转/直行/向左前方行驶) */
    sv_uint8_t  road[32];           /* 道路名称 (UTF-8) */
    sv_uint32_t seg_distance;       /* 该段距离 (单位: 米) */
    sv_uint32_t seg_duration;       /* 该段时间 (单位: 秒) */
} sc_navi_data_t;
#pragma pack(pop)

/**
 * @brief 简易导航 BLE 串行传输回调
 */
static void sc_navi_tran_callback(ble_serial_tran_event_t event, sv_uint8_t *data)
{
    switch (event)
    {
    case BLE_SERIAL_TRAN_DATA:
    {
        ble_serial_tran_data_t *d = (ble_serial_tran_data_t *)data;
        if (d->len >= sizeof(sc_navi_data_t))
        {
            sc_navi_data_t *navi = (sc_navi_data_t *)d->data;
            SV_LOG_INFO("SC_NAVI: total_dist=%d m, total_time=%d s, cur_dist=%d m, cur_time=%d s, dest=%s, cur=%s, inst=%s, road=%s, seg_dist=%d m, seg_dur=%d s",
                        (int)navi->total_distance, (int)navi->total_time,
                        (int)navi->cur_distance, (int)navi->cur_time,
                        (const char *)navi->dest_name,
                        (const char *)navi->cur_name,
                        (const char *)navi->instruction,
                        (const char *)navi->road,
                        (int)navi->seg_distance,
                        (int)navi->seg_duration);

            /* 写入投屏模块缓存, HMI 主循环读取显示 */
            sc_set_navi_data(navi->total_distance, navi->total_time,
                             navi->cur_distance, navi->cur_time,
                             navi->dest_name, navi->cur_name,
                             navi->instruction, navi->road,
                             navi->seg_distance, navi->seg_duration);
        }
        else
        {
            SV_LOG_INFO("SC_NAVI: bad data len %d", (int)d->len);
        }
        break;
    }
    default:
        break;
    }
}

/* 0x21 通道已由 HAL 统一注册(hal_bluetooth.c), 此处停用避免重复注册;
 * 注: 本文件回调 sc_navi_tran_callback 随之暂时无人引用(如需彻底清理可删除) */
//BLE_SERIAL_TRAN_EXPORT(SC_NAVI_CATE_ID, sc_navi_tran_callback);
