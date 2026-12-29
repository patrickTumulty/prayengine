
#include "prayevents_tests.h"
#include "common_types.h"
#include "prayevents.h"
#include "tmem.h"
#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>
#include <stdio.h>

typedef enum
{
    EVENT_A = 0,
    EVENT_B = 1,
    EVENT_C = 2,
} TestEvent;

typedef struct
{
    char word[25];
    char character;
} DataA;

typedef struct
{
    u32 num1;
    u32 num2;
} DataB;

static int eventHandlerACount = 0;
static int eventHandlerBCount = 0;
static int eventHandlerCCount = 0;
static int secondHandlerCount = 0;
static int thirdHandlerCount = 0;

static void clearEventCounters(void)
{
    eventHandlerACount = 0;
    eventHandlerBCount = 0;
    eventHandlerCCount = 0;
    secondHandlerCount = 0;
    thirdHandlerCount = 0;
}

void handleEventA(Event *event)
{
    CU_ASSERT_PTR_NOT_NULL_FATAL(event);
    CU_ASSERT_PTR_NOT_NULL_FATAL(event->internal);
    CU_ASSERT_PTR_NOT_NULL_FATAL(event->eventData);
    CU_ASSERT_EQUAL_FATAL(event->eventID, EVENT_A);
    CU_ASSERT_EQUAL_FATAL(event->eventDataLen, sizeof(DataA));

    if (event->eventID == EVENT_A)
    {
        eventHandlerACount++;
    }
}

void handleEventB(Event *event)
{
    CU_ASSERT_PTR_NOT_NULL_FATAL(event);
    CU_ASSERT_PTR_NOT_NULL_FATAL(event->internal);
    CU_ASSERT_PTR_NOT_NULL_FATAL(event->eventData);
    CU_ASSERT_EQUAL_FATAL(event->eventID, EVENT_B);
    CU_ASSERT_TRUE_FATAL(event->eventDataLen >= sizeof(DataB));

    if (event->eventID == EVENT_B)
    {
        eventHandlerBCount++;
    }
}

void handleEventC(Event *event)
{
    CU_ASSERT_PTR_NOT_NULL_FATAL(event);
    CU_ASSERT_PTR_NOT_NULL_FATAL(event->internal);
    CU_ASSERT_PTR_NULL_FATAL(event->eventData);
    CU_ASSERT_EQUAL_FATAL(event->eventID, EVENT_C);
    CU_ASSERT_EQUAL_FATAL(event->eventDataLen, 0);

    if (event->eventID == EVENT_C)
    {
        eventHandlerCCount++;
    }
}

void handleEventASecond(Event *event)
{
    CU_ASSERT_PTR_NOT_NULL_FATAL(event);
    CU_ASSERT_EQUAL_FATAL(event->eventID, EVENT_A);
    secondHandlerCount++;
}

void handleEventAThird(Event *event)
{
    CU_ASSERT_PTR_NOT_NULL_FATAL(event);
    CU_ASSERT_EQUAL_FATAL(event->eventID, EVENT_A);
    thirdHandlerCount++;
    prayEventConsume(event);
}

static void testMultipleHandlersOnSameEvent(void)
{
    clearEventCounters();

    prayEventsInit();

    rc_t rc = prayEventsRegisterHandler(EVENT_A, handleEventA);
    CU_ASSERT_EQUAL(rc, RC_OK);
    rc = prayEventsRegisterHandler(EVENT_A, handleEventASecond);
    CU_ASSERT_EQUAL(rc, RC_OK);
    rc = prayEventsRegisterHandler(EVENT_A, handleEventAThird);
    CU_ASSERT_EQUAL(rc, RC_OK);

    Event *eventA = prayEventsGetEvent(EVENT_A, sizeof(DataA));
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventA);

    prayEventsPostEvent(eventA);

    CU_ASSERT_EQUAL_FATAL(eventHandlerACount, 1);
    CU_ASSERT_EQUAL_FATAL(secondHandlerCount, 1);
    CU_ASSERT_EQUAL_FATAL(thirdHandlerCount, 1);

    Event *eventA2 = prayEventsGetEvent(EVENT_A, sizeof(DataA));
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventA2);

    prayEventsPostEvent(eventA2);

    CU_ASSERT_EQUAL_FATAL(eventHandlerACount, 2);
    CU_ASSERT_EQUAL_FATAL(secondHandlerCount, 2);
    CU_ASSERT_EQUAL_FATAL(thirdHandlerCount, 2);

    prayEventsDestroy();

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

