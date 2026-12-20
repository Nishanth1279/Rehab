#include "main.h"
#include "i2c.h"
#include "uart.h"
#include "lcd.h"
#include "Firmware/board_io.h"
#include "Firmware/mpu6500.h"
#include "Firmware/uart_comm.h"
#include "Firmware/power_manager.h"
#include "Software/ble_link.h"
#include "Software/exercise_config.h"
#include "Software/sensor_processing.h"
#include "Software/exercise_logic.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cmsis_os2.h"

typedef enum
{
    APP_WAIT_SELECTION=0,
    APP_WAIT_READY,
    APP_VALIDATING_POSTURE,
    APP_WAIT_CALIBRATION_START,
    APP_CALIBRATING,
    APP_WAIT_EXERCISE_START,
    APP_MONITORING,
    APP_COMPLETED,
    APP_ERROR
} AppState_t;

static AppState_t appState=APP_WAIT_SELECTION;
static ExerciseConfig_t activeConfig;
static uint8_t exerciseSelected=0U;
static uint8_t targetRepetitions=10U;
static uint32_t lastTelemetryTick=0U;
static uint32_t completedTick=0U;
static float lastAngle=0.0f;
static uint8_t sleepRequested=0U;
static uint8_t sessionWasActive=0U;
static uint32_t wakeGraceTick=0U;

/* FreeRTOS/CMSIS-RTOS2 command hand-off.  Only ApplicationTask changes
 * appState and exercise state; UARTTask only receives complete UART lines. */
#define FLEXCARE_COMMAND_QUEUE_DEPTH 8U
#define FLEXCARE_COMMAND_LENGTH      160U
static osMessageQueueId_t commandQueueHandle = NULL;
static volatile uint8_t commandQueueOverflow = 0U;
static void UARTReceiveTask(void *argument);
static void ApplicationTask(void *argument);

static void SystemClock_Config(void);
static void LCD_DisplayLines(const char *line1,const char *line2);
static void SendState(void);
static void SendRepStatus(void);
static void SendConfiguration(void);
static void ProcessCommand(const char *command);
static void ProcessApplicationState(void);
static void ResetSession(void);
static void StartExercise(void);
static void AbortExercise(const char *reason);
static void EnterLowPowerAndWait(void);

static const char *StateName(AppState_t state)
{
    switch(state)
    {
        case APP_WAIT_SELECTION: return "WAIT_SELECTION";
        case APP_WAIT_READY: return "WAIT_READY";
        case APP_VALIDATING_POSTURE: return "VALIDATING_POSTURE";
        case APP_WAIT_CALIBRATION_START: return "WAIT_CALIBRATION_START";
        case APP_CALIBRATING: return "CALIBRATION";
        case APP_WAIT_EXERCISE_START: return "WAIT_EXERCISE_START";
        case APP_MONITORING: return "MONITORING";
        case APP_COMPLETED: return "COMPLETED";
        default: return "ERROR";
    }
}

static void SendState(void)
{
    char line[48];
    (void)snprintf(line,sizeof(line),"STATE,%s",StateName(appState));
    UARTComm_SendLine(line);
}

static void SendRepStatus(void)
{
    char line[40];
    (void)snprintf(line,sizeof(line),"REP,%u,%u",
                   (unsigned)ExerciseLogic_GetCount(),(unsigned)targetRepetitions);
    UARTComm_SendLine(line);
}

static void SendConfiguration(void)
{
    char line[128];
    (void)snprintf(line,sizeof(line),
        "CONFIG,%s,%s,%s,%u,%u,%u,%u,%u,%u,%u",
        activeConfig.id,activeConfig.name,ExerciseConfig_AxisName(activeConfig.initialAxis),
        (unsigned)(activeConfig.initialAxisMinG*1000.0f),
        (unsigned)(activeConfig.initialAxisMaxG*1000.0f),
        (unsigned)(activeConfig.otherAxisMaxG*1000.0f),
        (unsigned)activeConfig.targetMinDeg,(unsigned)activeConfig.targetMaxDeg,
        (unsigned)activeConfig.movementStartDeg,(unsigned)activeConfig.returnDeg);
    UARTComm_SendLine(line);
}

