#ifndef MOCK_UART_HAL_H
#define MOCK_UART_HAL_H

#include "stm32f4xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

void MockUART_Reset(void);

void MockUART_InjectByte(uint8_t byte);
void MockUART_InjectString(const char *text);

int MockUART_GetMessageCount(void);
const char *MockUART_GetMessage(int index);

int MockUART_GetTransmitCallCount(void);
int MockUART_GetReceiveCallCount(void);

uint32_t MockUART_GetLastTimeout(void);
uint8_t MockUART_IsReceiveInterruptActive(void);

#ifdef __cplusplus
}
#endif

#endif

