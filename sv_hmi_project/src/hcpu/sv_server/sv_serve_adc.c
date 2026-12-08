/**
 * @file sv_serve_adc.c
 * @brief ADC服务层实现，提供ADC数据采集、滤波和队列管理功能
 * @date 2026-03-20
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include <string.h>

#include "sv_os.h"

#include "common_log.h"

#include "sever_common_adc.h"
#include "sv_bsp_adc.h"
#include "sv_server_adc.h"

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief ADC滤波器结构体
 */
typedef struct {
    sv_uint32_t count;              /* 计数器 */
    sv_uint32_t data[SV_ADC_FILTER_DATA_SIZE]; /* 数据缓冲区 */
    sv_uint32_t Max;                /* 最大值 */
    sv_uint32_t Min;                /* 最小值 */
    sv_uint32_t Result;             /* 滤波结果 */
    sv_uint32_t FinalResult;        /* 最终结果 */
    sv_uint8_t  Updated;            /* 更新标志 */
    sv_uint8_t  AdCounter;          /* ADC计数器 */
    sv_uint8_t  AdFilterSampleNum;  /* 滤波采样数 */
} sv_adc_filter_t;

/**
 * @brief Server层内部通道累积配置（含精度，用于sv_server_adc_start时分组调BSP）
 */
typedef struct {
    sv_bool_t              initialized;   /* 通道是否已初始化 */
    sv_adc_resolution_t    resolution;    /* 采样精度 */
} sv_server_adc_ch_cfg_entry_t;

/**
 * @brief ADC服务层全局变量集合 (统一收纳本文件所有文件级变量, 便于管理查看)
 */
typedef struct {
    sv_queue_t                    xADCTxQueue;                            /* ADC发送队列句柄 */
    sv_server_adc_result_t        queue_adc_msg;                          /* ADC结果队列消息 */
    sv_adc_filter_t               AdcFilter[BSP_ADC_CHANNEL_MAX];         /* ADC滤波器数组 */
    sv_server_adc_default_cfg_t   server_adc_cfg[BSP_ADC_CHANNEL_MAX];    /* ADC服务通道配置数组(下标=通道号) */
    sv_server_adc_ch_cfg_entry_t  s_ch_cfg_entries[BSP_ADC_CHANNEL_MAX];  /* 内部累积通道配置项(下标=通道号) */
    sv_bool_t                     adc_run_enable;                         /* ADC运行使能标志 */
} s_adc_var_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief ADC服务层全局变量 */
static s_adc_var_t s_adc_var = {
    .adc_run_enable = SV_FALSE,
};

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/**
 * @brief 创建ADC队列
 * @return SV_TRUE:成功，SV_FALSE:失败
 * @note 此函数仅供本文件内部使用
 */
static sv_uint32_t sv_adc_create_queue(void);

/**
 * @brief 删除ADC队列
 * @note 此函数仅供本文件内部使用
 */
static void sv_adc_delete_queue(void);

/**
 * @brief ADC采样循环处理
 * @param period 周期时间(ms)
 */
static void sv_server_adc_sample_process(sv_uint32_t period);

/**
 * @brief ADC轮询任务入口函数
 * @param argument 任务参数(未使用)
 * @note 由统一调度线程周期性调用，单轮执行采样+命令处理，由 s_adc_var.adc_run_enable 控制是否工作
 */
void sv_server_adc_task(sv_uint32_t period);

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化ADC服务层（创建队列、初始化内存数据结构）
 * @return SV_ADC_OK:成功，其他:失败
 * @note 应在 sv_server_adc_channel_init() 之前调用，仅需调用一次
 */
sv_adc_err_t sv_server_adc_init(void)
{
    /* 清空滤波器数据 */
    memset(s_adc_var.AdcFilter, 0, sizeof(s_adc_var.AdcFilter));

    /* 清空配置数据 */
    memset(s_adc_var.server_adc_cfg, 0, sizeof(s_adc_var.server_adc_cfg));
    memset(s_adc_var.s_ch_cfg_entries, 0, sizeof(s_adc_var.s_ch_cfg_entries));

    /* 创建队列 */
    if (sv_adc_create_queue() != SV_TRUE) {
        SV_LOG_INFO("[ERROR] [ADC] sv_server_adc_init: Queue creation failed");
        return SV_ADC_ERROR;
    }

    SV_LOG_INFO("[INFO] [ADC] sv_server_adc_init: ADC service initialized");
    return SV_ADC_OK;
}