static void LCD_DisplayLines(const char *line1,const char *line2)
{
    char row1[17],row2[17];
    (void)snprintf(row1,sizeof(row1),"%-16.16s",line1?line1:"");
    (void)snprintf(row2,sizeof(row2),"%-16.16s",line2?line2:"");
    LCD_Clear();
    LCD_SetCursor(0U,0U); LCD_SendString(row1);
    LCD_SetCursor(1U,0U); LCD_SendString(row2);
}

static void ResetSession(void)
{
    exerciseSelected=0U;
    targetRepetitions=10U;
    memset(&activeConfig,0,sizeof(activeConfig));
    ExerciseLogic_Init(NULL,10U);
    lastAngle=0.0f;
    BoardIO_BLE_Set(0U);
    BoardIO_Buzzer_Set(0U);
}

static void SendCurrentStatus(void)
{
    SendState();
    if(exerciseSelected!=0U)
    {
        SendConfiguration();
        SendRepStatus();
    }
}

static void AbortExercise(const char *reason)
{
    if (sessionWasActive != 0U || appState==APP_MONITORING || appState==APP_CALIBRATING || appState==APP_WAIT_EXERCISE_START || appState==APP_WAIT_READY || appState==APP_VALIDATING_POSTURE)
        UARTComm_SendLine("SESSION,ABORTED");
    BoardIO_Buzzer_Set(0U); BoardIO_BLE_Set(0U);
    (void)MPU6500_Sleep();
    LCD_DisplayLines("Session aborted","Select exercise");
    ResetSession(); appState=APP_WAIT_SELECTION; sleepRequested=1U; sessionWasActive=0U;
    if (reason != NULL) { (void)reason; }
}

static void EnterLowPowerAndWait(void)
{
    if (sleepRequested == 0U) return;
    sleepRequested=0U;
    BoardIO_Buzzer_Set(0U); BoardIO_BLE_Set(0U);
    (void)MPU6500_Sleep();
    LCD_Backlight(0U);
    UARTComm_SendLine("STM32,SLEEPING");
    HAL_Delay(60U); /* allow ESP32 loop to observe SLEEPING before UART becomes unavailable */
    /* Lock task switching while the current application task enters STOP.
       Interrupts remain enabled so EXTI10/13 can wake the MCU. */
    (void)osKernelLock();
    PowerManager_EnterStopMode();
    SystemClock_Config();
    MX_I2C1_Init(); MX_I2C2_Init(); MX_UART4_Init();
   if (UARTComm_Init() != HAL_OK)
{
    Error_Handler();
}
    BoardIO_WakeInput_Init();
    LCD_Init(&hi2c2); LCD_Backlight(1U);
    (void)MPU6500_Init();
    UARTComm_SendLine("STM32,WAKE_READY");
    wakeGraceTick=HAL_GetTick();
    LCD_DisplayLines("FLEXCARE ready","Select exercise");
    SendState();
    (void)osKernelUnlock();
}

