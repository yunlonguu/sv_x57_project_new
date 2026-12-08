/**
 * @file sv_server_io_in.c
 * @brief IO输入服务层实现，提供IO输入的滤波处理和队列管理服务
 * @date 2026-03-20
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_os.h"

#include "common_log.h"

#include "sever_common_io_in.h"
#include "sv_server_io_in.h"

#include <string.h>
#include "sv_bsp_io_in.h"

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief IO输入滤波结构体
 */
typedef struct {
    sv_uint32_t count;                  /**< 计数器 */
    sv_uint32_t total_sample_num;       /**< 总采样次数 */
    sv_uint32_t ValidNum;               /**< 有效计数 */
    sv_uint32_t InValidNum;             /**< 无效计数 */
    sv_uint32_t FilterNum;              /**< 已采样数量 */
    sv_uint32_t FilterNum_release;      /**< 释放采样数量 */
    sv_gpio_in_state_t ValidFlag;       /**< 有效标志状态 */
    sv_bool_t is_updated;               /**< 更新标志 */
} sv_io_in_filter_t;

/**
 * @brief IO输入服务层全局变量集合 (统一收纳本文件所有文件级变量, 便于管理查看)
 */
typedef struct {
    sv_queue_t                    xIOINTxQueue;                              /* IO输入发送队列句柄 */
    sv_server_io_in_result_t      queue_io_in_msg;                           /* IO输入结果队列消息 */
    sv_bool_t                     io_in_run_enable;                          /* IO输入运行使能标志 */
    sv_bool_t                     s_channel_initialized[SERVER_IO_IN_PIN_MAX];/* 通道初始化标志(下标=通道号) */
    sv_io_in_filter_t             IoInFilter[SERVER_IO_IN_PIN_MAX];          /* IO输入滤波数组 */
    sv_server_io_in_default_cfg_t server_io_in_cfg[SERVER_IO_IN_PIN_MAX];    /* IO输入服务配置数组 */
} s_io_in_var_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief IO输入服务层全局变量 */
static s_io_in_var_t s_io_in_var = {
    .io_in_run_enable      = SV_FALSE,
    .s_channel_initialized = {SV_FALSE},
};

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/**
 * @brief IO输入轮询处理函数（单轮）
 * @param period 调度周期(ms)，由统一调度线程传入
 * @note 由统一调度线程周期性调用，单轮执行采样滤波和命令处理。
 *       s_io_in_var.io_in_run_enable 控制是否执行。
 */
void sv_server_io_in_task(sv_uint32_t period);

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化IO输入服务模块
 * @return SV_TRUE:成功，SV_FALSE:失败
 * 
 * @details 此函数执行以下操作：
 *   1. 创建IO输入接收队列
 *   2. 创建IO输入发送队列
 *   3. 检查队列创建是否成功
 * 
 * @note 此函数应在系统初始化时调用
 */
sv_io_in_err_t sv_server_io_in_init(void)
{
    sv_io_in_err_t bspRet;

    /* 级联初始化 BSP 层 */
    bspRet = sv_bsp_io_in_init();
    if (bspRet != SV_IO_IN_OK) {
        SV_LOG_INFO("[ERROR] [IO_IN] sv_server_io_in_init: BSP init failed (err: %d)", bspRet);
        return bspRet;
    }

    /* 创建发送队列 */
    s_io_in_var.xIOINTxQueue = sv_queue_create(&(sv_queue_cfg_t){
        .name     = "io_in_tx",
        .msg_size = sizeof(sv_server_io_in_result_t),
        .max_msgs = SERVER_IO_IN_PIN_MAX
    });

    if (s_io_in_var.xIOINTxQueue.handle == SV_OS_NULL) {
        SV_LOG_INFO("[ERROR] [IO_IN] sv_server_io_in_init: Queue create failed");
        return SV_IO_IN_ERR_ALLOC_FAIL;
    }

    SV_LOG_INFO("[INFO] [IO_IN] sv_server_io_in_init: OK");
    return SV_IO_IN_OK;
}



