#ifndef EXERCISE_LOGIC_H
#define EXERCISE_LOGIC_H
#include "Software/exercise_config.h"
#include <stdint.h>
typedef enum { REP_EVENT_NONE=0, REP_EVENT_UNDER=1, REP_EVENT_TARGET=2, REP_EVENT_OVER=3 } RepEvent_t;
void ExerciseLogic_Init(const ExerciseConfig_t *config, uint8_t target);
RepEvent_t ExerciseLogic_Update(float angleDeg);
uint8_t ExerciseLogic_GetCount(void);
uint8_t ExerciseLogic_GetTarget(void);
uint16_t ExerciseLogic_GetUnderCount(void);
uint16_t ExerciseLogic_GetOverCount(void);
float ExerciseLogic_GetMaxAngle(void);
float ExerciseLogic_GetLastPeakAngle(void);
uint8_t ExerciseLogic_IsComplete(void);
#endif