static void ProcessCommand(const char *command)
{
    char id[4]={0};
    if(command==NULL || command[0]=='\0') return;

    if(BLE_Link_HandleCommand(command)!=0U)
    {
        if(strcmp(command,"BLE_CONNECTED")==0)
        {
            UARTComm_SendLine("ACK,BLE_CONNECTED");
            SendCurrentStatus();
        }
        else if(strcmp(command,"BLE_DISCONNECTED")==0)
        {
            if(appState!=APP_WAIT_SELECTION && appState!=APP_COMPLETED)
                UARTComm_SendLine("SESSION,ABORTED");
            ResetSession();
            BoardIO_BLE_Set(0U);
            appState=APP_WAIT_SELECTION; sleepRequested=1U; sessionWasActive=0U;
        }
        return;
    }

    if(strcmp(command,"STATUS")==0)
    {
        SendCurrentStatus();
        return;
    }
    if(strcmp(command,"HELP")==0)
    {
        UARTComm_SendLine("COMMANDS,E1,E2,N1-N99,READY,CALIBRATE,START,EXIT,STATUS");
        return;
    }
    if(strcmp(command,"EXIT")==0)
    {
        AbortExercise("APP_EXIT");
        UARTComm_SendLine("ACK,EXITED"); SendState();
        return;
    }

    if(strcmp(command,"E1")==0 || strcmp(command,"E2")==0)
    {
        /*
         * A repeated selection can occur when Android retries after a delayed
         * STATE notification. Treat the same selection in WAIT_READY as an
         * idempotent request instead of returning COMMAND_NOT_ALLOWED.
         * A different preset may replace it only before READY is accepted.
         */
        if(appState==APP_COMPLETED)
        {
            ResetSession();
            appState=APP_WAIT_SELECTION;
        }
        if(appState==APP_WAIT_READY && exerciseSelected!=0U &&
           strcmp(command,activeConfig.id)==0)
        {
            UARTComm_SendLine("ACK,EXERCISE_SELECTED");
            SendConfiguration();
            SendRepStatus();
            SendState();
            return;
        }
        if(appState==APP_WAIT_READY && exerciseSelected!=0U)
        {
            ResetSession();
            appState=APP_WAIT_SELECTION;
        }
        if(appState!=APP_WAIT_SELECTION)
        { UARTComm_SendLine("ERROR,COMMAND_NOT_ALLOWED"); return; }
        strcpy(id,command);
        if(!ExerciseConfig_LoadPreset(id,&activeConfig))
        { UARTComm_SendLine("ERROR,UNKNOWN_EXERCISE"); return; }
        exerciseSelected=1U;
        BoardIO_BLE_Set(1U);
        targetRepetitions=activeConfig.defaultRepetitions;
        appState=APP_WAIT_READY;
        UARTComm_SendLine("ACK,EXERCISE_SELECTED");
        {
            char line[40];
            (void)snprintf(line,sizeof(line),"EXERCISE,%s",activeConfig.id);
            UARTComm_SendLine(line);
        }
        SendConfiguration();
        SendRepStatus();
        UARTComm_SendLine("PROMPT,Place the arm in the initial posture, then press READY.");
        LCD_DisplayLines(activeConfig.name,"Place arm / READY");
        SendState();
        return;
    }

    if(command[0]=='N' && exerciseSelected!=0U)
    {
        char *endPtr=NULL;
        long value=strtol(command+1,&endPtr,10);
        if(appState!=APP_WAIT_READY || endPtr==command+1 || *endPtr!='\0' || value<1 || value>99)
        { UARTComm_SendLine("ERROR,INVALID_TARGET"); return; }
        targetRepetitions=(uint8_t)value;
        {
            char line[32];
            (void)snprintf(line,sizeof(line),"TARGET,SET,%u",(unsigned)targetRepetitions);
            UARTComm_SendLine(line);
        }
        SendRepStatus();
        return;
    }

    if(strcmp(command,"READY")==0)
    {
        if(appState!=APP_WAIT_READY || exerciseSelected==0U)
        { UARTComm_SendLine("ERROR,COMMAND_NOT_ALLOWED"); return; }
        appState=APP_VALIDATING_POSTURE;
        UARTComm_SendLine("ACK,READY_ACCEPTED");
        SendState();
        return;
    }
    if(strcmp(command,"CALIBRATE")==0)
    {
        if(appState!=APP_WAIT_CALIBRATION_START)
        { UARTComm_SendLine("ERROR,CALIBRATION_NOT_REQUESTED"); return; }
        appState=APP_CALIBRATING;
        UARTComm_SendLine("ACK,CALIBRATION_START_ACCEPTED");
        SendState();
        return;
    }
    if(strcmp(command,"START")==0)
    {
        if(appState!=APP_WAIT_EXERCISE_START)
        { UARTComm_SendLine("ERROR,EXERCISE_START_NOT_ALLOWED"); return; }
        StartExercise();
        return;
    }
    UARTComm_SendLine("ERROR,INVALID_COMMAND");
}

