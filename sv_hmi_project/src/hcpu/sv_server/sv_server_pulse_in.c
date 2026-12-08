/**
 * @file sv_server_pulse_in.c
 * @brief 脉冲输入服务层实现（优化版）
 * @date 2026-04-01
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */


#include <string.h>
#include "sv_server_pulse_in.h"
#include "sv_bsp_pulse_in.h"
#include "sv_bsp_pulse_in_cfg.h"
#include "common_log.h"
/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief 脉冲输入滤波结构体
 */
typedef struct {
    sv_uint32_t count;                  /**< 计数器 */
    sv_uint32_t data[24];               /**< 数据缓冲区 */
    sv_uint32_t Result;                 /**< 计算结果 */
    sv_uint32_t FinalResult;            /**< 最终结果 */
    sv_uint8_t Updated;                 /**< 更新标志 */
    sv_uint8_t AdCounter;               /**< 计数器索引 */
    sv_uint8_t no_signal_count;         /**< 无信号计数器 */
    sv_bool_t has_signal;               /**< 是否有信号标志 */
} sv_pulse_in_filter_t;

/**
 * @brief 脉冲输入服务层全局变量集合 (统一收纳本文件所有文件级变量, 便于管理查看)
 */
typedef struct {
    sv_pulse_in_filter_t             PulseInFilter[BSP_PULSE_IN_CHANNEL_MAX];          /* 脉冲输入滤波数组 */
    sv_server_pulse_in_default_cfg_t server_pulse_in_cfg[BSP_PULSE_IN_CHANNEL_MAX];   /* 脉冲输入服务配置数组 */
    sv_bool_t                        pulse_in_run_enable[BSP_PULSE_IN_CHANNEL_MAX];   /* 运行使能标志(每通道独立) */
    sv_bool_t                        s_channel_initialized[BSP_PULSE_IN_CHANNEL_MAX]; /* 通道初始化标志(下标=通道号) */
    sv_server_pulse_in_callback_t    s_pulse_in_callbacks[BSP_PULSE_IN_CHANNEL_MAX];  /* 回调函数数组 */
    sv_server_pulse_in_result_t      s_pulse_in_data[BSP_PULSE_IN_CHANNEL_MAX];       /* 测量结果(传递给回调) */
} s_pulse_in_var_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief 脉冲输入服务层全局变量 */
static s_pulse_in_var_t s_pulse_in_var = {
    .pulse_in_run_enable   = {SV_FALSE},
    .s_channel_initialized = {SV_FALSE},
    .s_pulse_in_callbacks  = {0},
};

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/**
 * @brief 脉冲输入采样循环函数
 * @param period 周期时间（毫秒）
 */
static void sv_server_pulse_in_sample_process(sv_uint32_t period);

/**
 * @brief 脉冲输入单轮处理函数 (由统一调度框架 sv_server_task 周期调用)
 * @param period 调度周期 (ms)
 * @note 每被调用一次执行一轮采样/滤波/回调; 不再自循环, 线程由 sv_server.c 统一管理
 */
void sv_server_pulse_in_task(sv_uint32_t period);

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 配置脉冲输入通道参数
 * @param cfg 配置参数指针
 * @return SV_PULSE_IN_OK:成功，其他:失败
 * 
 * @details 此函数执行以下操作：
 *   1. 设置通道配置参数
 *   2. 按逻辑通道匹配板级配置表, 初始化该通道硬件 (GPIO pinmux + 定时器 IC)
 *   3. 递增通道索引计数器
 */
