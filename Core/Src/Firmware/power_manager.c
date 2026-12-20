#include "main.h"
#include "Firmware/power_manager.h"
#include "Firmware/board_io.h"
#include "Firmware/watchdog.h"

#define RTC_EXTI_LINE (1UL << 22)

HAL_StatusTypeDef PowerManager_RTC_Init(void)
{
    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_PWR_EnableBkUpAccess();

    /* Start LSI; it also clocks the IWDG. */
    RCC->CSR |= RCC_CSR_LSION;
    while ((RCC->CSR & RCC_CSR_LSIRDY) == 0U) { }

    /* Reset the backup domain so RTC source and prescalers are deterministic. */
    RCC->BDCR |= RCC_BDCR_BDRST;
    RCC->BDCR &= ~RCC_BDCR_BDRST;
    /* Select LSI as RTC clock (RTCSEL = 10) and enable the RTC. */
    RCC->BDCR &= ~RCC_BDCR_RTCSEL;
    RCC->BDCR |= RCC_BDCR_RTCSEL_1;
    RCC->BDCR |= RCC_BDCR_RTCEN;

    /* Unlock RTC write protection and enter initialization mode. */
    RTC->WPR = 0xCAU;
    RTC->WPR = 0x53U;
    RTC->ISR |= RTC_ISR_INIT;
    while ((RTC->ISR & RTC_ISR_INITF) == 0U) { }

    /* LSI nominal 32 kHz: 128 x 250 = 32000, yielding 1 Hz calendar clock. */
    RTC->PRER = (127U << 16) | 249U;
    RTC->CR &= ~RTC_CR_FMT;
    RTC->ISR &= ~RTC_ISR_INIT;
    RTC->WPR = 0xFFU;

    /* RTC wakeup timer output is routed to EXTI line 22. */
    EXTI->IMR |= RTC_EXTI_LINE;
    EXTI->RTSR |= RTC_EXTI_LINE;
    EXTI->PR = RTC_EXTI_LINE;
    HAL_NVIC_SetPriority(RTC_WKUP_IRQn, 6U, 0U);
    HAL_NVIC_EnableIRQ(RTC_WKUP_IRQn);
    return HAL_OK;
}

HAL_StatusTypeDef PowerManager_StartWakeTimer(void)
{
    RTC->WPR = 0xCAU; RTC->WPR = 0x53U;
    RTC->CR &= ~RTC_CR_WUTE;
    while ((RTC->ISR & RTC_ISR_WUTWF) == 0U) { }
    RTC->WUTR = 2047U; /* RTCCLK/16: approximately one second */
    RTC->CR &= ~RTC_CR_WUCKSEL;
    /* WUCKSEL = 000 selects RTCCLK/16. */
    RTC->ISR &= ~RTC_ISR_WUTF;
    EXTI->PR = RTC_EXTI_LINE;
    RTC->CR |= RTC_CR_WUTIE | RTC_CR_WUTE;
    RTC->WPR = 0xFFU;
    return HAL_OK;
}

void PowerManager_EnterStopUntilButton(void)
{
    /* Periodic RTC wakeups allow the IWDG to be refreshed during STOP. */
    while (BoardIO_PowerButton_IsPressed() == 0U)
    {
        HAL_PWR_EnterSTOPMode(PWR_MAINREGULATOR_ON, PWR_STOPENTRY_WFI);
        if (BoardIO_PowerButton_IsPressed() == 0U)
            Watchdog_Refresh();
    }
}

void PowerManager_StopWakeTimer(void)
{
    RTC->WPR = 0xCAU; RTC->WPR = 0x53U;
    RTC->CR &= ~(RTC_CR_WUTE | RTC_CR_WUTIE);
    RTC->WPR = 0xFFU;
    EXTI->PR = RTC_EXTI_LINE;
}

/* STOP mode retains SRAM and GPIO state. PC10 rising (ESP32 GPIO25) or
 * PC13 user-button activity wakes the MCU. Clock/peripheral restoration is
 * deliberately performed by the application after this function returns. */
void PowerManager_EnterStopMode(void)
{
    __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WU);
    HAL_PWR_EnterSTOPMode(PWR_LOWPOWERREGULATOR_ON, PWR_STOPENTRY_WFI);
}
