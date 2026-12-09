#include "i2c_devices.h"

#include <hd44780.h>
#include <pcf8574.h>
#include <stdio.h>            
#include <inttypes.h>
#include "freertos/FreeRTOS.h"  
#include "freertos/task.h"      
#include "driver/gpio.h"     
#include "driver/i2c.h"         
#include "esp_log.h"  
#include "string.h"

//LCD struct and interface with pcf8574

static i2c_dev_t pcf8574;

static esp_err_t write_lcd_data(const hd44780_t *lcd, uint8_t data)
{
    return pcf8574_port_write(&pcf8574, data);
}

hd44780_t lcd =
    {
        .write_cb = write_lcd_data, // use callback to send data to LCD by I2C GPIO expander
        .font = HD44780_FONT_5X8,
        .lines = 2,
        .pins = {
            .rs = 0,
            .e  = 2,
            .d4 = 4,
            .d5 = 5,
            .d6 = 6,
            .d7 = 7,
            .bl = 3
        }
    };

//tag for error messages
static const char *TAG = "Authentification_System";

/**
 * @brief   Configures and installs the ESP-IDF I2C Master driver on I2C_NUM_0.
 *
 * @param   None
 * @return  esp_err_t   ESP_OK on success, or an ESP-IDF error code if
 *                      parameter configuration or driver installation fails.
 */
esp_err_t i2c_master_init()
{
    // Define I2C Master configuration parameters
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,               // Configure ESP32-S3 as I2C Controller (Master)
        .sda_io_num = I2C_MASTER_SDA,       // Route SDA signal to GPIO 38
        .scl_io_num = I2C_MASTER_SCL,       // Route SCL signal to GPIO 37
        .sda_pullup_en = GPIO_PULLUP_ENABLE,   // Enable internal weak pull-up on SDA
        .scl_pullup_en = GPIO_PULLUP_ENABLE,   // Enable internal weak pull-up on SCL
        .master.clk_speed = I2C_MASTER_FREQ_HZ,// Set clock frequency to 400 kHz
    };

    // Apply configuration structure to the I2C hardware port
    esp_err_t err = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (err != ESP_OK) return err;

    // Install the I2C driver in Master mode
    return i2c_driver_install(I2C_MASTER_NUM,
                              conf.mode,
                              I2C_MASTER_RX_BUF_DISABLE,
                              I2C_MASTER_TX_BUF_DISABLE,
                              0);
}

/**
 * @brief   Sends a block of data bytes over the I2C bus to a target peripheral.
 *          Generates: START -> [device_addr << 1 | W(0)] -> ACK -> data[0..length-1] -> ACK -> STOP
 *
 * @param   device_addr  7-bit I2C peripheral address (e.g., 0x2C or 0x68).
 * @param   data         Pointer to the byte buffer to transmit.
 * @param   length       Number of bytes to transmit from the buffer.
 * @return  esp_err_t    ESP_OK if all bytes are acknowledged, or an ESP-IDF error code.
 */
esp_err_t i2c_send_data_block(uint8_t device_addr, uint8_t *data, size_t length)
{
    esp_err_t ret = i2c_master_write_to_device(I2C_MASTER_NUM, device_addr, data, length, pdMS_TO_TICKS(1000));
    return ret;
}

/**
 * @brief   Writes data to the device to confirm it's address
 *
 * @param   device_addr  7-bit I2C peripheral address (e.g., 0x2C or 0x68).
 * @param   data         Pointer to the byte buffer to transmit.
 * @param   length       Number of bytes to transmit from the buffer.
 * @return  esp_err_t    ESP_OK if all bytes are acknowledged, or an ESP-IDF error code.
 */
esp_err_t i2c_read_bytes(uint8_t device_addr, uint8_t start_reg, uint8_t *buffer, size_t length)
{

    esp_err_t ret = i2c_master_write_read_device(
    I2C_MASTER_NUM,
    device_addr,            // 7-bit I2C device address
    &start_reg,             // Pointer to register address byte
    1,                      // Length of register address (1 byte)
    buffer,              // Buffer to store received data
    length,      // Number of bytes to read
    pdMS_TO_TICKS(1000)     // Timeout in ms
);

return ret;
}

/**
 * @brief   Writes a single byte of data to a specific internal register of the MPU-6050.
 *          Executes: START -> [MPU6050_ADDR + W] -> reg_addr -> data -> STOP.
 *
 * @param   reg_addr    The 8-bit internal register address in the MPU-6050 to write to.
 * @param   data        The 8-bit value to write into that register.
 * @return  esp_err_t   ESP_OK if the device acknowledged all bytes, or error code on failure.
 */
