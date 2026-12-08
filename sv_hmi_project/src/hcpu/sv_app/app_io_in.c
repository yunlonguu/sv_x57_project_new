/**
 * @file app_io_in.c
 * @brief IO 输入应用层 — 通过 Server 层接口读取 GPIO 输入
 * @date 2026-11-19
 *
 * 调用链: App → Server → BSP → HAL
 * App 层只能调用 server 层 API，禁止直接调用 bsp 层。
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include <stdio.h>

#include "app_io_in.h"
#include "common_gpio.h"
#include "sv_server_io_in.h"
#include "sv_os.h"

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

sv_int8_t app_io_in_init(void)
{
    sv_io_in_err_t status;

    /* 步骤1: 初始化 Server 层 (内部已级联 BSP init) */
    status = sv_server_io_in_init();
    if (status != SV_IO_IN_OK) {
        printf("APP_IO_IN: server init failed, err=%d\r\n", status);
        return -1;
    }

    /* 步骤2: 配置通道 0 (PB_29, 上拉输入, 带滤波, 自动上报) */
    {
        sv_server_io_in_default_cfg_t cfg = {
            .parm.channel       = 0,
            .pull_up            = SV_TRUE,
            .pull_down          = SV_FALSE,
            .active_level       = SV_GPIO_LEVEL_HIGH,
            .valid_sample_num   = 8,
            .invalid_sample_num = 8,
            .period             = 10,
            .auto_report        = SV_TRUE,
        };

        status = sv_server_io_in_channel_init(&cfg);
        if (status != SV_IO_IN_OK) {
            printf("APP_IO_IN: ch0 config failed, err=%d\r\n", status);
            return -1;
        }
        printf("APP_IO_IN: ch0 config ok\r\n");
    }

    /* 步骤3: 启动服务 */
    status = sv_server_io_in_start();
    if (status != SV_IO_IN_OK) {
        printf("APP_IO_IN: start failed, err=%d\r\n", status);
        return -1;
    }

    printf("APP_IO_IN: ch0 configured, service started\r\n");
    return 0;
}

void app_io_in_task(void)
{
    sv_server_io_in_result_t msg;

    /* 非阻塞读取队列中的状态变化消息 */
    while (sv_server_io_in_read_msg(&msg) == SV_OS_OK) {
        printf("APP_IO_IN: ch%d state=%s updated=%d\r\n",
               msg.number,
               (msg.state == SV_GPIO_IN_VALID) ? "VALID" : "INVALID",
               msg.is_updated);
    }
}
