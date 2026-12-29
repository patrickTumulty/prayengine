#include "common_types.h"
#include "prayevents_tests.h"
#include "praytimer.h"
#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>
#include <time.h>

static TimerContext timers;
static int calls[8];
static int callsCount = 0;

static int initTimers(void)
{
    callsCount = 0;
    return prayTimerContextInit(&timers) == RC_OK ? 0 : -1;
}

static void sleepMS(int ms)
{
    nanosleep(&(struct timespec){.tv_nsec = ms * 1000000L}, NULL);
}

static void recordCall(void *data)
{
    calls[callsCount++] = *(int *)data;
}

static void repeat(void *data)
{
    recordCall(data);
    prayTimerDelayCallback(&timers, 0, repeat, data);
}

static void cancelAll(void *data)
{
    recordCall(data);
    prayTimerCancelAll(&timers);
}

static void testCallbacksRunOnceInDueOrder(void)
{
    initTimers();
    int first = 1;
    int second = 2;
    int never = 3;
    CU_ASSERT_EQUAL(prayTimerDelayCallback(&timers, 60000, recordCall, &never), RC_OK);
    CU_ASSERT_EQUAL(prayTimerDelayCallback(&timers, 20, recordCall, &second), RC_OK);
    CU_ASSERT_EQUAL(prayTimerDelayCallback(&timers, 10, recordCall, &first), RC_OK);

    sleepMS(30);
    prayTimerTick(&timers);
    prayTimerTick(&timers);
    CU_ASSERT_EQUAL_FATAL(callsCount, 2);
    CU_ASSERT_EQUAL(calls[0], 1);
    CU_ASSERT_EQUAL(calls[1], 2);

    CU_ASSERT_EQUAL(prayTimerContextDestroy(&timers), RC_STILL_IN_USE);
    CU_ASSERT_EQUAL(prayTimerCancelAll(&timers), RC_OK);
    CU_ASSERT_EQUAL(prayTimerContextDestroy(&timers), RC_OK);
}

static void testCallbackCanRepeatItself(void)
{
    initTimers();
    int value = 1;
    prayTimerDelayCallback(&timers, 0, repeat, &value);
    for (int tick = 1; tick <= 5; tick++)
    {
        prayTimerTick(&timers);
        CU_ASSERT_EQUAL(callsCount, tick);
    }
    prayTimerCancelAll(&timers);
    CU_ASSERT_EQUAL(prayTimerContextDestroy(&timers), RC_OK);
}

static void testCallbackCanCancelTimers(void)
{
    initTimers();
    int value = 1;
    prayTimerDelayCallback(&timers, 0, cancelAll, &value);
    prayTimerDelayCallback(&timers, 0, recordCall, &value);
    prayTimerTick(&timers);
    CU_ASSERT_EQUAL(callsCount, 1);
    CU_ASSERT_EQUAL(prayTimerContextDestroy(&timers), RC_OK);
}

static void testBadTimerInput(void)
{
    initTimers();
    CU_ASSERT_EQUAL(prayTimerDelayCallback(&timers, -1, recordCall, NULL), RC_BAD_INPUT_ARG);
    CU_ASSERT_EQUAL(prayTimerDelayCallback(&timers, 0, NULL, NULL), RC_BAD_INPUT_ARG);
    CU_ASSERT_EQUAL(prayTimerContextDestroy(&timers), RC_OK);
}

void registerPrayTimerTests(void)
{
    CU_pSuite suite = CU_add_suite("Pray Timer Tests", NULL, NULL);
    CU_add_test(suite, "Callbacks Run Once In Due Order", testCallbacksRunOnceInDueOrder);
    CU_add_test(suite, "Callback Can Repeat Itself", testCallbackCanRepeatItself);
    CU_add_test(suite, "Callback Can Cancel Timers", testCallbackCanCancelTimers);
    CU_add_test(suite, "Bad Timer Input", testBadTimerInput);
}
