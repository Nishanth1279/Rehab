#include "i2c.h"
#include "mock_i2c_hal.h"

#include <string.h>

#define MPU_REGISTER_COUNT 128U

I2C_HandleTypeDef hi2c1 = {I2C1};
I2C_HandleTypeDef hi2c2 = {I2C2};

static uint8_t registers[MPU_REGISTER_COUNT];

static int readCount = 0;
static int writeCount = 0;

static int failReadAt = -1;
static int failWriteAt = -1;

static uint16_t lastAddress = 0U;
static uint8_t lastRegister = 0U;
static uint32_t lastTimeout = 0U;

static uint8_t failNextRead = 0U;
static uint8_t failNextWrite = 0U;

void MockI2C_Reset(void)
{
    memset(registers, 0, sizeof(registers));

    registers[0x75U] = 0x70U;

    readCount = 0;
    writeCount = 0;

    failReadAt = -1;
    failWriteAt = -1;

    lastAddress = 0U;
    lastRegister = 0U;
    lastTimeout = 0U;

    failNextRead = 0U;
    failNextWrite = 0U;
}

void MockI2C_SetRegister(uint8_t reg, uint8_t value)
{
    if (reg < MPU_REGISTER_COUNT)
        registers[reg] = value;
}

uint8_t MockI2C_GetRegister(uint8_t reg)
{
    if (reg >= MPU_REGISTER_COUNT)
        return 0U;

    return registers[reg];
}

void MockI2C_SetWHOAMI(uint8_t id)
{
    registers[0x75U] = id;
}

static void Set16BitValue(uint8_t reg, int16_t value)
{
    uint16_t raw = (uint16_t)value;

    registers[reg] = (uint8_t)(raw >> 8);
    registers[reg + 1U] = (uint8_t)raw;
}

void MockI2C_SetAccelRaw(int16_t x, int16_t y, int16_t z)
{
    Set16BitValue(0x3BU, x);
    Set16BitValue(0x3DU, y);
    Set16BitValue(0x3FU, z);
}

void MockI2C_FailNextRead(void)
{
    failNextRead = 1U;
}

void MockI2C_FailNextWrite(void)
{
    failNextWrite = 1U;
}

void MockI2C_FailReadAt(int call)
{
    failReadAt = call;
}

void MockI2C_FailWriteAt(int call)
{
    failWriteAt = call;
}

int MockI2C_GetReadCount(void)
{
    return readCount;
}

int MockI2C_GetWriteCount(void)
{
    return writeCount;
}

uint16_t MockI2C_GetLastAddress(void)
{
    return lastAddress;
}

uint8_t MockI2C_GetLastRegister(void)
{
    return lastRegister;
}

uint32_t MockI2C_GetLastTimeout(void)
{
    return lastTimeout;
}

HAL_StatusTypeDef HAL_I2C_Mem_Read(
    I2C_HandleTypeDef *hi2c,
    uint16_t DevAddress,
    uint16_t MemAddress,
    uint16_t MemAddSize,
    uint8_t *pData,
    uint16_t Size,
    uint32_t Timeout)
{
    uint16_t i;

    readCount++;

    lastAddress = DevAddress;
    lastRegister = (uint8_t)MemAddress;
    lastTimeout = Timeout;

    if (hi2c == NULL || pData == NULL)
        return HAL_ERROR;

    if (hi2c->Instance != I2C1)
        return HAL_ERROR;

    if (DevAddress != (0x68U << 1))
        return HAL_ERROR;

    if (MemAddSize != I2C_MEMADD_SIZE_8BIT)
        return HAL_ERROR;

    if (failNextRead != 0U ||
        (failReadAt > 0 && readCount == failReadAt))
    {
        failNextRead = 0U;
        return HAL_ERROR;
    }

    if ((uint32_t)MemAddress + Size > MPU_REGISTER_COUNT)
        return HAL_ERROR;

    for (i = 0U; i < Size; i++)
        pData[i] = registers[MemAddress + i];

    return HAL_OK;
}

HAL_StatusTypeDef HAL_I2C_Mem_Write(
    I2C_HandleTypeDef *hi2c,
    uint16_t DevAddress,
    uint16_t MemAddress,
    uint16_t MemAddSize,
    uint8_t *pData,
    uint16_t Size,
    uint32_t Timeout)
{
    uint16_t i;

    writeCount++;

    lastAddress = DevAddress;
    lastRegister = (uint8_t)MemAddress;
    lastTimeout = Timeout;

    if (hi2c == NULL || pData == NULL)
        return HAL_ERROR;

    if (hi2c->Instance != I2C1)
        return HAL_ERROR;

    if (DevAddress != (0x68U << 1))
        return HAL_ERROR;

    if (MemAddSize != I2C_MEMADD_SIZE_8BIT)
        return HAL_ERROR;

    if (failNextWrite != 0U ||
        (failWriteAt > 0 && writeCount == failWriteAt))
    {
        failNextWrite = 0U;
        return HAL_ERROR;
    }

    if ((uint32_t)MemAddress + Size > MPU_REGISTER_COUNT)
        return HAL_ERROR;

    for (i = 0U; i < Size; i++)
        registers[MemAddress + i] = pData[i];

    return HAL_OK;
}

/* HAL delay simulation */

static uint32_t mockDelay = 0U;

void HAL_Delay(uint32_t delay)
{
    mockDelay += delay;
}

uint32_t MockI2C_GetTotalDelay(void)
{
    return mockDelay;
}
