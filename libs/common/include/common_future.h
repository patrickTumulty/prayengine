
#ifndef COMMON_FUTURE_H
#define COMMON_FUTURE_H

#include "common_types.h"
#include "common_utils.h"

typedef void (*FutureCB)(void *data, rc_t rc);

typedef struct
{
    bool isStarted;
    bool isComplete;
    rc_t rc;
    void *data;
    FutureCB callback;
} FutureContext;

void futureComplete(FutureContext *future, rc_t futureRc);
void futureReset(FutureContext *future);

#endif // COMMON_FUTURE_H
