#include <gtest/gtest.h>

extern "C"
{
    #include "Firmware/mpu6500.h"
    #include "mock_i2c_hal.h"
}

#include <cstdint>

class MPU6500Test : public ::testing::Test
{
protected:

    void SetUp() override
    {
        MockI2C_Reset();

        MPU6500_Data = {};
        MPU6500_ID = 0U;
    }
};

/* -----------------------------------------
   INITIALIZATION TESTS
   ----------------------------------------- */

TEST_F(MPU6500Test, InitializesSuccessfully)
{
    EXPECT_EQ(MPU6500_Init(), HAL_OK);
}

TEST_F(MPU6500Test, ReadsCorrectDeviceID)
{
    EXPECT_EQ(MPU6500_Init(), HAL_OK);

    EXPECT_EQ(MPU6500_ID, 0x70U);
}

TEST_F(MPU6500Test, RejectsIncorrectDeviceID)
{
    MockI2C_SetWHOAMI(0x68U);

    EXPECT_EQ(MPU6500_Init(), HAL_ERROR);
}

TEST_F(MPU6500Test, RejectsInvalidDeviceID)
{
    MockI2C_SetWHOAMI(0x00U);

    EXPECT_EQ(MPU6500_Init(), HAL_ERROR);
}

TEST_F(MPU6500Test, ReadsWHOAMIRegister)
{
    MPU6500_Init();

    EXPECT_EQ(MockI2C_GetLastRegister(), 0x1CU);
}

TEST_F(MPU6500Test, ConfiguresPowerManagement)
{
    EXPECT_EQ(MPU6500_Init(), HAL_OK);

    EXPECT_EQ(MockI2C_GetRegister(0x6BU), 0x01U);
}

TEST_F(MPU6500Test, ConfiguresSampleRate)
{
    EXPECT_EQ(MPU6500_Init(), HAL_OK);

    EXPECT_EQ(MockI2C_GetRegister(0x19U), 0x00U);
}

TEST_F(MPU6500Test, ConfiguresDigitalLowPassFilter)
{
    EXPECT_EQ(MPU6500_Init(), HAL_OK);

    EXPECT_EQ(MockI2C_GetRegister(0x1AU), 0x03U);
}

TEST_F(MPU6500Test, ConfiguresAccelerometerRange)
{
    EXPECT_EQ(MPU6500_Init(), HAL_OK);

    EXPECT_EQ(MockI2C_GetRegister(0x1CU), 0x00U);
}

TEST_F(MPU6500Test, InitializationUses100MillisecondDelay)
{
    MPU6500_Init();

    EXPECT_EQ(MockI2C_GetTotalDelay(), 100U);
}

/* -----------------------------------------
   INITIALIZATION ERROR TESTS
   ----------------------------------------- */

TEST_F(MPU6500Test, HandlesWHOAMIReadFailure)
{
    MockI2C_FailNextRead();

    EXPECT_EQ(MPU6500_Init(), HAL_ERROR);
}

TEST_F(MPU6500Test, HandlesPowerRegisterWriteFailure)
{
    MockI2C_FailWriteAt(1);

    EXPECT_EQ(MPU6500_Init(), HAL_ERROR);
}

TEST_F(MPU6500Test, HandlesSampleRateWriteFailure)
{
    MockI2C_FailWriteAt(2);

    EXPECT_EQ(MPU6500_Init(), HAL_ERROR);
}

TEST_F(MPU6500Test, HandlesConfigurationWriteFailure)
{
    MockI2C_FailWriteAt(3);

    EXPECT_EQ(MPU6500_Init(), HAL_ERROR);
}

TEST_F(MPU6500Test, HandlesAccelerometerConfigurationFailure)
{
    MockI2C_FailWriteAt(4);

    EXPECT_EQ(MPU6500_Init(), HAL_ERROR);
}

/* -----------------------------------------
   RAW SENSOR DATA TESTS
   ----------------------------------------- */

TEST_F(MPU6500Test, ReadsRawAccelerometerData)
{
    MockI2C_SetAccelRaw(1000, 2000, 3000);

    EXPECT_EQ(MPU6500_Read_Raw(), HAL_OK);

    EXPECT_EQ(MPU6500_Data.Accel_X_Raw, 1000);
    EXPECT_EQ(MPU6500_Data.Accel_Y_Raw, 2000);
    EXPECT_EQ(MPU6500_Data.Accel_Z_Raw, 3000);
}

