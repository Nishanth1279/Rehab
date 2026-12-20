#ifndef MOCK_POWER_HAL_H
#define MOCK_POWER_HAL_H

#include "stm32f4xx_hal.h"

/* STOP mode tracking */
extern uint32_t Mock_StopCallCount;
extern uint32_t Mock_LastRegulator;
extern uint8_t Mock_LastStopEntry;

/* HAL function tracking */
extern uint32_t Mock_PWRClockEnableCount;
extern uint32_t Mock_BackupAccessCount;
extern uint32_t Mock_ClearFlagCount;
extern uint32_t Mock_NVICEnableCount;
extern uint32_t Mock_NVICPriorityCount;

extern IRQn_Type Mock_LastIRQ;
extern uint32_t Mock_LastPriority;
extern uint32_t Mock_LastSubPriority;
extern uint32_t Mock_LastClearedFlag;
/* Mock onboard button */
extern uint8_t Mock_ButtonPressed;
extern uint8_t Mock_ButtonPressAfterStop;

void MockBoardIO_SetButtonPressed(uint8_t pressed);
uint8_t BoardIO_PowerButton_IsPressed(void);
#endif
