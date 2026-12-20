#ifndef MPU6500_H
#define MPU6500_H
#include "stm32f4xx_hal.h"
typedef struct
{
    int16_t Accel_X_Raw, Accel_Y_Raw, Accel_Z_Raw;
    float Accel_X, Accel_Y, Accel_Z;
} MPU6500_Data_t;
extern MPU6500_Data_t MPU6500_Data;
extern uint8_t MPU6500_ID;
HAL_StatusTypeDef MPU6500_Init(void);
HAL_StatusTypeDef MPU6500_Sleep(void);
HAL_StatusTypeDef MPU6500_Read_Raw(void);
void MPU6500_Convert(void);
#endif
