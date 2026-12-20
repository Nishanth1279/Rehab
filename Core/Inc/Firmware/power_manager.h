#ifndef POWER_MANAGER_H
#define POWER_MANAGER_H
#include "stm32f4xx_hal.h"
HAL_StatusTypeDef PowerManager_RTC_Init(void);
HAL_StatusTypeDef PowerManager_StartWakeTimer(void);
void PowerManager_EnterStopUntilButton(void);
void PowerManager_StopWakeTimer(void);
void PowerManager_EnterStopMode(void);
#endif
