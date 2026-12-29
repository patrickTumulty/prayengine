
#include "common_future.h"

void futureComplete(FutureContext *future, rc_t futureRc)
{
    if (future == NULL)
    {
        return;
    }

    future->rc = futureRc;

    if (future->callback != NULL)
    {
        future->callback(future->data, futureRc);
    }

    future->isComplete = true;
}

void futureReset(FutureContext *future)
{
    future->callback = NULL;
    future->data = NULL;
    future->rc = 0;
    future->isComplete = false;
}
