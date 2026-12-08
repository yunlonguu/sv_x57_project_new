/**
 * @file app_sleep.c
 * @brief 休眠应用层示例
 * @date 2026-08-11
 *
 * @note 架构:
 *       App 层实现 condition_fn + action_fn 两个回调, 传入 Server 层
 *       - condition_fn: 判断是否满足休眠条件 (App 层决策)
 *       - action_fn:    执行休眠动作 (App 层实现)
 *
 *       Server 层线程循环调用 condition_fn, 满足时调用 action_fn
 *
 *       示例:
 *         condition_fn → 检查无 CAN 消息 5s、无触摸 30s
 *         action_fn    → 通知各模块关外设、进低功耗
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "app_sleep.h"
#include "sv_server_sleep.h"
#include "common_log.h"
#include "sv_os.h"

/* 进入深度休眠 (DEEP SLEEP)/关机 (Shutdown) 所需头文件 */
#include <rtthread.h>
#include <rthw.h>
#include <rtdevice.h>
#include <drivers/pm.h>
/* 注意: bf0_hal.h 需先于 bf0_pm.h, 因 bf0_pm.h 使用 AON_PinModeTypeDef
 * (定义于 bf0_hal_aon.h, 由 bf0_hal.h 引入) */
#include "bf0_hal.h"
#include "bf0_hal_pmu.h"
#include "bf0_pm.h"
#include "bf0_pin_const.h"
#include "system_bf0_ap.h"

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief 模拟: 休眠条件开关 (1=允许休眠, 0=不允许) */
#define APP_SLEEP_SIM_CONDITION_ENABLE   1U

/** @brief 进入 STANDBY 前的延时 (ms), 即 5s 后进入低功耗 */
#define APP_SLEEP_STANDBY_DELAY_MS       5000U

/** @brief 唤醒源: PB59 对应 HPAON_WAKEUP_SRC_PIN5 */
#define APP_SLEEP_WAKEUP_SRC             HPAON_WAKEUP_SRC_PIN5

/** @brief 唤醒触发模式: 上升沿唤醒 */
#define APP_SLEEP_WAKEUP_MODE            AON_PIN_MODE_POS_EDGE

/** @brief 唤醒脚 RT-Thread pin 号 (PB59 = 96 + 59 = 155) */
#define APP_SLEEP_WAKEUP_PIN             155

/** @brief 进入 STANDBY 线程栈大小(字节) */
#define APP_SLEEP_STANDBY_STACK_SIZE     2048U

/** @brief 进入 STANDBY 线程优先级 */
#define APP_SLEEP_STANDBY_PRIORITY       10U

/** @brief 休眠方式: 0=深度休眠(DEEP), 1=关机(Shutdown, 参考 coremark) */
#define APP_SLEEP_MODE_SHUTDOWN          1

#if APP_SLEEP_MODE_SHUTDOWN
/** @brief 关机唤醒脚: PB59 对应 AON wakeup pin 5 (PIN5, 供 HAL_PMU_SelectWakeupPin 使用) */
#define APP_SLEEP_SHUTDOWN_WAKEUP_PIN    5
#endif