/**
 * @brief 配置ADC服务（单通道逐个配置）
 * @param cfg ADC单通道默认配置指针 (输入)
 * @return SV_ADC_OK:成功，其他:失败
 * 
 * @details 此函数执行以下操作：
 *          1. 检查配置参数有效性
 *          2. 构造BSP层配置并立即调用 sv_bsp_adc_channel_init 完成硬件初始化
 *          3. 保存通道配置到服务层配置数组（用于后续采样循环的滤波处理）
 */
sv_adc_err_t sv_server_adc_channel_init(sv_server_adc_default_cfg_t *cfg)
{
    sv_adc_err_t bspRet;
    sv_uint8_t channel;

    /* 参数检查 */
    if (cfg == NULL) {
        SV_LOG_INFO("[ERROR] [ADC] sv_server_adc_channel_init: Invalid parameter (cfg: NULL)");
        return SV_ADC_ERROR_PARAM;
    }
    
    channel = cfg->channel;
    if (channel >= BSP_ADC_CHANNEL_MAX) {
        SV_LOG_INFO("[ERROR] [ADC] sv_server_adc_channel_init: Invalid channel (channel: %d, max: %d)",
                 channel, BSP_ADC_CHANNEL_MAX);
        return SV_ADC_ERROR_CHANNEL_INVALID;
    }
    
    if (s_adc_var.s_ch_cfg_entries[channel].initialized) {
        return SV_ADC_OK;
    }
    
    if (cfg->sample_num > SV_ADC_FILTER_DATA_SIZE) {
        SV_LOG_INFO("[ERROR] [ADC] sv_server_adc_channel_init: sample_num too large (sample_num: %d, max: %d)",
                 cfg->sample_num, SV_ADC_FILTER_DATA_SIZE);
        return SV_ADC_ERROR_PARAM;
    }
    
    /* 通道有效性: 板级默认配置存在即代表该通道已登记 */
    if (sv_bsp_adc_cfg_get_default_cfg(channel) == NULL) {
        SV_LOG_INFO("[ERROR] [ADC] sv_server_adc_channel_init: no default cfg (channel: %d)", channel);
        return SV_ADC_ERROR_CHANNEL_INVALID;
    }

    /* 构建BSP层配置: 通用配置参数整体下发, 通道号以 channel 为准 */
    {
        sv_bsp_adc_default_cfg_t bsp_cfg;

        bsp_cfg.parm         = cfg->parm;
        bsp_cfg.parm.channel = channel;

        bspRet = sv_bsp_adc_channel_init(&bsp_cfg);
    }
    if (bspRet != SV_ADC_OK) {
        SV_LOG_INFO("[ERROR] [ADC] sv_server_adc_channel_init: BSP config failed (err: %d, channel: %d)",
                 bspRet, channel);
        return bspRet;
    }

    /* 保存到服务层配置数组（用于采样循环的滤波处理，下标=通道号） */
    s_adc_var.server_adc_cfg[channel] = *cfg;
    
    /* 记录精度并标记已初始化 */
    s_adc_var.s_ch_cfg_entries[channel].initialized = SV_TRUE;
    s_adc_var.s_ch_cfg_entries[channel].resolution  = cfg->parm.resolution;

    SV_LOG_INFO("[INFO] [ADC] sv_server_adc_channel_init: Channel %d configured (%d-bit)",
             channel,
             (cfg->parm.resolution == SV_ADC_RESOLUTION_12BIT) ? 12 :
             (cfg->parm.resolution == SV_ADC_RESOLUTION_10BIT) ? 10 :
             (cfg->parm.resolution == SV_ADC_RESOLUTION_8BIT)  ? 8  : 16);
    
    return SV_ADC_OK;
}

/**
 * @brief 复位ADC服务
 * @return SV_ADC_OK:成功
 */
sv_adc_err_t sv_server_adc_reset(void)
{
    /* 停止ADC服务 */
    s_adc_var.adc_run_enable = SV_FALSE;
    
    /* 清空滤波器数据 */
    memset(s_adc_var.AdcFilter, 0, sizeof(s_adc_var.AdcFilter));
    
    /* 清空配置数据 */
    memset(s_adc_var.server_adc_cfg, 0, sizeof(s_adc_var.server_adc_cfg));
    memset(s_adc_var.s_ch_cfg_entries, 0, sizeof(s_adc_var.s_ch_cfg_entries));
    
    /* 清空队列 */
    if (s_adc_var.xADCTxQueue.handle != SV_OS_NULL) {
        sv_queue_reset(s_adc_var.xADCTxQueue);
    }
    
    return SV_ADC_OK;
}

