#include "Software/ble_link.h"
#include "Firmware/board_io.h"

#include <string.h>

static uint8_t connected = 0U;

uint8_t BLE_Link_HandleCommand(const char *command)
{
    if (command == NULL)
    {
        return 0U;
    }

    if (strcmp(command, "BLE_CONNECTED") == 0)
    {
        connected = 1U;

        BoardIO_BLE_Set(1U);

        return 1U;
    }

    if (strcmp(command, "BLE_DISCONNECTED") == 0)
    {
        connected = 0U;

        BoardIO_BLE_Set(0U);

        return 1U;
    }

    return 0U;
}

uint8_t BLE_Link_IsConnected(void)
{
    return connected;
}