static void testEventConsumeStopsHandlerChain(void)
{
    clearEventCounters();

    prayEventsInit();

    rc_t rc = prayEventsRegisterHandler(EVENT_A, handleEventA);
    CU_ASSERT_EQUAL(rc, RC_OK);

    Event *eventA = prayEventsGetEvent(EVENT_A, sizeof(DataA));
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventA);

    DataA *dataA = eventA->eventData;
    snprintf(dataA->word, sizeof(dataA->word), "Test");
    dataA->character = 't';

    prayEventConsume(eventA);
    prayEventsPostEvent(eventA);

    CU_ASSERT_EQUAL_FATAL(eventHandlerACount, 1);

    prayEventsDestroy();
}

static void testEventHandlersCalled(void)
{
    clearEventCounters();

    prayEventsInit();

    rc_t rc = prayEventsRegisterHandler(EVENT_A, handleEventA);
    CU_ASSERT_EQUAL(rc, RC_OK);
    rc = prayEventsRegisterHandler(EVENT_B, handleEventB);
    CU_ASSERT_EQUAL(rc, RC_OK);

    Event *eventA = prayEventsGetEvent(EVENT_A, sizeof(DataA));
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventA);
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventA->internal);
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventA->eventData);
    CU_ASSERT_EQUAL_FATAL(eventA->eventID, EVENT_A);
    CU_ASSERT_EQUAL_FATAL(eventA->eventDataLen, sizeof(DataA));

    DataA *dataA = eventA->eventData;
    snprintf(dataA->word, sizeof(dataA->word), "Hello!!!");
    dataA->character = 'a';

    prayEventsPostEvent(eventA);

    Event *eventB = prayEventsGetEvent(EVENT_B, sizeof(DataB));
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventB);
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventB->internal);
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventB->eventData);
    CU_ASSERT_EQUAL_FATAL(eventB->eventID, EVENT_B);
    CU_ASSERT_TRUE_FATAL(eventB->eventDataLen >= sizeof(DataB));

    Event *eventB2 = prayEventsGetEvent(EVENT_B, sizeof(DataB));
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventB2);
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventB2->internal);
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventB2->eventData);
    CU_ASSERT_EQUAL_FATAL(eventB2->eventID, EVENT_B);
    CU_ASSERT_TRUE_FATAL(eventB2->eventDataLen >= sizeof(DataB));

    CU_ASSERT_PTR_NOT_EQUAL_FATAL(eventB, eventB2);

    prayEventsPostEvent(eventB);
    prayEventsPostEvent(eventB2);

    Event *eventC = prayEventsGetEvent(EVENT_C, 0);
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventC);
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventC->internal);
    if (eventC->eventData == NULL)
    {
        CU_ASSERT_TRUE_FATAL(eventC->eventDataLen == 0);
    }
    CU_ASSERT_TRUE_FATAL(eventC->eventDataLen >= 0);
    CU_ASSERT_EQUAL_FATAL(eventC->eventID, EVENT_C);
    CU_ASSERT_TRUE_FATAL(eventC->eventDataLen >= 0);

    prayEventsPostEvent(eventC);

    CU_ASSERT_EQUAL_FATAL(eventHandlerACount, 1);
    CU_ASSERT_EQUAL_FATAL(eventHandlerBCount, 2);
    CU_ASSERT_EQUAL_FATAL(eventHandlerCCount, 0);

    rc = prayEventsUnregisterHandler(EVENT_B, handleEventC);
    CU_ASSERT_EQUAL(rc, RC_NOT_FOUND);

    eventB = prayEventsGetEvent(EVENT_B, sizeof(DataB));
    prayEventsPostEvent(eventB);

    CU_ASSERT_EQUAL_FATAL(eventHandlerBCount, 3);

    rc = prayEventsUnregisterHandler(EVENT_B, handleEventB);
    CU_ASSERT_EQUAL(rc, RC_OK);

    eventB = prayEventsGetEvent(EVENT_B, sizeof(DataB));
    prayEventsPostEvent(eventB);

    CU_ASSERT_EQUAL_FATAL(eventHandlerBCount, 3);

    prayEventsDestroy();

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

