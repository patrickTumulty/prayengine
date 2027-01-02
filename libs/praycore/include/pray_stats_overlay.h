
#ifndef PRAY_STATS_OVERLAY_H
#define PRAY_STATS_OVERLAY_H

#include "pray_plugin.h"
#include "pray_system.h"
#include "raylib.h"

typedef enum
{
    STATS_CORNER_TOP_LEFT,
    STATS_CORNER_TOP_RIGHT,
    STATS_CORNER_BOTTOM_LEFT,
    STATS_CORNER_BOTTOM_RIGHT,
} StatsCorner;

// Everything can be left at 0
typedef struct
{
    KeyboardKey toggleKey; // KEY_NULL for none. prayStatsSetEnabled does the same
    KeyboardKey windowKey; // Switches between 2, 5, 10 and 30 seconds of history while it is shown. KEY_NULL for none
    bool startsVisible;
    bool hidesHint; // Leaves out "Press F3 to show stats", which names the toggle key
    StatsCorner corner;
    int textSize;        // 0 picks one that fits the window. Multiples of 10 are the sharpest
    float opacity;       // Of the background, up to 1. 0 picks one that the game shows through
    float windowSeconds; // How much history it starts with. 0 is PRAY_STATS_DEFAULT_WINDOW
    int targetFps;       // For the line and the colors in the graph. 0 is 60
} StatsOverlayOptions;

/**
 * @brief Shows the results of praystats.h in every scene. Register it after all other plugins, so that it is drawn on
 * top:
 *
 * prayEngineRegisterPlugin(prayStatsOverlayPlugin((StatsOverlayOptions){.toggleKey = KEY_F3}));
 *
 * It stays shown or hidden when the scene changes. Nothing is measured while it is hidden. There is only one overlay,
 * so a game uses either this or prayRegisterStatsOverlay.
 *
 * @param[in] options the keys, the place and the look of the overlay
 * @return the plugin, for prayEngineRegisterPlugin
 */
PrayPlugin prayStatsOverlayPlugin(StatsOverlayOptions options);

/**
 * @brief Shows the results of praystats.h in one scene. Register it last, so that it is drawn on top:
 *
 * prayRegisterStatsOverlay(systems, (StatsOverlayOptions){.toggleKey = KEY_F3});
 *
 * Nothing is measured while it is hidden.
 *
 * @param[in] context the systems of the scene
 * @param[in] options the keys, the place and the look of the overlay
 */
void prayRegisterStatsOverlay(SystemsContext *context, StatsOverlayOptions options);

// To let players choose the key. The hint shows the new one.
void prayStatsOverlaySetToggleKey(KeyboardKey key);

#endif // PRAY_STATS_OVERLAY_H
