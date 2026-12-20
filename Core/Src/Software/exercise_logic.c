#include "Software/exercise_logic.h"

static const ExerciseConfig_t *activeConfig;
static uint8_t targetReps, goodReps;
static uint16_t underReps, overReps;
static uint8_t movementActive;
static float maxAngle, lastPeakAngle;

void ExerciseLogic_Init(const ExerciseConfig_t *config, uint8_t target)
{
    activeConfig=config;
    targetReps=(target>=1U && target<=99U)?target:10U;
    goodReps=0U; underReps=0U; overReps=0U;
    movementActive=0U; maxAngle=0.0f; lastPeakAngle=0.0f;
}

RepEvent_t ExerciseLogic_Update(float angleDeg)
{
    RepEvent_t event=REP_EVENT_NONE;
    if (activeConfig==0 || angleDeg<0.0f) return event;
    if (!movementActive && angleDeg>=activeConfig->movementStartDeg)
    {
        movementActive=1U;
        maxAngle=angleDeg;
    }
    if (movementActive)
    {
        if (angleDeg>maxAngle) maxAngle=angleDeg;
        if (angleDeg<=activeConfig->returnDeg)
        {
            lastPeakAngle=maxAngle;
            if (maxAngle<activeConfig->targetMinDeg)
            { underReps++; event=REP_EVENT_UNDER; }
            else if (maxAngle<=activeConfig->targetMaxDeg)
            { if (goodReps<99U) goodReps++; event=REP_EVENT_TARGET; }
            else
            { overReps++; event=REP_EVENT_OVER; }
            movementActive=0U;
            maxAngle=0.0f;
        }
    }
    return event;
}
uint8_t ExerciseLogic_GetCount(void){return goodReps;}
uint8_t ExerciseLogic_GetTarget(void){return targetReps;}
uint16_t ExerciseLogic_GetUnderCount(void){return underReps;}
uint16_t ExerciseLogic_GetOverCount(void){return overReps;}
float ExerciseLogic_GetMaxAngle(void){return maxAngle;}
float ExerciseLogic_GetLastPeakAngle(void){return lastPeakAngle;}
uint8_t ExerciseLogic_IsComplete(void){return (goodReps>=targetReps)?1U:0U;}
