
#include "common_future.h"

void futureComplete(FutureContext *future, rc_t futureRc)
{
    if (future == nullptr)
    {
        return;
    }

    future->rc = futureRc;

    if (future->callback != nullptr)
    {
        future->callback(future->data, futureRc);
    }

    future->isComplete = true;
}

void futureReset(FutureContext *future)
{
    future->callback = nullptr;
    future->data = nullptr;
    future->rc = 0;
    future->isComplete = false;
}