sv_pulse_in_err_t sv_server_pulse_in_channel_init(sv_server_pulse_in_default_cfg_t *cfg)
{
    sv_pulse_in_err_t ret;
    sv_uint8_t channel;

    if (cfg == NULL) {
        return SV_PULSE_IN_ERROR_PARAM;
    }

    channel = cfg->parm.logical_ch;
    if (channel >= BSP_PULSE_IN_CHANNEL_MAX) {
        return SV_PULSE_IN_ERROR_PARAM;
    }

    if (s_pulse_in_var.s_channel_initialized[channel]) {
        return SV_PULSE_IN_OK;
    }

    s_pulse_in_var.server_pulse_in_cfg[channel].parm.logical_ch = channel;
    s_pulse_in_var.server_pulse_in_cfg[channel].period_ms  = cfg->period_ms;
    s_pulse_in_var.server_pulse_in_cfg[channel].sample_num = cfg->sample_num;
    s_pulse_in_var.server_pulse_in_cfg[channel].filter_type     = cfg->filter_type;
    s_pulse_in_var.server_pulse_in_cfg[channel].value_type      = cfg->value_type;

    /* 按逻辑通道从板级配置表查找对应硬件映射, 初始化 GPIO pinmux + 定时器 IC */
    {
        sv_bsp_pulse_in_map_t pulse_in_map[BSP_PULSE_IN_CHANNEL_MAX];
        int ch_cnt = bsp_pulse_in_cfg_get_table(pulse_in_map, BSP_PULSE_IN_CHANNEL_MAX);
        int j;
        sv_bool_t found = SV_FALSE;

        for (j = 0; j < ch_cnt; j++) {
            if (pulse_in_map[j].logical_ch == channel) {
                /* 硬件映射 + 采集参数均由 BSP 板级默认配置表提供, 直接作为 channel_init 入参;
                 * 映射表在此仅用于判定该逻辑通道是否已接线 */
                const sv_bsp_pulse_in_default_cfg_t *def_cfg =
                    sv_bsp_pulse_in_get_default_cfg((sv_uint8_t)channel);
                if (def_cfg == SV_NULL) {
                    return SV_PULSE_IN_ERROR_PARAM;
                }
                ret = sv_bsp_pulse_in_channel_init(def_cfg);
                if (ret != SV_PULSE_IN_OK) {
                    SV_LOG_INFO("[ERROR] [PULSE] sv_server_pulse_in_channel_init: ch=%d BSP init failed (err: %d)",
                                (int)channel, ret);
                    return ret;
                }
                found = SV_TRUE;
                break;
            }
        }

        if (!found) {
            SV_LOG_INFO("[ERROR] [PULSE] sv_server_pulse_in_channel_init: ch=%d not found in config table", (int)channel);
            return SV_PULSE_IN_ERROR_PARAM;
        }
    }

    s_pulse_in_var.s_channel_initialized[channel] = SV_TRUE;
    return SV_PULSE_IN_OK;
}

/**
 * @brief 初始化脉冲输入服务模块
 * @return SV_PULSE_IN_OK:成功，其他:失败
 * 
 * @details 此函数执行以下操作：
 *   1. 调用BSP层全局初始化（1MHz 计数频率, 实际定时器由 HAL 资源表决定: GPTIM5/ATIM1/ATIM2）
 *   2. 初始化滤波器和数据结构
 * @note 各通道硬件 (GPIO + 定时器 IC) 的初始化延迟到 sv_server_pulse_in_channel_init() 调用时进行
 *       此函数应在系统初始化时调用
 *       不再创建独立线程; 周期采样由统一调度框架 sv_server_task 调用 sv_server_pulse_in_task
 */
sv_pulse_in_err_t sv_server_pulse_in_init(void)
{
    sv_uint8_t i;
    sv_pulse_in_err_t ret;
    
    /* 初始化BSP层脉冲输入模块 (HAL 全局初始化: 1MHz 计数频率) */
    ret = sv_bsp_pulse_in_init();
    if (ret != SV_PULSE_IN_OK) {
        SV_LOG_INFO("[ERROR] [PULSE] sv_server_pulse_in_init: BSP init failed (err: %d)", ret);
        return ret;
    }

    /* 初始化滤波器、运行状态、回调 */
    for (i = 0; i < BSP_PULSE_IN_CHANNEL_MAX; i++) {
        memset(&s_pulse_in_var.PulseInFilter[i], 0, sizeof(sv_pulse_in_filter_t));
        memset(&s_pulse_in_var.s_pulse_in_data[i], 0, sizeof(sv_server_pulse_in_result_t));
        s_pulse_in_var.s_pulse_in_callbacks[i] = NULL;
        s_pulse_in_var.pulse_in_run_enable[i] = SV_FALSE;
        s_pulse_in_var.s_channel_initialized[i] = SV_FALSE;
    }
    
    SV_LOG_INFO("[INFO] [PULSE] sv_server_pulse_in_init: initialized (no thread, scheduled by sv_server_task)");
    return SV_PULSE_IN_OK;
}