/* ======================================================================
 * HCPU 支持的唤醒脚 (SF32LB58X, 对应 HAL_HPAON_WakeupPinMapTbl[])
 * 唤醒源枚举 HPAON_WakeupSrcTypeDef:
 *   通过 HAL_HPAON_EnableWakeupSrc(HPAON_WAKEUP_SRC_PINx, mode) 使能
 * ======================================================================
 * 唤醒源      物理管脚      GPIO           RT-Thread pin 号    备注
 * ----------  ----------   ----------     ---------------    ----------
 * PIN0        PB54         GPIO_B54       150                默认唤醒脚 (#WKUP_PIN0)
 * PIN1        PB55         GPIO_B55       151
 * PIN2        PB56         GPIO_B56       152
 * PIN3        PB57         GPIO_B57       153
 * PIN4        PB58         GPIO_B58       154
 * PIN5        PB59         GPIO_B59       155                <-- 本文件使用的唤醒脚
 * PIN6        PA64         GPIO_A64       64
 * PIN7        PA65         GPIO_A65       65
 * PIN8        PA66         GPIO_A66       66
 * PIN9        PA67         GPIO_A67       67
 * PIN10       PA68         GPIO_A68       68
 * PIN11       PA69         GPIO_A69       69
 * PIN12       PBR0         备份域          -                 备份域管脚
 * PIN13       PBR1         备份域          -                 备份域管脚
 * PIN14       PBR2         备份域          -                 备份域管脚
 * PIN15       PBR3         备份域          -                 备份域管脚
 * PIN16       PBR4         备份域          -                 备份域管脚
 * PIN17       PBR5         备份域          -                 备份域管脚
 * ======================================================================
 * 说明:
 *   - RT-Thread pin 号换算: PB 组 = 96 + 引脚号, PA 组 = 引脚号
 *   - 唤醒触发模式 AON_PinModeTypeDef:
 *       AON_PIN_MODE_HIGH         高电平唤醒
 *       AON_PIN_MODE_LOW          低电平唤醒
 *       AON_PIN_MODE_POS_EDGE     上升沿唤醒
 *       AON_PIN_MODE_NEG_EDGE     下降沿唤醒
 *       AON_PIN_MODE_DOUBLE_EDGE  上升/下降沿唤醒
 * ====================================================================== */

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/**
 * @brief 进入 STANDBY 低功耗线程入口函数
 * @param argument 任务参数(未使用)
 * @note 延时 5s 后, 配置 PB59 为 IO 唤醒源, 再释放 PM 锁定进入 STANDBY
 */
static void app_sleep_standby_entry(void *argument);

/**
 * @brief 休眠线程入口函数
 * @param argument 任务参数(未使用)
 * @note 延时 APP_SLEEP_STANDBY_DELAY_MS (5s) 后调用 Server 层进入休眠
 */
static void app_sleep_enter_entry(void *argument);

/**
 * @brief 休眠条件判断回调
 * @return SV_TRUE:  满足休眠条件
 *         SV_FALSE: 不满足休眠条件
 * @note  App 层实现休眠决策逻辑:
 *        - 检查各模块是否空闲 (无 CAN 收发、无 UART 传输等)
 *        - 检查是否超时无用户操作 (触摸屏、按键等)
 *        - 全部满足 → 返回 SV_TRUE
 */
static sv_bool_t app_sleep_condition_fn(void)
{
    /* TODO: 实际休眠条件判断
     *       if (can_is_idle() && uart_is_idle() && no_touch_30s()) {
     *           return SV_TRUE;
     *       }
     */

    if (APP_SLEEP_SIM_CONDITION_ENABLE) {
        return SV_TRUE;
    }
    return SV_FALSE;
}

/**
 * @brief 执行休眠回调
 * @note  App 层实现休眠动作:
 *        1. 通知各模块准备休眠 (关外设、停中断)
 *        2. 保存关键数据到 NVM
 *        3. 进入 MCU 低功耗模式 (WFI / STOP / STANDBY)
 */
static void app_sleep_action_fn(void)
{
    SV_LOG_INFO("[SLEEP-APP] action: entering sleep");

    /* TODO: 实际休眠动作
     *       1. sv_server_can_stop();
     *       2. sv_server_uart_stop();
     *       3. sv_server_adc_stop();
     *       4. sv_server_nvm_send_cmd(...)  保存关键数据
     *       5. hal_pm_enter_sleep();        进入低功耗
     */

    SV_LOG_INFO("[SLEEP-APP] action: TODO enter MCU low-power mode");
}

/**
 * @brief 深度休眠策略表 (参考 example/pm/gpio)
 * @note 系统空闲 5s 后由 PM 框架进入 DEEP 深度休眠
 */
static const pm_policy_t s_app_sleep_policy[] = {
    {5, PM_SLEEP_MODE_DEEP},
};

/**
 * @brief 进入低功耗线程入口函数
 * @param argument 任务参数(未使用)
 * @note 由 APP_SLEEP_MODE_SHUTDOWN 宏区分两种里程:
 *       - APP_SLEEP_MODE_SHUTDOWN=1: 关机里程 (参考 example/pm/coremark, SF32LB58X)
 *       - APP_SLEEP_MODE_SHUTDOWN=0: 深度休眠里程 (参考 example/pm/gpio)
 *       两者均延时 APP_SLEEP_STANDBY_DELAY_MS (5s) 后执行
 */
