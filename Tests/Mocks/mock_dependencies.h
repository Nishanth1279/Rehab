#ifndef MOCK_DEPENDENCIES_H
#define MOCK_DEPENDENCIES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void MockMPU_Reset(void);

void MockMPU_SetData(float x, float y, float z);

void MockMPU_SetReadFailureAt(int sample);

int MockMPU_GetReadCount(void);

int MockMPU_GetConvertCount(void);

void MockHAL_Reset(void);

int MockHAL_GetDelayCount(void);

uint32_t MockHAL_GetTotalDelay(void);

void MockUART_Reset(void);

int MockUART_GetMessageCount(void);

const char *MockUART_GetMessage(int index);

#ifdef __cplusplus
}
#endif

#endif