/**
 * @brief 配置IO输入引脚滤波参数（单引脚逐个初始化）
 * @param cfg 引脚配置参数指针
 * @return SV_TRUE:成功，SV_FALSE:失败
 * 
 * @details 此函数执行以下操作：
 *   1. 设置引脚配置参数
 *   2. 初始化滤波状态
 *   3. 递增引脚索引计数器
 * @note 每次配置一个引脚，内部调用BSP完成引脚初始化并累积配置
 */
sv_io_in_err_t sv_server_io_in_channel_init(sv_server_io_in_default_cfg_t *cfg)
{
    sv_io_in_err_t status;
    sv_bsp_io_in_default_cfg_t pin_in_cfg = {0};
    sv_uint8_t channel;

    if(cfg == NULL)
    {
        SV_LOG_INFO("[ERROR] [IO_IN] sv_server_io_in_channel_init: cfg is NULL");
        return SV_IO_IN_ERROR_PARAM;
    }

    channel = cfg->parm.channel;
    if(channel >= SERVER_IO_IN_PIN_MAX)
    {
        SV_LOG_INFO("[ERROR] [IO_IN] sv_server_io_in_channel_init: channel %d exceeds max %d",
                    channel, SERVER_IO_IN_PIN_MAX);
        return SV_IO_IN_ERR_OVER_NUM;
    }

    if (s_io_in_var.s_channel_initialized[channel]) {
        return SV_IO_IN_OK;
    }
    
    /* 转换为BSP层配置 (物理引脚号由BSP层板级映射表提供) */
    pin_in_cfg.parm.channel = channel;

    /* 上下拉: 上拉/下拉互斥, 均未使能则为无上下拉 */
    if (cfg->pull_up) {
        pin_in_cfg.parm.pull_config = SV_GPIO_PULL_UP;
    } else if (cfg->pull_down) {
        pin_in_cfg.parm.pull_config = SV_GPIO_PULL_DOWN;
    } else {
        pin_in_cfg.parm.pull_config = SV_GPIO_PULL_NONE;
    }

    status = sv_bsp_io_in_channel_init(&pin_in_cfg);
    if(status != SV_IO_IN_OK)
    {
        SV_LOG_INFO("[ERROR] [IO_IN] sv_server_io_in_channel_init: BSP config failed (err: %d)", status);
        return status;
    }
    /* 配置滤波参数 */              
    s_io_in_var.server_io_in_cfg[channel].parm.channel       = channel;
    s_io_in_var.server_io_in_cfg[channel].valid_sample_num   = cfg->valid_sample_num;
    s_io_in_var.server_io_in_cfg[channel].invalid_sample_num = cfg->invalid_sample_num;
    s_io_in_var.server_io_in_cfg[channel].period             = cfg->period;
    s_io_in_var.server_io_in_cfg[channel].auto_report        = cfg->auto_report;
    s_io_in_var.server_io_in_cfg[channel].active_level       = cfg->active_level;

    /* 初始化滤波状态 */
    s_io_in_var.IoInFilter[channel].count = 0;
    s_io_in_var.IoInFilter[channel].total_sample_num = 0;
    s_io_in_var.IoInFilter[channel].ValidNum = 0;
    s_io_in_var.IoInFilter[channel].InValidNum = 0;
    s_io_in_var.IoInFilter[channel].FilterNum = 2;
    s_io_in_var.IoInFilter[channel].FilterNum_release = 60;
    s_io_in_var.IoInFilter[channel].ValidFlag = SV_GPIO_IN_INVALID;
    s_io_in_var.IoInFilter[channel].is_updated = SV_FALSE;

    s_io_in_var.s_channel_initialized[channel] = SV_TRUE;
        
    return SV_IO_IN_OK;
}

