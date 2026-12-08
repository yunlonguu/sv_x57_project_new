/**
 * @file common_pulse_in.h
 * @brief Pulse Input(脉冲输入/输入捕获) 通用层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 * @note 本文件只定义与芯片无关的脉冲输入公共类型(模式 / 边沿 / 极性 / 滤波 /
 *       通用配置 / 捕获数据 / 测量数据 / 错误码), 各层 (HAL/BSP/Server) 统一复用
 */

#ifndef COMMON_PULSE_IN_H
#define COMMON_PULSE_IN_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_COMMON_PULSE_IN extern

/** @brief 计算统一物理通道号: (timer - 1) * 4 + (comp - 1)
 *  @note 思澈平台无 COMP_0, 定时器/通道编号均从 1 开始
 */
#define SV_PULSE_IN_PHYSICAL_CH(timer, comp)  ((sv_uint8_t)(((timer) - 1) * 4 + ((comp) - 1)))

/** @brief 最大物理通道数 ((GPTMR1~5 + ATMR1~2) × 4个COMP通道) */
#define SV_PULSE_IN_PHYSICAL_CH_MAX                 28

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief 脉冲输入工作模式
 */
typedef enum {
    SV_PULSE_IN_MODE_COUNTER = 0,       /* 计数模式 - 计算脉冲个数 */
    SV_PULSE_IN_MODE_FREQUENCY,         /* 频率测量模式 - 测量信号频率 */
    SV_PULSE_IN_MODE_PULSE_WIDTH,       /* 脉宽测量模式 - 测量高/低电平宽度 */
    SV_PULSE_IN_MODE_DUTY_CYCLE,        /* 占空比测量模式 - 测量占空比 */
    SV_PULSE_IN_MODE_PERIOD             /* 周期测量模式 - 测量信号周期 */
} sv_pulse_in_mode_t;

/**
 * @brief 脉冲输入边沿触发类型
 */
typedef enum {
    SV_PULSE_IN_EDGE_RISING = 0,        /* 上升沿触发 */
    SV_PULSE_IN_EDGE_FALLING,           /* 下降沿触发 */
    SV_PULSE_IN_EDGE_BOTH               /* 双边沿触发 */
} sv_pulse_in_edge_t;

/**
 * @brief 脉冲输入极性
 */
typedef enum {
    SV_PULSE_IN_POLARITY_HIGH = 0,      /* 高电平有效 */
    SV_PULSE_IN_POLARITY_LOW            /* 低电平有效 */
} sv_pulse_in_polarity_t;

/**
 * @brief 脉冲输入滤波模式
 */
typedef enum {
    SV_PULSE_IN_FILTER_NONE = 0,        /* 无滤波 */
    SV_PULSE_IN_FILTER_DIGITAL,         /* 数字滤波 */
    SV_PULSE_IN_FILTER_ANALOG           /* 模拟滤波 */
} sv_pulse_in_filter_mode_t;

/**
 * @brief 脉冲输入模块错误码 (范围: -300 ~ -399)
 * @note 各层脉冲输入函数统一使用此枚举返回错误状态
 */
typedef enum {
    SV_PULSE_IN_OK              = 1,        /* 操作成功             */
    SV_PULSE_IN_ERROR           = -100,     /* 通用错误             */
    SV_PULSE_IN_ERROR_TIMEOUT   = -101,     /* 超时错误             */
    SV_PULSE_IN_ERROR_PARAM     = -102,     /* 参数错误             */
    SV_PULSE_IN_ERROR_NOT_SUPPORTED = -103, /* 不支持的操作         */
    SV_PULSE_IN_ERROR_BUSY      = -104,     /* 设备忙               */
    SV_PULSE_IN_ERROR_OVERFLOW  = -105,     /* 计数器溢出           */
    SV_PULSE_IN_ERROR_NO_SIGNAL = -106,     /* 无信号               */
    SV_PULSE_IN_ERROR_CHANNEL_INVALID = -107, /* 无效通道号         */
    SV_PULSE_IN_ERROR_NOT_INITIALIZED = -108, /* 未初始化            */
    SV_PULSE_IN_ERROR_HAL_FAIL  = -109      /* HAL层初始化失败      */
} sv_pulse_in_err_t;

/**
 * @brief 脉冲输入通道
 */
typedef enum {
    SV_PULSE_IN_CHANNEL0 = 0,  
    SV_PULSE_IN_CHANNEL1 = 1,  
    SV_PULSE_IN_CHANNEL2 = 2,  
    SV_PULSE_IN_CHANNEL3 = 3
} sv_pulse_in_channel_t;

/**
 * @brief 脉冲输入滤波器类型
 * @note 服务层算法选择 (由 sv_server_pulse_in 使用)
 */