static void app_sleep_standby_demo_entry(void *argument)
{
    (void)argument;

#if APP_SLEEP_MODE_SHUTDOWN
    /* ===================== 关机里程 (参考 coremark) ===================== */
    SV_LOG_INFO("[SLEEP-APP] will SHUTDOWN in %u ms...",
                (unsigned int)APP_SLEEP_STANDBY_DELAY_MS);
    sv_os_delay_ms(APP_SLEEP_STANDBY_DELAY_MS);

    /* 配置 PB59 为 GPIO 输入 (关机唤醒脚) */
    HAL_PIN_Set(PAD_PB59, GPIO_B59, PIN_PULLDOWN, 0);   /* PB 组, cpu_ch=0 (LCPU) */
    rt_pin_mode(APP_SLEEP_WAKEUP_PIN, PIN_MODE_INPUT);

    /* 选择并使能 PB59 唤醒 (参考 coremark SF32LB58X):
     * - HAL_PMU_SelectWakeupPin(pin, aon_wakeup_pin): pin 范围 0~1 (选择位),
     *   aon_wakeup_pin 范围 0~15, PB59 对应 AON wakeup pin 5
     * - HAL_PMU_EnablePinWakeup(pin, mode): mode 0=高电平, 1=低电平,
     *   2=上升沿, 3=下降沿; 这里用上升沿与硬件匹配 */
    HAL_PMU_SelectWakeupPin(0, APP_SLEEP_SHUTDOWN_WAKEUP_PIN);
    HAL_PMU_EnablePinWakeup(0, 2);
    hwp_rtc->PAWKUP = 0x003F003F;
    hwp_pmuc->WKUP_CNT = 0x000F000F;

    /* 关中断后进入关机, 只能通过唤醒脚唤醒 */
    rt_hw_interrupt_disable();
    SV_LOG_INFO("[SLEEP-APP] entering SHUTDOWN...");
    HAL_PMU_EnterShutdown();

    /* 关机后不会执行到这里; 若被唤醒(冷启动)则打印 */
    while (1) {
        sv_os_delay_ms(1000U);
        SV_LOG_INFO("[SLEEP-APP] wakeup from shutdown, running");
    }
#else
    /* ===================== 深度休眠里程 (参考 gpio) ===================== */
    HAL_StatusTypeDef status;

    /* 1. 延时 5s 后进入深度休眠 */
    SV_LOG_INFO("[SLEEP-APP] will enter DEEP SLEEP in %u ms...",
                (unsigned int)APP_SLEEP_STANDBY_DELAY_MS);
    sv_os_delay_ms(APP_SLEEP_STANDBY_DELAY_MS);

    /* 2. 配置 PB59 为 GPIO 输入并复用为 AON 唤醒脚 (进入休眠前) */
    HAL_PIN_Set(PAD_PB59, GPIO_B59, PIN_PULLDOWN, 0);   /* PB 组, cpu_ch=0 (LCPU) */
    rt_pin_mode(APP_SLEEP_WAKEUP_PIN, PIN_MODE_INPUT);

    /* 3. 使能 AON 唤醒源 */
    status = HAL_HPAON_EnableWakeupSrc(APP_SLEEP_WAKEUP_SRC, APP_SLEEP_WAKEUP_MODE);
    if (status != HAL_OK) {
        SV_LOG_INFO("[SLEEP-APP] enable wakeup src failed: %d", (int)status);
    } else {
        SV_LOG_INFO("[SLEEP-APP] PB59 wakeup source enabled");
    }

    /* 4. 注册深度休眠策略: 系统空闲 5s 后由 PM 框架进入 DEEP (参考 gpio 例程) */
    rt_pm_policy_register(sizeof(s_app_sleep_policy) / sizeof(s_app_sleep_policy[0]),
                          s_app_sleep_policy);
    SV_LOG_INFO("[SLEEP-APP] DEEP policy registered, idle 5s then enter DEEP SLEEP...");

    /* 5. 切换运行频率 (参考 gpio 例程) */
    rt_pm_run_enter(PM_RUN_MODE_MEDIUM_SPEED);

    /* 6. 线程让出 CPU, 系统空闲 5s 后由 PM 框架执行 pm_enter_deep_sleep */
    while (1) {
        sv_os_delay_ms(1000U);
        SV_LOG_INFO("[SLEEP-APP] wakeup, running");
    }
#endif /* APP_SLEEP_MODE_SHUTDOWN */
}

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 休眠应用层初始化
 * @details 调用 Server 层:
 *          1. sv_server_sleep_init        初始化休眠服务层
 *          2. sv_server_sleep_get_default_cfg 获取默认配置
 *          3. sv_server_sleep_channel_init    初始化唤醒通道 (下传 BSP/HAL)
 *          4. sv_server_sleep_start          开始休眠管理
 */
