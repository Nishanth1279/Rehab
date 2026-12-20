#include <gtest/gtest.h>

extern "C"
{
#include "Firmware/watchdog.h"
#include "mock_power_hal.h"
}

class WatchdogTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        MockHAL_Reset();
    }
};

/* Test watchdog initialization */
TEST_F(WatchdogTest, InitializesWatchdog)
{
    Watchdog_Init();

    EXPECT_NE(Mock_RCC.CSR & RCC_CSR_LSION, 0U);

    EXPECT_EQ(Mock_IWDG.PR, 6U);
    EXPECT_EQ(Mock_IWDG.RLR, 999U);

    EXPECT_NE(
        Mock_DBGMCU.APB1FZ &
        DBGMCU_APB1_FZ_DBG_IWDG_STOP,
        0U
    );

    EXPECT_EQ(Mock_IWDG.KR, 0xAAAAU);
}

/* Test watchdog refresh */
TEST_F(WatchdogTest, RefreshesWatchdog)
{
    Watchdog_Refresh();

    EXPECT_EQ(Mock_IWDG.KR, 0xAAAAU);
}
