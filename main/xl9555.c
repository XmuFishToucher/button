#include "xl9555.h"
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#define XL9555_I2C_ADDR 0x20

static i2c_master_bus_handle_t xl9555_bus_handle = NULL;

static i2c_master_dev_handle_t xl9555_dev_handle = NULL;

static EventGroupHandle_t xl9555_event_group = NULL;

static xl9555_input_callback_t xl9555_input_callback = NULL;

static gpio_num_t xl9555_int_io;

#define XL9555_INT_BIT BIT0

static void IRAM_ATTR xl9555_isr_handler(void *arg)
{
    BaseType_t taskWake;
    xEventGroupSetBitsFromISR(xl9555_event_group, XL9555_INT_BIT, &taskWake);
    portYIELD_FROM_ISR(taskWake);
}

static void xl9555_task(void *arg)
{
    EventBits_t ev;
    uint16_t last_input;

    xl9555_read_word(0x00, &last_input); // Read initial input state

    while(1)
    {
        ev = xEventGroupWaitBits(xl9555_event_group, XL9555_INT_BIT, pdTRUE, pdFALSE, portMAX_DELAY);
        if(ev&XL9555_INT_BIT)
        {
            // Handle the interrupt, for example, read the input port to clear the interrupt
            uint16_t input = 0;
            esp_rom_delay_us(1000);
            if(gpio_get_level(xl9555_int_io) != 0) { // Check if the interrupt pin is still high, if not, it might be a glitch
                continue;
            }
            esp_err_t ret = xl9555_read_word(0x00, &input);
            if(ret == ESP_OK) {
                for(int i = 0; i < 16; i++) {
                    uint8_t last_value = last_input & (1 << i) ? 1 : 0;
                    uint8_t current_value = input & (1 << i) ? 1 : 0;
                    if(current_value != last_value && xl9555_input_callback) {
                        xl9555_input_callback(1 << i, current_value);
                    }
                }
                last_input = input;
            }
        }
    }
}

esp_err_t xl9555_init(gpio_num_t sda_pin, gpio_num_t scl_pin, gpio_num_t int_pin, xl9555_input_callback_t input_callback)
{
    i2c_master_bus_config_t bus_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .sda_io_num = sda_pin,
        .scl_io_num = scl_pin,
        .glitch_ignore_cnt = 7,
        .i2c_port = 1,
        .flags = {
            .enable_internal_pullup = 1,
        },
    };
    i2c_new_master_bus(&bus_config, &xl9555_bus_handle);

    i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = XL9555_I2C_ADDR, // XL9555 I2C address
        .scl_speed_hz = 100000, // 100kHz
    };
    
    i2c_master_bus_add_device(xl9555_bus_handle, &dev_config, &xl9555_dev_handle);

    xl9555_input_callback = input_callback;

    if(int_pin != GPIO_NUM_NC) {
        xl9555_event_group = xEventGroupCreate();
        xl9555_int_io = int_pin;
        gpio_config_t io_conf = {
            .intr_type = GPIO_INTR_NEGEDGE,
            .mode = GPIO_MODE_INPUT,
            .pin_bit_mask = (1ULL << int_pin),
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .pull_up_en = GPIO_PULLUP_ENABLE,
        };
        gpio_config(&io_conf);
        gpio_install_isr_service(0);
        gpio_isr_handler_add(int_pin, xl9555_isr_handler, (void*)int_pin);
        
        xTaskCreatePinnedToCore(xl9555_task, "xl9555_task", 4096, NULL, 3, NULL, 1);
    }

    return ESP_OK;
}

esp_err_t xl9555_write_word(uint8_t reg_addr, uint16_t data)
{
    uint8_t write_buf[3];
    write_buf[0] = reg_addr; // Register address
    write_buf[1] = data & 0xFF; // Low byte
    write_buf[2] = (data >> 8) & 0xFF; // High byte
    return i2c_master_transmit(xl9555_dev_handle, write_buf, 3, 500);
}

esp_err_t xl9555_read_word(uint8_t reg_addr, uint16_t *data)
{
    uint8_t write_buf[1] = { reg_addr }; // Register address
    return i2c_master_transmit_receive(xl9555_dev_handle, write_buf, 1, (uint8_t *)data, 2, 500);
}

esp_err_t xl9555_ioconfig(uint16_t config)
{
    esp_err_t ret;
    do
    {
        ret = xl9555_write_word(0x06, config);
        vTaskDelay(pdMS_TO_TICKS(150)); // Delay to ensure the configuration is applied
    }while(ret != ESP_OK);
    
    return ret;
}

int xl9555_pin_read(uint16_t pin_num)
{
    uint16_t data;
    xl9555_read_word(0x00, &data); // Read input port 0
    return (data & pin_num) ? 1 : 0; // Return 1 if the pin is high, otherwise return 0
}

esp_err_t xl9555_pin_write(uint16_t pin_num, int value)
{
    uint16_t data;
    xl9555_read_word(0x02, &data); // Read output port 0
    if (value)
    {
        data |= pin_num; // Set the pin
    }
    else
    {
        data &= ~pin_num; // Clear the pin
    }
    return xl9555_write_word(0x02, data); // Write the updated value to the output port
}