/**
 * @brief 注册脉冲输入回调函数
 * @param channel 通道号
 * @param callback 回调函数指针（NULL表示注销）
 * @return SV_TRUE:成功，SV_FALSE:失败
 * 
 * @details 当通道有新数据时，会调用注册的回调函数
 * @note 回调函数会在Service层的任务上下文中调用，可安全访问FreeRTOS API
 */
sv_bool_t sv_server_pulse_in_register_callback(
    sv_uint8_t channel,
    sv_server_pulse_in_callback_t callback)
{
    if (channel >= BSP_PULSE_IN_CHANNEL_MAX) {
        return SV_FALSE;
    }
    
    s_pulse_in_var.s_pulse_in_callbacks[channel] = callback;
    return SV_TRUE;
}

/**
 * @brief 启动所有通道的脉冲输入服务
 * @return SV_PULSE_IN_OK:成功
 */
sv_pulse_in_err_t sv_server_pulse_in_start(void)
{
    sv_uint8_t channel;
    sv_pulse_in_err_t ret;

    for (channel = 0; channel < BSP_PULSE_IN_CHANNEL_MAX; channel++) {
        if (!s_pulse_in_var.s_channel_initialized[channel]) {
            continue;
        }

        ret = sv_bsp_pulse_in_channel_start(channel);
        if (ret != SV_PULSE_IN_OK) {
            SV_LOG_INFO("[ERROR] [PULSE] sv_server_pulse_in_start: BSP start failed (err: %d, channel: %d)",
                     ret, channel);
            return ret;
        }

        s_pulse_in_var.pulse_in_run_enable[channel] = SV_TRUE;
    }

    return SV_PULSE_IN_OK;
}

/**
 * @brief 停止所有通道的脉冲输入服务
 * @return SV_PULSE_IN_OK:成功
 */
sv_pulse_in_err_t sv_server_pulse_in_stop(void)
{
    sv_uint8_t channel;

    for (channel = 0; channel < BSP_PULSE_IN_CHANNEL_MAX; channel++) {
        if (s_pulse_in_var.s_channel_initialized[channel]) {
            s_pulse_in_var.pulse_in_run_enable[channel] = SV_FALSE;
            sv_bsp_pulse_in_channel_stop(channel);
        }
    }

    return SV_PULSE_IN_OK;
}

/**
 * @brief 反初始化脉冲输入服务（停止所有通道，线程由 sv_server.c 统一管理）
 * @return SV_PULSE_IN_OK:成功
 */