static void testEventReuseAndMemoryManagement(void)
{
    prayEventsInit();

    Event *eventA1 = prayEventsGetEvent(EVENT_A, sizeof(DataA));
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventA1);
    void *firstEventPtr = eventA1;

    prayEventsPostEvent(eventA1);

    Event *eventA2 = prayEventsGetEvent(EVENT_A, sizeof(DataA));
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventA2);
    CU_ASSERT_PTR_EQUAL(firstEventPtr, eventA2);

    Event *eventLarger = prayEventsGetEvent(EVENT_A, sizeof(DataA) * 2);
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventLarger);
    CU_ASSERT_TRUE(eventLarger->eventDataLen >= sizeof(DataA) * 2);

    prayEventsPostEvent(eventA2);
    prayEventsPostEvent(eventLarger);

    Event *eventSmaller = prayEventsGetEvent(EVENT_A, sizeof(DataA));
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventSmaller);
    CU_ASSERT_TRUE(eventSmaller->eventDataLen >= sizeof(DataA));

    prayEventsPostEvent(eventSmaller);

    prayEventsDestroy();

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

static void testPostEventWithNoListeners(void)
{
    prayEventsInit();

    Event *eventA = prayEventsGetEvent(EVENT_A, sizeof(DataA));
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventA);

    rc_t rc = prayEventsPostEvent(eventA);
    CU_ASSERT_EQUAL(rc, RC_NOT_FOUND);

    prayEventsDestroy();

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

