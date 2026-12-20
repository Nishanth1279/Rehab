#ifndef SENSOR_PROCESSING_H
#define SENSOR_PROCESSING_H
#include "Software/exercise_config.h"
#include <stdint.h>
uint8_t SensorProcessing_CheckStablePosture(const ExerciseConfig_t *config);
uint8_t SensorProcessing_Calibrate(void);
float SensorProcessing_GetRelativeAngle(void);
#endif