/**
 * @brief 获取数字输入默认配置 (服务层算法参数 + BSP层板级默认值)
 * @param channel 逻辑通道号
 * @return 默认配置指针; NULL表示该逻辑通道无板级默认配置(未登记)
 * @note 返回值指向内部static缓冲区, 非线程安全, 调用者应在下次调用前完成拷贝
 */
const sv_server_io_in_default_cfg_t *sv_server_io_in_get_default_cfg(sv_uint8_t channel)
{
    static sv_server_io_in_default_cfg_t default_cfg = {
        .valid_sample_num   = 8,
        .invalid_sample_num = 8,
        .period             = 10,
        .auto_report        = SV_FALSE,
        .active_level       = SV_GPIO_LEVEL_LOW,
        .pull_up            = SV_FALSE,
        .pull_down          = SV_FALSE,
    };
    const sv_bsp_io_in_default_cfg_t *bsp_cfg = sv_bsp_io_in_get_default_cfg(channel);

    /* 无板级默认配置即代表该逻辑通道未登记, 返回NULL */
    if (bsp_cfg == SV_NULL) {
        return SV_NULL;
    }

    /* ① BSP层板级默认值(通道号 + 上下拉) */
    default_cfg.parm         = bsp_cfg->parm;
    default_cfg.parm.channel = channel;

    return &default_cfg;
}

/**
 * @brief 重置IO输入服务模块
 * @return SV_IO_IN_OK:成功
 */
sv_io_in_err_t sv_server_io_in_reset(void)
{
    return SV_IO_IN_OK;
}

/**
 * @brief 启动IO输入服务
 * @return SV_IO_IN_OK:成功
 */
sv_io_in_err_t sv_server_io_in_start(void)
{
    s_io_in_var.io_in_run_enable = SV_TRUE;
    return SV_IO_IN_OK;
}

/**
 * @brief 停止IO输入服务
 * @return SV_IO_IN_OK:成功
 */
sv_io_in_err_t sv_server_io_in_stop(void)
{
    s_io_in_var.io_in_run_enable = SV_FALSE;
    return SV_IO_IN_OK;
}

/**
 * @brief 向IO输入服务写入命令
 * @param msg 命令消息指针
 * @return SV_OS_OK:成功，SV_OS_ERROR:失败
 */


/**
 * @brief 从IO输入服务读取结果消息
 * @param msg 结果消息指针（输出参数）
 * @return SV_OS_OK:成功，SV_OS_ERROR:失败
 */
sv_err_t sv_server_io_in_read_msg(sv_server_io_in_result_t *msg)
{
    sv_err_t xTransed = SV_OS_EINVAL;
    
    if (s_io_in_var.xIOINTxQueue.handle != SV_OS_NULL) {
        xTransed = sv_queue_recv(s_io_in_var.xIOINTxQueue, msg, sizeof(sv_server_io_in_result_t));
    }

    return xTransed;
}

/**
 * @brief IO输入采样循环函数
 * @param period 周期时间（毫秒）
 * 
 * @details 此函数执行以下操作：
 *   1. 遍历所有IO输入引脚
 *   2. 读取引脚电平状态
 *   3. 执行滤波处理
 *   4. 根据配置决定是否自动上报
 */
