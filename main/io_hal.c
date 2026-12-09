//includes
#include "io_hal.h"
#include <stdio.h>            
#include <inttypes.h>
#include "freertos/FreeRTOS.h" 
#include "freertos/task.h"      
#include "driver/gpio.h" 
#include "esp_log.h" 

/**
 * @brief Reads a character from the keypad
 * @param _keys - 2d array of keypad keys
 * @param _scanColPins - array of column pins
 * @param _rowPins - array of row pins
 * @return pressed key or null character if none pressed
 */
char readKeyPadSingleScan(char _keys[ROW][COL], uint8_t _scanColPins[COL], uint8_t _rowPins[ROW] )
{
    int scan;
    
    for (int i = 0; i < ROW; i++)
    { 

        scan = ~(1 << i);

        for (int j = 0; j < ROW; j++)
        {
            gpio_set_level(_rowPins[j], (scan >> j) & 1);
        }

        vTaskDelay(pdMS_TO_TICKS(5));

        for (int j = 0; j < COL; j++)
        {
            if (gpio_get_level(_scanColPins[j]) == 0)
            {
                return _keys[i][j];
            }
        }
    }

    return '\0';
}

/**
 * @brief Sets the colour of the LED by controlling the red, green and blue channels
 * @param r - Set high for red
 * @param g - Set high for green
 * @param b - Set high for blue
 * @return void
 */
void setLED(bool r, bool g, bool b)
{
    gpio_set_level(LED_R, !r);
    gpio_set_level(LED_G, !g);
    gpio_set_level(LED_B, !b);
}

void reset(char *entered[], char *currentKey, char *lastKey, int *index)
{
    for (int k = 0; k < PASS_LGTH; k++)
    {
        entered[k] = '\0';
    }
    *currentKey = '\0';
    *lastKey = '\0';
    *index = 0;
    
    setLED(0,0,1);
}