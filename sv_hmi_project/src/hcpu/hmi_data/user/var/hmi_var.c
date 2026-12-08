#include "hmi_var.h"
#include "custom/custom.h"      /* 业务总入口：custom_init / custom_loop */
#include "custom/app_main_page.h"  /* hmi_var_* 访问器声明 */
#include <string.h>

/* 全局变量实例 (初值取 variables[].value; _old 由 hmi_var_init 同步) */
hmi_var_t hmi_var = { 0 };
hmi_var_t hmi_var_old;

/* 控制层 ↔ 数据层访问器 (框架空实现，实体逻辑待填充) */
static sv_uint8_t s_turn_light_flags = 0U;
static sv_uint8_t s_media_status     = 0U;
static sv_uint8_t s_container        = 0U;

sv_uint32_t hmi_var_get_speed_kmh(void)       { return 0U; }
sv_uint32_t hmi_var_get_odo_km(void)          { return 0U; }
sv_uint32_t hmi_var_get_trip_a_kmx10(void)    { return 0U; }
sv_uint8_t  hmi_var_get_gear(void)            { return 0U; }
void hmi_var_set_turn_light(sv_uint8_t left_on, sv_uint8_t right_on, sv_uint8_t hazard_on)
{
    s_turn_light_flags = (sv_uint8_t)((left_on ? 1U : 0U) | (right_on ? 2U : 0U) | (hazard_on ? 4U : 0U));
}
sv_uint8_t hmi_var_get_turn_flags(void)       { return s_turn_light_flags; }
void hmi_var_set_drive_data(sv_int32_t speed, sv_uint32_t trip, sv_uint32_t total, sv_uint8_t gear)
{
    (void)speed; (void)trip; (void)total; (void)gear;
}
sv_uint8_t hmi_var_get_media_status(void)     { return s_media_status; }
sv_uint8_t hmi_var_get_container(void)        { return s_container; }
void hmi_var_set_container(sv_uint8_t container) { s_container = container; }

void hmi_var_init(void)
{
    memcpy(&hmi_var_old, &hmi_var, sizeof(hmi_var_t));
    custom_init();                  /* 集中初始化 custom/ 下各业务模块 */
}

void hmi_var_loop(uint32_t ts)
{
    custom_loop(ts);                /* 薄转发：界面状态机全部在 custom_loop 内 */
}

