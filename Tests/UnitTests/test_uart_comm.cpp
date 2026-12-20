#include <gtest/gtest.h>

extern "C"
{
    #include "Firmware/uart_comm.h"
    #include "uart.h"
    #include "mock_uart_hal.h"
}

#include <cstring>
#include <string>

class UARTCommTest : public ::testing::Test
{
protected:

    void SetUp() override
    {
        MockUART_Reset();
        UARTComm_Init();
    }

    void Inject(const char *text)
    {
        MockUART_InjectString(text);
    }

    std::string ReadMessage()
    {
        char buffer[160];

        int result = UARTComm_ReadLine(buffer, sizeof(buffer));

        if (result == 1)
            return std::string(buffer);

        return "";
    }
};

/* -------------------------------------------------
   INITIALIZATION TESTS
   ------------------------------------------------- */

TEST_F(UARTCommTest, InitializationStartsReceiveInterrupt)
{
    EXPECT_TRUE(MockUART_IsReceiveInterruptActive());
}

TEST_F(UARTCommTest, InitializationCallsReceiveInterruptOnce)
{
    EXPECT_EQ(MockUART_GetReceiveCallCount(), 1);
}

/* -------------------------------------------------
   TRANSMISSION TESTS
   ------------------------------------------------- */

TEST_F(UARTCommTest, SendsMessage)
{
    UARTComm_SendLine("HELLO");

    EXPECT_EQ(MockUART_GetMessageCount(), 1);
    EXPECT_STREQ(MockUART_GetMessage(0), "HELLO");
}

TEST_F(UARTCommTest, AppendsNewLine)
{
    UARTComm_SendLine("TEST");

    EXPECT_EQ(MockUART_GetTransmitCallCount(), 2);
}

TEST_F(UARTCommTest, UsesCorrectTimeout)
{
    UARTComm_SendLine("TEST");

    EXPECT_EQ(MockUART_GetLastTimeout(), 200U);
}

TEST_F(UARTCommTest, NullMessageIsIgnored)
{
    UARTComm_SendLine(NULL);

    EXPECT_EQ(MockUART_GetTransmitCallCount(), 0);
}

TEST_F(UARTCommTest, SendsMultipleMessages)
{
    UARTComm_SendLine("FIRST");
    UARTComm_SendLine("SECOND");

    EXPECT_EQ(MockUART_GetMessageCount(), 2);

    EXPECT_STREQ(MockUART_GetMessage(0), "FIRST");
    EXPECT_STREQ(MockUART_GetMessage(1), "SECOND");
}

/* -------------------------------------------------
   RECEPTION TESTS
   ------------------------------------------------- */

TEST_F(UARTCommTest, ReceivesCompleteMessage)
{
    Inject("HELLO\n");

    EXPECT_EQ(ReadMessage(), "HELLO");
}

TEST_F(UARTCommTest, IgnoresCarriageReturn)
{
    Inject("HELLO\r\n");

    EXPECT_EQ(ReadMessage(), "HELLO");
}

TEST_F(UARTCommTest, ReceivesMultipleMessages)
{
    Inject("FIRST\nSECOND\nTHIRD\n");

    EXPECT_EQ(ReadMessage(), "FIRST");
    EXPECT_EQ(ReadMessage(), "SECOND");
    EXPECT_EQ(ReadMessage(), "THIRD");
}

TEST_F(UARTCommTest, EmptyLineIsIgnored)
{
    Inject("\n");

    char buffer[160];

    EXPECT_EQ(UARTComm_ReadLine(buffer, sizeof(buffer)), 0);
}

TEST_F(UARTCommTest, IncompleteMessageIsNotAvailable)
{
    Inject("HELLO");

    char buffer[160];

    EXPECT_EQ(UARTComm_ReadLine(buffer, sizeof(buffer)), 0);
}

TEST_F(UARTCommTest, MessageIsNullTerminated)
{
    Inject("HELLO\n");

    char buffer[160];

    EXPECT_EQ(UARTComm_ReadLine(buffer, sizeof(buffer)), 1);
    EXPECT_EQ(buffer[5], '\0');
}

/* -------------------------------------------------
   DESTINATION VALIDATION
   ------------------------------------------------- */

