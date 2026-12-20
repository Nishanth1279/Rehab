#include <gtest/gtest.h>
#include <cstring>

extern "C" {
#include "Software/exercise_config.h"
}

class ExerciseConfigTest : public ::testing::Test
{
protected:
    ExerciseConfig_t config{};

    void SetUp() override
    {
        std::memset(&config, 0, sizeof(config));
    }
};

// 1. Load E1 preset
TEST_F(ExerciseConfigTest, LoadsE1Preset)
{
    EXPECT_EQ(ExerciseConfig_LoadPreset("E1", &config), 1);

    EXPECT_STREQ(config.id, "E1");
    EXPECT_STREQ(config.name, "TABLE ARM");
    EXPECT_EQ(config.initialAxis, AXIS_Z);
    EXPECT_FLOAT_EQ(config.targetMinDeg, 60.0f);
    EXPECT_FLOAT_EQ(config.targetMaxDeg, 100.0f);
    EXPECT_EQ(config.defaultRepetitions, 10);
}

// 2. Load E2 preset
TEST_F(ExerciseConfigTest, LoadsE2Preset)
{
    EXPECT_EQ(ExerciseConfig_LoadPreset("E2", &config), 1);

    EXPECT_STREQ(config.id, "E2");
    EXPECT_STREQ(config.name, "FREE ARM");
    EXPECT_EQ(config.initialAxis, AXIS_Y);
    EXPECT_FLOAT_EQ(config.targetMinDeg, 60.0f);
    EXPECT_FLOAT_EQ(config.targetMaxDeg, 150.0f);
}

// 3. Invalid exercise ID
TEST_F(ExerciseConfigTest, RejectsInvalidPreset)
{
    EXPECT_EQ(ExerciseConfig_LoadPreset("E3", &config), 0);
}

// 4. Null exercise ID
TEST_F(ExerciseConfigTest, RejectsNullID)
{
    EXPECT_EQ(ExerciseConfig_LoadPreset(nullptr, &config), 0);
}

// 5. Null configuration pointer
TEST_F(ExerciseConfigTest, RejectsNullConfiguration)
{
    EXPECT_EQ(ExerciseConfig_LoadPreset("E1", nullptr), 0);
}

// 6. E1 posture validation
TEST_F(ExerciseConfigTest, AcceptsValidE1Posture)
{
    ExerciseConfig_LoadPreset("E1", &config);

    EXPECT_EQ(
        ExerciseConfig_ValidatePosture(&config, 0.1f, 0.2f, 1.0f),
        1
    );
}

// 7. E2 posture validation
TEST_F(ExerciseConfigTest, AcceptsValidE2Posture)
{
    ExerciseConfig_LoadPreset("E2", &config);

    EXPECT_EQ(
        ExerciseConfig_ValidatePosture(&config, 0.1f, 1.0f, 0.2f),
        1
    );
}

// 8. Rejects insufficient dominant axis
TEST_F(ExerciseConfigTest, RejectsLowDominantAxis)
{
    ExerciseConfig_LoadPreset("E1", &config);

    EXPECT_EQ(
        ExerciseConfig_ValidatePosture(&config, 0.1f, 0.1f, 0.4f),
        0
    );
}

// 9. Rejects excessive dominant axis
TEST_F(ExerciseConfigTest, RejectsHighDominantAxis)
{
    ExerciseConfig_LoadPreset("E1", &config);

    EXPECT_EQ(
        ExerciseConfig_ValidatePosture(&config, 0.1f, 0.1f, 1.5f),
        0
    );
}

// 10. Rejects excessive movement in other axes
TEST_F(ExerciseConfigTest, RejectsExcessiveOtherAxisMovement)
{
    ExerciseConfig_LoadPreset("E1", &config);

    EXPECT_EQ(
        ExerciseConfig_ValidatePosture(&config, 0.6f, 0.1f, 1.0f),
        0
    );
}

// 11. Accepts negative accelerometer values by magnitude
TEST_F(ExerciseConfigTest, HandlesNegativeAccelerometerValues)
{
    ExerciseConfig_LoadPreset("E1", &config);

    EXPECT_EQ(
        ExerciseConfig_ValidatePosture(&config, -0.1f, -0.2f, -1.0f),
        1
    );
}

// 12. Null posture configuration
TEST(ExerciseConfigNullTest, RejectsNullPostureConfiguration)
{
    EXPECT_EQ(
        ExerciseConfig_ValidatePosture(nullptr, 0.0f, 0.0f, 1.0f),
        0
    );
}

// 13. Axis X name
TEST(ExerciseAxisTest, ReturnsXAxisName)
{
    EXPECT_STREQ(ExerciseConfig_AxisName(AXIS_X), "X");
}

// 14. Axis Y name
TEST(ExerciseAxisTest, ReturnsYAxisName)
{
    EXPECT_STREQ(ExerciseConfig_AxisName(AXIS_Y), "Y");
}

// 15. Axis Z name
TEST(ExerciseAxisTest, ReturnsZAxisName)
{
    EXPECT_STREQ(ExerciseConfig_AxisName(AXIS_Z), "Z");
}

// 16. Invalid axis defaults to Z
TEST(ExerciseAxisTest, InvalidAxisReturnsZ)
{
    EXPECT_STREQ(
        ExerciseConfig_AxisName(static_cast<ExerciseAxis_t>(99)),
        "Z"
    );
}
