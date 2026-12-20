#include "main.h"
#include "Firmware/board_io.h"
#define POWER_BUTTON_PIN GPIO_PIN_13
#define STM32_WAKE_PIN GPIO_PIN_10
#define POWER_BUTTON_PORT GPIOC
#define BLE_LED_PIN GPIO_PIN_5
#define BLE_LED_PORT GPIOA
#define BUZZER_PIN GPIO_PIN_8
#define BUZZER_PORT GPIOA
#define POWER_LONG_PRESS_MS 2000U
#define BUTTON_DEBOUNCE_MS 50U
/* Shared long-press event flag; defined here to provide storage for the EXTI callback. */
volatile uint8_t Button_Power_LongPress_Flag = 0U;
static volatile uint8_t power_pressed=0U;
static volatile uint32_t power_press_tick=0U;
static uint32_t raw_change_tick=0U;
static uint32_t long_press_start=0U;
static uint8_t raw_button_state=0U;
static uint8_t stable_button_state=0U;
static uint8_t long_press_latched=0U;
typedef enum { BUZZER_IDLE=0, BUZZER_RANGE, BUZZER_COMPLETE } BuzzerMode_t;
static BuzzerMode_t buzzer_mode=BUZZER_IDLE;
static uint8_t buzzer_phase=0U;
static uint32_t buzzer_phase_tick=0U;
void BoardIO_Init(void)
{
 GPIO_InitTypeDef g={0}; __HAL_RCC_GPIOA_CLK_ENABLE(); __HAL_RCC_GPIOC_CLK_ENABLE();
 __HAL_RCC_SYSCFG_CLK_ENABLE(); __HAL_RCC_PWR_CLK_ENABLE();
 HAL_GPIO_WritePin(GPIOA, BLE_LED_PIN|BUZZER_PIN, GPIO_PIN_RESET);
 g.Pin=BLE_LED_PIN|BUZZER_PIN; g.Mode=GPIO_MODE_OUTPUT_PP; g.Pull=GPIO_NOPULL; g.Speed=GPIO_SPEED_FREQ_LOW; HAL_GPIO_Init(GPIOA,&g);
 /* NUCLEO-F446RE B1 USER button is active HIGH on PC13. */
 g.Pin=POWER_BUTTON_PIN; g.Mode=GPIO_MODE_IT_RISING_FALLING; g.Pull=GPIO_PULLDOWN; g.Speed=GPIO_SPEED_FREQ_LOW; HAL_GPIO_Init(GPIOC,&g);
 /* PC10 = CN7 pin 1, active-HIGH wake from ESP32 GPIO25. */
 g.Pin=STM32_WAKE_PIN; g.Mode=GPIO_MODE_IT_RISING; g.Pull=GPIO_PULLDOWN; g.Speed=GPIO_SPEED_FREQ_LOW; HAL_GPIO_Init(GPIOC,&g);
 HAL_NVIC_SetPriority(EXTI15_10_IRQn,5U,0U); HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
}
void BoardIO_Buzzer_Set(uint8_t on) { HAL_GPIO_WritePin(BUZZER_PORT,BUZZER_PIN,on?GPIO_PIN_SET:GPIO_PIN_RESET); if(!on)buzzer_mode=BUZZER_IDLE; }
void BoardIO_Buzzer_StartRange(void) { buzzer_mode=BUZZER_RANGE; buzzer_phase=0U; buzzer_phase_tick=HAL_GetTick(); HAL_GPIO_WritePin(BUZZER_PORT,BUZZER_PIN,GPIO_PIN_SET); }
void BoardIO_Buzzer_StartComplete(void) { buzzer_mode=BUZZER_COMPLETE; buzzer_phase=0U; buzzer_phase_tick=HAL_GetTick(); HAL_GPIO_WritePin(BUZZER_PORT,BUZZER_PIN,GPIO_PIN_SET); }
uint8_t BoardIO_Buzzer_IsActive(void) { return (buzzer_mode!=BUZZER_IDLE); }
void BoardIO_Buzzer_Service(void)
{
 uint32_t elapsed; if(buzzer_mode==BUZZER_IDLE)return; elapsed=HAL_GetTick()-buzzer_phase_tick;
 if(buzzer_mode==BUZZER_RANGE) { if(elapsed>=1000U){HAL_GPIO_WritePin(BUZZER_PORT,BUZZER_PIN,GPIO_PIN_RESET);buzzer_mode=BUZZER_IDLE;} return; }
 if(buzzer_phase==0U && elapsed>=500U){HAL_GPIO_WritePin(BUZZER_PORT,BUZZER_PIN,GPIO_PIN_RESET);buzzer_phase=1U;buzzer_phase_tick=HAL_GetTick();}
 else if(buzzer_phase==1U && elapsed>=500U){HAL_GPIO_WritePin(BUZZER_PORT,BUZZER_PIN,GPIO_PIN_SET);buzzer_phase=2U;buzzer_phase_tick=HAL_GetTick();}
 else if(buzzer_phase==2U && elapsed>=500U){HAL_GPIO_WritePin(BUZZER_PORT,BUZZER_PIN,GPIO_PIN_RESET);buzzer_mode=BUZZER_IDLE;}
}
void BoardIO_BLE_Set(uint8_t connected) { HAL_GPIO_WritePin(BLE_LED_PORT,BLE_LED_PIN,connected?GPIO_PIN_SET:GPIO_PIN_RESET); }
uint8_t BoardIO_PowerButton_IsPressed(void) { return (HAL_GPIO_ReadPin(POWER_BUTTON_PORT,POWER_BUTTON_PIN)==GPIO_PIN_SET)?1U:0U; }
void BoardIO_ClearPowerButtonState(void)
{
    power_pressed = 0U;
    power_press_tick = 0U;
    Button_Power_LongPress_Flag = 0U;
    raw_change_tick = HAL_GetTick();
    raw_button_state = BoardIO_PowerButton_IsPressed();
    stable_button_state = raw_button_state;
    long_press_start = 0U;
    long_press_latched = 0U;
    __HAL_GPIO_EXTI_CLEAR_IT(POWER_BUTTON_PIN);
}