static void sv_server_io_in_sample_process(sv_uint32_t period)
{
    sv_uint32_t i = 0;
    sv_gpio_level_t level;
    sv_io_in_err_t state;

    for (i = 0; i < SERVER_IO_IN_PIN_MAX; i++) {
        if (!s_io_in_var.s_channel_initialized[i]) {
            continue;
        }

        s_io_in_var.IoInFilter[i].count += period;
        if (s_io_in_var.IoInFilter[i].count >= s_io_in_var.server_io_in_cfg[i].period) {
            s_io_in_var.IoInFilter[i].count = 0;
            state = sv_bsp_io_in_read_level(i, &level);
            
            if (state == SV_IO_IN_OK) {
                /* 更新总采样次数 */
                if (s_io_in_var.IoInFilter[i].total_sample_num < s_io_in_var.server_io_in_cfg[i].valid_sample_num) {
                    s_io_in_var.IoInFilter[i].total_sample_num++;
                }
                else {
                    s_io_in_var.IoInFilter[i].is_updated = SV_TRUE;
                }
              
                /* 检测有效电平 */
                if (level == s_io_in_var.server_io_in_cfg[i].active_level) {
                    if (s_io_in_var.IoInFilter[i].ValidNum < s_io_in_var.server_io_in_cfg[i].valid_sample_num) {
                        s_io_in_var.IoInFilter[i].ValidNum++;
                    }
                    else {
                        s_io_in_var.IoInFilter[i].ValidFlag = SV_GPIO_IN_VALID;

                        /* 自动上报有效状态 */
                        if (s_io_in_var.server_io_in_cfg[i].auto_report == SV_TRUE) {
                            s_io_in_var.queue_io_in_msg.number = i;
                            s_io_in_var.queue_io_in_msg.err = SV_IO_IN_ERR_NONE;
                            s_io_in_var.queue_io_in_msg.state = s_io_in_var.IoInFilter[i].ValidFlag;
                            s_io_in_var.queue_io_in_msg.is_updated = 1;
                            (void)sv_queue_send(s_io_in_var.xIOINTxQueue, &s_io_in_var.queue_io_in_msg, sizeof(sv_server_io_in_result_t)); 
                        }
                    }

                    s_io_in_var.IoInFilter[i].InValidNum = 0;
                }
                else {
                    /* 检测无效电平 */
                    if (s_io_in_var.IoInFilter[i].InValidNum < s_io_in_var.server_io_in_cfg[i].invalid_sample_num) {
                        s_io_in_var.IoInFilter[i].InValidNum++;
                    }
                    else {
                        s_io_in_var.IoInFilter[i].ValidFlag = SV_GPIO_IN_INVALID;
                        
                        /* 自动上报无效状态 */
                        if (s_io_in_var.server_io_in_cfg[i].auto_report == SV_TRUE) {
                            s_io_in_var.queue_io_in_msg.number = i;
                            s_io_in_var.queue_io_in_msg.err = SV_IO_IN_ERR_NONE;
                            s_io_in_var.queue_io_in_msg.state = s_io_in_var.IoInFilter[i].ValidFlag;
                            s_io_in_var.queue_io_in_msg.is_updated = 1;
                            (void)sv_queue_send(s_io_in_var.xIOINTxQueue, &s_io_in_var.queue_io_in_msg, sizeof(sv_server_io_in_result_t)); 
                        }
                    }

                    s_io_in_var.IoInFilter[i].ValidNum = 0;
                }
            }
        }
    }   
}

/**
 * @brief 反初始化IO输入服务（删除线程 + 队列）
 * @return SV_IO_IN_OK:成功
 */
sv_io_in_err_t sv_server_io_in_deinit(void)
{
    /* 停止服务 */
    s_io_in_var.io_in_run_enable = SV_FALSE;

    /* 删除发送队列 */
    if (s_io_in_var.xIOINTxQueue.handle != SV_OS_NULL) {
        sv_queue_delete(s_io_in_var.xIOINTxQueue);
        s_io_in_var.xIOINTxQueue.handle = SV_OS_NULL;
    }

    /* 清空初始化标志 */
    memset(s_io_in_var.s_channel_initialized, 0, sizeof(s_io_in_var.s_channel_initialized));

    return SV_IO_IN_OK;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief IO输入轮询处理函数（单轮）
 * @param period 调度周期(ms)，由统一调度线程传入
 * @note 由统一调度线程周期性调用，每轮执行一次采样滤波和命令处理。
 *       由 s_io_in_var.io_in_run_enable 控制是否执行。
 */
void sv_server_io_in_task(sv_uint32_t period)
{
    if (s_io_in_var.io_in_run_enable == SV_TRUE) {
        sv_server_io_in_sample_process(period);
    }
}