esp_err_t mpu6050_write_byte(uint8_t reg_addr, uint8_t data)
{
    // Pack the target register address and the data byte into a 2-byte transmission buffer
    uint8_t buf[2] = { reg_addr, data };

    // Transmit both bytes over the I2C bus to the MPU-6050
    return i2c_master_write_to_device(I2C_MASTER_NUM,
                                      MPU6050_ADDR,
                                      buf,
                                      sizeof(buf),
                                      1000 / portTICK_PERIOD_MS);
}

/**
 * @brief   Reads one or more consecutive bytes from the MPU-6050 starting at a
 *          specified register address using a Combined Format transaction
 *          (Write register address -> Repeated Start -> Read 'len' bytes).
 *
 * @param   reg_addr    The starting 8-bit register address inside the MPU-6050.
 * @param   data        Pointer to the destination buffer where read bytes will be stored.
 * @param   len         Number of consecutive bytes to read into the buffer.
 * @return  esp_err_t   ESP_OK on success, or an ESP-IDF error code on timeout/NACK.
 */
esp_err_t mpu6050_read_bytes(uint8_t reg_addr, uint8_t *data, size_t len)
{
    // Perform combined write-then-read transaction using a Repeated Start (Sr) condition
    return i2c_master_write_read_device(I2C_MASTER_NUM,
                                        MPU6050_ADDR,
                                        &reg_addr,
                                        1,
                                        data,
                                        len,
                                        1000 / portTICK_PERIOD_MS);
}

/**
 * @brief Returns the value requested from the mpu6050
 * @param value [x_g, y_g, z_g, gx_dps, gy_dps, gz_dps, tmp]
 * @return Requested value
 */
float return_mpu6050(int value)
{
        uint8_t data[14];
        i2c_read_bytes(MPU6050_ADDR, MPU6050_ACCEL_XOUT_H, data, sizeof(data));

        // Reconstruct 16-bit signed integers by shifting the High byte left by 8 bits
        // and combining it with the corresponding Low byte using bitwise OR (|)
        int16_t ax = (data[0] << 8) | data[1];    // Accel X (0x3B, 0x3C)
        int16_t ay = (data[2] << 8) | data[3];    // Accel Y (0x3D, 0x3E)
        int16_t az = (data[4] << 8) | data[5];    // Accel Z (0x3F, 0x40)
        int16_t gx = (data[8] << 8) | data[9];    // Gyro X  (0x43, 0x44)
        int16_t gy = (data[10] << 8) | data[11];  // Gyro Y  (0x45, 0x46)
        int16_t gz = (data[12] << 8) | data[13];  // Gyro Z  (0x47, 0x48)
        int16_t tmp_raw = (data[6] << 8) | data[7]; //Temp

        //convert acceleration into Gs
        float x_g = ax / 16384.0;
        float y_g = ay / 16384.0;
        float z_g = az / 16384.0;
 
        //convert gyro into degrees/s
        float gx_dps = gx / 131.0;
        float gy_dps = gy / 131.0;
        float gz_dps = gz / 131.0;

        //convert tmp into deg C
        float tmp = tmp_raw / 340.0f + 36.53f;

        //make array of possible return values
        float arr[] = {x_g, y_g, z_g, gx_dps, gy_dps, gz_dps, tmp};

        //return only the desired value
        return arr[value];
}

/**
 * @brief Seutup of LCD screen on the i2c bus, turn on backlight and print ready message
 * @param None
 * @return void
 */

void lcd_setup()
{
    ESP_ERROR_CHECK(i2cdev_init());

    memset(&pcf8574, 0, sizeof(i2c_dev_t));
    ESP_ERROR_CHECK(pcf8574_init_desc(&pcf8574, LCD_ADDR, 0, I2C_MASTER_SDA, I2C_MASTER_SCL));

    ESP_ERROR_CHECK(hd44780_init(&lcd));

    hd44780_switch_backlight(&lcd, true);
    hd44780_gotoxy(&lcd, 0, 0);
    hd44780_puts(&lcd, "Ready...");
}

/**
 * @brief print a string to the LCD display
 * @param str[] - string to write
 * @param x - starting column to write in 
 * @param y - starting row to write to
 * @return void
 */

void lcd_write(char str[], int x, int y)
{
    hd44780_gotoxy(&lcd, x, y);
    hd44780_puts(&lcd, str);
}

/**
 * @brief clear LCD display
 * @param None
 * @return void
 */
void lcd_clear()
{
    hd44780_clear(&lcd);
}
