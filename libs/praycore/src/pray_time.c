
#include "pray_time.h"
#include "common_utils.h"

typedef struct
{
    float scale;
    float delta;
    float fixedDelta;
    float unsimulated; // Always less than a step after prayTimeAdvance
} GameTime;

static GameTime gameTime = {.scale = 1, .fixedDelta = 1.0f / 60};

void prayTimeStart(int stepsPerSecond)
{
    gameTime = (GameTime){.scale = 1, .fixedDelta = 1 / (float)stepsPerSecond};
}

int prayTimeAdvance(float frameSeconds)
{
    // Or a slow frame would need so many steps that the next one is slow too
    constexpr float LONGEST_FRAME = 0.1f;
    gameTime.delta = MIN(frameSeconds, LONGEST_FRAME) * gameTime.scale;
    gameTime.unsimulated += gameTime.delta;
    int steps = 0;
    while (gameTime.unsimulated >= gameTime.fixedDelta)
    {
        gameTime.unsimulated -= gameTime.fixedDelta;
        steps++;
    }
    return steps;
}

float prayTimeDelta()
{
    return gameTime.delta;
}

float prayTimeFixedDelta()
{
    return gameTime.fixedDelta;
}

float prayTimeStepProgress()
{
    return gameTime.unsimulated / gameTime.fixedDelta;
}

void prayTimeSetScale(float scale)
{
    gameTime.scale = MAX(scale, 0);
}

float prayTimeGetScale()
{
    return gameTime.scale;
}