TEST_F(MPU6500Test, ReadsNegativeAccelerometerValues)
{
    MockI2C_SetAccelRaw(-1000, -2000, -3000);

    EXPECT_EQ(MPU6500_Read_Raw(), HAL_OK);

    EXPECT_EQ(MPU6500_Data.Accel_X_Raw, -1000);
    EXPECT_EQ(MPU6500_Data.Accel_Y_Raw, -2000);
    EXPECT_EQ(MPU6500_Data.Accel_Z_Raw, -3000);
}

TEST_F(MPU6500Test, ReadsZeroAccelerometerValues)
{
    MockI2C_SetAccelRaw(0, 0, 0);

    EXPECT_EQ(MPU6500_Read_Raw(), HAL_OK);

    EXPECT_EQ(MPU6500_Data.Accel_X_Raw, 0);
    EXPECT_EQ(MPU6500_Data.Accel_Y_Raw, 0);
    EXPECT_EQ(MPU6500_Data.Accel_Z_Raw, 0);
}

TEST_F(MPU6500Test, HandlesMaximumRawValues)
{
    MockI2C_SetAccelRaw(32767, 32767, 32767);

    EXPECT_EQ(MPU6500_Read_Raw(), HAL_OK);

    EXPECT_EQ(MPU6500_Data.Accel_X_Raw, 32767);
}

TEST_F(MPU6500Test, HandlesMinimumRawValues)
{
    MockI2C_SetAccelRaw(-32768, -32768, -32768);

    EXPECT_EQ(MPU6500_Read_Raw(), HAL_OK);

    EXPECT_EQ(MPU6500_Data.Accel_X_Raw, -32768);
}

TEST_F(MPU6500Test, HandlesRawReadFailure)
{
    MockI2C_FailNextRead();

    EXPECT_EQ(MPU6500_Read_Raw(), HAL_ERROR);
}

/* -----------------------------------------
   ACCELEROMETER CONVERSION TESTS
   ----------------------------------------- */

TEST_F(MPU6500Test, ConvertsOneGCorrectly)
{
    MPU6500_Data.Accel_X_Raw = 16384;
    MPU6500_Data.Accel_Y_Raw = 0;
    MPU6500_Data.Accel_Z_Raw = 0;

    MPU6500_Convert();

    EXPECT_FLOAT_EQ(MPU6500_Data.Accel_X, 1.0f);
    EXPECT_FLOAT_EQ(MPU6500_Data.Accel_Y, 0.0f);
    EXPECT_FLOAT_EQ(MPU6500_Data.Accel_Z, 0.0f);
}

TEST_F(MPU6500Test, ConvertsNegativeOneGCorrectly)
{
    MPU6500_Data.Accel_X_Raw = -16384;

    MPU6500_Convert();

    EXPECT_FLOAT_EQ(MPU6500_Data.Accel_X, -1.0f);
}

TEST_F(MPU6500Test, ConvertsHalfGCorrectly)
{
    MPU6500_Data.Accel_X_Raw = 8192;

    MPU6500_Convert();

    EXPECT_FLOAT_EQ(MPU6500_Data.Accel_X, 0.5f);
}

TEST_F(MPU6500Test, ConvertsAllThreeAxes)
{
    MPU6500_Data.Accel_X_Raw = 16384;
    MPU6500_Data.Accel_Y_Raw = 8192;
    MPU6500_Data.Accel_Z_Raw = -16384;

    MPU6500_Convert();

    EXPECT_FLOAT_EQ(MPU6500_Data.Accel_X, 1.0f);
    EXPECT_FLOAT_EQ(MPU6500_Data.Accel_Y, 0.5f);
    EXPECT_FLOAT_EQ(MPU6500_Data.Accel_Z, -1.0f);
}

/* -----------------------------------------
   SLEEP MODE TESTS
   ----------------------------------------- */

TEST_F(MPU6500Test, EntersSleepMode)
{
    EXPECT_EQ(MPU6500_Sleep(), HAL_OK);

    EXPECT_EQ(MockI2C_GetRegister(0x6BU), 0x40U);
}

TEST_F(MPU6500Test, HandlesSleepWriteFailure)
{
    MockI2C_FailNextWrite();

    EXPECT_EQ(MPU6500_Sleep(), HAL_ERROR);
}

/* -----------------------------------------
   I2C CONFIGURATION TESTS
   ----------------------------------------- */

TEST_F(MPU6500Test, UsesCorrectI2CAddress)
{
    MPU6500_Init();

    EXPECT_EQ(MockI2C_GetLastAddress(), (0x68U << 1));
}

TEST_F(MPU6500Test, Uses100MillisecondI2CTimeout)
{
    MPU6500_Init();

    EXPECT_EQ(MockI2C_GetLastTimeout(), 100U);
}
