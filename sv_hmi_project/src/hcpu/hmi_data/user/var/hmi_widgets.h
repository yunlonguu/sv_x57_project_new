#ifndef HMI_WIDGETS_H
#define HMI_WIDGETS_H

#include "lvgl.h"

/* 页面级控件句柄集合: 页面创建时登记, 页面卸载时清空(避免悬空指针) */
/* 供变量联动(hmi_var_loop)按页面统一访问本页控件 */

/* ===== 页面 log_page 控件句柄集合 ===== */
typedef struct {
    lv_obj_t * ui_log_an;
    lv_obj_t * ui_cpu_ctr;
    lv_obj_t * ui_fps;
    lv_obj_t * ui_cpu;
    lv_obj_t * ui_fps_text;
    lv_obj_t * ui_cpu_text;
} hmi_page_log_page_widgets_t;

extern hmi_page_log_page_widgets_t g_widgets_log_page;
/* 页面卸载时清空句柄集合(全部置 NULL) */
void hmi_widgets_log_page_clear(void);

/* ===== 页面 two_point_page 控件句柄集合 ===== */
typedef struct {
    lv_obj_t * ui_main_page;
    lv_obj_t * ui_left_rpm_b;
    lv_obj_t * ui_right_rpm_b;
    lv_obj_t * ui_left_car;
    lv_obj_t * ui_right_car;
    lv_obj_t * ui_left_arc;
    lv_obj_t * ui_right_arc;
    lv_obj_t * ui_image_16;
    lv_obj_t * ui_image_16_copy1;
    lv_obj_t * ui_mai_car;
    lv_obj_t * ui_image_18;
    lv_obj_t * ui_left_pepol;
    lv_obj_t * ui_right_pepol;
    lv_obj_t * ui_container_8;
    lv_obj_t * ui_two_point_left_led;
    lv_obj_t * ui_two_point_right_led;
    lv_obj_t * ui_image_20;
    lv_obj_t * ui_image_21;
    lv_obj_t * ui_two_point_set_seting;
    lv_obj_t * ui_image_23;
    lv_obj_t * ui_two_point_set_nv;
    lv_obj_t * ui_two_point_set_car;
    lv_obj_t * ui_two_point_time_text;
    lv_obj_t * ui_label_9;
    lv_obj_t * ui_label_9_copy1;
    lv_obj_t * ui_label_10;
    lv_obj_t * ui_label_8_copy1;
    lv_obj_t * ui_trap_a;
    lv_obj_t * ui_trap_a_text;
    lv_obj_t * ui_trap_a_uint;
    lv_obj_t * ui_odo;
    lv_obj_t * ui_odo_text;
    lv_obj_t * ui_odo_uint;
    lv_obj_t * ui_trap_b;
    lv_obj_t * ui_trap_b_text;
    lv_obj_t * ui_trap_b_uint;
    lv_obj_t * ui_scan_ctr;
    lv_obj_t * ui_scan_dev_1;
    lv_obj_t * ui_scan_dev_2;
    lv_obj_t * ui_scan_dev_3;
    lv_obj_t * ui_scan_dev_4;
    lv_obj_t * ui_scan_dev_5;
    lv_obj_t * ui_scan_dev_tile;
    lv_obj_t * ui_scan_name_1;
    lv_obj_t * ui_scan_name_2;
    lv_obj_t * ui_scan_name_3;
    lv_obj_t * ui_scan_name_4;
    lv_obj_t * ui_scan_name_5;
    lv_obj_t * ui_scan_behend;
    lv_obj_t * ui_scan_next;
    lv_obj_t * ui_phone_ctr;
    lv_obj_t * ui_phon_dev_1;
    lv_obj_t * ui_phon_dev_2;
    lv_obj_t * ui_phon_dev_3;
    lv_obj_t * ui_phon_dev_4;
    lv_obj_t * ui_phon_dev_5;
    lv_obj_t * ui_phon_tile;
    lv_obj_t * ui_phon_name_1;
    lv_obj_t * ui_phon_name_2;
    lv_obj_t * ui_phon_name_3;
    lv_obj_t * ui_phon_name_4;
    lv_obj_t * ui_phon_name_5;
    lv_obj_t * ui_phon_behend;
    lv_obj_t * ui_phon_next;
    lv_obj_t * ui_phone_hist_ctr;
    lv_obj_t * ui_phon_his_dev_1;
    lv_obj_t * ui_phon_his_dev_2;
    lv_obj_t * ui_phon_his_dev_3;
    lv_obj_t * ui_phon_his_dev_4;
    lv_obj_t * ui_phon_his_dev_5;
    lv_obj_t * ui_phon_his_tile;
    lv_obj_t * ui_phon_his_name_1;
    lv_obj_t * ui_phon_his_name_2;
    lv_obj_t * ui_phon_his_name_3;
    lv_obj_t * ui_phon_his_name_4;
    lv_obj_t * ui_phon_his_name_5;
    lv_obj_t * ui_phon_his_behend;
    lv_obj_t * ui_phon_his_next;
    lv_obj_t * ui_musc_ctr;
    lv_obj_t * ui_musc_name;
    lv_obj_t * ui_musc_text;
    lv_obj_t * ui_musc_lyrics_text;
    lv_obj_t * ui_musc_behend;
    lv_obj_t * ui_musc_next;
    lv_obj_t * ui_musc_lyrics;
    lv_obj_t * ui_musc_name_text;
    lv_obj_t * ui_ear_ctr;
    lv_obj_t * ui_ear_title;
    lv_obj_t * ui_ear_exp;
    lv_obj_t * ui_ear_switch;
    lv_obj_t * ui_seting_ctr;
    lv_obj_t * ui_seting_tile;
    lv_obj_t * ui_seting_scan_tile;
    lv_obj_t * ui_seting_phone_tile;
    lv_obj_t * ui_seting_phone_his_tile;
    lv_obj_t * ui_seting_musc_tile;
    lv_obj_t * ui_seting_ear_tile;
    lv_obj_t * ui_left_zh;
    lv_obj_t * ui_right_zh;
    lv_obj_t * ui_two_point_cpu_ctr;
    lv_obj_t * ui_two_point_fps;
    lv_obj_t * ui_two_point_cpu;
    lv_obj_t * ui_two_point_fps_text;
    lv_obj_t * ui_two_point_cpu_text;
} hmi_page_two_point_page_widgets_t;

