#ifndef MOCK_BOARD_IO_H
#define MOCK_BOARD_IO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void MockBoardIO_Reset(void);

uint8_t MockBoardIO_GetBLEState(void);

uint32_t MockBoardIO_GetBLECallCount(void);

void MockBoardIO_RecordBLEWrite(uint8_t state);

#ifdef __cplusplus
}
#endif

#endif
