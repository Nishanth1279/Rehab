#include <gtest/gtest.h>

extern "C"
{
#include "Firmware/power_manager.h"
#include "mock_power_hal.h"
}

/* Reset mock hardware before every test */
class PowerManagerTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        MockHAL_Reset();
    }
};

/* Test RTC initialization */
TEST_F(PowerManagerTest, RTCInitialization)
{
    HAL_StatusTypeDef status = PowerManager_RTC_Init();

    EXPECT_EQ(status, HAL_OK);

    EXPECT_NE(Mock_RCC.CSR & RCC_CSR_LSION, 0U);
    EXPECT_NE(Mock_RCC.BDCR & RCC_BDCR_RTCEN, 0U);

    EXPECT_EQ(
        Mock_RCC.BDCR & RCC_BDCR_RTCSEL,
        RCC_BDCR_RTCSEL_1
    );

    EXPECT_EQ(
        Mock_RTC.PRER,
        (127U << 16) | 249U
    );

    EXPECT_NE(Mock_EXTI.IMR & EXTI_RTC_LINE, 0U);
    EXPECT_NE(Mock_EXTI.RTSR & EXTI_RTC_LINE, 0U);

    EXPECT_EQ(Mock_PWRClockEnableCount, 1U);
    EXPECT_EQ(Mock_BackupAccessCount, 1U);

    EXPECT_EQ(Mock_NVICPriorityCount, 1U);
    EXPECT_EQ(Mock_NVICEnableCount, 1U);

    EXPECT_EQ(Mock_LastIRQ, RTC_WKUP_IRQn);
    EXPECT_EQ(Mock_LastPriority, 6U);
    EXPECT_EQ(Mock_LastSubPriority, 0U);
}

/* Test RTC wake timer configuration */
TEST_F(PowerManagerTest, StartWakeTimer)
{
    HAL_StatusTypeDef status = PowerManager_StartWakeTimer();

    EXPECT_EQ(status, HAL_OK);

    EXPECT_EQ(Mock_RTC.WUTR, 2047U);

    EXPECT_NE(Mock_RTC.CR & RTC_CR_WUTE, 0U);
    EXPECT_NE(Mock_RTC.CR & RTC_CR_WUTIE, 0U);

    EXPECT_EQ(
        Mock_RTC.CR & RTC_CR_WUCKSEL,
        0U
    );
}

/* Test stopping RTC wake timer */
TEST_F(PowerManagerTest, StopWakeTimer)
{
    Mock_RTC.CR = RTC_CR_WUTE | RTC_CR_WUTIE;

    PowerManager_StopWakeTimer();

    EXPECT_EQ(
        Mock_RTC.CR & (RTC_CR_WUTE | RTC_CR_WUTIE),
        0U
    );
}

/* Test entering STOP mode */
TEST_F(PowerManagerTest, EnterStopMode)
{
    PowerManager_EnterStopMode();

    EXPECT_EQ(Mock_StopCallCount, 1U);

    EXPECT_EQ(
        Mock_LastRegulator,
        PWR_LOWPOWERREGULATOR_ON
    );

    EXPECT_EQ(
        Mock_LastStopEntry,
        PWR_STOPENTRY_WFI
    );

    EXPECT_EQ(Mock_ClearFlagCount, 1U);
    EXPECT_EQ(Mock_LastClearedFlag, PWR_FLAG_WU);
}

/* Test entering STOP until button press */
TEST_F(PowerManagerTest, EnterStopUntilButtonPressed)
{
    MockBoardIO_SetButtonPressed(0U);
    Mock_ButtonPressAfterStop = 1U;

    PowerManager_EnterStopUntilButton();

    EXPECT_EQ(Mock_StopCallCount, 1U);
    EXPECT_EQ(Mock_ButtonPressed, 1U);
}
TEST_F(PowerManagerTest, RefreshesWatchdogWhenButtonNotPressedAfterWake)
{
    MockBoardIO_SetButtonPressed(0U);

    /* Press the button after the second STOP entry. */
    Mock_ButtonPressAfterStop = 2U;

    PowerManager_EnterStopUntilButton();

    EXPECT_EQ(Mock_StopCallCount, 2U);

    /* Watchdog must have been refreshed after the first wakeup. */
    EXPECT_EQ(Mock_IWDG.KR, 0xAAAAU);

    EXPECT_EQ(Mock_ButtonPressed, 1U);
}
