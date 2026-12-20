#include <gtest/gtest.h>

extern "C"
{
#include "Firmware/board_io.h"
#include "mock_board_io_control.h"
#include "mock_dependencies.h"
#include "mock_board_io.h"
}

/* -------------------------------------------------
   Test fixture
   ------------------------------------------------- */

class BoardIOTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        MockHAL_Reset();

        BoardIO_Init();

        BoardIO_ClearPowerButtonState();

        BoardIO_Buzzer_Set(0U);
    }
};

/* -------------------------------------------------
   Initialization tests
   ------------------------------------------------- */

TEST_F(BoardIOTest, InitializesBLELEDAsOutput)
{
    EXPECT_EQ(
        MockHAL_GetPinMode(GPIOA, GPIO_PIN_5),
        GPIO_MODE_OUTPUT_PP
    );
}

TEST_F(BoardIOTest, InitializesBuzzerAsOutput)
{
    EXPECT_EQ(
        MockHAL_GetPinMode(GPIOA, GPIO_PIN_8),
        GPIO_MODE_OUTPUT_PP
    );
}

TEST_F(BoardIOTest, InitializesPowerButtonAsRisingFallingInterrupt)
{
    EXPECT_EQ(
        MockHAL_GetPinMode(GPIOC, GPIO_PIN_13),
        GPIO_MODE_IT_RISING_FALLING
    );
}

TEST_F(BoardIOTest, ConfiguresPowerButtonWithPullDown)
{
    EXPECT_EQ(
        MockHAL_GetPinPull(GPIOC, GPIO_PIN_13),
        GPIO_PULLDOWN
    );
}

TEST_F(BoardIOTest, InitializesWakeInputAsRisingInterrupt)
{
    EXPECT_EQ(
        MockHAL_GetPinMode(GPIOC, GPIO_PIN_10),
        GPIO_MODE_IT_RISING
    );
}

TEST_F(BoardIOTest, ConfiguresWakeInputWithPullDown)
{
    EXPECT_EQ(
        MockHAL_GetPinPull(GPIOC, GPIO_PIN_10),
        GPIO_PULLDOWN
    );
}

TEST_F(BoardIOTest, EnablesEXTIInterrupt)
{
    EXPECT_EQ(MockHAL_IsIRQEnabled(), 1U);
    EXPECT_EQ(MockHAL_GetNVICPriority(), 5U);
}

/* -------------------------------------------------
   BLE LED tests
   ------------------------------------------------- */

TEST_F(BoardIOTest, TurnsBLELEDOn)
{
    BoardIO_BLE_Set(1U);

    EXPECT_EQ(
        MockHAL_GetOutput(GPIOA, GPIO_PIN_5),
        GPIO_PIN_SET
    );

    EXPECT_EQ(MockBoardIO_GetBLEState(), 1U);
}

TEST_F(BoardIOTest, TurnsBLELEDOff)
{
    BoardIO_BLE_Set(1U);
    BoardIO_BLE_Set(0U);

    EXPECT_EQ(
        MockHAL_GetOutput(GPIOA, GPIO_PIN_5),
        GPIO_PIN_RESET
    );

    EXPECT_EQ(MockBoardIO_GetBLEState(), 0U);
}

/* -------------------------------------------------
   Buzzer tests
   ------------------------------------------------- */

TEST_F(BoardIOTest, TurnsBuzzerOn)
{
    BoardIO_Buzzer_Set(1U);

    EXPECT_EQ(
        MockHAL_GetOutput(GPIOA, GPIO_PIN_8),
        GPIO_PIN_SET
    );
}

TEST_F(BoardIOTest, TurnsBuzzerOff)
{
    BoardIO_Buzzer_Set(1U);
    BoardIO_Buzzer_Set(0U);

    EXPECT_EQ(
        MockHAL_GetOutput(GPIOA, GPIO_PIN_8),
        GPIO_PIN_RESET
    );

    EXPECT_EQ(BoardIO_Buzzer_IsActive(), 0U);
}

