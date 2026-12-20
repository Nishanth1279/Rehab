#ifndef UART_COMM_H
#define UART_COMM_H
#include "main.h"
#include <stddef.h>
#include <stdint.h>
HAL_StatusTypeDef UARTComm_Init(void);
void UARTComm_SendLine(const char *line);
int UARTComm_ReadLine(char *destination, size_t destinationSize);
#endif