/**
 * @brief 反初始化ADC服务
 * @param[in] channel ADC通道号（预留参数，当前未使用）
 * @return SV_ADC_OK:成功，其他:失败
 * @details 停止ADC服务，删除队列，清空滤波器和配置，调用BSP层反初始化
 */
sv_adc_err_t sv_server_adc_deinit(sv_uint8_t channel)
{
    sv_adc_err_t bspRet;

    /* 停止ADC服务 */
    (void)channel; /* 当前执行全局反初始化，channel预留用于后续按通道deinit */
    s_adc_var.adc_run_enable = SV_FALSE;

    /* 清空滤波器数据 */
    memset(s_adc_var.AdcFilter, 0, sizeof(s_adc_var.AdcFilter));

    /* 清空配置数据 */
    memset(s_adc_var.server_adc_cfg, 0, sizeof(s_adc_var.server_adc_cfg));
    memset(s_adc_var.s_ch_cfg_entries, 0, sizeof(s_adc_var.s_ch_cfg_entries));

    /* 删除队列 */
    sv_adc_delete_queue();
    
    /* 调用BSP层反初始化 */
    bspRet = sv_bsp_adc_deinit(channel);
    if (bspRet != SV_ADC_OK) {
        SV_LOG_INFO("[ERROR] [ADC] sv_server_adc_deinit: BSP deinit failed (err: %d, channel: %d)", 
                  bspRet, channel);
        return bspRet;
    }
    
    SV_LOG_INFO("[INFO] [ADC] sv_server_adc_deinit: ADC service deinitialized successfully");
    return SV_ADC_OK;
}

/**
 * @brief 启动ADC服务
 * @return SV_ADC_OK:成功，其他:失败
 * 
 * @details 设置运行使能标志，允许采样循环开始工作。
 *          BSP硬件初始化已在 sv_server_adc_channel_init() 中完成，
 *          队列已在 sv_server_adc_init() 中创建。
 */
sv_adc_err_t sv_server_adc_start(void)
{
    sv_uint8_t i;
    sv_adc_err_t bspRet;

    for (i = 0; i < BSP_ADC_CHANNEL_MAX; i++) {
        if (!s_adc_var.s_ch_cfg_entries[i].initialized) {
            continue;
        }

        /* 调用BSP层启动硬件采样 */
        bspRet = sv_bsp_adc_start(i);
        if (bspRet != SV_ADC_OK) {
            SV_LOG_INFO("[ERROR] [ADC] sv_server_adc_start: BSP start failed (err: %d, channel: %d)",
                     bspRet, i);
            return bspRet;
        }
    }

    s_adc_var.adc_run_enable = SV_TRUE;

    SV_LOG_INFO("[INFO] [ADC] sv_server_adc_start: ADC service started");
    return SV_ADC_OK;
}

/**
 * @brief 停止ADC服务
 * @return SV_ADC_OK:成功
 */
sv_adc_err_t sv_server_adc_stop(void)
{
    sv_uint8_t i;

    s_adc_var.adc_run_enable = SV_FALSE;

    /* 调用BSP层停止所有已初始化通道的硬件采样 */
    for (i = 0; i < BSP_ADC_CHANNEL_MAX; i++) {
        if (s_adc_var.s_ch_cfg_entries[i].initialized) {
            sv_bsp_adc_stop(i);
        }
    }

    memset(s_adc_var.AdcFilter, 0, sizeof(s_adc_var.AdcFilter));
    return SV_ADC_OK;
}

/**
 * @brief 从ADC服务读取结果
 * @param msg 结果消息指针
 * @return SV_OS_OK:成功，SV_OS_ERROR:失败
 * @note 结果为全局混合队列，读取后需通过 msg->channel 判断数据来源通道
 */
sv_err_t sv_server_adc_read_msg(sv_server_adc_result_t *msg)
{
    sv_err_t xTransed;

    xTransed = sv_queue_recv(s_adc_var.xADCTxQueue, msg, sizeof(sv_server_adc_result_t));

    return xTransed;
}

/**
 * @brief ADC服务层轮询处理函数（单轮）
 * @param argument 任务参数(未使用)
 * 
 * @details 由统一调度线程周期性调用，每轮执行一次采样+命令处理。
 *          由 s_adc_var.adc_run_enable 控制是否工作，start()/stop() 只切换该标志。
 */
