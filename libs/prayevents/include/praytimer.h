
#ifndef PRAYTIMER_H
#define PRAYTIMER_H

#include "common_types.h"

typedef struct
{
    void *internal;
} TimerContext;

typedef void (*TimerCallback)(void *data);

rc_t prayTimerContextInit(TimerContext *context);
rc_t prayTimerContextDestroy(TimerContext *context);
rc_t prayTimerTick(TimerContext *context);
rc_t prayTimerDelayCallback(TimerContext *context, int delayMS, TimerCallback callback, void *data);
rc_t prayTimerCancelAll(TimerContext *context);

#endif // PRAYTIMER_H