static void testDuplicateHandlerRegistration(void)
{
    clearEventCounters();

    prayEventsInit();

    rc_t rc = prayEventsRegisterHandler(EVENT_A, handleEventA);
    CU_ASSERT_EQUAL(rc, RC_OK);

    rc = prayEventsRegisterHandler(EVENT_A, handleEventA);
    CU_ASSERT_EQUAL(rc, RC_OK);

    Event *eventA = prayEventsGetEvent(EVENT_A, sizeof(DataA));
    CU_ASSERT_PTR_NOT_NULL_FATAL(eventA);

    prayEventsPostEvent(eventA);

    CU_ASSERT_EQUAL_FATAL(eventHandlerACount, 2);

    prayEventsDestroy();

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

static void testInitDestroyMultipleTimes(void)
{
    rc_t rc = prayEventsInit();
    CU_ASSERT_EQUAL(rc, RC_OK);

    rc = prayEventsInit();
    CU_ASSERT_EQUAL(rc, RC_ALREADY_DONE);

    rc = prayEventsDestroy();
    CU_ASSERT_EQUAL(rc, RC_OK);

    rc = prayEventsInit();
    CU_ASSERT_EQUAL(rc, RC_OK);

    rc = prayEventsDestroy();
    CU_ASSERT_EQUAL(rc, RC_OK);

    TMemStats stats = tMemGetStats();
    CU_ASSERT_EQUAL(stats.current, 0);
}

static int selfRemovingHandlerCount = 0;
static int registeringHandlerCount = 0;

static void handleEventAOnce(Event *event)
{
    selfRemovingHandlerCount++;
    CU_ASSERT_EQUAL(prayEventsUnregisterHandler(EVENT_A, handleEventAOnce), RC_OK);
}

static void handleEventAByRegisteringAnother(Event *event)
{
    registeringHandlerCount++;
    prayEventsRegisterHandler(EVENT_A, handleEventASecond);
}

static void handleEventAByPostingAgainOnce(Event *event)
{
    prayEventsUnregisterHandler(EVENT_A, handleEventAByPostingAgainOnce);
    prayEventsPostEvent(prayEventsGetEvent(EVENT_A, sizeof(DataA)));
}

static rc_t postEventA(void)
{
    Event *event = prayEventsGetEvent(EVENT_A, sizeof(DataA));
    CU_ASSERT_PTR_NOT_NULL_FATAL(event);
    return prayEventsPostEvent(event);
}

static void testHandlerUnregistersItself(void)
{
    clearEventCounters();
    selfRemovingHandlerCount = 0;
    prayEventsInit();

    prayEventsRegisterHandler(EVENT_A, handleEventAOnce);
    prayEventsRegisterHandler(EVENT_A, handleEventA);
    prayEventsRegisterHandler(EVENT_A, handleEventASecond);

    CU_ASSERT_EQUAL(postEventA(), RC_OK);
    CU_ASSERT_EQUAL(selfRemovingHandlerCount, 1);
    CU_ASSERT_EQUAL(eventHandlerACount, 1);
    CU_ASSERT_EQUAL(secondHandlerCount, 1);

    CU_ASSERT_EQUAL(postEventA(), RC_OK);
    CU_ASSERT_EQUAL(selfRemovingHandlerCount, 1);
    CU_ASSERT_EQUAL(eventHandlerACount, 2);
    CU_ASSERT_EQUAL(secondHandlerCount, 2);

    prayEventsDestroy();
}

static void testOnlyHandlerUnregistersItself(void)
{
    selfRemovingHandlerCount = 0;
    prayEventsInit();

    prayEventsRegisterHandler(EVENT_A, handleEventAOnce);
    CU_ASSERT_EQUAL(postEventA(), RC_OK);
    CU_ASSERT_EQUAL(postEventA(), RC_NOT_FOUND);
    CU_ASSERT_EQUAL(selfRemovingHandlerCount, 1);

    prayEventsRegisterHandler(EVENT_A, handleEventAOnce);
    CU_ASSERT_EQUAL(postEventA(), RC_OK);
    CU_ASSERT_EQUAL(selfRemovingHandlerCount, 2);

    prayEventsDestroy();
}

static void testUnregisterKeepsHandlerOrder(void)
{
    clearEventCounters();
    prayEventsInit();

    prayEventsRegisterHandler(EVENT_A, handleEventA);
    prayEventsRegisterHandler(EVENT_A, handleEventASecond);
    prayEventsRegisterHandler(EVENT_A, handleEventAThird); // Consumes the event
    prayEventsUnregisterHandler(EVENT_A, handleEventA);

    postEventA();
    CU_ASSERT_EQUAL(eventHandlerACount, 0);
    CU_ASSERT_EQUAL(secondHandlerCount, 1);
    CU_ASSERT_EQUAL(thirdHandlerCount, 1);

    prayEventsDestroy();
}

static void testHandlerRegisteredDuringEventWaitsForNextEvent(void)
{
    clearEventCounters();
    registeringHandlerCount = 0;
    prayEventsInit();

    prayEventsRegisterHandler(EVENT_A, handleEventAByRegisteringAnother);
    postEventA();
    CU_ASSERT_EQUAL(registeringHandlerCount, 1);
    CU_ASSERT_EQUAL(secondHandlerCount, 0);

    postEventA();
    CU_ASSERT_EQUAL(secondHandlerCount, 1);

    prayEventsDestroy();
}

static void testUnregisterThenPostFromHandler(void)
{
    clearEventCounters();
    prayEventsInit();

    prayEventsRegisterHandler(EVENT_A, handleEventAByPostingAgainOnce);
    prayEventsRegisterHandler(EVENT_A, handleEventA);
    prayEventsRegisterHandler(EVENT_A, handleEventASecond);
    postEventA();
    CU_ASSERT_EQUAL(eventHandlerACount, 2);
    CU_ASSERT_EQUAL(secondHandlerCount, 2);

    prayEventsDestroy();
}

void registerPrayEventsTests(void)
{
    CU_pSuite suite = CU_add_suite("Pray Events Tests", NULL, NULL);

    CU_add_test(suite, "Test Event Handler", testEventHandlersCalled);
    CU_add_test(suite, "Test Event Consume Stops Handler Chain", testEventConsumeStopsHandlerChain);
    CU_add_test(suite, "Test Event Reuse And Memory Management", testEventReuseAndMemoryManagement);
    CU_add_test(suite, "Test Multiple Handlers On Same Event", testMultipleHandlersOnSameEvent);
    CU_add_test(suite, "Test Post Event With No Listeners", testPostEventWithNoListeners);
    CU_add_test(suite, "Test Duplicate Handler Registration", testDuplicateHandlerRegistration);
    CU_add_test(suite, "Test Init Destroy Multiple Times", testInitDestroyMultipleTimes);
    CU_add_test(suite, "Test Handler Unregisters Itself", testHandlerUnregistersItself);
    CU_add_test(suite, "Test Only Handler Unregisters Itself", testOnlyHandlerUnregistersItself);
    CU_add_test(suite, "Test Unregister Keeps Handler Order", testUnregisterKeepsHandlerOrder);
    CU_add_test(suite, "Test Handler Registered During Event Waits", testHandlerRegisteredDuringEventWaitsForNextEvent);
    CU_add_test(suite, "Test Unregister Then Post From Handler", testUnregisterThenPostFromHandler);
}
