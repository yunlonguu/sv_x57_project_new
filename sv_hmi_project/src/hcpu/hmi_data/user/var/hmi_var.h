#ifndef HMI_VAR_H
#define HMI_VAR_H

#include "lvgl.h"
#include "hmi_resource.h"

#define HMI_TEXT_BUF_SIZE  128   /* 文本缓冲区大小 */

/* ===== 变量总结构体 (工程未定义变量, 占位成员保证非空) ===== */
typedef struct {
    uint8_t hmi_reserved;
} hmi_var_t;

extern hmi_var_t hmi_var;
extern hmi_var_t hmi_var_old;

/* 初始化变量 */
void hmi_var_init(void);

/* 变量轮询: 检测变化并更新控件, ts为时间戳(ms) */
void hmi_var_loop(uint32_t ts);

#endif /* HMI_VAR_H */
