#include "mock_board_io.h"

static uint8_t bleState = 0U;
static uint32_t bleSetCallCount = 0U;

void MockBoardIO_Reset(void)
{
    bleState = 0U;
    bleSetCallCount = 0U;
}

uint8_t MockBoardIO_GetBLEState(void)
{
    return bleState;
}

uint32_t MockBoardIO_GetBLECallCount(void)
{
    return bleSetCallCount;
}

/* Called by the mock HAL when the real firmware writes the BLE LED pin. */
void MockBoardIO_RecordBLEWrite(uint8_t state)
{
    bleState = state;
    bleSetCallCount++;
}