void sv_server_adc_task(sv_uint32_t period)
{
    if (s_adc_var.adc_run_enable == SV_TRUE)
    {
        sv_server_adc_sample_process(period);
    }
}

/**
 * @brief 获取ADC板载默认配置
 * @param channel ADC通道号
 * @return 默认配置指针，NULL表示通道号无效
 * @note 从BSP层读取精度，server层算法参数使用固定默认值
 */
const sv_server_adc_default_cfg_t *sv_server_adc_get_default_cfg(sv_uint8_t channel)
{
    static sv_server_adc_default_cfg_t s_cfg;
    const sv_bsp_adc_default_cfg_t *bsp_cfg = sv_bsp_adc_cfg_get_default_cfg(channel);

    if (bsp_cfg == NULL) {
        return NULL;
    }

    s_cfg.filter_type = SV_ADC_FILTER_NO1;
    s_cfg.sample_num  = 8;
    s_cfg.period      = 5;
    s_cfg.auto_report = 1;
    s_cfg.value_type  = SV_ADC_VALUE_FILTER;
    s_cfg.parm.resolution         = bsp_cfg->parm.resolution;

    return &s_cfg;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief 创建ADC队列
 * @return SV_TRUE:成功，SV_FALSE:失败
 * @note 此函数仅供本文件内部使用
 */
static sv_uint32_t sv_adc_create_queue(void)
{
    /* 创建ADC发送队列 */
    s_adc_var.xADCTxQueue = sv_queue_create(&(sv_queue_cfg_t){
        .name      = "adc_tx",
        .msg_size = sizeof(sv_server_adc_result_t),
        .max_msgs = BSP_ADC_CHANNEL_MAX
    });
    if (s_adc_var.xADCTxQueue.handle == SV_OS_NULL) {
        SV_LOG_INFO("[ERROR] [ADC] sv_adc_create_queue: Tx queue create failed");
        return SV_FALSE;
    }

    SV_LOG_INFO("[INFO] [ADC] sv_adc_create_queue: Queues created successfully");
    return SV_TRUE;
}

/**
 * @brief 删除ADC队列
 * @note 此函数仅供本文件内部使用
 */
static void sv_adc_delete_queue(void)
{
    if (s_adc_var.xADCTxQueue.handle != SV_OS_NULL) {
        sv_queue_delete(s_adc_var.xADCTxQueue);
        s_adc_var.xADCTxQueue.handle = SV_OS_NULL;
    }
}

/**
 * @brief ADC采样循环处理
 * @param period 周期时间(ms)
 * 
 * @details 此函数执行以下操作：
 *   1. 触发ADC采样
 *   2. 读取ADC值
 *   3. 执行滤波处理（支持三种滤波算法）
 *   4. 自动上报结果（如已配置）
 * 
 * @note 滤波算法说明：
 *   - SV_ADC_FILTER_NO1: 简单均值滤波
 *   - SV_ADC_FILTER_NO2: 去极值均值滤波
 *   - SV_ADC_FILTER_NO3: 滑动平均滤波
 */
static void sv_server_adc_sample_process(sv_uint32_t period)
{
    sv_err_t xSend;
    sv_adc_err_t status = SV_ADC_OK;
    sv_uint8_t i = 0;
    sv_uint32_t value;

    /* 遍历已初始化的通道进行采样和滤波 */
    for (i = 0; i < BSP_ADC_CHANNEL_MAX; i++)
    {
        if (!s_adc_var.s_ch_cfg_entries[i].initialized) {
            continue;
        }

        s_adc_var.AdcFilter[i].count += period;
        if (s_adc_var.AdcFilter[i].count >= s_adc_var.server_adc_cfg[i].period)
        {
            s_adc_var.AdcFilter[i].count -= s_adc_var.server_adc_cfg[i].period;
            status = sv_bsp_adc_get_value(s_adc_var.server_adc_cfg[i].channel, &value);
            if (status == SV_ADC_OK)
            {
                switch (s_adc_var.server_adc_cfg[i].filter_type)
                {
                case SV_ADC_FILTER_NO1:
                    /* 简单均值滤波 */
                    s_adc_var.AdcFilter[i].Result += value;  /* AD值累加 */
                    s_adc_var.AdcFilter[i].data[s_adc_var.AdcFilter[i].AdCounter] = value;  /* 赋值给数组 */
                    s_adc_var.AdcFilter[i].AdCounter++;  /* 计数值增加 */
                    if (s_adc_var.AdcFilter[i].AdCounter == s_adc_var.server_adc_cfg[i].sample_num)
                    {
                        s_adc_var.AdcFilter[i].Result = (s_adc_var.AdcFilter[i].Result) / (s_adc_var.server_adc_cfg[i].sample_num);  /* 取平均数 */
                        if (s_adc_var.server_adc_cfg[i].value_type == SV_ADC_VALUE_FILTER)
                        {
                            s_adc_var.AdcFilter[i].FinalResult = s_adc_var.AdcFilter[i].Result;
                        }
                        else if (s_adc_var.server_adc_cfg[i].value_type == SV_ADC_VALUE_RAW)
                        {
                            s_adc_var.AdcFilter[i].FinalResult = value;
                        }
                        s_adc_var.AdcFilter[i].Updated = 1;  /* 第一个滤波周期完成标志 */

                        SV_LOG_INFO("[ADC] CH%d value: %d", s_adc_var.server_adc_cfg[i].channel, s_adc_var.AdcFilter[i].FinalResult);

                        if (s_adc_var.server_adc_cfg[i].auto_report == SV_TRUE)
                        {
                            s_adc_var.queue_adc_msg.channel = s_adc_var.server_adc_cfg[i].channel;
                            s_adc_var.queue_adc_msg.err = SV_ADC_OK;
                            s_adc_var.queue_adc_msg.value = s_adc_var.AdcFilter[i].FinalResult;
                            s_adc_var.queue_adc_msg.is_updated = 1;
                            xSend = sv_queue_send(s_adc_var.xADCTxQueue, &s_adc_var.queue_adc_msg, sizeof(s_adc_var.queue_adc_msg));
                            if (xSend != SV_OS_OK) {
                                SV_LOG_INFO("[WARN] [ADC] Queue send failed (ch: %d)", s_adc_var.server_adc_cfg[i].channel);
                            }
                        }

                        s_adc_var.AdcFilter[i].Result = 0;
                        s_adc_var.AdcFilter[i].AdCounter = 0;
                    }
                    break;

                case SV_ADC_FILTER_NO2:
                    /* 去极值均值滤波 */
                    s_adc_var.AdcFilter[i].Result += value;
                    if (s_adc_var.AdcFilter[i].Max < value)
                    {
                        s_adc_var.AdcFilter[i].Max = value;
                    }
                    if (s_adc_var.AdcFilter[i].Min > value)
                    {
                        s_adc_var.AdcFilter[i].Min = value;
                    }
                    s_adc_var.AdcFilter[i].data[s_adc_var.AdcFilter[i].AdCounter] = value;
                    s_adc_var.AdcFilter[i].AdCounter++;
                    if (s_adc_var.AdcFilter[i].AdCounter == s_adc_var.server_adc_cfg[i].sample_num)
                    {
                        s_adc_var.AdcFilter[i].Result = (s_adc_var.AdcFilter[i].Result - s_adc_var.AdcFilter[i].Max - s_adc_var.AdcFilter[i].Min) / (s_adc_var.server_adc_cfg[i].sample_num - 2);
                        if (s_adc_var.server_adc_cfg[i].value_type == SV_ADC_VALUE_FILTER)
                        {
                            s_adc_var.AdcFilter[i].FinalResult = s_adc_var.AdcFilter[i].Result;
                        }
                        else if (s_adc_var.server_adc_cfg[i].value_type == SV_ADC_VALUE_RAW)
                        {
                            s_adc_var.AdcFilter[i].FinalResult = value;
                        }
                        s_adc_var.AdcFilter[i].Updated = 1;

                        SV_LOG_INFO("[ADC] CH%d value: %d", s_adc_var.server_adc_cfg[i].channel, s_adc_var.AdcFilter[i].FinalResult);

                        if (s_adc_var.server_adc_cfg[i].auto_report == SV_TRUE)
                        {
                            s_adc_var.queue_adc_msg.channel = s_adc_var.server_adc_cfg[i].channel;
                            s_adc_var.queue_adc_msg.err = SV_ADC_OK;
                            s_adc_var.queue_adc_msg.value = s_adc_var.AdcFilter[i].FinalResult;
                            s_adc_var.queue_adc_msg.is_updated = 1;
                            xSend = sv_queue_send(s_adc_var.xADCTxQueue, &s_adc_var.queue_adc_msg, sizeof(s_adc_var.queue_adc_msg));
                            if (xSend != SV_OS_OK) {
                                SV_LOG_INFO("[WARN] [ADC] Queue send failed (ch: %d)", s_adc_var.server_adc_cfg[i].channel);
                            }
                        }

                        s_adc_var.AdcFilter[i].Max = 0;
                        s_adc_var.AdcFilter[i].Min = 0xFFFFFFFF;
                        s_adc_var.AdcFilter[i].Result = 0;
                        s_adc_var.AdcFilter[i].AdCounter = 0;
                    }
                    break;

                case SV_ADC_FILTER_NO3:
                    /* 滑动平均滤波 */
                    if (s_adc_var.AdcFilter[i].Updated != 1)
                    {
                        /* 初始化阶段 */
                        s_adc_var.AdcFilter[i].Result += value;
                        s_adc_var.AdcFilter[i].data[s_adc_var.AdcFilter[i].AdCounter] = value;
                        s_adc_var.AdcFilter[i].AdCounter++;
                        if (s_adc_var.AdcFilter[i].AdCounter == s_adc_var.server_adc_cfg[i].sample_num)
                        {
                            s_adc_var.AdcFilter[i].FinalResult = (s_adc_var.AdcFilter[i].Result) / (s_adc_var.server_adc_cfg[i].sample_num);
                            if (s_adc_var.server_adc_cfg[i].value_type == SV_ADC_VALUE_FILTER)
                            {
                                s_adc_var.AdcFilter[i].FinalResult = s_adc_var.AdcFilter[i].FinalResult;
                            }
                            else if (s_adc_var.server_adc_cfg[i].value_type == SV_ADC_VALUE_RAW)
                            {
                                s_adc_var.AdcFilter[i].FinalResult = value;
                            }
                            s_adc_var.AdcFilter[i].Updated = 1;

                            SV_LOG_INFO("[ADC] CH%d value: %d", s_adc_var.server_adc_cfg[i].channel, s_adc_var.AdcFilter[i].FinalResult);

                            s_adc_var.AdcFilter[i].AdCounter = 0;
                        }
                    }
                    else
                    {
                        /* 滑动阶段 */
                        s_adc_var.AdcFilter[i].Result -= s_adc_var.AdcFilter[i].data[s_adc_var.AdcFilter[i].AdCounter];  /* 去掉旧值 */
                        s_adc_var.AdcFilter[i].Result += value;  /* 累加新值 */
                        s_adc_var.AdcFilter[i].data[s_adc_var.AdcFilter[i].AdCounter] = value;  /* 赋值给数组 */
                        s_adc_var.AdcFilter[i].AdCounter++;  /* 序号增加 */
                        s_adc_var.AdcFilter[i].FinalResult = (s_adc_var.AdcFilter[i].Result) / (s_adc_var.server_adc_cfg[i].sample_num);  /* 计算平均值 */
                        if (s_adc_var.server_adc_cfg[i].value_type == SV_ADC_VALUE_FILTER)
                        {
                            s_adc_var.AdcFilter[i].FinalResult = s_adc_var.AdcFilter[i].FinalResult;  /* 最终滤波值 */
                        }
                        else if (s_adc_var.server_adc_cfg[i].value_type == SV_ADC_VALUE_RAW)
                        {
                            s_adc_var.AdcFilter[i].FinalResult = value;
                        }
                        if (s_adc_var.AdcFilter[i].AdCounter == s_adc_var.server_adc_cfg[i].sample_num)  /* 取值循环 */
                        {
                            s_adc_var.AdcFilter[i].AdCounter = 0;

                            SV_LOG_INFO("[ADC] CH%d value: %d", s_adc_var.server_adc_cfg[i].channel, s_adc_var.AdcFilter[i].FinalResult);

                            if (s_adc_var.server_adc_cfg[i].auto_report == SV_TRUE)
                            {
                                s_adc_var.queue_adc_msg.channel = s_adc_var.server_adc_cfg[i].channel;
                                s_adc_var.queue_adc_msg.err = SV_ADC_OK;
                                s_adc_var.queue_adc_msg.value = s_adc_var.AdcFilter[i].FinalResult;
                                s_adc_var.queue_adc_msg.is_updated = 1;
                                xSend = sv_queue_send(s_adc_var.xADCTxQueue, &s_adc_var.queue_adc_msg, sizeof(s_adc_var.queue_adc_msg));
                                if (xSend != SV_OS_OK) {
                                    SV_LOG_INFO("[WARN] [ADC] Queue send failed (ch: %d)", s_adc_var.server_adc_cfg[i].channel);
                                }
                            }
                        }
                    }
                    break;

                default:
                    break;
                }
            }
        }
    }
}
