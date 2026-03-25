#include <stdio.h>
#include "button.h"
#include "xl9555.h"
#include "esp_err.h"
#include "esp_log.h"

#define TAG "main"

volatile uint16_t xl9555_button_level = 0xFFFF; 

void xl9555_callback(uint16_t pin_num, int value)
{
    if(value)
    {
        xl9555_button_level |= pin_num; // Set the bit for the pin
    }
    else
    {
        xl9555_button_level &= ~pin_num; // Clear the bit for the pin
    }
}

void btn_short_press_callback(int gpio_num)
{
    ESP_LOGI(TAG, "Button %d pressed", gpio_num);
}

void btn_long_press_callback(int gpio_num)
{
    ESP_LOGI(TAG, "Button %d long pressed", gpio_num);
}

int get_gpio_level_callback(int gpio_num)
{
    return (xl9555_button_level & gpio_num) ? 1 : 0; // Return 1 if the bit for the pin is set, otherwise return 0
}

void app_main(void)
{
    xl9555_init(GPIO_NUM_41, GPIO_NUM_42, GPIO_NUM_17, xl9555_callback);
    xl9555_ioconfig(0xFFFF);

    button_config_t btn_cfg = {
        .active_level = 0,
        .long_press_time = 2000,
        .gpio_num = IO1_7,
        .short_press_callback = btn_short_press_callback,
        .long_press_callback = btn_long_press_callback,
        .get_level_callback = get_gpio_level_callback,
    };

    button_event_set(&btn_cfg);
    btn_cfg.gpio_num = IO1_6;
    button_event_set(&btn_cfg);
    btn_cfg.gpio_num = IO1_5;
    button_event_set(&btn_cfg);
    btn_cfg.gpio_num = IO1_4;
    button_event_set(&btn_cfg);
}