typedef enum {
    SV_PULSE_IN_FILTER_TYPE1 = 0,    /* 滤波器类型1 */
    SV_PULSE_IN_FILTER_TYPE2,        /* 滤波器类型2 */
    SV_PULSE_IN_FILTER_TYPE3,        /* 滤波器类型3 */
    SV_PULSE_IN_FILTER_TYPE_MAX      /* 滤波器类型最大值 */
} sv_pulse_in_filter_type_t;

/**
 * @brief 脉冲输入值类型
 */
typedef enum {
    SV_PULSE_IN_VALUE_RAW = 0,       /* 原始值 */
    SV_PULSE_IN_VALUE_FILTER         /* 滤波后的值 */
} sv_pulse_in_value_type_t;

/**
 * @brief 脉冲输入通用配置参数 (跨层共享)
 * @note BSP层板级默认值(sv_bsp_pulse_in_default_cfg_t.parm)与Server层默认配置
 *       (sv_server_pulse_in_default_cfg_t.parm)均引用本类型;
 *       硬件映射(gpio_pin/physical_ch)为板级专有, 不在本类型内;
 *       服务层算法参数(采样周期/滤波采样次数)见 sv_server_pulse_in_default_cfg_t
 */
typedef struct {
    sv_uint8_t                  logical_ch;      /* 通道编号(0-N) */
    sv_pulse_in_mode_t          mode;            /* 工作模式 */
    sv_pulse_in_edge_t          edge;            /* 边沿触发类型 */
    sv_pulse_in_polarity_t      polarity;        /* 输入极性 */
    sv_pulse_in_filter_mode_t   filter_mode;     /* 滤波模式 */
    sv_uint32_t                 filter_time_us;  /* 滤波时间(us), 0=无滤波 */
    sv_uint32_t                 max_count;       /* 最大计数值(0=无限制) */
    sv_bool_t                   auto_reload;     /* 计数器自动重载 */
} sv_pulse_in_cfg_t;

/**
 * @brief 脉冲输入捕获数据 (原始 ticks)
 * @note HAL捕获统计 → BSP转发 → Server累加, 三层复用同一结构体;
 *       每次读取返回一个样本, 读取后 HAL 内部统计自动清零
 */
typedef struct {
    sv_uint32_t     sum_pulse_width;    /* 累计脉宽 (ticks) */
    sv_uint32_t     sample_count;       /* 本周期捕获的脉冲个数 */
    sv_uint32_t     max_pulse_width;    /* 最大脉宽 (ticks) */
    sv_uint32_t     min_pulse_width;    /* 最小脉宽 (ticks) */
    sv_bool_t       is_valid;           /* 数据有效性标志 */
} sv_pulse_in_capture_t;

/**
 * @brief 脉冲输入测量数据结构体
 */
typedef struct {
    sv_uint32_t             count;          /* 脉冲计数值 */
    sv_uint32_t             frequency_hz;   /* 频率(Hz) */
    sv_uint32_t             pulse_width_us; /* 脉宽(微秒) */
    sv_uint32_t             period_us;      /* 周期(微秒) */
    sv_uint32_t             duty_cycle;     /* 占空比(0-10000, 表示0.00%-100.00%) */
    sv_uint64_t             timestamp_us;   /* 时间戳(微秒) */
} sv_pulse_in_data_t;

/**
 * @brief 脉冲输入回调函数类型
 * @param channel 通道编号
 * @param data 测量数据
 * @param user_data 用户数据指针
 */
typedef void (*sv_pulse_in_callback_t)(sv_uint32_t channel, 
                                        const sv_pulse_in_data_t *data,
                                        void *user_data);

/**
 * @brief 脉冲输入信息结构体
 */
typedef struct {
    sv_uint32_t             channel;        /* 通道编号 */
    sv_uint32_t             capabilities;   /* 能力标志 */
    sv_uint32_t             max_frequency_hz; /* 最大测量频率(Hz) */
    sv_uint32_t             min_pulse_width_us; /* 最小脉宽(us) */
    sv_uint32_t             max_count;      /* 最大计数值 */
    sv_uint32_t             resolution_ns;  /* 时间分辨率(ns) */
} sv_pulse_in_info_t;

/**
 * @brief 脉冲输入状态结构体
 */
typedef struct {
    sv_bool_t               is_running;     /* 是否运行中 */
    sv_pulse_in_mode_t      mode;           /* 当前工作模式 */
    sv_uint32_t             total_count;    /* 总计数值 */
    sv_uint32_t             overflow_count; /* 溢出次数 */
    sv_bool_t               has_signal;     /* 是否检测到信号 */
} sv_pulse_in_state_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* COMMON_PULSE_IN_H */
