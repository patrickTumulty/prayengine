#ifndef PRAY_PLUGINS_H
#define PRAY_PLUGINS_H

#include "pray_plugin.h"

// The list of plugins. The engine calls these. See pray_plugin.h and prayEngineRegisterPlugin for what games use.

rc_t prayPluginsAdd(PrayPlugin plugin);
void prayPluginsInit(void);
void prayPluginsDestroy(void); // Also empties the list

void prayPluginsEnterScene(const Scene *scene);
void prayPluginsLeaveScene(void);

// The callbacks of those that are in the scene, for praySystemsRun...
SystemsContext *prayPluginsSystems(void);
bool prayPluginsHoldScene(void);
bool prayPluginsHavePostProcess(void);
void prayPluginsRunPostProcess(void);

#endif // PRAY_PLUGINS_H
