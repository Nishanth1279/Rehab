#include <gtest/gtest.h>

extern "C"
{
#include "Software/ble_link.h"
#include "mock_board_io.h"
}

class BLELinkTest : public ::testing::Test
{
protected:

    void SetUp() override
    {
        MockBoardIO_Reset();

        BLE_Link_HandleCommand("BLE_DISCONNECTED");
        MockBoardIO_Reset();
    }
};

// --------------------------------------------------
// CONNECTION TESTS
// --------------------------------------------------

TEST_F(BLELinkTest, InitiallyDisconnected)
{
    EXPECT_EQ(BLE_Link_IsConnected(), 0U);
}

TEST_F(BLELinkTest, ConnectsSuccessfully)
{
    EXPECT_EQ(
        BLE_Link_HandleCommand("BLE_CONNECTED"),
        1U
    );

    EXPECT_EQ(BLE_Link_IsConnected(), 1U);

    EXPECT_EQ(MockBoardIO_GetBLEState(), 1U);
}

TEST_F(BLELinkTest, DisconnectsSuccessfully)
{
    BLE_Link_HandleCommand("BLE_CONNECTED");

    EXPECT_EQ(
        BLE_Link_HandleCommand("BLE_DISCONNECTED"),
        1U
    );

    EXPECT_EQ(BLE_Link_IsConnected(), 0U);

    EXPECT_EQ(MockBoardIO_GetBLEState(), 0U);
}

// --------------------------------------------------
// INVALID COMMAND TESTS
// --------------------------------------------------

TEST_F(BLELinkTest, RejectsInvalidCommand)
{
    EXPECT_EQ(
        BLE_Link_HandleCommand("INVALID_COMMAND"),
        0U
    );

    EXPECT_EQ(BLE_Link_IsConnected(), 0U);
}

TEST_F(BLELinkTest, RejectsNullCommand)
{
    EXPECT_EQ(
        BLE_Link_HandleCommand(nullptr),
        0U
    );

    EXPECT_EQ(BLE_Link_IsConnected(), 0U);
}

// --------------------------------------------------
// STATE TRANSITION TESTS
// --------------------------------------------------

TEST_F(BLELinkTest, RepeatedConnectionMaintainsConnectedState)
{
    BLE_Link_HandleCommand("BLE_CONNECTED");
    BLE_Link_HandleCommand("BLE_CONNECTED");

    EXPECT_EQ(BLE_Link_IsConnected(), 1U);
    EXPECT_EQ(MockBoardIO_GetBLEState(), 1U);
}

TEST_F(BLELinkTest, RepeatedDisconnectionMaintainsDisconnectedState)
{
    BLE_Link_HandleCommand("BLE_CONNECTED");

    BLE_Link_HandleCommand("BLE_DISCONNECTED");
    BLE_Link_HandleCommand("BLE_DISCONNECTED");

    EXPECT_EQ(BLE_Link_IsConnected(), 0U);
    EXPECT_EQ(MockBoardIO_GetBLEState(), 0U);
}

TEST_F(BLELinkTest, InvalidCommandDoesNotChangeConnectionState)
{
    BLE_Link_HandleCommand("BLE_CONNECTED");

    EXPECT_EQ(
        BLE_Link_HandleCommand("UNKNOWN"),
        0U
    );

    EXPECT_EQ(BLE_Link_IsConnected(), 1U);
    EXPECT_EQ(MockBoardIO_GetBLEState(), 1U);
}

TEST_F(BLELinkTest, ConnectionUpdatesBoardOutput)
{
    BLE_Link_HandleCommand("BLE_CONNECTED");

    EXPECT_EQ(MockBoardIO_GetBLECallCount(), 1U);

    BLE_Link_HandleCommand("BLE_DISCONNECTED");

    EXPECT_EQ(MockBoardIO_GetBLECallCount(), 2U);
}