/**
 * @brief 休眠线程入口函数
 * @note 延时 APP_SLEEP_STANDBY_DELAY_MS (5s) 后调用 Server 层进入休眠
 */
static void app_sleep_enter_entry(void *argument)
{
    (void)argument;
    sv_sleep_err_t ret;

    SV_LOG_INFO("[SLEEP-APP] will enter sleep in %u ms...",
                (unsigned int)APP_SLEEP_STANDBY_DELAY_MS);
    sv_os_delay_ms(APP_SLEEP_STANDBY_DELAY_MS);

    /* 调用 Server 层进入休眠 */
    ret = sv_server_sleep_enter();
    if (ret != SV_SLEEP_OK) {
        SV_LOG_INFO("[SLEEP-APP] server enter failed: %d", (int)ret);
    }

    /* 若被唤醒返回则持续运行 */
    while (1) {
        sv_os_delay_ms(1000U);
        SV_LOG_INFO("[SLEEP-APP] wakeup, running");
    }
}

/**
 * @brief 休眠应用层初始化
 * @details 调用 Server 层完成初始化, 并创建线程 5s 后进入休眠
 */
void app_sleep_init(void)
{
    sv_sleep_err_t ret;
    const sv_server_sleep_default_cfg_t *cfg;
    sv_uint8_t ch;

    /* ① 初始化休眠服务层 */
    ret = sv_server_sleep_init();
    if (ret != SV_SLEEP_OK) {
        SV_LOG_INFO("[SLEEP-APP] server init failed: %d", (int)ret);
        return;
    }

    /* ② 初始化各唤醒通道 (逻辑通道0=PB59, 逻辑通道1=PB57) */
    for (ch = 0; ch < 2; ch++) {
        cfg = sv_server_sleep_get_default_cfg(ch);
        if (cfg == SV_NULL) {
            SV_LOG_INFO("[SLEEP-APP] ch=%u get default cfg failed", (unsigned int)ch);
            return;
        }

        ret = sv_server_sleep_channel_init(cfg);
        if (ret != SV_SLEEP_OK) {
            SV_LOG_INFO("[SLEEP-APP] ch=%u channel init failed: %d",
                        (unsigned int)ch, (int)ret);
            return;
        }
    }

    /* ③ 开始休眠管理 */
    ret = sv_server_sleep_start();
    if (ret != SV_SLEEP_OK) {
        SV_LOG_INFO("[SLEEP-APP] server start failed: %d", (int)ret);
        return;
    }

    /* ④ 创建休眠线程: 5s 后进入休眠 */
    {
        sv_thread_cfg_t task_cfg = {
            .name       = "sleep_enter",
            .entry      = app_sleep_enter_entry,
            .arg        = SV_NULL,
            .stack_size = APP_SLEEP_STANDBY_STACK_SIZE,
            .priority   = APP_SLEEP_STANDBY_PRIORITY,
        };
        sv_thread_t thread = sv_thread_create(&task_cfg);
        if (thread.handle == SV_NULL) {
            SV_LOG_INFO("[SLEEP-APP] sleep task create failed");
            return;
        }
        sv_thread_startup(thread);
        SV_LOG_INFO("[SLEEP-APP] init OK");
    }
}
void app_demo_sleep_init(void)
{
    /* ③ 创建进入 STANDBY 的独立线程: 5s 后进入低功耗, 进入前配置 PB59 唤醒 */
    {
        sv_thread_cfg_t task_cfg = {
            .name       = "sleep_stdby",
            .entry      = app_sleep_standby_demo_entry,
            .arg        = SV_NULL,
            .stack_size = APP_SLEEP_STANDBY_STACK_SIZE,
            .priority   = APP_SLEEP_STANDBY_PRIORITY,
        };
        sv_thread_t thread = sv_thread_create(&task_cfg);
        if (thread.handle == SV_NULL) {
            SV_LOG_INFO("[SLEEP-APP] standby task create failed");
            return;
        }
        sv_thread_startup(thread);
        SV_LOG_INFO("[SLEEP-APP] standby task created");
    } 
}