TEST_F(BoardIOTest, StartsRangeFeedback)
{
    BoardIO_Buzzer_StartRange();

    EXPECT_EQ(BoardIO_Buzzer_IsActive(), 1U);

    EXPECT_EQ(
        MockHAL_GetOutput(GPIOA, GPIO_PIN_8),
        GPIO_PIN_SET
    );
}

TEST_F(BoardIOTest, StopsRangeFeedbackAfterOneSecond)
{
    BoardIO_Buzzer_StartRange();

    MockHAL_AdvanceTick(999U);
    BoardIO_Buzzer_Service();

    EXPECT_EQ(BoardIO_Buzzer_IsActive(), 1U);

    MockHAL_AdvanceTick(1U);
    BoardIO_Buzzer_Service();

    EXPECT_EQ(BoardIO_Buzzer_IsActive(), 0U);

    EXPECT_EQ(
        MockHAL_GetOutput(GPIOA, GPIO_PIN_8),
        GPIO_PIN_RESET
    );
}

TEST_F(BoardIOTest, StartsCompletionFeedback)
{
    BoardIO_Buzzer_StartComplete();

    EXPECT_EQ(BoardIO_Buzzer_IsActive(), 1U);

    EXPECT_EQ(
        MockHAL_GetOutput(GPIOA, GPIO_PIN_8),
        GPIO_PIN_SET
    );
}

TEST_F(BoardIOTest, CompletionFeedbackFollowsThreePhases)
{
    BoardIO_Buzzer_StartComplete();

    /* First 500 ms: buzzer turns OFF */
    MockHAL_AdvanceTick(500U);
    BoardIO_Buzzer_Service();

    EXPECT_EQ(
        MockHAL_GetOutput(GPIOA, GPIO_PIN_8),
        GPIO_PIN_RESET
    );

    EXPECT_EQ(BoardIO_Buzzer_IsActive(), 1U);

    /* Second 500 ms: buzzer turns ON */
    MockHAL_AdvanceTick(500U);
    BoardIO_Buzzer_Service();

    EXPECT_EQ(
        MockHAL_GetOutput(GPIOA, GPIO_PIN_8),
        GPIO_PIN_SET
    );

    /* Third 500 ms: buzzer turns OFF permanently */
    MockHAL_AdvanceTick(500U);
    BoardIO_Buzzer_Service();

    EXPECT_EQ(
        MockHAL_GetOutput(GPIOA, GPIO_PIN_8),
        GPIO_PIN_RESET
    );

    EXPECT_EQ(BoardIO_Buzzer_IsActive(), 0U);
}

TEST_F(BoardIOTest, BuzzerServiceDoesNothingWhenIdle)
{
    BoardIO_Buzzer_Service();

    EXPECT_EQ(BoardIO_Buzzer_IsActive(), 0U);
}

/* -------------------------------------------------
   Power button tests
   ------------------------------------------------- */

TEST_F(BoardIOTest, DetectsReleasedPowerButton)
{
    MockBoardIO_SetPowerButton(0U);

    EXPECT_EQ(BoardIO_PowerButton_IsPressed(), 0U);
}

TEST_F(BoardIOTest, DetectsPressedPowerButton)
{
    MockBoardIO_SetPowerButton(1U);

    EXPECT_EQ(BoardIO_PowerButton_IsPressed(), 1U);
}

TEST_F(BoardIOTest, DoesNotTriggerBeforeDebounce)
{
    MockBoardIO_SetPowerButton(1U);

    EXPECT_EQ(BoardIO_PowerButton_LongPressed(), 0U);

    MockHAL_AdvanceTick(49U);

    EXPECT_EQ(BoardIO_PowerButton_LongPressed(), 0U);
}

