/**
 * @file sv_key_lib.h
 * @brief 通用按键状态机库 — 接口声明
 * @date 2026-11-19
 *
 * @note 本库只做"电平 → 短按/长按/连按/释放"的状态机换算, 不直接访问 GPIO;
 *       调用者需按固定周期提供当前按键电平 (见 sv_key_task 的 ucKeyState)。
 *       配置中的时间类参数单位均为"调用周期数", 不是毫秒。
 */

#ifndef _SV_KEY_LIB_H_
#define _SV_KEY_LIB_H_

#ifndef _SV_KEY_LIB_C_
#define EXTERN_SV_KEY	extern 
#else
#define EXTERN_SV_KEY	extern 
#endif 

/**
 * @brief 单个按键的运行状态
 * @note 由 sv_key_task() 内部维护, 调用者不要修改。
 */
typedef struct 
{
 unsigned int uiDownTime;                               ///< 按下持续时间计数 (单位: 调用周期)
 unsigned int uiUpTime;                                 ///< 松开持续时间计数 (单位: 调用周期)
 unsigned int uiDownTimeActual;                         ///< 按下实际计数 (用于超时/错误判定)


 unsigned int ContinuousCnt;                            ///< 连续短按次数
 unsigned int ContinuousTime;                           ///< 连续按键按下计时
 unsigned int ContinuousStartTimeF;                     ///< 连续短按计时开始标志
}sv_key_t;

/**
 * @brief 单个按键的配置
 * @note 时间参数单位: 调用周期数; 事件回调为 NULL 表示不触发。
 */
typedef struct 
{
 unsigned int uiRepeatTime;                             ///< 长按后重复触发间隔
 unsigned int uiErrorTime;                              ///< 长按超时/错误判定时间
 unsigned int uiShortPushTime;                          ///< 短按判定时间
 unsigned int uiLongPushTime;                           ///< 长按判定时间
 unsigned int uiFreePushTime;                           ///< 松开后触发释放事件的时间
 unsigned int uiRepeatFreeTime;                         ///< 释放重复时间
 unsigned int uiMinFilterTime;                          ///< 最小滤波时间 (小于该值不判为有效按下)
 unsigned int uiContinuousShortPushTime;                ///< 连续短按窗口时间
 unsigned int ContinuousCnt;                            ///< 连续短按次数阈值
 unsigned int  ContinuousKeyIsEnable;                   ///< 连按功能开关: 0=关闭, 非0=开启

  void (*DownPushEvent)(void);                          ///< 按下事件回调
  void (*ShortPushEvent)(void);                         ///< 短按事件回调
  void (*ContinuousShortPushEvent)(void);               ///< 连续短按(连击)事件回调
  void (*LongPushEvent)(void);                          ///< 长按事件回调
  void (*FreePushEvent)(void);                          ///< 释放事件回调
  void (*UpEvent)(void);                                ///< 抬起事件回调
  void (*RepeatPushEvent)(void);                        ///< 长按重复事件回调
  void (*RepeatFreeEvent)(void);                        ///< 释放重复事件回调
  void (*ErrorEvent)(void);                             ///< 错误(超时)事件回调
}sv_key_cfg_t;

/**
 * @brief 初始化按键状态与默认配置
 * @param[out] key 按键运行状态 (内部清零)
 * @param[out] Cfg 按键配置 (被写入默认值, 所有事件回调清空)
 * @note  调用后需按需覆盖 Cfg 的时间参数与事件回调;
 *        时间参数以"调用周期"为单位, 不是毫秒。
 * @par 默认值
 *      短按 5 周期、长按 50 周期、释放 20 周期、重复 2 周期、最小滤波 2 周期。
 */
EXTERN_SV_KEY void sv_key_init(sv_key_t *key,sv_key_cfg_t *Cfg);

/**
 * @brief 按键状态机单步处理 (需按固定周期调用)
 * @param[in,out] key        按键运行状态
 * @param[in]     keyCfg     按键配置
 * @param[in]     ucKeyState 当前按键状态: 0=松开, 非0=按下
 * @note  每调用一次推进一个周期; 周期长度必须与 keyCfg 的时间参数换算单位一致。
 *        事件回调在该函数内触发, 回调内不要做耗时操作。
 */
EXTERN_SV_KEY void sv_key_task(sv_key_t *key,sv_key_cfg_t *keyCfg,unsigned char ucKeyState);

#endif 