static void StartExercise(void)
{
    sessionWasActive=1U;
    ExerciseLogic_Init(&activeConfig,targetRepetitions);
    appState=APP_MONITORING;
    lastTelemetryTick=HAL_GetTick();
    lastAngle=0.0f;
    UARTComm_SendLine("ACK,EXERCISE_START_ACCEPTED");
    SendState();
    UARTComm_SendLine("EXERCISE,STARTED");
    SendRepStatus();
    UARTComm_SendLine("PROMPT,Move through the target angle and return to the initial posture.");
    LCD_DisplayLines("Exercise running","Reps: 0");
}

static void ProcessApplicationState(void)
{
    switch(appState)
    {
        case APP_VALIDATING_POSTURE:
            LCD_DisplayLines("Checking posture","Keep arm still");
            if(SensorProcessing_CheckStablePosture(&activeConfig)!=0U)
            {
                UARTComm_SendLine("POSTURE,VALID");
                appState=APP_WAIT_CALIBRATION_START;
                LCD_DisplayLines("Posture valid","Press CALIBRATE");
                UARTComm_SendLine("PROMPT,Posture valid. Press CALIBRATE to record the initial sensor orientation.");
            }
            else
            {
                UARTComm_SendLine("POSTURE,INVALID");
                UARTComm_SendLine("PROMPT,Initial posture not stable or axis limits not met. Reposition the arm and press READY again.");
                appState=APP_WAIT_READY;
                LCD_DisplayLines("Invalid posture","Reposition / READY");
            }
            SendState();
            break;

        case APP_CALIBRATING:
            LCD_DisplayLines("Calibrating","Keep arm still");
            if(SensorProcessing_Calibrate()!=0U)
            {
                UARTComm_SendLine("CALIBRATION,DONE");
                appState=APP_WAIT_EXERCISE_START;
                LCD_DisplayLines("Calibration OK","Press START");
                UARTComm_SendLine("PROMPT,Calibration complete. Press START when ready.");
            }
            else
            {
                UARTComm_SendLine("CALIBRATION,ERROR");
                appState=APP_WAIT_CALIBRATION_START;
                LCD_DisplayLines("Calibration error","Press CALIBRATE");
            }
            SendState();
            break;

        case APP_MONITORING:
        {
            float angle=SensorProcessing_GetRelativeAngle();
            if(angle>=0.0f)
            {
                RepEvent_t event;
                lastAngle=angle;
                event=ExerciseLogic_Update(angle);
                if(event!=REP_EVENT_NONE)
                {
                    char line[72];
                    const char *result=(event==REP_EVENT_TARGET)?"TARGET":
                                       (event==REP_EVENT_UNDER)?"UNDER":"OVER";
                    (void)snprintf(line,sizeof(line),"REP_RESULT,%s,MAX_ANGLE_X10,%d",result,
                                   (int)(ExerciseLogic_GetLastPeakAngle()*10.0f));
                    UARTComm_SendLine(line);
                    SendRepStatus();
                    if(event==REP_EVENT_UNDER || event==REP_EVENT_OVER)
                        BoardIO_Buzzer_StartRange();
                    /* LCD is refreshed with live counters in the telemetry block below. */
                }
            }
            BoardIO_Buzzer_Service();
            if((HAL_GetTick()-lastTelemetryTick)>=500U)
            {
                char line[128];
                lastTelemetryTick=HAL_GetTick();
                {
                    char lcdTop[17], lcdBottom[17];
                    (void)snprintf(lcdTop,sizeof(lcdTop),"REPS: %02u/%02u",
                        (unsigned)ExerciseLogic_GetCount(),(unsigned)targetRepetitions);
                    (void)snprintf(lcdBottom,sizeof(lcdBottom),"U:%02u  O:%02u",
                        (unsigned)ExerciseLogic_GetUnderCount(),(unsigned)ExerciseLogic_GetOverCount());
                    LCD_DisplayLines(lcdTop,lcdBottom);
                }
                (void)snprintf(line,sizeof(line),
                    "DATA,REP,%u,TARGET,%u,UNDER_COUNT,%u,OVER_COUNT,%u,ANGLE_X10,%d",
                    (unsigned)ExerciseLogic_GetCount(),(unsigned)targetRepetitions,
                    (unsigned)ExerciseLogic_GetUnderCount(),(unsigned)ExerciseLogic_GetOverCount(),
                    (int)(lastAngle*10.0f));
                UARTComm_SendLine(line);
            }
            if(ExerciseLogic_IsComplete()!=0U)
            {
                appState=APP_COMPLETED;
                completedTick=HAL_GetTick();
                BoardIO_Buzzer_StartComplete();
                LCD_DisplayLines("EXERCISE DONE","Target reached");
                UARTComm_SendLine("STATE,COMPLETED");
                UARTComm_SendLine("EXERCISE,COMPLETED");
                SendRepStatus();
                {
                    char line[100];
                    (void)snprintf(line,sizeof(line),"RESULT,REP,%u,TARGET,%u,UNDER_COUNT,%u,OVER_COUNT,%u",
                        (unsigned)ExerciseLogic_GetCount(),(unsigned)targetRepetitions,
                        (unsigned)ExerciseLogic_GetUnderCount(),(unsigned)ExerciseLogic_GetOverCount());
                    UARTComm_SendLine(line);
                }
            }
            break;
        }
        case APP_COMPLETED:
            BoardIO_Buzzer_Service();
            if((HAL_GetTick()-completedTick)>=2500U)
            {
                ResetSession();
                BoardIO_BLE_Set(0U);
                appState=APP_WAIT_SELECTION;
                LCD_DisplayLines("Exercise complete","Select exercise");
                SendState(); sleepRequested=1U; sessionWasActive=0U;
            }
            break;
        case APP_WAIT_SELECTION:
            BoardIO_Buzzer_Service();
            break;
        default:
            BoardIO_Buzzer_Service();
            break;
    }
}