extern hmi_page_two_point_page_widgets_t g_widgets_two_point_page;
/* 页面卸载时清空句柄集合(全部置 NULL) */
void hmi_widgets_two_point_page_clear(void);

/* ===== 页面 one_point_page 控件句柄集合 ===== */
typedef struct {
    lv_obj_t * ui_image_2;
    lv_obj_t * ui_container_7;
    lv_obj_t * ui_time_text;
    lv_obj_t * ui_led_1;
    lv_obj_t * ui_led_2;
    lv_obj_t * ui_led_3;
    lv_obj_t * ui_led_3_copy1;
    lv_obj_t * ui_led_3_copy1_copy1;
    lv_obj_t * ui_led_3_copy1_copy1_copy1;
    lv_obj_t * ui_label_3;
    lv_obj_t * ui_label_3_copy1;
    lv_obj_t * ui_label_3_copy1_copy1;
    lv_obj_t * ui_trip_a;
    lv_obj_t * ui_trip_a_text;
    lv_obj_t * ui_trip_a_unit;
    lv_obj_t * ui_trip_b;
    lv_obj_t * ui_trip_b_text;
    lv_obj_t * ui_trip_b_unit;
    lv_obj_t * ui_left_led;
    lv_obj_t * ui_right_led;
    lv_obj_t * ui_long_led;
    lv_obj_t * ui_short_led;
    lv_obj_t * ui_open_led;
    lv_obj_t * ui_waring_led;
    lv_obj_t * ui_red_led;
    lv_obj_t * ui_oil_0;
    lv_obj_t * ui_oil_1;
    lv_obj_t * ui_oil_2;
    lv_obj_t * ui_oil_3;
    lv_obj_t * ui_oil_4;
    lv_obj_t * ui_oil_5;
    lv_obj_t * ui_oil_6;
    lv_obj_t * ui_oil_7;
    lv_obj_t * ui_oil_8;
    lv_obj_t * ui_oil_9;
    lv_obj_t * ui_oil_10;
    lv_obj_t * ui_oil_led_w;
    lv_obj_t * ui_oil_w_text;
    lv_obj_t * ui_image_8;
    lv_obj_t * ui_image_9;
    lv_obj_t * ui_warter_1;
    lv_obj_t * ui_warter_2;
    lv_obj_t * ui_warter_3;
    lv_obj_t * ui_warter_4;
    lv_obj_t * ui_warter_5;
    lv_obj_t * ui_warter_6;
    lv_obj_t * ui_warter_7;
    lv_obj_t * ui_warter_8;
    lv_obj_t * ui_warter_9;
    lv_obj_t * ui_warter_10;
    lv_obj_t * ui_image_10;
    lv_obj_t * ui_water_w_text;
    lv_obj_t * ui_rpm_0;
    lv_obj_t * ui_rpm_1;
    lv_obj_t * ui_rpm_2;
    lv_obj_t * ui_rpm_3;
    lv_obj_t * ui_rpm_4;
    lv_obj_t * ui_rpm_5;
    lv_obj_t * ui_rpm_6;
    lv_obj_t * ui_rpm_7;
    lv_obj_t * ui_rpm_8;
    lv_obj_t * ui_rpm_9;
    lv_obj_t * ui_rpm_10;
    lv_obj_t * ui_rpm_text;
    lv_obj_t * ui_image_39;
    lv_obj_t * ui_arc_3;
    lv_obj_t * ui_one_point_cpu_ctr;
    lv_obj_t * ui_one_point_fps;
    lv_obj_t * ui_one_point_cpu;
    lv_obj_t * ui_one_point_fps_text;
    lv_obj_t * ui_one_point_cpu_text;
} hmi_page_one_point_page_widgets_t;

