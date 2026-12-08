/**
 * @file app_rtc.c
 * @brief RTC应用层实现
 * @date 2026-09-02
 *
 * @note 调用链: App → Server → BSP → HAL
 * @note 对外仅暴露 app_rtc_init():
 *       init 内完成 Server 层初始化 + 掉电丢时兜底校时 + 创建 rtc_thread,
 *       周期读取/打印等业务逻辑全部封装在线程内
 * @note Server 层为"查询-响应"模型(单次寄存器读, 瞬时完成),
 *       故线程内直接读硬件即为当前值, 无需缓存/队列
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_os.h"
#include "app_rtc.h"
#include "common_log.h"

#include <stddef.h>

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief RTC 线程栈大小 (字节) */
#define APP_RTC_THREAD_STACK_SIZE       1024U

/** @brief RTC 线程优先级 */
#define APP_RTC_THREAD_PRIORITY         24U

/** @brief RTC 线程周期 (ms) */
#define APP_RTC_THREAD_PERIOD_MS        500U

/** @brief 每月最大天数 (非闰年, 仅做粗校验) */
#define APP_RTC_DAY_MAX                 31U

/** @brief 上电兜底时间 (检测到硬件时间非法时写入) */
#define APP_RTC_DEFAULT_YEAR            2026U
#define APP_RTC_DEFAULT_MONTH           9U
#define APP_RTC_DEFAULT_DAY             2U
#define APP_RTC_DEFAULT_HOURS           12U
#define APP_RTC_DEFAULT_MINUTES         0U
#define APP_RTC_DEFAULT_SECONDS         0U
#define APP_RTC_DEFAULT_WEEKDAY         SV_RTC_WEEKDAY_WEDNESDAY

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief RTC 应用层资源结构体 (集中管理模块全部状态)
 */
typedef struct {
    sv_thread_t       thread;            /* RTC 线程句柄              */
    sv_rtc_datetime_t last_datetime;     /* 最近一次读取到的时间      */
    sv_bool_t         ready;             /* 初始化完成标记            */
} app_rtc_resource_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief RTC 应用层资源实例 */
static app_rtc_resource_t s_app_rtc = {
    .thread = {
        .handle = SV_OS_NULL
    },
    .last_datetime = {
        .hours   = 0U,
        .minutes = 0U,
        .seconds = 0U,
        .year    = 0U,
        .month   = 0U,
        .day     = 0U,
        .weekday = SV_RTC_WEEKDAY_MONDAY
    },
    .ready = SV_FALSE
};

/** @brief 星期字符串表 (按 SV_RTC_WEEKDAY_MONDAY=1 顺序排列) */
static const char * const s_app_rtc_weekday_str[] = {
    "MON",
    "TUE",
    "WED",
    "THU",
    "FRI",
    "SAT",
    "SUN"
};

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/**
 * @brief 判断日期时间是否合法
 * @param[in] datetime 日期时间结构体指针
 * @return SV_TRUE:合法, SV_FALSE:非法
 */
static sv_bool_t app_rtc_is_datetime_valid(const sv_rtc_datetime_t *datetime);

/**
 * @brief 写入兜底时间 (未校时 / 掉电丢时场景)
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 遵循 stop → set_datetime → start 顺序, 避免写入过程中秒进位
 */
static sv_rtc_err_t app_rtc_apply_default_datetime(void);

/**
 * @brief 创建并启动 RTC 线程
 * @return SV_TRUE:成功, SV_FALSE:失败
 */
static sv_bool_t app_rtc_thread_create(void);

/**
 * @brief RTC 线程入口 (周期读取时间, 秒变化时打印一次)
 * @param[in] parameter 入口参数 (未使用)
 */
static void app_rtc_thread_entry(void *parameter);

/**
 * @brief 打印日期时间
 * @param[in] datetime 日期时间结构体指针
 */
static void app_rtc_print_datetime(const sv_rtc_datetime_t *datetime);

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化RTC应用模块
 */
