#include "mock_power_hal.h"

/* Mock peripheral registers */
RCC_TypeDef Mock_RCC;
RTC_TypeDef Mock_RTC;
EXTI_TypeDef Mock_EXTI;
IWDG_TypeDef Mock_IWDG;
DBGMCU_TypeDef Mock_DBGMCU;

/* STOP mode tracking */
uint32_t Mock_StopCallCount = 0U;
uint32_t Mock_LastRegulator = 0U;
uint8_t Mock_LastStopEntry = 0U;
uint8_t Mock_ButtonPressed = 0U;
uint8_t Mock_ButtonPressAfterStop = 0U;
/* HAL function tracking */
uint32_t Mock_PWRClockEnableCount = 0U;
uint32_t Mock_BackupAccessCount = 0U;
uint32_t Mock_ClearFlagCount = 0U;
uint32_t Mock_NVICEnableCount = 0U;
uint32_t Mock_NVICPriorityCount = 0U;

IRQn_Type Mock_LastIRQ = RTC_WKUP_IRQn;
uint32_t Mock_LastPriority = 0U;
uint32_t Mock_LastSubPriority = 0U;
uint32_t Mock_LastClearedFlag = 0U;

void MockHAL_Reset(void)
{
    Mock_RCC.CSR = RCC_CSR_LSIRDY;
    Mock_RCC.BDCR = 0U;
    Mock_ButtonPressed = 0U;
Mock_ButtonPressAfterStop = 0U;
    Mock_RTC.WPR = 0U;
    Mock_RTC.ISR = RTC_ISR_INITF | RTC_ISR_WUTWF;
    Mock_RTC.PRER = 0U;
    Mock_RTC.CR = 0U;
    Mock_RTC.WUTR = 0U;

    Mock_EXTI.IMR = 0U;
    Mock_EXTI.RTSR = 0U;
    Mock_EXTI.PR = 0U;

    Mock_IWDG.KR = 0U;
    Mock_IWDG.PR = 0U;
    Mock_IWDG.RLR = 0U;
    Mock_IWDG.SR = 0U;

    Mock_DBGMCU.APB1FZ = 0U;

    Mock_StopCallCount = 0U;
    Mock_LastRegulator = 0U;
    Mock_LastStopEntry = 0U;

    Mock_PWRClockEnableCount = 0U;
    Mock_BackupAccessCount = 0U;
    Mock_ClearFlagCount = 0U;
    Mock_NVICEnableCount = 0U;
    Mock_NVICPriorityCount = 0U;

    Mock_LastIRQ = RTC_WKUP_IRQn;
    Mock_LastPriority = 0U;
    Mock_LastSubPriority = 0U;
    Mock_LastClearedFlag = 0U;
}

void MockHAL_RCC_PWR_CLK_ENABLE(void)
{
    Mock_PWRClockEnableCount++;
}

void MockHAL_PWR_EnableBkUpAccess(void)
{
    Mock_BackupAccessCount++;
}

void MockHAL_PWR_EnterSTOPMode(uint32_t regulator,
                               uint8_t stopEntry)
{
    Mock_StopCallCount++;
    Mock_LastRegulator = regulator;
    Mock_LastStopEntry = stopEntry;

    if (Mock_ButtonPressAfterStop != 0U)
    {
        Mock_ButtonPressAfterStop--;

        if (Mock_ButtonPressAfterStop == 0U)
        {
            Mock_ButtonPressed = 1U;
        }
    }
}

void MockHAL_PWR_ClearFlag(uint32_t flag)
{
    Mock_ClearFlagCount++;
    Mock_LastClearedFlag = flag;
}

void MockHAL_NVIC_SetPriority(IRQn_Type irq,
                              uint32_t priority,
                              uint32_t subPriority)
{
    Mock_NVICPriorityCount++;
    Mock_LastIRQ = irq;
    Mock_LastPriority = priority;
    Mock_LastSubPriority = subPriority;
}

void MockHAL_NVIC_EnableIRQ(IRQn_Type irq)
{
    Mock_NVICEnableCount++;
    Mock_LastIRQ = irq;
}
void MockBoardIO_SetButtonPressed(uint8_t pressed)
{
    Mock_ButtonPressed = pressed;
}

uint8_t BoardIO_PowerButton_IsPressed(void)
{
    return Mock_ButtonPressed;
}
