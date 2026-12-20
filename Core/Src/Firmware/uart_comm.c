#include "Firmware/uart_comm.h"
#include "uart.h"
#include <string.h>

#define UART_LINE_BUFFER_SIZE 160U
#define UART_LINE_QUEUE_DEPTH 8U
static uint8_t rxByte;
static char buildBuffer[UART_LINE_BUFFER_SIZE];
static volatile uint16_t buildLength = 0U;
static volatile uint8_t buildOverflow = 0U;
static char lineQueue[UART_LINE_QUEUE_DEPTH][UART_LINE_BUFFER_SIZE];
static volatile uint8_t queueHead = 0U;
static volatile uint8_t queueTail = 0U;
static volatile uint8_t queueOverflow = 0U;

HAL_StatusTypeDef UARTComm_Init(void)
{
    buildLength = 0U;
    buildOverflow = 0U;

    queueHead = 0U;
    queueTail = 0U;
    queueOverflow = 0U;

    return HAL_UART_Receive_IT(&huart4, &rxByte, 1U);
}

void UARTComm_SendLine(const char *line)
{
    if (line == NULL) return;
    (void)HAL_UART_Transmit(&huart4, (uint8_t *)line, (uint16_t)strlen(line), 200U);
    (void)HAL_UART_Transmit(&huart4, (uint8_t *)"\r\n", 2U, 200U);
}

int UARTComm_ReadLine(char *destination, size_t destinationSize)
{
    uint8_t tail;
    uint16_t length;
    uint32_t primask;

    if (destination == NULL || destinationSize == 0U)
    {
        return 0;
    }

    primask = __get_PRIMASK();
    __disable_irq();

    if (queueOverflow != 0U)
    {
        queueOverflow = 0U;
        __set_PRIMASK(primask);
        return -1;
    }

    if (queueTail == queueHead)
    {
        __set_PRIMASK(primask);
        return 0;
    }

    tail = queueTail;
    length = (uint16_t)strlen(lineQueue[tail]);

    if ((size_t)length >= destinationSize)
    {
        length = (uint16_t)(destinationSize - 1U);
    }

    memcpy(destination, lineQueue[tail], length);
    destination[length] = '\0';

    queueTail = (uint8_t)((queueTail + 1U) % UART_LINE_QUEUE_DEPTH);

    __set_PRIMASK(primask);

    return 1;
}
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == UART4)
    {
        if (rxByte == '\n')
        {
            if (buildLength > 0U && buildOverflow == 0U)
            {
                uint8_t next = (uint8_t)((queueHead + 1U) % UART_LINE_QUEUE_DEPTH);
                if (next != queueTail)
                {
                    buildBuffer[buildLength] = '\0';
                    memcpy(lineQueue[queueHead], buildBuffer, buildLength + 1U);
                    queueHead = next;
                }
                else queueOverflow = 1U;
            }
            buildLength = 0U; buildOverflow = 0U;
        }
        else if (rxByte != '\r')
        {
            if (buildLength < (UART_LINE_BUFFER_SIZE - 1U)) buildBuffer[buildLength++] = (char)rxByte;
            else { buildLength = 0U; buildOverflow = 1U; }
        }
        (void)HAL_UART_Receive_IT(&huart4, &rxByte, 1U);
    }
}
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart == NULL)
    {
        return;
    }

    if (huart->Instance == UART4)
    {
        /* Discard any partially received command. */
        buildLength = 0U;
        buildOverflow = 0U;

        /* Notify the application that UART data was lost. */
        queueOverflow = 1U;

        /* Restart reception after HAL has recovered its Rx state. */
        (void)HAL_UART_Receive_IT(&huart4, &rxByte, 1U);
    }
}
