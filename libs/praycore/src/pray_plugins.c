
#include "pray_plugins.h"
#include "logging_facade.h"
#include "praystats.h"
#include "standard_array_list.h"

typedef struct
{
    PrayPlugin plugin;
    PrayInputMapId inputMap;
    bool isInScene;
} Entry;

typedef struct
{
    array_list_t entries; // NULL until there is one
    SystemsContext systems;
    bool isRunning;
} Plugins;

static Plugins plugins = {0};

static int countEntries(void)
{
    return plugins.entries != NULL ? array_list_get_length(plugins.entries) : 0;
}

static Entry *entryAt(int index)
{
    return array_list_get_element(plugins.entries, index);
}

static void runIfSet(Callback callback)
{
    if (callback != NULL)
    {
        callback();
    }
}

/**
 * @return RC_OK, or an error if the engine runs already or there is no memory
 */
rc_t prayPluginsAdd(PrayPlugin plugin)
{
    if (plugins.isRunning)
    {
        lfLogError("Plugins have to be registered before prayEngineRun, and %s wasn't", plugin.system.name);
        return RC_BAD_INPUT_ARG;
    }
    if (plugins.entries == NULL)
    {
        array_list_init(&plugins.entries, 0, sizeof(Entry));
        praySystemsContextInit(&plugins.systems);
    }
    if (plugin.input.layer < PRAY_INPUT_PLUGIN)
    {
        plugin.input.layer = PRAY_INPUT_PLUGIN;
    }
    Entry entry = {.plugin = plugin};
    return array_list_append(plugins.entries, &entry);
}

void prayPluginsInit(void)
{
    plugins.isRunning = true;
    for (int i = 0; i < countEntries(); i++)
    {
        Entry *entry = entryAt(i);
        lfLogInfo("Starting plugin %s", entry->plugin.system.name);
        if (entry->plugin.input.count > 0)
        {
            entry->inputMap = prayInputRegister(entry->plugin.input);
            prayInputSetActive(entry->inputMap, false);
        }
        runIfSet(entry->plugin.system.init);
    }
}

void prayPluginsDestroy(void)
{
    // The other way round, because later ones may use earlier ones
    for (int i = countEntries() - 1; i >= 0 && plugins.isRunning; i--)
    {
        Entry *entry = entryAt(i);
        runIfSet(entry->plugin.system.destroy);
        prayInputUnregister(entry->inputMap);
    }
    if (plugins.entries != NULL)
    {
        praySystemsContextDestroy(&plugins.systems);
        array_list_free(plugins.entries);
    }
    plugins = (Plugins){0};
}

void prayPluginsEnterScene(const Scene *scene)
{
    for (int i = 0; i < countEntries(); i++)
    {
        Entry *entry = entryAt(i);
        entry->isInScene = entry->plugin.isWanted == NULL || entry->plugin.isWanted(scene);
        prayInputSetActive(entry->inputMap, entry->isInScene);
        if (entry->isInScene)
        {
            praySystemsRegister(&plugins.systems, entry->plugin.system);
        }
    }
    praySystemsRunStart(prayPluginsSystems());
}

void prayPluginsLeaveScene(void)
{
    praySystemsRunStop(prayPluginsSystems());
    for (int i = 0; i < countEntries(); i++)
    {
        entryAt(i)->isInScene = false;
        prayInputSetActive(entryAt(i)->inputMap, false);
    }
    if (plugins.entries != NULL)
    {
        praySystemsContextClear(&plugins.systems);
    }
}

SystemsContext *prayPluginsSystems(void)
{
    return &plugins.systems;
}

bool prayPluginsHoldScene(void)
{
    for (int i = 0; i < countEntries(); i++)
    {
        const Entry *entry = entryAt(i);
        if (entry->isInScene && entry->plugin.holdsScene != NULL && entry->plugin.holdsScene())
        {
            return true;
        }
    }
    return false;
}

bool prayPluginsHavePostProcess(void)
{
    for (int i = 0; i < countEntries(); i++)
    {
        if (entryAt(i)->isInScene && entryAt(i)->plugin.renderPostProcess != NULL)
        {
            return true;
        }
    }
    return false;
}

void prayPluginsRunPostProcess(void)
{
    for (int i = 0; i < countEntries(); i++)
    {
        const Entry *entry = entryAt(i);
        if (entry->isInScene && entry->plugin.renderPostProcess != NULL)
        {
            prayStatsBeginGpu(entry->plugin.system.name);
            entry->plugin.renderPostProcess();
            prayStatsEnd();
        }
    }
}