TEST_F(BoardIOTest, StartsLongPressTimerAfterDebounce)
{
    MockBoardIO_SetPowerButton(1U);

    BoardIO_PowerButton_LongPressed();

    MockHAL_AdvanceTick(49U);

    BoardIO_PowerButton_LongPressed();

    MockHAL_AdvanceTick(1U);

    EXPECT_EQ(BoardIO_PowerButton_LongPressed(), 0U);

    /* 2000 ms after debounce */
    MockHAL_AdvanceTick(1999U);

    EXPECT_EQ(BoardIO_PowerButton_LongPressed(), 0U);

    MockHAL_AdvanceTick(1U);

    EXPECT_EQ(BoardIO_PowerButton_LongPressed(), 1U);
}

TEST_F(BoardIOTest, LongPressTriggersOnlyOnce)
{
    MockBoardIO_SetPowerButton(1U);

    BoardIO_PowerButton_LongPressed();

    MockHAL_AdvanceTick(50U);

    BoardIO_PowerButton_LongPressed();

    MockHAL_AdvanceTick(2000U);

    EXPECT_EQ(BoardIO_PowerButton_LongPressed(), 1U);

    MockHAL_AdvanceTick(1000U);

    EXPECT_EQ(BoardIO_PowerButton_LongPressed(), 0U);
}

TEST_F(BoardIOTest, ReleasingButtonResetsLongPress)
{
    MockBoardIO_SetPowerButton(1U);

    BoardIO_PowerButton_LongPressed();

    MockHAL_AdvanceTick(50U);

    BoardIO_PowerButton_LongPressed();

    MockHAL_AdvanceTick(1000U);

    MockBoardIO_SetPowerButton(0U);

    BoardIO_PowerButton_LongPressed();

    MockHAL_AdvanceTick(50U);

    EXPECT_EQ(BoardIO_PowerButton_LongPressed(), 0U);
}

TEST_F(BoardIOTest, NewPressCanTriggerAnotherLongPress)
{
    /* First press */
    MockBoardIO_SetPowerButton(1U);
    BoardIO_PowerButton_LongPressed();

    MockHAL_AdvanceTick(50U);
    BoardIO_PowerButton_LongPressed();

    MockHAL_AdvanceTick(2000U);

    EXPECT_EQ(BoardIO_PowerButton_LongPressed(), 1U);

    /* Release */
    MockBoardIO_SetPowerButton(0U);
    BoardIO_PowerButton_LongPressed();

    MockHAL_AdvanceTick(50U);
    BoardIO_PowerButton_LongPressed();

    /* Second press */
    MockBoardIO_SetPowerButton(1U);
    BoardIO_PowerButton_LongPressed();

    MockHAL_AdvanceTick(50U);
    BoardIO_PowerButton_LongPressed();

    MockHAL_AdvanceTick(2000U);

    EXPECT_EQ(BoardIO_PowerButton_LongPressed(), 1U);
}

/* -------------------------------------------------
   Wake input and EXTI tests
   ------------------------------------------------- */

TEST_F(BoardIOTest, WakeInputInitializationClearsPC10Interrupt)
{
    BoardIO_WakeInput_Init();

    EXPECT_EQ(
        MockHAL_GetLastEXTICleared(),
        GPIO_PIN_10
    );
}

TEST_F(BoardIOTest, PowerButtonClearResetsButtonState)
{
    MockBoardIO_SetPowerButton(1U);

    BoardIO_PowerButton_LongPressed();

    BoardIO_ClearPowerButtonState();

    EXPECT_EQ(
        MockHAL_GetLastEXTICleared(),
        GPIO_PIN_13
    );

    EXPECT_EQ(BoardIO_PowerButton_LongPressed(), 0U);
}

TEST_F(BoardIOTest, ExtiCallbackClearsPowerButtonInterrupt)
{
    HAL_GPIO_EXTI_Callback(GPIO_PIN_13);

    EXPECT_EQ(
        MockHAL_GetLastEXTICleared(),
        GPIO_PIN_13
    );
}
