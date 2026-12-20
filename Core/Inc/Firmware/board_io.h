#ifndef BOARD_IO_H
#define BOARD_IO_H
#include <stdint.h>
void BoardIO_Init(void);
void BoardIO_Buzzer_Set(uint8_t on);
void BoardIO_Buzzer_StartRange(void);
void BoardIO_Buzzer_StartComplete(void);
void BoardIO_Buzzer_Service(void);
uint8_t BoardIO_Buzzer_IsActive(void);
void BoardIO_BLE_Set(uint8_t connected);
uint8_t BoardIO_PowerButton_IsPressed(void);
void BoardIO_ClearPowerButtonState(void);
uint8_t BoardIO_PowerButton_LongPressed(void);
void BoardIO_WakeInput_Init(void);
#endif
