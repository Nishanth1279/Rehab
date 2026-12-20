#ifndef BLE_LINK_H
#define BLE_LINK_H
#include <stdint.h>
uint8_t BLE_Link_HandleCommand(const char *command);
uint8_t BLE_Link_IsConnected(void);
#endif
