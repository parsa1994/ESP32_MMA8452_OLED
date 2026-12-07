#include<stdio.h>
#include<string.h>
#include"driver/i2c_master.h"
#include"freertos/FreeRTOS.h"
#include"freertos/task.h"
#include"ssd1306.h"

#define SCL 4
#define SDA 5
#define ADDR_SENSOR 0x1C
#define ACTIVE 0x01
#define CTRL_REG 0x2A
#define X_OUT_MSB 0x01
#define X_OUT_LSB 0x02
#define Y_OUT_MSB 0x03
#define Y_OUT_LSB 0x04
#define Z_OUT_MSB 0x05
#define Z_OUT_LSB 0x06

void app_main(void){
    SSD1306_t oled;
    i2c_master_init(
        &oled,
        SDA,
        SCL,
        -1
    );
    ssd1306_init(
        &oled,
        128,
        64
    );
    ssd1306_clear_screen(
        &oled,
        false
    );
    char line1[20];
    char line2[20];
    char line3[20];
    char line4[20];

    i2c_master_dev_handle_t sensor_handle;
    i2c_device_config_t sensor_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = ADDR_SENSOR,
        .scl_speed_hz = 100000,
    };
    i2c_master_bus_add_device(
        oled._i2c_bus_handle,
        &sensor_cfg,
        &sensor_handle
    );

    uint8_t wake[2] = {CTRL_REG, ACTIVE};
    i2c_master_transmit(
        sensor_handle,
        wake,
        2,
        1000
    );

    while (1)
    {
        uint8_t reg = X_OUT_MSB, D[6];
        if(i2c_master_transmit_receive(
            sensor_handle,
            &reg,
            1,
            D,
            6,
            1000
        ) == ESP_OK){
            float X = ((int16_t)((D[0] << 8) | D[1]) >> 4) / 1024.0f;
            float Y = ((int16_t)((D[2] << 8) | D[3]) >> 4) / 1024.0f;
            float Z = ((int16_t)((D[4] << 8) | D[5]) >> 4) / 1024.0f;

            const char *dir = X > 0.5f ? "LEFT" : X < -0.5f ? "RIGHT"
                                              : Y > 0.5f    ? "UP"
                                              : Y < -0.5f    ? "DOWN"
                                                            : "CENTRE";

            printf("X = %6.3f, Y = %6.3f, Z = %6.3f -> DIRECTION = %s", X, Y, Z, dir);

            snprintf(line1, sizeof(line1), "X = %.2f", X);
            snprintf(line2, sizeof(line2), "Y = %.2f", Y);
            snprintf(line3, sizeof(line3), "Z = %.2f", Z);
            snprintf(line4, sizeof(line4), "DIR = %s", dir);

            ssd1306_clear_screen(
                &oled,
                false
            );

            ssd1306_display_text(
                &oled,
                0,
                line1,
                strlen(line1),
                false
            );            

            ssd1306_display_text(
                &oled,
                1,
                line2,
                strlen(line2),
                false
            );   
            ssd1306_display_text(
                &oled,
                2,
                line3,
                strlen(line3),
                false
            );   
            ssd1306_display_text(
                &oled,
                4,
                line4,
                strlen(line4),
                false
            );   
        }

        vTaskDelay(100 / portTICK_PERIOD_MS);
    }
}