#include "main.h"
#include "Firmware/watchdog.h"
/* IWDG is clocked by LSI and remains active in STOP mode. */
void Watchdog_Init(void)
{
    /* Ensure LSI is ready before starting the IWDG. */
    RCC->CSR |= RCC_CSR_LSION;
    while ((RCC->CSR & RCC_CSR_LSIRDY) == 0U) { }
    /* Freeze IWDG when the debugger halts the core. */
    DBGMCU->APB1FZ |= DBGMCU_APB1_FZ_DBG_IWDG_STOP;
    IWDG->KR = 0xCCCCU;
    IWDG->KR = 0x5555U;
    IWDG->PR = 6U;       /* Prescaler /128 */
    IWDG->RLR = 999U;    /* About 4 seconds at nominal 32 kHz LSI */
    while ((IWDG->SR & (IWDG_SR_PVU | IWDG_SR_RVU)) != 0U) { }
    IWDG->KR = 0xAAAAU;  /* First refresh */
}
void Watchdog_Refresh(void)
{
    IWDG->KR = 0xAAAAU;
}
