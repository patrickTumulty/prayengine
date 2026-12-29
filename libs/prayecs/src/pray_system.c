
#include "pray_system.h"
#include "praystats.h"
#include "standard_array_list.h"
#include "tmem.h"

void praySystemNoop(void)
{
    // no-op
}

SystemsContext *praySystemsContextNew()
{
    SystemsContext *context = tmemcalloc(1, sizeof(SystemsContext));
    praySystemsContextInit(context);
    return context;
}

void praySystemsContextFree(SystemsContext *context)
{
    praySystemsContextDestroy(context);
    tmemfree(context);
}

void praySystemsContextInit(SystemsContext *context)
{
    array_list_init(&context->systems, 0, sizeof(System));
}

void praySystemsContextDestroy(SystemsContext *context)
{
    array_list_free(context->systems);
    context->systems = nullptr;
}

/**
 * @brief Remove all systems. The context stays usable.
 */
void praySystemsContextClear(SystemsContext *context)
{
    array_list_clear(context->systems);
}

#define SET_NOOP_IF_NULL(A) (A) = (A) != nullptr ? (A) : praySystemNoop

rc_t praySystemsRegister(SystemsContext *context, System system)
{
    SET_NOOP_IF_NULL(system.init);
    SET_NOOP_IF_NULL(system.start);
    SET_NOOP_IF_NULL(system.stop);
    SET_NOOP_IF_NULL(system.destroy);
    SET_NOOP_IF_NULL(system.gameUpdate);
    SET_NOOP_IF_NULL(system.fixedUpdate);
    SET_NOOP_IF_NULL(system.lateUpdate);
    SET_NOOP_IF_NULL(system.renderPrepare);
    SET_NOOP_IF_NULL(system.renderUpdateScreenSpace);
    SET_NOOP_IF_NULL(system.renderUpdateWorldSpace);
    return array_list_append(context->systems, &system);
}

void praySystemsRunInit(SystemsContext *context)
{
    for (int i = 0; i < array_list_get_length(context->systems); i++)
    {
        System *system = array_list_get_element(context->systems, i);
        system->init();
    }
}

void praySystemsRunDestroy(SystemsContext *context)
{
    for (int i = 0; i < array_list_get_length(context->systems); i++)
    {
        System *system = array_list_get_element(context->systems, i);
        system->destroy();
    }
}

void praySystemsRunStart(SystemsContext *context)
{
    for (int i = 0; i < array_list_get_length(context->systems); i++)
    {
        System *system = array_list_get_element(context->systems, i);
        system->start();
    }
}

void praySystemsRunStop(SystemsContext *context)
{
    for (int i = 0; i < array_list_get_length(context->systems); i++)
    {
        System *system = array_list_get_element(context->systems, i);
        system->stop();
    }
}

// Systems that do nothing here are left out of the stats
static void runMeasured(const System *system, Callback callback, void (*begin)(const char *name))
{
    if (callback == praySystemNoop)
    {
        return;
    }
    begin(system->name);
    callback();
    prayStatsEnd();
}

void praySystemsRunGameUpdate(SystemsContext *context)
{
    for (int i = 0; i < array_list_get_length(context->systems); i++)
    {
        System *system = array_list_get_element(context->systems, i);
        runMeasured(system, system->gameUpdate, prayStatsBegin);
    }
}

void praySystemsRunFixedUpdate(SystemsContext *context)
{
    for (int i = 0; i < array_list_get_length(context->systems); i++)
    {
        System *system = array_list_get_element(context->systems, i);
        runMeasured(system, system->fixedUpdate, prayStatsBegin);
    }
}

void praySystemsRunLateUpdate(SystemsContext *context)
{
    for (int i = 0; i < array_list_get_length(context->systems); i++)
    {
        System *system = array_list_get_element(context->systems, i);
        runMeasured(system, system->lateUpdate, prayStatsBegin);
    }
}

void praySystemsRunRenderPrepare(SystemsContext *context)
{
    for (int i = 0; i < array_list_get_length(context->systems); i++)
    {
        System *system = array_list_get_element(context->systems, i);
        runMeasured(system, system->renderPrepare, prayStatsBeginGpu);
    }
}

void praySystemsRunRenderUpdateWorldSpace(SystemsContext *context)
{
    for (int i = 0; i < array_list_get_length(context->systems); i++)
    {
        System *system = array_list_get_element(context->systems, i);
        runMeasured(system, system->renderUpdateWorldSpace, prayStatsBeginGpu);
    }
}

void praySystemsRunRenderUpdateScreenSpace(SystemsContext *context)
{
    for (int i = 0; i < array_list_get_length(context->systems); i++)
    {
        System *system = array_list_get_element(context->systems, i);
        runMeasured(system, system->renderUpdateScreenSpace, prayStatsBeginGpu);
    }
}
