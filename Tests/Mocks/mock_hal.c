#include "main.h"
#include "mock_dependencies.h"
#include "mock_board_io.h"
#include "mock_board_io_control.h"

/* Simulated STM32 GPIO ports */
GPIO_TypeDef Mock_GPIOA = {0U, 0U};
GPIO_TypeDef Mock_GPIOC = {0U, 0U};
static uint32_t mockPrimask = 0U;
#define MOCK_MAX_PINS 16U

typedef struct
{
    uint32_t mode;
    uint32_t pull;
    uint8_t configured;
} MockPinConfig_t;

static MockPinConfig_t gpioAConfig[MOCK_MAX_PINS];
static MockPinConfig_t gpioCConfig[MOCK_MAX_PINS];

static uint32_t mockTick = 0U;
static int delayCount = 0;
static uint32_t totalDelay = 0U;

static uint32_t nvicPriority = 0U;
static uint8_t irqEnabled = 0U;

static uint16_t lastEXTICleared = 0U;
static uint32_t extiClearCount = 0U;

/* Return configuration array for selected GPIO port */
static MockPinConfig_t *GetConfig(GPIO_TypeDef *port)
{
    if (port == GPIOA)
    {
        return gpioAConfig;
    }

    if (port == GPIOC)
    {
        return gpioCConfig;
    }

    return 0;
}

/* Reset mock hardware */
void MockHAL_Reset(void)
{
    uint32_t i;
    mockPrimask = 0U;
    delayCount = 0;
    totalDelay = 0U;
    mockTick = 0U;

    Mock_GPIOA.ODR = 0U;
    Mock_GPIOA.IDR = 0U;
    Mock_GPIOC.ODR = 0U;
    Mock_GPIOC.IDR = 0U;

    for (i = 0U; i < MOCK_MAX_PINS; i++)
    {
        gpioAConfig[i].mode = 0U;
        gpioAConfig[i].pull = 0U;
        gpioAConfig[i].configured = 0U;

        gpioCConfig[i].mode = 0U;
        gpioCConfig[i].pull = 0U;
        gpioCConfig[i].configured = 0U;
    }

    nvicPriority = 0U;
    irqEnabled = 0U;

    lastEXTICleared = 0U;
    extiClearCount = 0U;

    MockBoardIO_Reset();
}

void HAL_Delay(uint32_t delay)
{
    delayCount++;
    totalDelay += delay;
    mockTick += delay;
}

uint32_t HAL_GetTick(void)
{
    return mockTick;
}

void MockHAL_SetTick(uint32_t tick)
{
    mockTick = tick;
}

void MockHAL_AdvanceTick(uint32_t milliseconds)
{
    mockTick += milliseconds;
}

int MockHAL_GetDelayCount(void)
{
    return delayCount;
}

uint32_t MockHAL_GetTotalDelay(void)
{
    return totalDelay;
}

/* GPIO initialization */
void HAL_GPIO_Init(GPIO_TypeDef *port, GPIO_InitTypeDef *config)
{
    uint32_t pin;
    MockPinConfig_t *settings = GetConfig(port);

    if (settings == 0 || config == 0)
    {
        return;
    }

    for (pin = 0U; pin < MOCK_MAX_PINS; pin++)
    {
        if ((config->Pin & (1U << pin)) != 0U)
        {
            settings[pin].mode = config->Mode;
            settings[pin].pull = config->Pull;
            settings[pin].configured = 1U;
        }
    }
}

/* GPIO output */
void HAL_GPIO_WritePin(
    GPIO_TypeDef *port,
    uint16_t pin,
    GPIO_PinState state)
{
    if (port == 0)
    {
        return;
    }

    if (state == GPIO_PIN_SET)
    {
        port->ODR |= pin;
    }
    else
    {
        port->ODR &= ~(uint32_t)pin;
    }

    /* Track real firmware BLE LED writes */
    if (port == GPIOA && pin == GPIO_PIN_5)
    {
        MockBoardIO_RecordBLEWrite(
            (state == GPIO_PIN_SET) ? 1U : 0U
        );
    }
}

/* GPIO input */
GPIO_PinState HAL_GPIO_ReadPin(
    GPIO_TypeDef *port,
    uint16_t pin)
{
    if (port == 0)
    {
        return GPIO_PIN_RESET;
    }

    return ((port->IDR & pin) != 0U)
        ? GPIO_PIN_SET
        : GPIO_PIN_RESET;
}

/* Simulate the NUCLEO PC13 button */
void MockBoardIO_SetPowerButton(uint8_t pressed)
{
    if (pressed != 0U)
    {
        Mock_GPIOC.IDR |= GPIO_PIN_13;
    }
    else
    {
        Mock_GPIOC.IDR &= ~(uint32_t)GPIO_PIN_13;
    }
}

/* GPIO output inspection */
GPIO_PinState MockHAL_GetOutput(GPIO_TypeDef *port, uint16_t pin)
{
    if (port == 0)
    {
        return GPIO_PIN_RESET;
    }

    return ((port->ODR & pin) != 0U)
        ? GPIO_PIN_SET
        : GPIO_PIN_RESET;
}

/* GPIO configuration inspection */
uint32_t MockHAL_GetPinMode(GPIO_TypeDef *port, uint16_t pin)
{
    MockPinConfig_t *settings = GetConfig(port);
    uint32_t index = 0U;

    while (index < MOCK_MAX_PINS)
    {
        if (pin == (1U << index))
        {
            return (settings != 0 && settings[index].configured != 0U)
                ? settings[index].mode : 0U;
        }

        index++;
    }

    return 0U;
}

uint32_t MockHAL_GetPinPull(GPIO_TypeDef *port, uint16_t pin)
{
    MockPinConfig_t *settings = GetConfig(port);
    uint32_t index = 0U;

    while (index < MOCK_MAX_PINS)
    {
        if (pin == (1U << index))
        {
            return (settings != 0 && settings[index].configured != 0U)
                ? settings[index].pull : 0U;
        }

        index++;
    }

    return 0U;
}

/* NVIC simulation */
void HAL_NVIC_SetPriority(
    IRQn_Type IRQn,
    uint32_t priority,
    uint32_t subpriority)
{
    (void)IRQn;
    (void)subpriority;

    nvicPriority = priority;
}

void HAL_NVIC_EnableIRQ(IRQn_Type IRQn)
{
    (void)IRQn;
    irqEnabled = 1U;
}

uint32_t MockHAL_GetNVICPriority(void)
{
    return nvicPriority;
}

uint8_t MockHAL_IsIRQEnabled(void)
{
    return irqEnabled;
}

/* EXTI simulation */
void MockHAL_EXTI_Clear(uint16_t pin)
{
    lastEXTICleared = pin;
    extiClearCount++;
}

uint16_t MockHAL_GetLastEXTICleared(void)
{
    return lastEXTICleared;
}

uint32_t MockHAL_GetEXTIClearCount(void)
{
    return extiClearCount;
}

/* Interrupt masking simulation */

void MockHAL_DisableIRQ(void)
{
    mockPrimask = 1U;
}

void MockHAL_EnableIRQ(void)
{
    mockPrimask = 0U;
}

uint32_t MockHAL_GetPRIMASK(void)
{
    return mockPrimask;
}

void MockHAL_SetPRIMASK(uint32_t state)
{
    mockPrimask = (state != 0U) ? 1U : 0U;
}
void Error_Handler(void)
{
    /* Not required by unit tests */
}