void app_rtc_init(void)
{
    const sv_server_rtc_default_cfg_t *def_cfg;
    sv_rtc_err_t                       err;

    /* ① 获取 Server 层默认配置 (内容来自 BSP 配置表) */
    def_cfg = sv_server_rtc_get_default_cfg();
    if (def_cfg == SV_NULL) {
        SV_LOG_INFO("[ERROR] [RTC] app_rtc_init: get default cfg failed");
        return;
    }

    /* ② Server 层初始化 (内部完成 BSP/HAL 初始化并自动开始走时) */
    err = sv_server_rtc_init(def_cfg);
    if (err != SV_RTC_OK) {
        SV_LOG_INFO("[ERROR] [RTC] app_rtc_init: server init failed (%d)", (int)err);
        return;
    }

    /* ③ 读取当前时间, 判断是否需要兜底校时 */
    err = sv_server_rtc_read_data(&s_app_rtc.last_datetime);
    if (err != SV_RTC_OK) {
        SV_LOG_INFO("[ERROR] [RTC] app_rtc_init: get datetime failed (%d)", (int)err);
        return;
    }

    /* ④ 时间非法 (首次上电 / 备份电池耗尽) → 写入兜底时间 */
    if (app_rtc_is_datetime_valid(&s_app_rtc.last_datetime) == SV_FALSE) {
        SV_LOG_INFO("[WARN] [RTC] app_rtc_init: datetime invalid, apply default");

        err = app_rtc_apply_default_datetime();
        if (err != SV_RTC_OK) {
            SV_LOG_INFO("[ERROR] [RTC] app_rtc_init: apply default failed (%d)", (int)err);
            return;
        }
    }

    /* ⑤ 创建线程承载周期读取/打印等业务逻辑 */
    if (app_rtc_thread_create() != SV_TRUE) {
        SV_LOG_INFO("[ERROR] [RTC] app_rtc_init: create thread failed");
        return;
    }

    s_app_rtc.ready = SV_TRUE;

    SV_LOG_INFO("[INFO] [RTC] app_rtc_init: OK (source %d)", (int)def_cfg->source);
    app_rtc_print_datetime(&s_app_rtc.last_datetime);
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief 判断日期时间是否合法
 */
static sv_bool_t app_rtc_is_datetime_valid(const sv_rtc_datetime_t *datetime)
{
    if (datetime == SV_NULL) {
        return SV_FALSE;
    }

    if ((datetime->year < (sv_uint16_t)SV_RTC_YEAR_MIN) ||
        (datetime->year > (sv_uint16_t)SV_RTC_YEAR_MAX)) {
        return SV_FALSE;
    }

    if ((datetime->month < 1U) || (datetime->month > 12U)) {
        return SV_FALSE;
    }

    if ((datetime->day < 1U) || (datetime->day > (sv_uint8_t)APP_RTC_DAY_MAX)) {
        return SV_FALSE;
    }

    if ((datetime->hours > 23U) ||
        (datetime->minutes > 59U) ||
        (datetime->seconds > 59U)) {
        return SV_FALSE;
    }

    return SV_TRUE;
}

/**
 * @brief 写入兜底时间
 */
static sv_rtc_err_t app_rtc_apply_default_datetime(void)
{
    sv_rtc_err_t err;

    const sv_rtc_datetime_t def_datetime = {
        .hours   = (sv_uint8_t)APP_RTC_DEFAULT_HOURS,
        .minutes = (sv_uint8_t)APP_RTC_DEFAULT_MINUTES,
        .seconds = (sv_uint8_t)APP_RTC_DEFAULT_SECONDS,
        .year    = (sv_uint16_t)APP_RTC_DEFAULT_YEAR,
        .month   = (sv_uint8_t)APP_RTC_DEFAULT_MONTH,
        .day     = (sv_uint8_t)APP_RTC_DEFAULT_DAY,
        .weekday = (sv_rtc_weekday_t)APP_RTC_DEFAULT_WEEKDAY
    };

    /* 停止走时 → 写入 → 恢复走时 */
    err = sv_server_rtc_stop();
    if (err != SV_RTC_OK) {
        SV_LOG_INFO("[ERROR] [RTC] apply_default: stop failed (%d)", (int)err);
        return err;
    }

    err = sv_server_rtc_write_data(&def_datetime);
    if (err != SV_RTC_OK) {
        SV_LOG_INFO("[ERROR] [RTC] apply_default: set failed (%d)", (int)err);
        (void)sv_server_rtc_start();
        return err;
    }

    err = sv_server_rtc_start();
    if (err != SV_RTC_OK) {
        SV_LOG_INFO("[ERROR] [RTC] apply_default: start failed (%d)", (int)err);
        return err;
    }

    s_app_rtc.last_datetime = def_datetime;

    return SV_RTC_OK;
}

/**
 * @brief 创建并启动 RTC 线程
 */
static sv_bool_t app_rtc_thread_create(void)
{
    sv_thread_t thread;

    if (s_app_rtc.thread.handle != SV_OS_NULL) {
        SV_LOG_INFO("[WARN] [RTC] thread already created");
        return SV_TRUE;
    }

    thread = sv_thread_create(&(sv_thread_cfg_t){
        .name       = "rtc_thread",
        .entry      = app_rtc_thread_entry,
        .arg        = SV_OS_NULL,
        .stack_size = APP_RTC_THREAD_STACK_SIZE,
        .priority   = APP_RTC_THREAD_PRIORITY
    });

    if (thread.handle == SV_OS_NULL) {
        return SV_FALSE;
    }

    s_app_rtc.thread = thread;

    if (sv_thread_startup(thread) != SV_OS_OK) {
        SV_LOG_INFO("[ERROR] [RTC] thread startup failed");
        return SV_FALSE;
    }

    return SV_TRUE;
}

/**
 * @brief RTC 线程入口
 * @note Server 层 get_datetime 为单次寄存器读(非阻塞), 故必须加延时保护
 */
static void app_rtc_thread_entry(void *parameter)
{
    (void)parameter;

    SV_LOG_INFO("[INFO] [RTC] thread started");

    while (1) {
        sv_rtc_datetime_t datetime;
        sv_rtc_err_t      err;

        err = sv_server_rtc_read_data(&datetime);
        if (err != SV_RTC_OK) {
            SV_LOG_INFO("[ERROR] [RTC] thread: get datetime failed (%d)", (int)err);
        } else if (datetime.seconds != s_app_rtc.last_datetime.seconds) {
            /* 仅在秒变化时更新并打印, 避免重复输出 */
            s_app_rtc.last_datetime = datetime;
            app_rtc_print_datetime(&datetime);
        } else {
            /* 时间未变化, 无需处理 */
        }

        sv_os_delay_ms(APP_RTC_THREAD_PERIOD_MS);
    }
}

/**
 * @brief 打印日期时间
 */
static void app_rtc_print_datetime(const sv_rtc_datetime_t *datetime)
{
    const char *weekday_str;

    if (datetime == SV_NULL) {
        return;
    }

    weekday_str = "UNK";
    if ((datetime->weekday >= SV_RTC_WEEKDAY_MONDAY) &&
        (datetime->weekday <= SV_RTC_WEEKDAY_SUNDAY)) {
        weekday_str = s_app_rtc_weekday_str[datetime->weekday - SV_RTC_WEEKDAY_MONDAY];
    }

    SV_LOG_INFO("[INFO] [RTC] %04u-%02u-%02u %s %02u:%02u:%02u",
                (unsigned)datetime->year,
                (unsigned)datetime->month,
                (unsigned)datetime->day,
                weekday_str,
                (unsigned)datetime->hours,
                (unsigned)datetime->minutes,
                (unsigned)datetime->seconds);
}