sv_pulse_in_err_t sv_server_pulse_in_deinit_all(void)
{
    sv_uint8_t i;
    
    /* 停止所有通道 */
    for (i = 0; i < BSP_PULSE_IN_CHANNEL_MAX; i++) {
        if (s_pulse_in_var.s_channel_initialized[i]) {
            s_pulse_in_var.pulse_in_run_enable[i] = SV_FALSE;
            sv_bsp_pulse_in_channel_stop(i);
        }
    }

    /* 清空初始化标志 */
    memset(s_pulse_in_var.s_channel_initialized, 0, sizeof(s_pulse_in_var.s_channel_initialized));

    return SV_PULSE_IN_OK;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief 脉冲输入采样循环函数
 * @param period 周期时间（毫秒）
 * 
 * @details 此函数执行以下操作：
 *   1. 遍历所有脉冲输入通道
 *   2. 从BSP层获取统计数据（原子操作，自动清零）
 *   3. 检测无信号状态（连续多个周期无脉冲则判定为无信号）
 *   4. 执行滤波处理（支持3种滤波类型）
 *   5. 根据配置决定是否自动上报
 * 
 * @note 此函数仅供本文件内部使用，优化后不再使用FIFO
 */
static void sv_server_pulse_in_sample_process(sv_uint32_t period)
{
    sv_uint8_t i = 0;
    sv_uint32_t sum_pulse_width = 0;
    sv_uint32_t sample_count = 0;
    sv_uint32_t avg_pulse_width = 0;
    sv_uint32_t avg_freq = 0;
    sv_pulse_in_capture_t bsp_data;

    for (i = 0; i < BSP_PULSE_IN_CHANNEL_MAX; i++) {
        /* 该通道未启动，跳过 */
        if (s_pulse_in_var.pulse_in_run_enable[i] == SV_FALSE) {
            continue;
        }
        
        s_pulse_in_var.PulseInFilter[i].count += period;
        
        if (s_pulse_in_var.PulseInFilter[i].count >= s_pulse_in_var.server_pulse_in_cfg[i].period_ms) {
            s_pulse_in_var.PulseInFilter[i].count = 0;
            
            /* 从BSP层读取脉冲数据: HAL单次只返回一个样本, 需循环读空后自行累加统计
             * 读取后环形缓冲自动前移, 样本不重复、不遗漏 (等价于原"一次读完"的聚合效果) */
            sum_pulse_width = 0U;
            sample_count    = 0U;

            while (sv_bsp_pulse_in_read(i, &bsp_data) == SV_TRUE) {
                sum_pulse_width += bsp_data.sum_pulse_width;
                sample_count    += bsp_data.sample_count;

                /* 达到上限即停止, 剩余样本留待下一周期, 避免长时间占用轮询任务 */
                if (sample_count >= SV_SERVER_PULSE_IN_MAX_READ_PER_CYCLE) {
                    break;
                }
            }

            /* 本周期有样本 → 走滤波上报; 无样本 → 走无信号检测 */
            if (sample_count > 0U) {
                /* 有脉冲信号，重置无信号计数器 */
                s_pulse_in_var.PulseInFilter[i].no_signal_count = 0;
                s_pulse_in_var.PulseInFilter[i].has_signal = SV_TRUE;
                
                /* 计算平均脉宽 */
                avg_pulse_width = sum_pulse_width / sample_count;
                
                /* 转换为频率 */
                if (avg_pulse_width > 0) {
                    avg_freq = SV_PULSE_IN_BSP_CLOCK_HZ / avg_pulse_width;
                }
                    
                    switch (s_pulse_in_var.server_pulse_in_cfg[i].filter_type) {
                        case SV_PULSE_IN_FILTER_TYPE1:
                            /* 滤波类型1：直接使用平均值 */
                            s_pulse_in_var.PulseInFilter[i].FinalResult = avg_freq;
                            s_pulse_in_var.PulseInFilter[i].Updated = 1;
                            break;

                        case SV_PULSE_IN_FILTER_TYPE2:
                            /* 滤波类型2：去极值均值滤波 */
                            /* 存储历史数据 */
                            s_pulse_in_var.PulseInFilter[i].data[s_pulse_in_var.PulseInFilter[i].AdCounter] = avg_freq;
                            s_pulse_in_var.PulseInFilter[i].AdCounter++;
                            
                            if (s_pulse_in_var.PulseInFilter[i].AdCounter >= s_pulse_in_var.server_pulse_in_cfg[i].sample_num) {
                                sv_uint32_t max_val = s_pulse_in_var.PulseInFilter[i].data[0];
                                sv_uint32_t min_val = s_pulse_in_var.PulseInFilter[i].data[0];
                                sv_uint32_t sum = 0;
                                sv_uint8_t j;
                                
                                /* 找出最大值和最小值，并计算总和 */
                                for (j = 0; j < s_pulse_in_var.server_pulse_in_cfg[i].sample_num; j++) {
                                    if (s_pulse_in_var.PulseInFilter[i].data[j] > max_val) {
                                        max_val = s_pulse_in_var.PulseInFilter[i].data[j];
                                    }
                                    if (s_pulse_in_var.PulseInFilter[i].data[j] < min_val) {
                                        min_val = s_pulse_in_var.PulseInFilter[i].data[j];
                                    }
                                    sum += s_pulse_in_var.PulseInFilter[i].data[j];
                                }
                                
                                /* 去除最大值和最小值后计算平均值 */
                                if (s_pulse_in_var.server_pulse_in_cfg[i].sample_num > 2) {
                                    s_pulse_in_var.PulseInFilter[i].FinalResult = (sum - max_val - min_val) / (s_pulse_in_var.server_pulse_in_cfg[i].sample_num - 2);
                                } else {
                                    s_pulse_in_var.PulseInFilter[i].FinalResult = sum / s_pulse_in_var.server_pulse_in_cfg[i].sample_num;
                                }
                                
                                s_pulse_in_var.PulseInFilter[i].Updated = 1;
                                
                                /* 重置 */
                                s_pulse_in_var.PulseInFilter[i].AdCounter = 0;
                            }
                            break;

                        case SV_PULSE_IN_FILTER_TYPE3:
                            /* 滤波类型3：滑动平均滤波 */
                            if (s_pulse_in_var.PulseInFilter[i].Updated != 1) {
                                /* 初始化阶段：填充缓冲区 */
                                s_pulse_in_var.PulseInFilter[i].data[s_pulse_in_var.PulseInFilter[i].AdCounter] = avg_freq;
                                s_pulse_in_var.PulseInFilter[i].Result += avg_freq;
                                s_pulse_in_var.PulseInFilter[i].AdCounter++;
                                
                                if (s_pulse_in_var.PulseInFilter[i].AdCounter >= s_pulse_in_var.server_pulse_in_cfg[i].sample_num) {
                                    s_pulse_in_var.PulseInFilter[i].FinalResult = s_pulse_in_var.PulseInFilter[i].Result / s_pulse_in_var.server_pulse_in_cfg[i].sample_num;
                                    s_pulse_in_var.PulseInFilter[i].Updated = 1;
                                    s_pulse_in_var.PulseInFilter[i].AdCounter = 0;
                                    s_pulse_in_var.PulseInFilter[i].Result = 0;
                                }
                            }
                            else {
                                /* 运行阶段：滑动更新 */
                                sv_uint32_t old_value = s_pulse_in_var.PulseInFilter[i].data[s_pulse_in_var.PulseInFilter[i].AdCounter];
                                s_pulse_in_var.PulseInFilter[i].Result = s_pulse_in_var.PulseInFilter[i].Result - old_value + avg_freq;
                                s_pulse_in_var.PulseInFilter[i].data[s_pulse_in_var.PulseInFilter[i].AdCounter] = avg_freq;
                                s_pulse_in_var.PulseInFilter[i].AdCounter++;
                                
                                if (s_pulse_in_var.PulseInFilter[i].AdCounter >= s_pulse_in_var.server_pulse_in_cfg[i].sample_num) {
                                    s_pulse_in_var.PulseInFilter[i].AdCounter = 0;
                                }
                                
                                s_pulse_in_var.PulseInFilter[i].FinalResult = s_pulse_in_var.PulseInFilter[i].Result / s_pulse_in_var.server_pulse_in_cfg[i].sample_num;
                            }
                            break;

                        default:
                            s_pulse_in_var.PulseInFilter[i].FinalResult = avg_freq;
                            s_pulse_in_var.PulseInFilter[i].Updated = 1;
                            break;
                    }

                    /* 数据有效，触发回调 */
                    if (s_pulse_in_var.PulseInFilter[i].Updated == 1) {
                        /* 填充测量数据结构体 */
                        s_pulse_in_var.s_pulse_in_data[i].channel = i;
                        s_pulse_in_var.s_pulse_in_data[i].freq_hz = s_pulse_in_var.PulseInFilter[i].FinalResult;
                        s_pulse_in_var.s_pulse_in_data[i].timestamp_ms = sv_os_get_tick_ms();
                        s_pulse_in_var.s_pulse_in_data[i].sample_count = sample_count;
                        s_pulse_in_var.s_pulse_in_data[i].is_valid = SV_TRUE;
                        
                        /* 调用回调函数 */
                        if (s_pulse_in_var.s_pulse_in_callbacks[i] != NULL) {
                            s_pulse_in_var.s_pulse_in_callbacks[i](&s_pulse_in_var.s_pulse_in_data[i]);
                        }
                    }
                } else {
                    /* 无脉冲信号，递增无信号计数器 */
                    s_pulse_in_var.PulseInFilter[i].no_signal_count++;
                    
                    /* 达到无信号阈值，设置频率为0 */
                    if (s_pulse_in_var.PulseInFilter[i].no_signal_count >= PULSE_IN_NO_SIGNAL_THRESHOLD) {
                        /* 标记为无信号 */
                        s_pulse_in_var.PulseInFilter[i].has_signal = SV_FALSE;
                        s_pulse_in_var.PulseInFilter[i].FinalResult = 0;
                        s_pulse_in_var.PulseInFilter[i].Updated = 1;
                        
                        /* 填充测量数据结构体 */
                        s_pulse_in_var.s_pulse_in_data[i].channel = i;
                        s_pulse_in_var.s_pulse_in_data[i].freq_hz = 0;
                        s_pulse_in_var.s_pulse_in_data[i].timestamp_ms = sv_os_get_tick_ms();
                        s_pulse_in_var.s_pulse_in_data[i].sample_count = 0;
                        s_pulse_in_var.s_pulse_in_data[i].is_valid = SV_FALSE;  /* 标记数据无效 */
                        
                        /* 调用回调函数，通知应用层无信号 */
                        if (s_pulse_in_var.s_pulse_in_callbacks[i] != NULL) {
                            s_pulse_in_var.s_pulse_in_callbacks[i](&s_pulse_in_var.s_pulse_in_data[i]);
                        }
                    }
                }
            }
        }
    }

/**
 * @brief 脉冲输入单轮处理函数 (供统一调度框架 sv_server_task 调用)
 * @param period 调度周期 (ms)
 *
 * @note 每被调用一次执行一轮采样/滤波/回调 (不再自循环):
 *       遍历所有通道, 仅处理已启用的通道
 *       由各通道的 s_pulse_in_var.pulse_in_run_enable 标志控制该通道是否参与轮询
 */
void sv_server_pulse_in_task(sv_uint32_t period)
{
    sv_server_pulse_in_sample_process(period);
}

/**
 * @brief 获取指定通道的默认配置（采集参数取自BSP板级默认值）
 * @param channel 通道号
 * @retval 非NULL 成功, 返回默认配置指针
 * @retval NULL    通道号无效
 * @note 返回指向内部static缓冲区的指针, 非线程安全; 调用者应在下次调用前完成拷贝
 */
const sv_server_pulse_in_default_cfg_t *sv_server_pulse_in_get_default_cfg(sv_uint8_t channel)
{
    static sv_server_pulse_in_default_cfg_t s_cfg;
    const sv_bsp_pulse_in_default_cfg_t *bsp_cfg = sv_bsp_pulse_in_get_default_cfg(channel);

    if (bsp_cfg == SV_NULL) {
        return SV_NULL;
    }

    /* 通用采集参数整体取自BSP板级默认值 (含通道号/工作模式/边沿等) */
    s_cfg.parm = bsp_cfg->parm;

    /* 服务层算法参数默认值 (板级不感知) */
    s_cfg.period_ms   = SV_SERVER_PULSE_IN_DEFAULT_PERIOD_MS;
    s_cfg.sample_num  = SV_SERVER_PULSE_IN_DEFAULT_SAMPLE_NUM;
    s_cfg.filter_type = SV_SERVER_PULSE_IN_DEFAULT_FILTER_TYPE;
    s_cfg.value_type  = SV_SERVER_PULSE_IN_DEFAULT_VALUE_TYPE;

    return &s_cfg;
}
