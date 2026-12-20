#include "Software/exercise_config.h"
#include <math.h>
#include <string.h>

uint8_t ExerciseConfig_LoadPreset(const char *id, ExerciseConfig_t *config)
{
    if (id == NULL || config == NULL) return 0U;
    memset(config, 0, sizeof(*config));
    config->initialAxisMinG = 0.60f;
    config->initialAxisMaxG = 1.30f;
    config->otherAxisMaxG = 0.50f;
    config->targetMinDeg = 60.0f;
    config->movementStartDeg = 20.0f;
    config->returnDeg = 10.0f;
    config->defaultRepetitions = 10U;

    if (strcmp(id, "E1") == 0)
    {
        strcpy(config->id, "E1");
        strcpy(config->name, "TABLE ARM");
        config->initialAxis = AXIS_Z;
        config->targetMaxDeg = 100.0f;
        return 1U;
    }
    if (strcmp(id, "E2") == 0)
    {
        strcpy(config->id, "E2");
        strcpy(config->name, "FREE ARM");
        config->initialAxis = AXIS_Y;
        config->targetMaxDeg = 150.0f;
        return 1U;
    }
    return 0U;
}

uint8_t ExerciseConfig_ValidatePosture(const ExerciseConfig_t *c,
                                       float x, float y, float z)
{
    float dominant, other1, other2;
    if (c == NULL) return 0U;
    x = fabsf(x); y = fabsf(y); z = fabsf(z);
    if (c->initialAxis == AXIS_X) { dominant=x; other1=y; other2=z; }
    else if (c->initialAxis == AXIS_Y) { dominant=y; other1=x; other2=z; }
    else { dominant=z; other1=x; other2=y; }
    return (dominant >= c->initialAxisMinG &&
            dominant <= c->initialAxisMaxG &&
            other1 < c->otherAxisMaxG &&
            other2 < c->otherAxisMaxG) ? 1U : 0U;
}

const char *ExerciseConfig_AxisName(ExerciseAxis_t axis)
{
    if (axis == AXIS_X) return "X";
    if (axis == AXIS_Y) return "Y";
    return "Z";
}