/* Poll PC13 from the application task. B1 on NUCLEO-F446RE is active HIGH.
 * A press must remain stable for BUTTON_DEBOUNCE_MS before timing starts.
 * The event is generated once, while the button is still held, at 2 seconds.
 */
uint8_t BoardIO_PowerButton_LongPressed(void)
{
    uint32_t now = HAL_GetTick();
    uint8_t raw = BoardIO_PowerButton_IsPressed();

    if (raw != raw_button_state)
    {
        raw_button_state = raw;
        raw_change_tick = now;
    }

    if ((now - raw_change_tick) < BUTTON_DEBOUNCE_MS)
        return 0U;

    if (stable_button_state != raw_button_state)
    {
        stable_button_state = raw_button_state;
        if (stable_button_state != 0U)
        {
            long_press_start = now;
            long_press_latched = 0U;
        }
        else
        {
            long_press_start = 0U;
            long_press_latched = 0U;
        }
    }

    if (stable_button_state == 0U || long_press_latched != 0U)
        return 0U;

    if ((now - long_press_start) >= POWER_LONG_PRESS_MS)
    {
        long_press_latched = 1U;
        return 1U;
    }
    return 0U;
}
void BoardIO_WakeInput_Init(void)
{
    GPIO_InitTypeDef g={0}; __HAL_RCC_GPIOC_CLK_ENABLE(); __HAL_RCC_SYSCFG_CLK_ENABLE();
    g.Pin=STM32_WAKE_PIN; g.Mode=GPIO_MODE_IT_RISING; g.Pull=GPIO_PULLDOWN; g.Speed=GPIO_SPEED_FREQ_LOW; HAL_GPIO_Init(GPIOC,&g);
    __HAL_GPIO_EXTI_CLEAR_IT(STM32_WAKE_PIN);
    HAL_NVIC_SetPriority(EXTI15_10_IRQn,5U,0U); HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
}
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    /* PC13 is intentionally handled by the debounced application-task poller.
     * PC10 is a wake source; no application action is required in this callback.
     */
    if (GPIO_Pin == POWER_BUTTON_PIN)
    {
        __HAL_GPIO_EXTI_CLEAR_IT(POWER_BUTTON_PIN);
    }
}
