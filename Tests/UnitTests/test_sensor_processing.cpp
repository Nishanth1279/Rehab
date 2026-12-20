#include <gtest/gtest.h>
#include <cmath>
#include <cstring>

extern "C"
{
#include "Software/sensor_processing.h"
#include "Software/exercise_config.h"
#include "mock_dependencies.h"
}

class SensorProcessingTest : public ::testing::Test
{
protected:

    ExerciseConfig_t config{};

    void SetUp() override
    {
        MockMPU_Reset();
        MockHAL_Reset();
        MockUART_Reset();

        ExerciseConfig_LoadPreset("E1", &config);
    }
};

/* ---------------------------------------------------
   STABLE POSTURE TESTS
   --------------------------------------------------- */

TEST_F(SensorProcessingTest, AcceptsStablePosture)
{
    MockMPU_SetData(0.0f, 0.0f, 1.0f);

    EXPECT_EQ(
        SensorProcessing_CheckStablePosture(&config),
        1U
    );

    EXPECT_EQ(MockMPU_GetReadCount(), 20);
    EXPECT_EQ(MockMPU_GetConvertCount(), 20);
    EXPECT_EQ(MockHAL_GetDelayCount(), 20);
    EXPECT_EQ(MockHAL_GetTotalDelay(), 400U);
}

TEST_F(SensorProcessingTest, RejectsPostureWhenSensorReadFails)
{
    MockMPU_SetData(0.0f, 0.0f, 1.0f);
    MockMPU_SetReadFailureAt(5);

    EXPECT_EQ(
        SensorProcessing_CheckStablePosture(&config),
        0U
    );

    EXPECT_EQ(MockMPU_GetReadCount(), 5);
    EXPECT_EQ(MockMPU_GetConvertCount(), 4);
    EXPECT_EQ(MockHAL_GetDelayCount(), 4);
}

TEST_F(SensorProcessingTest, RejectsUnstablePosture)
{
    MockMPU_SetData(0.0f, 0.0f, 0.2f);

    EXPECT_EQ(
        SensorProcessing_CheckStablePosture(&config),
        0U
    );

    EXPECT_EQ(MockMPU_GetReadCount(), 1);
    EXPECT_EQ(MockMPU_GetConvertCount(), 1);
    EXPECT_EQ(MockHAL_GetDelayCount(), 0);
}

TEST_F(SensorProcessingTest, RejectsNullConfiguration)
{
    MockMPU_SetData(0.0f, 0.0f, 1.0f);

    EXPECT_EQ(
        SensorProcessing_CheckStablePosture(nullptr),
        0U
    );

    EXPECT_EQ(MockMPU_GetReadCount(), 1);
}

/* ---------------------------------------------------
   CALIBRATION TESTS
   --------------------------------------------------- */

TEST_F(SensorProcessingTest, CalibrationCompletesSuccessfully)
{
    MockMPU_SetData(0.0f, 0.0f, 1.0f);

    EXPECT_EQ(SensorProcessing_Calibrate(), 1U);

    EXPECT_EQ(MockMPU_GetReadCount(), 200);
    EXPECT_EQ(MockMPU_GetConvertCount(), 200);

    EXPECT_EQ(MockHAL_GetDelayCount(), 200);
    EXPECT_EQ(MockHAL_GetTotalDelay(), 2000U);

    EXPECT_EQ(MockUART_GetMessageCount(), 10);
}

TEST_F(SensorProcessingTest, CalibrationReportsProgress)
{
    MockMPU_SetData(0.0f, 0.0f, 1.0f);

    ASSERT_EQ(SensorProcessing_Calibrate(), 1U);

    EXPECT_STREQ(
        MockUART_GetMessage(0),
        "CALIBRATION,PROGRESS,0"
    );

    EXPECT_STREQ(
        MockUART_GetMessage(1),
        "CALIBRATION,PROGRESS,10"
    );

    EXPECT_STREQ(
        MockUART_GetMessage(9),
        "CALIBRATION,PROGRESS,90"
    );
}

TEST_F(SensorProcessingTest, CalibrationFailsWhenSensorReadFails)
{
    MockMPU_SetData(0.0f, 0.0f, 1.0f);
    MockMPU_SetReadFailureAt(10);

    EXPECT_EQ(SensorProcessing_Calibrate(), 0U);

    EXPECT_EQ(MockMPU_GetReadCount(), 10);
    EXPECT_EQ(MockMPU_GetConvertCount(), 9);
    EXPECT_EQ(MockHAL_GetDelayCount(), 9);
}

/* ---------------------------------------------------
   RELATIVE ANGLE TESTS
   --------------------------------------------------- */

TEST_F(SensorProcessingTest, IdenticalOrientationReturnsZeroDegrees)
{
    MockMPU_SetData(0.0f, 0.0f, 1.0f);

    ASSERT_EQ(SensorProcessing_Calibrate(), 1U);

    MockMPU_SetData(0.0f, 0.0f, 1.0f);

    EXPECT_NEAR(
        SensorProcessing_GetRelativeAngle(),
        0.0f,
        0.01f
    );
}

TEST_F(SensorProcessingTest, PerpendicularOrientationReturnsNinetyDegrees)
{
    MockMPU_SetData(0.0f, 0.0f, 1.0f);

    ASSERT_EQ(SensorProcessing_Calibrate(), 1U);

    MockMPU_SetData(1.0f, 0.0f, 0.0f);

    EXPECT_NEAR(
        SensorProcessing_GetRelativeAngle(),
        90.0f,
        0.01f
    );
}

TEST_F(SensorProcessingTest, OppositeOrientationReturnsOneEightyDegrees)
{
    MockMPU_SetData(0.0f, 0.0f, 1.0f);

    ASSERT_EQ(SensorProcessing_Calibrate(), 1U);

    MockMPU_SetData(0.0f, 0.0f, -1.0f);

    EXPECT_NEAR(
        SensorProcessing_GetRelativeAngle(),
        180.0f,
        0.01f
    );
}

TEST_F(SensorProcessingTest, ReturnsMinusOneWhenSensorReadFails)
{
    MockMPU_SetData(0.0f, 0.0f, 1.0f);

    ASSERT_EQ(SensorProcessing_Calibrate(), 1U);

    MockMPU_Reset();
    MockMPU_SetReadFailureAt(1);

    EXPECT_FLOAT_EQ(
        SensorProcessing_GetRelativeAngle(),
        -1.0f
    );
}

TEST_F(SensorProcessingTest, ReturnsMinusOneForZeroReferenceMagnitude)
{
    MockMPU_SetData(0.0f, 0.0f, 0.0f);

    ASSERT_EQ(SensorProcessing_Calibrate(), 1U);

    MockMPU_SetData(0.0f, 0.0f, 1.0f);

    EXPECT_FLOAT_EQ(
        SensorProcessing_GetRelativeAngle(),
        -1.0f
    );
}

TEST_F(SensorProcessingTest, ReturnsMinusOneForZeroCurrentMagnitude)
{
    MockMPU_SetData(0.0f, 0.0f, 1.0f);

    ASSERT_EQ(SensorProcessing_Calibrate(), 1U);

    MockMPU_SetData(0.0f, 0.0f, 0.0f);

    EXPECT_FLOAT_EQ(
        SensorProcessing_GetRelativeAngle(),
        -1.0f
    );
}
