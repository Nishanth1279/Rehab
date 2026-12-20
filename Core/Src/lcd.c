#include "lcd.h"

#define LCD_RS  0x01
#define LCD_EN  0x04
#define LCD_BL  0x08

static I2C_HandleTypeDef *LCD_I2C = NULL;
static uint8_t Backlight_State = LCD_BL;

volatile HAL_StatusTypeDef LCD_I2C_Status = HAL_OK;

static void LCD_ExpanderWrite(uint8_t data)
{
    if (LCD_I2C == NULL)
    {
        LCD_I2C_Status = HAL_ERROR;
        return;
    }

    LCD_I2C_Status = HAL_I2C_Master_Transmit(
        LCD_I2C,
        LCD_I2C_ADDR,
        &data,
        1,
        100
    );
}

static void LCD_EnablePulse(uint8_t data)
{
    LCD_ExpanderWrite(data | LCD_EN);
    HAL_Delay(1);

    LCD_ExpanderWrite(data & (uint8_t)~LCD_EN);
    HAL_Delay(1);
}

static void LCD_Write4Bits(uint8_t data)
{
    data |= Backlight_State;

    LCD_ExpanderWrite(data);
    LCD_EnablePulse(data);
}

static void LCD_Send(uint8_t value, uint8_t mode)
{
    uint8_t high = value & 0xF0;
    uint8_t low = (uint8_t)((value << 4) & 0xF0);

    LCD_Write4Bits(high | mode);
    LCD_Write4Bits(low | mode);
}

static void LCD_SendCommand(uint8_t command)
{
    LCD_Send(command, 0x00);
}

void LCD_Init(I2C_HandleTypeDef *hi2c)
{
    LCD_I2C = hi2c;

    if (LCD_I2C == NULL)
    {
        LCD_I2C_Status = HAL_ERROR;
        return;
    }

    HAL_Delay(50);

    LCD_Write4Bits(0x30);
    HAL_Delay(5);

    LCD_Write4Bits(0x30);
    HAL_Delay(1);

    LCD_Write4Bits(0x30);
    HAL_Delay(1);

    LCD_Write4Bits(0x20);
    HAL_Delay(1);

    LCD_SendCommand(0x28);
    LCD_SendCommand(0x0C);
    LCD_SendCommand(0x06);

    LCD_Clear();
    LCD_Backlight(1);
}

void LCD_Clear(void)
{
    LCD_SendCommand(0x01);
    HAL_Delay(2);
}

void LCD_SetCursor(uint8_t row, uint8_t col)
{
    uint8_t address;

    if (row == 0)
        address = 0x00 + col;
    else
        address = 0x40 + col;

    LCD_SendCommand(0x80 | address);
}

void LCD_SendChar(char data)
{
    LCD_Send((uint8_t)data, LCD_RS);
}

void LCD_SendString(char *str)
{
    if (str == NULL)
        return;

    while (*str != '\0')
    {
        LCD_SendChar(*str++);
    }
}

void LCD_Backlight(uint8_t state)
{
    Backlight_State = state ? LCD_BL : 0x00;
    LCD_ExpanderWrite(Backlight_State);
}
