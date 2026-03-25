#ifndef _BUTTON_H_
#define _BUTTON_H_
#include "esp_err.h"

//按键回调函数类型定义
typedef void(*button_press_callback_t)(int gpio_num);

//获取GPIO电平的操作回调函数类型定义
typedef int(*button_getlevel_callback_t)(int gpio_num);

typedef struct
{
    int gpio_num;//GPIO编号
    int active_level;//有效电平
    int long_press_time;//长按时间，单位ms
    button_press_callback_t short_press_callback;//短按回调函数
    button_press_callback_t long_press_callback;//长按回调函数
    button_getlevel_callback_t get_level_callback;//获取GPIO电平的操作回调函数
} button_config_t;

typedef enum
{
    BUTTON_RELEASE,
    BUTTON_PRESS,
    BUTTON_HOLD,
    BUTTON_LONG_PRESS_HOLD,
} BUTTON_STATE;

typedef struct button_info
{
    button_config_t btn_cfg;
    BUTTON_STATE state;//按键状态
    int press_cnt;//按键计数
    struct button_info *next;//链表指针
} button_info_t;

esp_err_t button_event_set(button_config_t* cfg);

#endif