extern hmi_page_one_point_page_widgets_t g_widgets_one_point_page;
/* 页面卸载时清空句柄集合(全部置 NULL) */
void hmi_widgets_one_point_page_clear(void);

/* ===== 页面 ar_page 控件句柄集合 ===== */
typedef struct {
    lv_obj_t * ui_container_1;
    lv_obj_t * ui_qrcode_1;
    lv_obj_t * ui_label_1;
} hmi_page_ar_page_widgets_t;

extern hmi_page_ar_page_widgets_t g_widgets_ar_page;
/* 页面卸载时清空句柄集合(全部置 NULL) */
void hmi_widgets_ar_page_clear(void);

/* ===== 页面 oat_page 控件句柄集合 ===== */
typedef struct {
    void * __reserved;
} hmi_page_oat_page_widgets_t;

extern hmi_page_oat_page_widgets_t g_widgets_oat_page;
/* 页面卸载时清空句柄集合(全部置 NULL) */
void hmi_widgets_oat_page_clear(void);

/* ===== 页面 nv_page 控件句柄集合 ===== */
typedef struct {
    lv_obj_t * ui_container_2;
    lv_obj_t * ui_nv_img;      /* 投屏画面显示目标 (container_2 下) */
    lv_obj_t * ui_container_3;
    lv_obj_t * ui_image_26;
    lv_obj_t * ui_image_27;
    lv_obj_t * ui_label_11;
    lv_obj_t * ui_image_29;
    lv_obj_t * ui_image_30;
    lv_obj_t * ui_image_31;
    lv_obj_t * ui_label_12;
    lv_obj_t * ui_label_13;
    lv_obj_t * ui_image_33;
    lv_obj_t * ui_image_34;
    lv_obj_t * ui_image_35;
    lv_obj_t * ui_nv_cpu_ctr;
    lv_obj_t * ui_nv_point_fps;
    lv_obj_t * ui_nv_cpu;
    lv_obj_t * ui_nv_fps_text;
    lv_obj_t * ui_nv_cpu_text;
} hmi_page_nv_page_widgets_t;

extern hmi_page_nv_page_widgets_t g_widgets_nv_page;
/* 页面卸载时清空句柄集合(全部置 NULL) */
void hmi_widgets_nv_page_clear(void);

#endif /* HMI_WIDGETS_H */
