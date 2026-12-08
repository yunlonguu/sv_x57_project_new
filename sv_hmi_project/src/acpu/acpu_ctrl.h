/*
 * SPDX-FileCopyrightText: 2019-2026 SiFli Technologies(Nanjing) Co., Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef __ACPU_CTRL_H__
#define __ACPU_CTRL_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ACPU_ERR_OK         0
#define ACPU_ERR_ASSERT     0xff

typedef struct
{
    void *st;
    int fs;
    int channels;
    int application;
} opus_encode_init_arg_t;

typedef struct
{
    void *st;
    int id;
} opus_encode_ctl_arg_t;

typedef struct
{
    void *st;
    int fs;
    int channels;
} opus_decode_init_arg_t;

typedef struct
{
    void *st;
    int id;
} opus_decode_ctl_arg_t;

typedef struct
{
    void *st;
    const int16_t *pcm;
    int analysis_frame_size;
    uint8_t *data;
    int32_t max_data_bytes;
} opus_encode_arg_t;

typedef struct
{
    void *st;
    const uint8_t *data;
    int32_t len;
    int16_t *pcm;
    int frame_size;
    int decode_fec;
} opus_decode_arg_t;

typedef struct
{
    uint32_t rw_addr;
    uint32_t rw_size;
    uint8_t *buffer;
} rw_buffer_arg_t;

typedef struct
{
    void *p_drv_epic;
    void *p_render_list;
    void *p_scaled_area;
} epic_rl_arg_t;

/** ACPU task name macro */
#define ACPU_TASK_INVALID                (0)
#define ACPU_TASK_0                      (1)
#define ACPU_TASK_1                      (2)
#define ACPU_TASK_opus_encoder_init      (3)
#define ACPU_TASK_opus_encoder_ctl       (4)
#define ACPU_TASK_opus_encode            (5)
#define ACPU_TASK_opus_decoder_init      (6)
#define ACPU_TASK_opus_decoder_ctl       (7)
#define ACPU_TASK_opus_decode            (8)
#define ACPU_TASK_audio_3a_open          (9)
#define ACPU_TASK_audio_3a_close         (10)
#define ACPU_TASK_audio_3a_downlink      (11)
#define ACPU_TASK_audio_3a_uplink        (12)
#define ACPU_TASK_read                   (13)
#define ACPU_TASK_write                  (14)
#define ACPU_TASK_epic_rl                (15)
#define ACPU_TASK_COUNT                  (16)

/** HCPU task name */
#define HCPU_TASK_INVALID                (0)
#define HCPU_TASK_MALLOC                 (1)
#define HCPU_TASK_FREE                   (2)
#define HCPU_TASK_PRINTF                 (3)

/**
 * @brief 上电 ACPU
 */
void acpu_power_on(void);

/**
 * @brief 断电 ACPU
 */
void acpu_power_off(void);

/**
 * @brief 通过 IPC 向 ACPU 发送任务
 *
 * @param task_name 任务 ID
 * @param param 参数缓冲区指针
 * @param param_size 参数大小
 * @param error_code 返回错误码指针
 * @return ACPU 返回的结果值
 */
void *acpu_run_task(uint8_t task_name, void *param, uint32_t param_size, uint8_t *error_code);

/**
 * @brief ACPU 主函数入口
 * 用户需要实现此函数来提供自定义 ACPU 功能
 *
 * @param task_name 任务 ID
 * @param param 由 HCPU 传入的参数
 */
void acpu_main(uint8_t task_name, void *param);

/**
 * @brief ACPU 返回结果给 HCPU
 *
 * @param err_code 错误码
 * @param ret_value 返回值
 */
void acpu_send_result(uint32_t err_code, uint32_t ret_value);

#ifdef __cplusplus
}
#endif
#endif /* __ACPU_CTRL_H__ */