TEST_F(UARTCommTest, NullDestinationIsRejected)
{
    EXPECT_EQ(UARTComm_ReadLine(NULL, 10U), 0);
}

TEST_F(UARTCommTest, ZeroDestinationSizeIsRejected)
{
    char buffer[10];

    EXPECT_EQ(UARTComm_ReadLine(buffer, 0U), 0);
}

TEST_F(UARTCommTest, SmallDestinationIsSafelyTruncated)
{
    Inject("HELLO WORLD\n");

    char buffer[5];

    EXPECT_EQ(UARTComm_ReadLine(buffer, sizeof(buffer)), 1);

    EXPECT_STREQ(buffer, "HELL");
}

/* -------------------------------------------------
   BUFFER LIMIT TESTS
   ------------------------------------------------- */

TEST_F(UARTCommTest, MaximumValidMessageIsAccepted)
{
    std::string message(159U, 'A');

    Inject(message.c_str());
    Inject("\n");

    char buffer[160];

    EXPECT_EQ(UARTComm_ReadLine(buffer, sizeof(buffer)), 1);
    EXPECT_EQ(strlen(buffer), 159U);
}

TEST_F(UARTCommTest, OversizedMessageIsDiscarded)
{
    std::string message(160U, 'A');

    Inject(message.c_str());
    Inject("\n");

    char buffer[160];

    EXPECT_EQ(UARTComm_ReadLine(buffer, sizeof(buffer)), 0);
}

TEST_F(UARTCommTest, ValidMessageAfterOverflowIsAccepted)
{
    std::string oversized(160U, 'A');

    Inject(oversized.c_str());
    Inject("\n");
    Inject("RECOVERED\n");

    char buffer[160];

    EXPECT_EQ(UARTComm_ReadLine(buffer, sizeof(buffer)), 1);
    EXPECT_STREQ(buffer, "RECOVERED");
}

/* -------------------------------------------------
   QUEUE TESTS
   ------------------------------------------------- */

TEST_F(UARTCommTest, QueuePreservesMessageOrder)
{
    Inject("ONE\nTWO\nTHREE\n");

    EXPECT_EQ(ReadMessage(), "ONE");
    EXPECT_EQ(ReadMessage(), "TWO");
    EXPECT_EQ(ReadMessage(), "THREE");
}

TEST_F(UARTCommTest, EmptyQueueReturnsZero)
{
    char buffer[160];

    EXPECT_EQ(UARTComm_ReadLine(buffer, sizeof(buffer)), 0);
}

TEST_F(UARTCommTest, QueueOverflowReturnsMinusOne)
{
    /*
     * Queue depth is 8.
     * One slot is reserved to distinguish full from empty.
     * Therefore, capacity is 7 messages.
     */

    Inject(
        "1\n"
        "2\n"
        "3\n"
        "4\n"
        "5\n"
        "6\n"
        "7\n"
        "8\n"
    );

    char buffer[160];

    EXPECT_EQ(UARTComm_ReadLine(buffer, sizeof(buffer)), -1);
}

TEST_F(UARTCommTest, QueueOverflowIsReportedOnlyOnce)
{
    Inject(
        "1\n2\n3\n4\n5\n6\n7\n8\n"
    );

    char buffer[160];

    EXPECT_EQ(UARTComm_ReadLine(buffer, sizeof(buffer)), -1);

    EXPECT_EQ(UARTComm_ReadLine(buffer, sizeof(buffer)), 1);
    EXPECT_STREQ(buffer, "1");
}

/* -------------------------------------------------
   INTERRUPT REARM TESTS
   ------------------------------------------------- */

TEST_F(UARTCommTest, ReceiveInterruptIsRearmedAfterByte)
{
    MockUART_InjectByte('A');

    EXPECT_TRUE(MockUART_IsReceiveInterruptActive());
}

TEST_F(UARTCommTest, ReceiveInterruptIsRearmedAfterNewline)
{
    Inject("HELLO\n");

    EXPECT_TRUE(MockUART_IsReceiveInterruptActive());
}

TEST_F(UARTCommTest, IgnoresOtherUARTInterrupts)
{
    UART_HandleTypeDef otherUART = {5U};

    HAL_UART_RxCpltCallback(&otherUART);

    EXPECT_TRUE(MockUART_IsReceiveInterruptActive());
}
