#ifndef LCD_H
#define LCD_H

#include "main.h"
#include <stdint.h>

#define LCD_I2C_ADDR (0x27 << 1)

extern volatile HAL_StatusTypeDef LCD_I2C_Status;

void LCD_Init(I2C_HandleTypeDef *hi2c);
void LCD_Clear(void);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_SendString(char *str);
void LCD_SendChar(char data);
void LCD_Backlight(uint8_t state);

#endif
