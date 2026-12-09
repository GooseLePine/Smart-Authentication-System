#ifndef IO_HAL_H
#define IO_HAL_H

//includes
#include <stdio.h>            
#include <inttypes.h>
#include "freertos/FreeRTOS.h" 
#include "freertos/task.h"      
#include "driver/gpio.h" 
#include "esp_log.h" 

//define row and column amounts
#define ROW 4
#define COL 4

//define LED pins
#define LED_R 4
#define LED_G 6
#define LED_B 7

//define password length
#define PASS_LGTH 4

//keypad functions
char readKeyPadSingleScan(char _keys[ROW][COL], uint8_t _scanColPins[ROW], uint8_t _rowPins[COL]);
void reset(char *entered[], char *currentKey, char *lastKey, int *index);

//LED functions
void setLED(bool r, bool g, bool b);

#endif