#include "Firmware/mpu6500.h"
#include "i2c.h"
#define MPU6500_ADDR (0x68U << 1)
#define MPU6500_WHO_AM_I 0x75U
#define MPU6500_PWR_MGMT_1 0x6BU
#define MPU6500_SMPLRT_DIV 0x19U
#define MPU6500_CONFIG 0x1AU
#define MPU6500_ACCEL_CONFIG 0x1CU
#define MPU6500_ACCEL_XOUT_H 0x3BU
MPU6500_Data_t MPU6500_Data;
uint8_t MPU6500_ID=0U;

static HAL_StatusTypeDef writeReg(uint8_t reg, uint8_t value)
{
    return HAL_I2C_Mem_Write(&hi2c1, MPU6500_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
                             &value, 1U, 100U);
}
static HAL_StatusTypeDef readReg(uint8_t reg, uint8_t *value)
{
    return HAL_I2C_Mem_Read(&hi2c1, MPU6500_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
                            value, 1U, 100U);
}
HAL_StatusTypeDef MPU6500_Init(void)
{
    if (readReg(MPU6500_WHO_AM_I,&MPU6500_ID)!=HAL_OK || MPU6500_ID!=0x70U) return HAL_ERROR;
    if (writeReg(MPU6500_PWR_MGMT_1,0x01U)!=HAL_OK) return HAL_ERROR;
    HAL_Delay(100U);
    if (writeReg(MPU6500_SMPLRT_DIV,0x00U)!=HAL_OK) return HAL_ERROR;
    if (writeReg(MPU6500_CONFIG,0x03U)!=HAL_OK) return HAL_ERROR;
    if (writeReg(MPU6500_ACCEL_CONFIG,0x00U)!=HAL_OK) return HAL_ERROR; /* +/-2 g */
    return HAL_OK;
}
HAL_StatusTypeDef MPU6500_Read_Raw(void)
{
    uint8_t b[6];
    if (HAL_I2C_Mem_Read(&hi2c1,MPU6500_ADDR,MPU6500_ACCEL_XOUT_H,
                         I2C_MEMADD_SIZE_8BIT,b,6U,100U)!=HAL_OK) return HAL_ERROR;
    MPU6500_Data.Accel_X_Raw=(int16_t)(((uint16_t)b[0]<<8)|b[1]);
    MPU6500_Data.Accel_Y_Raw=(int16_t)(((uint16_t)b[2]<<8)|b[3]);
    MPU6500_Data.Accel_Z_Raw=(int16_t)(((uint16_t)b[4]<<8)|b[5]);
    return HAL_OK;
}
void MPU6500_Convert(void)
{
    MPU6500_Data.Accel_X=(float)MPU6500_Data.Accel_X_Raw/16384.0f;
    MPU6500_Data.Accel_Y=(float)MPU6500_Data.Accel_Y_Raw/16384.0f;
    MPU6500_Data.Accel_Z=(float)MPU6500_Data.Accel_Z_Raw/16384.0f;
}

HAL_StatusTypeDef MPU6500_Sleep(void)
{
    return writeReg(MPU6500_PWR_MGMT_1, 0x40U); /* SLEEP=1 */
}
