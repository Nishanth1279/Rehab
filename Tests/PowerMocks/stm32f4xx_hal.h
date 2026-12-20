#ifndef POWER_MOCK_STM32F4XX_HAL_H
#define POWER_MOCK_STM32F4XX_HAL_H

#include <stdint.h>

/* HAL status */
typedef enum
{
    HAL_OK = 0x00U,
    HAL_ERROR = 0x01U,
    HAL_BUSY = 0x02U,
    HAL_TIMEOUT = 0x03U
} HAL_StatusTypeDef;

/* Mock peripheral registers */
typedef struct
{
    volatile uint32_t CSR;
    volatile uint32_t BDCR;
} RCC_TypeDef;

typedef struct
{
    volatile uint32_t WPR;
    volatile uint32_t ISR;
    volatile uint32_t PRER;
    volatile uint32_t CR;
    volatile uint32_t WUTR;
} RTC_TypeDef;

typedef struct
{
    volatile uint32_t IMR;
    volatile uint32_t RTSR;
    volatile uint32_t PR;
} EXTI_TypeDef;

typedef struct
{
    volatile uint32_t KR;
    volatile uint32_t PR;
    volatile uint32_t RLR;
    volatile uint32_t SR;
} IWDG_TypeDef;

typedef struct
{
    volatile uint32_t APB1FZ;
} DBGMCU_TypeDef;

/* Mock peripheral instances */
extern RCC_TypeDef Mock_RCC;
extern RTC_TypeDef Mock_RTC;
extern EXTI_TypeDef Mock_EXTI;
extern IWDG_TypeDef Mock_IWDG;
extern DBGMCU_TypeDef Mock_DBGMCU;

#define RCC     (&Mock_RCC)
#define RTC     (&Mock_RTC)
#define EXTI    (&Mock_EXTI)
#define IWDG    (&Mock_IWDG)
#define DBGMCU  (&Mock_DBGMCU)

/* RCC */
#define RCC_CSR_LSION          (1UL << 0)
#define RCC_CSR_LSIRDY         (1UL << 1)
#define RCC_BDCR_BDRST         (1UL << 16)
#define RCC_BDCR_RTCSEL        (3UL << 8)
#define RCC_BDCR_RTCSEL_1      (2UL << 8)
#define RCC_BDCR_RTCEN         (1UL << 15)

/* RTC ISR */
#define RTC_ISR_INIT           (1UL << 7)
#define RTC_ISR_INITF          (1UL << 6)
#define RTC_ISR_WUTWF          (1UL << 2)
#define RTC_ISR_WUTF           (1UL << 10)

/* RTC CR */
#define RTC_CR_FMT             (1UL << 6)
#define RTC_CR_WUTE            (1UL << 10)
#define RTC_CR_WUCKSEL         (7UL << 0)
#define RTC_CR_WUTIE           (1UL << 14)

/* EXTI */
#define EXTI_RTC_LINE          (1UL << 22)

/* NVIC */
typedef enum
{
    RTC_WKUP_IRQn = 3
} IRQn_Type;

/* IWDG */
#define IWDG_SR_PVU             (1UL << 0)
#define IWDG_SR_RVU             (1UL << 1)

/* Debug MCU */
#define DBGMCU_APB1_FZ_DBG_IWDG_STOP (1UL << 12)

/* Power modes */
#define PWR_MAINREGULATOR_ON       0x00000000U
#define PWR_LOWPOWERREGULATOR_ON   0x00000001U
#define PWR_STOPENTRY_WFI          0x00000002U
#define PWR_FLAG_WU                0x00000001U

/* Mock HAL functions */
void MockHAL_Reset(void);

void MockHAL_RCC_PWR_CLK_ENABLE(void);
void MockHAL_PWR_EnableBkUpAccess(void);

void MockHAL_PWR_EnterSTOPMode(uint32_t regulator,
                               uint8_t stopEntry);

void MockHAL_PWR_ClearFlag(uint32_t flag);

void MockHAL_NVIC_SetPriority(IRQn_Type irq,
                              uint32_t priority,
                              uint32_t subPriority);

void MockHAL_NVIC_EnableIRQ(IRQn_Type irq);

#define __HAL_RCC_PWR_CLK_ENABLE() \
    MockHAL_RCC_PWR_CLK_ENABLE()

#define HAL_PWR_EnableBkUpAccess() \
    MockHAL_PWR_EnableBkUpAccess()

#define HAL_PWR_EnterSTOPMode(regulator, entry) \
    MockHAL_PWR_EnterSTOPMode((regulator), (entry))

#define __HAL_PWR_CLEAR_FLAG(flag) \
    MockHAL_PWR_ClearFlag((flag))

#define HAL_NVIC_SetPriority(irq, priority, subPriority) \
    MockHAL_NVIC_SetPriority((irq), (priority), (subPriority))

#define HAL_NVIC_EnableIRQ(irq) \
    MockHAL_NVIC_EnableIRQ((irq))

#endif
