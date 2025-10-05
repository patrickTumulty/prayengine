
#ifndef COMMON_FUTURE_H
#define COMMON_FUTURE_H

#include "common_types.h"
#include "common_utils.h"

typedef void(*FutureCB)(void *data, Rc rc);

typedef struct {
    bool isStarted;
    bool isComplete;
    Rc rc;
    void *data;
    FutureCB callback;
} FutureContext;

void futureComplete(FutureContext *future, Rc futureRc);
void futureReset(FutureContext *future);

#endif // COMMON_FUTURE_H
