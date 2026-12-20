#ifndef MOCK_I2C_HAL_H
#define MOCK_I2C_HAL_H

#include "stm32f4xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

void MockI2C_Reset(void);

void MockI2C_SetRegister(uint8_t reg, uint8_t value);

uint8_t MockI2C_GetRegister(uint8_t reg);

void MockI2C_SetWHOAMI(uint8_t id);

void MockI2C_SetAccelRaw(
    int16_t x,
    int16_t y,
    int16_t z
);

void MockI2C_FailNextRead(void);

void MockI2C_FailNextWrite(void);

void MockI2C_FailReadAt(int call);

void MockI2C_FailWriteAt(int call);

int MockI2C_GetReadCount(void);

int MockI2C_GetWriteCount(void);

uint16_t MockI2C_GetLastAddress(void);

uint8_t MockI2C_GetLastRegister(void);

uint32_t MockI2C_GetLastTimeout(void);

#ifdef __cplusplus
}
#endif
uint32_t MockI2C_GetTotalDelay(void);
#endif
