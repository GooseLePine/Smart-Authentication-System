#ifndef I2C_DEVICES_H
#define I2C_DEVICES_H

//includes
#include <stdio.h>            
#include <inttypes.h>
#include "freertos/FreeRTOS.h" 
#include "freertos/task.h"      
#include "driver/gpio.h" 
#include "esp_log.h" 

//----- i2c master bus config -----
#define I2C_MASTER_SCL 37
#define I2C_MASTER_SDA 38
#define I2C_MASTER_NUM              I2C_NUM_0
#define I2C_MASTER_FREQ_HZ          400000 
#define I2C_MASTER_TX_BUF_DISABLE   0
#define I2C_MASTER_RX_BUF_DISABLE   0 

//----- MPU-6050 address macros -----
#define MPU6050_ADDR 0x69
#define MPU6050_WHOAMI 0x75
#define MPU6050_PWR_MGMT_1 0x6B
#define MPU6050_ACCEL_XOUT_H 0x3B

//----- LCD1602 address macros -----
#define LCD_ADDR 0x27
#define LCD_COLS 16
#define LCD_ROWS 2

//----- i2c general functions
esp_err_t i2c_master_init();
esp_err_t i2c_send_data_block(uint8_t device_addr, uint8_t *data, size_t length);
esp_err_t i2c_read_bytes(uint8_t device_addr, uint8_t start_reg, uint8_t *buffer, size_t length);

//----- i2c MPU6050 functions -----
esp_err_t mpu6050_write_byte(uint8_t reg_addr, uint8_t data);
esp_err_t mpu6050_read_bytes(uint8_t reg_addr, uint8_t *data, size_t len);
float return_mpu6050(int value);

//----- i2c LCD1602 functions
void lcd_setup();
void lcd_write(char str[], int x, int y);
void lcd_clear();

#endif