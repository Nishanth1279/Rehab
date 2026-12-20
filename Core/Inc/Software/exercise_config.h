#ifndef EXERCISE_CONFIG_H
#define EXERCISE_CONFIG_H
#include <stdint.h>
typedef enum { AXIS_X = 0, AXIS_Y = 1, AXIS_Z = 2 } ExerciseAxis_t;
typedef struct
{
    char id[4];
    char name[24];
    ExerciseAxis_t initialAxis;
    float initialAxisMinG;
    float initialAxisMaxG;
    float otherAxisMaxG;
    float targetMinDeg;
    float targetMaxDeg;
    float movementStartDeg;
    float returnDeg;
    uint8_t defaultRepetitions;
} ExerciseConfig_t;
uint8_t ExerciseConfig_LoadPreset(const char *id, ExerciseConfig_t *config);
uint8_t ExerciseConfig_ValidatePosture(const ExerciseConfig_t *config,
                                       float x, float y, float z);
const char *ExerciseConfig_AxisName(ExerciseAxis_t axis);
#endif
