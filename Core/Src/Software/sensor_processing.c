#include "Software/sensor_processing.h"
#include "Firmware/mpu6500.h"
#include "main.h"
#include <math.h>
#include <stdio.h>
#include "Firmware/uart_comm.h"

#define POSTURE_STABLE_SAMPLES 20U
#define CALIBRATION_SAMPLES 200U
static float referenceX, referenceY, referenceZ;

uint8_t SensorProcessing_CheckStablePosture(const ExerciseConfig_t *config)
{
    uint8_t i;
    for (i = 0U; i < POSTURE_STABLE_SAMPLES; ++i)
    {
        if (MPU6500_Read_Raw() != HAL_OK) return 0U;
        MPU6500_Convert();
        if (!ExerciseConfig_ValidatePosture(config, MPU6500_Data.Accel_X,
                                            MPU6500_Data.Accel_Y,
                                            MPU6500_Data.Accel_Z)) return 0U;
        HAL_Delay(20U);
    }
    return 1U;
}

uint8_t SensorProcessing_Calibrate(void)
{
    uint16_t i;
    float sx=0.0f, sy=0.0f, sz=0.0f;
    for (i=0U; i<CALIBRATION_SAMPLES; ++i)
    {
        if (MPU6500_Read_Raw() != HAL_OK) return 0U;
        MPU6500_Convert();
        sx += MPU6500_Data.Accel_X;
        sy += MPU6500_Data.Accel_Y;
        sz += MPU6500_Data.Accel_Z;
        if ((i % 20U) == 0U)
        {
            char msg[32];
            (void)snprintf(msg, sizeof(msg), "CALIBRATION,PROGRESS,%u", (unsigned)((i*100U)/CALIBRATION_SAMPLES));
            UARTComm_SendLine(msg);
        }
        HAL_Delay(10U);
    }
    referenceX=sx/(float)CALIBRATION_SAMPLES;
    referenceY=sy/(float)CALIBRATION_SAMPLES;
    referenceZ=sz/(float)CALIBRATION_SAMPLES;
    return 1U;
}

float SensorProcessing_GetRelativeAngle(void)
{
    float dot, refMag, curMag, cosine;
    if (MPU6500_Read_Raw() != HAL_OK) return -1.0f;
    MPU6500_Convert();
    dot = referenceX*MPU6500_Data.Accel_X + referenceY*MPU6500_Data.Accel_Y + referenceZ*MPU6500_Data.Accel_Z;
    refMag = sqrtf(referenceX*referenceX + referenceY*referenceY + referenceZ*referenceZ);
    curMag = sqrtf(MPU6500_Data.Accel_X*MPU6500_Data.Accel_X + MPU6500_Data.Accel_Y*MPU6500_Data.Accel_Y + MPU6500_Data.Accel_Z*MPU6500_Data.Accel_Z);
    if (refMag < 0.1f || curMag < 0.1f) return -1.0f;
    cosine = dot/(refMag*curMag);
    if (cosine > 1.0f) cosine=1.0f;
    if (cosine < -1.0f) cosine=-1.0f;
    return acosf(cosine)*57.2957795f;
}
