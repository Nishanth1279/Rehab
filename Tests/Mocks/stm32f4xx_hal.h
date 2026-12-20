#ifndef MOCK_STM32F4XX_HAL_H
#define MOCK_STM32F4XX_HAL_H

#include <stdint.h>
uint32_t MockHAL_GetPRIMASK(void);
void MockHAL_SetPRIMASK(uint32_t state);

#define __get_PRIMASK()    MockHAL_GetPRIMASK()
#define __set_PRIMASK(x)   MockHAL_SetPRIMASK(x)
typedef enum
{
    HAL_OK = 0x00U,
    HAL_ERROR = 0x01U,
    HAL_BUSY = 0x02U,
    HAL_TIMEOUT = 0x03U
} HAL_StatusTypeDef;
typedef struct
{
    uint32_t Instance;
} I2C_HandleTypeDef;

#define I2C1 1U
#define I2C2 2U

#define I2C_MEMADD_SIZE_8BIT 1U
typedef struct
{
    uint32_t Instance;
} UART_HandleTypeDef;

#define UART4 4U
typedef enum
{
    GPIO_PIN_RESET = 0U,
    GPIO_PIN_SET = 1U
	} GPIO_PinState;

typedef struct
{
    uint32_t ODR;
    uint32_t IDR;
} GPIO_TypeDef;

typedef struct
{
    uint32_t Pin;
    uint32_t Mode;
    uint32_t Pull;
    uint32_t Speed;
} GPIO_InitTypeDef;

typedef enum
{
    EXTI15_10_IRQn = 40
} IRQn_Type;

/* Mock GPIO ports */

extern GPIO_TypeDef Mock_GPIOA;
extern GPIO_TypeDef Mock_GPIOC;

#define GPIOA (&Mock_GPIOA)
#define GPIOC (&Mock_GPIOC)

/* GPIO pins */

#define GPIO_PIN_0       (1U << 0)
#define GPIO_PIN_1       (1U << 1)
#define GPIO_PIN_5       (1U << 5)
#define GPIO_PIN_8       (1U << 8)
#define GPIO_PIN_10      (1U << 10)
#define GPIO_PIN_13      (1U << 13)

#define GPIO_PIN_ALL     0xFFFFU

/* GPIO configuration */

#define GPIO_MODE_OUTPUT_PP       0x01U
#define GPIO_MODE_IT_RISING       0x02U
#define GPIO_MODE_IT_RISING_FALLING 0x03U

#define GPIO_NOPULL               0x00U
#define GPIO_PULLDOWN             0x01U

#define GPIO_SPEED_FREQ_LOW       0x00U

/* RCC mock macros */

#define __HAL_RCC_GPIOA_CLK_ENABLE()  ((void)0)
#define __HAL_RCC_GPIOC_CLK_ENABLE()  ((void)0)
#define __HAL_RCC_SYSCFG_CLK_ENABLE() ((void)0)
#define __HAL_RCC_PWR_CLK_ENABLE()    ((void)0)

/* EXTI mock */

void MockHAL_EXTI_Clear(uint16_t pin);

#define __HAL_GPIO_EXTI_CLEAR_IT(pin) MockHAL_EXTI_Clear(pin)

/* HAL functions */

void HAL_Delay(uint32_t delay);

uint32_t HAL_GetTick(void);

void HAL_GPIO_Init(GPIO_TypeDef *port, GPIO_InitTypeDef *config);

void HAL_GPIO_WritePin(
    GPIO_TypeDef *port,
    uint16_t pin,
    GPIO_PinState state
);

GPIO_PinState HAL_GPIO_ReadPin(
    GPIO_TypeDef *port,
    uint16_t pin
);

void HAL_NVIC_SetPriority(
    IRQn_Type IRQn,
    uint32_t priority,
    uint32_t subpriority
);

void HAL_NVIC_EnableIRQ(IRQn_Type IRQn);
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin);
/* UART mock functions */

HAL_StatusTypeDef HAL_UART_Transmit(
    UART_HandleTypeDef *huart,
    uint8_t *data,
    uint16_t size,
    uint32_t timeout
);

HAL_StatusTypeDef HAL_UART_Receive_IT(
    UART_HandleTypeDef *huart,
    uint8_t *data,
    uint16_t size
);

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);

/* Interrupt control mocks */

/* Interrupt control mocks */

void MockHAL_DisableIRQ(void);
void MockHAL_EnableIRQ(void);
uint32_t MockHAL_GetPRIMASK(void);
void MockHAL_SetPRIMASK(uint32_t state);

#define __disable_irq()  MockHAL_DisableIRQ()
#define __enable_irq()   MockHAL_EnableIRQ()
#define __get_PRIMASK()  MockHAL_GetPRIMASK()
#define __set_PRIMASK(x) MockHAL_SetPRIMASK(x)
#define __enable_irq()  MockHAL_EnableIRQ()

/* I2C HAL functions */

HAL_StatusTypeDef HAL_I2C_Mem_Write(
    I2C_HandleTypeDef *hi2c,
    uint16_t DevAddress,
    uint16_t MemAddress,
    uint16_t MemAddSize,
    uint8_t *pData,
    uint16_t Size,
    uint32_t Timeout
);

HAL_StatusTypeDef HAL_I2C_Mem_Read(
    I2C_HandleTypeDef *hi2c,
    uint16_t DevAddress,
    uint16_t MemAddress,
    uint16_t MemAddSize,
    uint8_t *pData,
    uint16_t Size,
    uint32_t Timeout
);
#endif
