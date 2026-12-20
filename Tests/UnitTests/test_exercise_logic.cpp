#include <gtest/gtest.h>

extern "C" {
#include "Software/exercise_logic.h"
#include "Software/exercise_config.h"
}

// Common test configuration
class ExerciseLogicTest : public ::testing::Test
{
protected:
    ExerciseConfig_t config{};

    void SetUp() override
    {
        config.targetMinDeg = 60.0f;
        config.targetMaxDeg = 100.0f;
        config.movementStartDeg = 20.0f;
        config.returnDeg = 10.0f;

        ExerciseLogic_Init(&config, 10);
    }

    RepEvent_t CompleteMovement(float peakAngle)
    {
        ExerciseLogic_Update(20.0f);
        ExerciseLogic_Update(peakAngle);

        return ExerciseLogic_Update(10.0f);
    }
};

// 1. Initialization
TEST_F(ExerciseLogicTest, InitializesCountersToZero)
{
    EXPECT_EQ(ExerciseLogic_GetCount(), 0);
    EXPECT_EQ(ExerciseLogic_GetUnderCount(), 0);
    EXPECT_EQ(ExerciseLogic_GetOverCount(), 0);
    EXPECT_FLOAT_EQ(ExerciseLogic_GetMaxAngle(), 0.0f);
    EXPECT_FLOAT_EQ(ExerciseLogic_GetLastPeakAngle(), 0.0f);
}

// 2. Valid repetition target
TEST_F(ExerciseLogicTest, AcceptsValidTarget)
{
    ExerciseLogic_Init(&config, 15);

    EXPECT_EQ(ExerciseLogic_GetTarget(), 15);
}

// 3. Invalid repetition target defaults to 10
TEST_F(ExerciseLogicTest, InvalidTargetDefaultsToTen)
{
    ExerciseLogic_Init(&config, 0);

    EXPECT_EQ(ExerciseLogic_GetTarget(), 10);

    ExerciseLogic_Init(&config, 100);

    EXPECT_EQ(ExerciseLogic_GetTarget(), 10);
}

// 4. Good repetition detection
TEST_F(ExerciseLogicTest, DetectsGoodRepetition)
{
    RepEvent_t event = CompleteMovement(80.0f);

    EXPECT_EQ(event, REP_EVENT_TARGET);
    EXPECT_EQ(ExerciseLogic_GetCount(), 1);
    EXPECT_EQ(ExerciseLogic_GetUnderCount(), 0);
    EXPECT_EQ(ExerciseLogic_GetOverCount(), 0);
}

// 5. Under-target repetition detection
TEST_F(ExerciseLogicTest, DetectsUnderTargetRepetition)
{
    RepEvent_t event = CompleteMovement(45.0f);

    EXPECT_EQ(event, REP_EVENT_UNDER);
    EXPECT_EQ(ExerciseLogic_GetUnderCount(), 1);
    EXPECT_EQ(ExerciseLogic_GetCount(), 0);
}

// 6. Over-target repetition detection
TEST_F(ExerciseLogicTest, DetectsOverTargetRepetition)
{
    RepEvent_t event = CompleteMovement(120.0f);

    EXPECT_EQ(event, REP_EVENT_OVER);
    EXPECT_EQ(ExerciseLogic_GetOverCount(), 1);
    EXPECT_EQ(ExerciseLogic_GetCount(), 0);
}

// 7. Maximum angle tracking
TEST_F(ExerciseLogicTest, TracksMaximumAngleDuringMovement)
{
    ExerciseLogic_Update(20.0f);
    ExerciseLogic_Update(45.0f);
    ExerciseLogic_Update(75.0f);
    ExerciseLogic_Update(65.0f);

    EXPECT_FLOAT_EQ(ExerciseLogic_GetMaxAngle(), 75.0f);
}

// 8. Last peak angle tracking
TEST_F(ExerciseLogicTest, StoresLastPeakAngle)
{
    CompleteMovement(85.0f);

    EXPECT_FLOAT_EQ(ExerciseLogic_GetLastPeakAngle(), 85.0f);
    EXPECT_FLOAT_EQ(ExerciseLogic_GetMaxAngle(), 0.0f);
}

// 9. Negative angle handling
TEST_F(ExerciseLogicTest, IgnoresNegativeAngle)
{
    RepEvent_t event = ExerciseLogic_Update(-10.0f);

    EXPECT_EQ(event, REP_EVENT_NONE);
    EXPECT_EQ(ExerciseLogic_GetCount(), 0);
    EXPECT_EQ(ExerciseLogic_GetUnderCount(), 0);
    EXPECT_EQ(ExerciseLogic_GetOverCount(), 0);
}

// 10. Null configuration handling
TEST(ExerciseLogicNullTest, IgnoresMovementWithoutConfiguration)
{
    ExerciseLogic_Init(nullptr, 10);

    EXPECT_EQ(ExerciseLogic_Update(80.0f), REP_EVENT_NONE);
    EXPECT_EQ(ExerciseLogic_GetCount(), 0);
}

// 11. Exercise completion
TEST_F(ExerciseLogicTest, CompletesWhenTargetRepetitionsReached)
{
    ExerciseLogic_Init(&config, 2);

    EXPECT_EQ(ExerciseLogic_IsComplete(), 0);

    CompleteMovement(80.0f);

    EXPECT_EQ(ExerciseLogic_GetCount(), 1);
    EXPECT_EQ(ExerciseLogic_IsComplete(), 0);

    CompleteMovement(80.0f);

    EXPECT_EQ(ExerciseLogic_GetCount(), 2);
    EXPECT_EQ(ExerciseLogic_IsComplete(), 1);
}

// 12. Under and over repetitions do not count as good repetitions
TEST_F(ExerciseLogicTest, InvalidRepetitionsDoNotIncreaseGoodCount)
{
    CompleteMovement(40.0f);
    CompleteMovement(120.0f);

    EXPECT_EQ(ExerciseLogic_GetCount(), 0);
    EXPECT_EQ(ExerciseLogic_GetUnderCount(), 1);
    EXPECT_EQ(ExerciseLogic_GetOverCount(), 1);
}

// 13. Good repetition counter limit
TEST_F(ExerciseLogicTest, GoodRepetitionCounterDoesNotExceed99)
{
    ExerciseLogic_Init(&config, 99);

    for (int i = 0; i < 100; i++)
    {
        CompleteMovement(80.0f);
    }

    EXPECT_EQ(ExerciseLogic_GetCount(), 99);
    EXPECT_EQ(ExerciseLogic_IsComplete(), 1);
}

// 14. Movement must reach start angle
TEST_F(ExerciseLogicTest, DoesNotCountMovementBelowStartAngle)
{
    ExerciseLogic_Update(15.0f);
    ExerciseLogic_Update(10.0f);

    EXPECT_EQ(ExerciseLogic_GetCount(), 0);
    EXPECT_EQ(ExerciseLogic_GetUnderCount(), 0);
    EXPECT_EQ(ExerciseLogic_GetOverCount(), 0);
}

// 15. Target boundary validation
TEST_F(ExerciseLogicTest, AcceptsExactTargetMinimum)
{
    EXPECT_EQ(CompleteMovement(60.0f), REP_EVENT_TARGET);
    EXPECT_EQ(ExerciseLogic_GetCount(), 1);
}

// 16. Maximum target boundary validation
TEST_F(ExerciseLogicTest, AcceptsExactTargetMaximum)
{
    EXPECT_EQ(CompleteMovement(100.0f), REP_EVENT_TARGET);
    EXPECT_EQ(ExerciseLogic_GetCount(), 1);
}
