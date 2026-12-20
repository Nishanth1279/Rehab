#include "Firmware/uart_comm.h"
#include "mock_dependencies.h"

#include <string.h>

#define MOCK_UART_MAX_MESSAGES 20
#define MOCK_UART_MESSAGE_SIZE 64

static char messages[MOCK_UART_MAX_MESSAGES]
                   [MOCK_UART_MESSAGE_SIZE];

static int messageCount = 0;

void MockUART_Reset(void)
{
    messageCount = 0;

    memset(messages, 0, sizeof(messages));
}

void UARTComm_Init(void)
{
}

void UARTComm_SendLine(const char *line)
{
    if (line == 0)
    {
        return;
    }

    if (messageCount < MOCK_UART_MAX_MESSAGES)
    {
        strncpy(messages[messageCount],
                line,
                MOCK_UART_MESSAGE_SIZE - 1U);

        messageCount++;
    }
}

int UARTComm_ReadLine(char *destination, size_t destinationSize)
{
    (void)destination;
    (void)destinationSize;

    return 0;
}

int MockUART_GetMessageCount(void)
{
    return messageCount;
}

const char *MockUART_GetMessage(int index)
{
    if (index < 0 || index >= messageCount)
    {
        return "";
    }

    return messages[index];
}
