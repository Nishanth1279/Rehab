#ifndef MOCK_BOARD_IO_CONTROL_H
#define MOCK_BOARD_IO_CONTROL_H

#include "stm32f4xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Simulated input */
void MockBoardIO_SetPowerButton(uint8_t pressed);

/* Simulated time */
void MockHAL_SetTick(uint32_t tick);
void MockHAL_AdvanceTick(uint32_t milliseconds);

/* GPIO output inspection */
GPIO_PinState MockHAL_GetOutput(GPIO_TypeDef *port, uint16_t pin);

/* GPIO configuration inspection */
uint32_t MockHAL_GetPinMode(GPIO_TypeDef *port, uint16_t pin);
uint32_t MockHAL_GetPinPull(GPIO_TypeDef *port, uint16_t pin);

/* NVIC inspection */
uint32_t MockHAL_GetNVICPriority(void);
uint8_t MockHAL_IsIRQEnabled(void);

/* EXTI inspection */
uint16_t MockHAL_GetLastEXTICleared(void);
uint32_t MockHAL_GetEXTIClearCount(void);

#ifdef __cplusplus
}
#endif

#endif
