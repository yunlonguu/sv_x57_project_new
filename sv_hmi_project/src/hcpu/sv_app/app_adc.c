/**
 * @file app_adc.c
 * @brief ADC采样应用层实现
 * @date 2026-07-01
 *
 * @note 调用链: App → Server → BSP → HAL
 *       每个ADC通道逐个调用 sv_server_adc_channel_init() 配置，
 *       全部配置完成后调用 sv_server_adc_start() 统一启动
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "app_adc.h"
#include <string.h>
#include <stdio.h>
#include "sever_common_adc.h"
#include "sv_os.h"
#include "common_log.h"

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief ADC数据打印线程栈大小(字节) */
#define APP_ADC_PRINT_TASK_STACK_SIZE    1024U

/** @brief ADC数据打印线程优先级 */
#define APP_ADC_PRINT_TASK_PRIORITY      10U

/** @brief ADC数据打印周期(ms) */
#define APP_ADC_PRINT_INTERVAL_MS        1000U

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief 应用层ADC通道映射表
 * @note 定义应用层需要初始化的BSP通道ID列表
 */
static const sv_uint8_t s_app_adc_channels[APP_ADC_MAX] = {
    APP_ADC_CH0,   /* ADC通道0 */
    APP_ADC_CH1,   /* ADC通道1 */
};

/** @brief ADC数据打印线程句柄 */
static sv_thread_t s_app_adc_print_task_handle;

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/**
 * @brief ADC数据周期打印线程入口函数
 * @param argument 任务参数(未使用)
 * @note 内部自循环，每1s从Server层队列读取采集数据并打印
 */
static void app_adc_print_task(void *argument);

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化ADC采样模块
 * @details 逐个通道获取默认配置并调用 sv_server_adc_channel_init()，
 *          全部配置完成后调用 sv_server_adc_start() 统一启动。
 *          ADC轮询线程由 sv_server_adc_init() 内部创建并自运行，
 *          本函数无需创建任何线程。
 */
void app_adc_init(void)
{
    sv_uint8_t channel = APP_ADC_CH0;
    sv_adc_err_t ret;

    /* 初始化ADC服务层（创建队列等内存资源） */
    if (sv_server_adc_init() != SV_ADC_OK) {
        printf("[APP] [ADC] Server init failed\r\n");
        return;
    }

    /* 获取通道0的默认配置 */
    const sv_server_adc_default_cfg_t *def_cfg = sv_server_adc_get_default_cfg(channel);
    if (def_cfg == NULL) {
        printf("[APP] [ADC] Channel %d: no default config, skipping\r\n", channel);
        return;
    }

    /* 复制默认配置并填入通道号 */
    sv_server_adc_default_cfg_t cfg0;
    memcpy(&cfg0, def_cfg, sizeof(cfg0));
    cfg0.channel = channel;

    /* 调用Server层配置通道0 */
    ret = sv_server_adc_channel_init(&cfg0);
    if (ret != SV_ADC_OK) {
        printf("[APP] [ADC] Channel %d: config failed (ret: %d)\r\n", channel, ret);
        return;
    }

    /* 通道1配置 */
    channel = APP_ADC_CH1;

    /* 获取通道1的默认配置 */
    def_cfg = sv_server_adc_get_default_cfg(channel);
    if (def_cfg == NULL) {
        printf("[APP] [ADC] Channel %d: no default config, skipping\r\n", channel);
        return;
    }

    /* 复制默认配置并填入通道号 */
    sv_server_adc_default_cfg_t cfg1;
    memcpy(&cfg1, def_cfg, sizeof(cfg1));
    cfg1.channel = channel;

    /* 调用Server层配置通道1 */
    ret = sv_server_adc_channel_init(&cfg1);
    if (ret != SV_ADC_OK) {
        printf("[APP] [ADC] Channel %d: config failed (ret: %d)\r\n", channel, ret);
        return;
    }

    /* 配置完成后启动ADC服务 */
    ret = sv_server_adc_start();
    if (ret != SV_ADC_OK) {
        printf("[APP] [ADC] ADC start failed (ret: %d)\r\n", ret);
        return;
    }

    /* 创建ADC数据周期打印线程 */
    {
        sv_thread_cfg_t print_task_cfg = {
            .name       = "adc_print",
            .entry      = app_adc_print_task,
            .arg        = SV_NULL,
            .stack_size = APP_ADC_PRINT_TASK_STACK_SIZE,
            .priority   = APP_ADC_PRINT_TASK_PRIORITY,
        };
        s_app_adc_print_task_handle = sv_thread_create(&print_task_cfg);
    }
    if (s_app_adc_print_task_handle.handle == SV_OS_NULL) {
        printf("[APP] [ADC] Print task create failed\r\n");
        return;
    }
    sv_thread_startup(s_app_adc_print_task_handle);

    printf("[APP] [ADC] ADC module initialized (channel 0 & 1)\r\n");
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief ADC数据周期打印线程入口函数
 * @param argument 任务参数(未使用)
 * @note 内部自循环，每1s从Server层队列读取采集数据并打印。
 *       结果队列为全局混合队列，读取后通过 msg->channel 判断数据来源通道。
 */
static void app_adc_print_task(void *argument)
{
    (void)argument;

    sv_server_adc_result_t msg;

    while (1)
    {
        sv_os_delay_ms(APP_ADC_PRINT_INTERVAL_MS);

        /* 读取Server层采集结果（非阻塞，队列为空则跳过本次） */
        while (sv_server_adc_read_msg(&msg) == SV_OS_OK)
        {
            SV_LOG_INFO("[APP] [ADC] CH%d value: %lu (err: %d, updated: %d)",
                        msg.channel, (unsigned long)msg.value, msg.err, msg.is_updated);
        }
    }
}
