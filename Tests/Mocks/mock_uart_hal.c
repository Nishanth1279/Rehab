#include "uart.h"
#include "mock_uart_hal.h"

#include <string.h>

#define MOCK_UART_MAX_MESSAGES 20
#define MOCK_UART_MESSAGE_SIZE 160

UART_HandleTypeDef huart4 = {UART4};

static uint8_t *receiveBuffer = NULL;

static int transmitCallCount = 0;
static int receiveCallCount = 0;

static uint32_t lastTimeout = 0U;

static char messages[MOCK_UART_MAX_MESSAGES]
                   [MOCK_UART_MESSAGE_SIZE];

static char transmitBuffer[MOCK_UART_MESSAGE_SIZE];

static uint16_t transmitLength = 0U;
static int messageCount = 0;

static uint8_t receiveActive = 0U;

void MockUART_Reset(void)
{
    memset(messages, 0, sizeof(messages));
    memset(transmitBuffer, 0, sizeof(transmitBuffer));

    receiveBuffer = NULL;

    transmitCallCount = 0;
    receiveCallCount = 0;

    lastTimeout = 0U;

    transmitLength = 0U;
    messageCount = 0;

    receiveActive = 0U;
}

HAL_StatusTypeDef HAL_UART_Transmit(
    UART_HandleTypeDef *huart,
    uint8_t *data,
    uint16_t size,
    uint32_t timeout)
{
    uint16_t i;

    if (huart == NULL || data == NULL)
        return HAL_ERROR;

    if (huart->Instance != UART4)
        return HAL_ERROR;

    transmitCallCount++;
    lastTimeout = timeout;

    for (i = 0U; i < size; i++)
    {
        if (data[i] == '\n' && transmitLength > 0U)
        {
            if (messageCount < MOCK_UART_MAX_MESSAGES)
            {
                transmitBuffer[transmitLength] = '\0';

                strncpy(
                    messages[messageCount],
                    transmitBuffer,
                    MOCK_UART_MESSAGE_SIZE - 1U
                );

                messageCount++;
            }

            transmitLength = 0U;
            memset(transmitBuffer, 0, sizeof(transmitBuffer));
        }
        else if (data[i] != '\r')
        {
            if (transmitLength < MOCK_UART_MESSAGE_SIZE - 1U)
            {
                transmitBuffer[transmitLength++] = (char)data[i];
            }
        }
    }

    return HAL_OK;
}

HAL_StatusTypeDef HAL_UART_Receive_IT(
    UART_HandleTypeDef *huart,
    uint8_t *data,
    uint16_t size)
{
    if (huart == NULL || data == NULL || size != 1U)
        return HAL_ERROR;

    if (huart->Instance != UART4)
        return HAL_ERROR;

    receiveBuffer = data;

    receiveCallCount++;
    receiveActive = 1U;

    return HAL_OK;
}

void MockUART_InjectByte(uint8_t byte)
{
    if (receiveActive == 0U || receiveBuffer == NULL)
        return;

    *receiveBuffer = byte;

    receiveActive = 0U;

    HAL_UART_RxCpltCallback(&huart4);
}

void MockUART_InjectString(const char *text)
{
    if (text == NULL)
        return;

    while (*text != '\0')
    {
        MockUART_InjectByte((uint8_t)*text);
        text++;
    }
}

int MockUART_GetMessageCount(void)
{
    return messageCount;
}

const char *MockUART_GetMessage(int index)
{
    if (index < 0 || index >= messageCount)
        return "";

    return messages[index];
}

int MockUART_GetTransmitCallCount(void)
{
    return transmitCallCount;
}

int MockUART_GetReceiveCallCount(void)
{
    return receiveCallCount;
}

uint32_t MockUART_GetLastTimeout(void)
{
    return lastTimeout;
}

uint8_t MockUART_IsReceiveInterruptActive(void)
{
    return receiveActive;
}