static void UARTReceiveTask(void *argument)
{
    char command[FLEXCARE_COMMAND_LENGTH];
    int readResult;
    (void)argument;

    for (;;)
    {
        readResult = UARTComm_ReadLine(command, sizeof(command));
        if (readResult == 1)
        {
            /* Queue copy: UART ISR buffer is released immediately. */
            if (osMessageQueuePut(commandQueueHandle, command, 0U, 0U) != osOK)
                commandQueueOverflow = 1U;
        }
        else if (readResult < 0)
        {
            commandQueueOverflow = 1U;
        }
        osDelay(2U);
    }
}

static void ApplicationTask(void *argument)
{
    char command[FLEXCARE_COMMAND_LENGTH];
    osStatus_t queueStatus;
    (void)argument;

    for (;;)
    {
        /* Non-blocking dequeue followed by the same state-loop period as
         * the original superloop (20 ms while monitoring, otherwise 10 ms). */
        queueStatus = osMessageQueueGet(commandQueueHandle, command, NULL, 0U);
        if (queueStatus == osOK) ProcessCommand(command);
        if (commandQueueOverflow != 0U)
        {
            commandQueueOverflow = 0U;
            UARTComm_SendLine("ERROR,UART_LINE_OVERFLOW");
        }

        /* If BLE link drops, abort the unfinished session exactly as before. */
        if (BLE_Link_IsConnected() == 0U &&
            appState != APP_WAIT_SELECTION && appState != APP_COMPLETED)
        {
            ResetSession();
            BoardIO_BLE_Set(0U);
            BoardIO_Buzzer_Set(0U);
            appState = APP_WAIT_SELECTION;
            LCD_DisplayLines("BLE disconnected", "Session stopped");
        }

        /* The physical stop button must work throughout an active session,
         * not only while the repetition-monitoring state is running.
         */
        if ((appState == APP_WAIT_READY ||
             appState == APP_WAIT_EXERCISE_START ||
             appState == APP_CALIBRATING ||
             appState == APP_VALIDATING_POSTURE ||
             appState == APP_MONITORING) &&
            BoardIO_PowerButton_LongPressed() != 0U)
        {
            AbortExercise("ONBOARD_BUTTON");
        }
        if (appState==APP_WAIT_SELECTION && exerciseSelected==0U && wakeGraceTick!=0U &&
            (HAL_GetTick()-wakeGraceTick)>=2000U) { sleepRequested=1U; wakeGraceTick=0U; }
        ProcessApplicationState();
        EnterLowPowerAndWait();
        osDelay(appState == APP_MONITORING ? 20U : 10U);
    }
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    BoardIO_Init();
    MX_I2C1_Init();
    MX_I2C2_Init();
    MX_UART4_Init();
   if (UARTComm_Init() != HAL_OK)
{
    Error_Handler();
}

    LCD_Init(&hi2c2);
    LCD_Backlight(1U);
    LCD_DisplayLines("FLEXCARE STM32","Starting...");
    UARTComm_SendLine("STM32,BOOT");
    UARTComm_SendLine("STATE,STARTING");

    while(MPU6500_Init()!=HAL_OK)
    {
        LCD_DisplayLines("MPU6500 error","Check sensor/I2C");
        UARTComm_SendLine("ERROR,MPU6500_INIT");
        HAL_Delay(1000U);
    }
    UARTComm_SendLine("MPU6500,READY");
    ResetSession();
    appState=APP_WAIT_SELECTION;
    LCD_DisplayLines("FLEXCARE ready","Waiting BLE app");
    UARTComm_SendLine("STATE,WAIT_SELECTION");
    UARTComm_SendLine("PROMPT,Select E1 or E2 from the FLEXCARE patient app.");
    sleepRequested=1U;

    /* Start the RTOS only after all HAL peripherals and the sensor are ready.
     * Exercise state-machine behaviour and the wire protocol remain unchanged. */
    if (osKernelInitialize() != osOK) Error_Handler();

    commandQueueHandle = osMessageQueueNew(
        FLEXCARE_COMMAND_QUEUE_DEPTH, FLEXCARE_COMMAND_LENGTH, NULL);
    if (commandQueueHandle == NULL) Error_Handler();

    {
        const osThreadAttr_t uartTaskAttributes = {
            .name = "UARTReceive",
            .priority = osPriorityAboveNormal,
            .stack_size = 1024U
        };
        const osThreadAttr_t appTaskAttributes = {
            .name = "Application",
            .priority = osPriorityNormal,
            .stack_size = 2048U
        };
        if (osThreadNew(UARTReceiveTask, NULL, &uartTaskAttributes) == NULL)
            Error_Handler();
        if (osThreadNew(ApplicationTask, NULL, &appTaskAttributes) == NULL)
            Error_Handler();
    }

    if (osKernelStart() != osOK) Error_Handler();

    /* The scheduler should not return. */
    for (;;) { }
}

static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc={0};
    RCC_ClkInitTypeDef clk={0};
    osc.OscillatorType=RCC_OSCILLATORTYPE_HSI;
    osc.HSIState=RCC_HSI_ON;
    osc.HSICalibrationValue=RCC_HSICALIBRATION_DEFAULT;
    osc.PLL.PLLState=RCC_PLL_NONE;
    if(HAL_RCC_OscConfig(&osc)!=HAL_OK) Error_Handler();
    clk.ClockType=RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK|RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource=RCC_SYSCLKSOURCE_HSI;
    clk.AHBCLKDivider=RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider=RCC_HCLK_DIV1;
    clk.APB2CLKDivider=RCC_HCLK_DIV1;
    if(HAL_RCC_ClockConfig(&clk,FLASH_LATENCY_0)!=HAL_OK) Error_Handler();
}

void Error_Handler(void)
{
    __disable_irq();
    while(1) { }
}
