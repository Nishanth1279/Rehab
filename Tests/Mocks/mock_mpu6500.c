#include "Firmware/mpu6500.h"
#include "mock_dependencies.h"

MPU6500_Data_t MPU6500_Data;
uint8_t MPU6500_ID = 0U;

static int readCount = 0;
static int convertCount = 0;
static int failureAt = -1;

static float mockX = 0.0f;
static float mockY = 0.0f;
static float mockZ = 1.0f;

void MockMPU_Reset(void)
{
    readCount = 0;
    convertCount = 0;
    failureAt = -1;

    mockX = 0.0f;
    mockY = 0.0f;
    mockZ = 1.0f;

    MPU6500_Data.Accel_X = 0.0f;
    MPU6500_Data.Accel_Y = 0.0f;
    MPU6500_Data.Accel_Z = 1.0f;
}

void MockMPU_SetData(float x, float y, float z)
{
    mockX = x;
    mockY = y;
    mockZ = z;
}

void MockMPU_SetReadFailureAt(int sample)
{
    failureAt = sample;
}

int MockMPU_GetReadCount(void)
{
    return readCount;
}

int MockMPU_GetConvertCount(void)
{
    return convertCount;
}

HAL_StatusTypeDef MPU6500_Read_Raw(void)
{
    readCount++;

    if (failureAt > 0 && readCount == failureAt)
    {
        return HAL_ERROR;
    }

    return HAL_OK;
}

void MPU6500_Convert(void)
{
    convertCount++;

    MPU6500_Data.Accel_X = mockX;
    MPU6500_Data.Accel_Y = mockY;
    MPU6500_Data.Accel_Z = mockZ;
}
