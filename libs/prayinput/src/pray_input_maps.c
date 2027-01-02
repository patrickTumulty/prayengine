#include "pray_input_maps.h"
#include "logging_facade.h"
#include <stddef.h>

#define MAX_MAPS 32
#define MAX_REPORTED 64

typedef struct
{
    PrayInputMap map;
    PrayInputMapId id;
    bool isActive;
    bool willBeActive; // From the next frame on
} Entry;

typedef struct
{
    const PrayAction *winning;
    const PrayAction *losing;
} Reported;

typedef struct
{
    Entry entries[MAX_MAPS]; // In the order in which they get a key
    int count;
    PrayInputMapId lastId;
    bool hasChanged;
    Reported reported[MAX_REPORTED];
    int reportedCount;
} Maps;

static Maps maps = {0};

// ---------------------------------------------------------------- The list

static Entry *findEntry(PrayInputMapId id)
{
    for (int i = 0; i < maps.count; i++)
    {
        if (maps.entries[i].id == id)
        {
            return &maps.entries[i];
        }
    }
    return NULL;
}

PrayInputMapId prayInputRegister(PrayInputMap map)
{
    if (maps.count == MAX_MAPS)
    {
        lfLogError("Unable to register the input of %s, because there are %d maps already", map.name, MAX_MAPS);
        return 0;
    }
    int place = maps.count;
    for (; place > 0 && maps.entries[place - 1].map.layer < map.layer; place--)
    {
        maps.entries[place] = maps.entries[place - 1];
    }
    maps.count++;
    maps.lastId++;
    maps.entries[place] = (Entry){.map = map, .id = maps.lastId, .isActive = true, .willBeActive = true};
    maps.hasChanged = true;
    return maps.lastId;
}

void prayInputUnregister(PrayInputMapId id)
{
    Entry *entry = findEntry(id);
    if (entry == NULL)
    {
        return;
    }
    maps.count--;
    for (int i = (int)(entry - maps.entries); i < maps.count; i++)
    {
        maps.entries[i] = maps.entries[i + 1];
    }
}

void prayInputSetActive(PrayInputMapId id, bool isActive)
{
    Entry *entry = findEntry(id);
    if (entry != NULL)
    {
        entry->willBeActive = isActive;
    }
}

bool prayInputIsActive(PrayInputMapId id)
{
    const Entry *entry = findEntry(id);
    return entry != NULL && entry->isActive;
}

const PrayInputMap *prayInputMapAt(int index)
{
    for (int i = 0; i < maps.count; i++)
    {
        if (maps.entries[i].isActive && index-- == 0)
        {
            return &maps.entries[i].map;
        }
    }
    return NULL;
}

// ---------------------------------------------------------------- Who gets a key

static bool isInMap(const PrayInputMap *map, const PrayAction *action)
{
    return action >= map->actions && action < map->actions + map->count;
}

PrayInputOwner prayInputMapsOwner(const PrayAction *action)
{
    PrayInputOwner owner = {0};
    for (int i = 0; i < maps.count; i++)
    {
        const Entry *entry = &maps.entries[i];
        if (!isInMap(&entry->map, action))
        {
            continue;
        }
        if (entry->isActive)
        {
            return (PrayInputOwner){.map = &entry->map, .id = entry->id};
        }
        owner.isAsleep = true;
    }
    return owner;
}

static bool isSameInput(PrayBinding a, PrayBinding b)
{
    return a.kind != PRAY_BINDING_NONE && a.kind == b.kind && a.code == b.code;
}

bool prayInputMapsTake(PrayBinding binding, const PrayInputOwner *owner, bool (*isMatching)(PrayBinding binding))
{
    // Only those before it in the list, which is all of them for an action without a map
    for (int i = 0; i < maps.count && maps.entries[i].id != owner->id; i++)
    {
        const PrayInputMap *map = &maps.entries[i].map;
        for (int j = 0; maps.entries[i].isActive && j < map->count * PRAY_ACTION_MAX_BINDINGS; j++)
        {
            PrayBinding other = map->actions[j / PRAY_ACTION_MAX_BINDINGS].bindings[j % PRAY_ACTION_MAX_BINDINGS];
            if (isSameInput(other, binding) && isMatching(other))
            {
                return true;
            }
        }
    }
    return false;
}

// ---------------------------------------------------------------- Conflicts

// Whether the second one is never triggered, because the first one always is at the same time
static bool isHiding(PrayBinding first, PrayBinding second)
{
    bool isIgnoringShift = first.modifiers == 0 && second.modifiers == PRAY_SHIFT;
    return isSameInput(first, second) && (first.modifiers == second.modifiers || isIgnoringShift);
}

static const PrayAction *findHiding(const PrayInputMap *map, PrayBinding binding)
{
    for (int i = 0; i < map->count; i++)
    {
        for (int j = 0; j < PRAY_ACTION_MAX_BINDINGS; j++)
        {
            if (isHiding(map->actions[i].bindings[j], binding))
            {
                return &map->actions[i];
            }
        }
    }
    return NULL;
}

static bool findConflict(const Entry *loser, const PrayAction *losing, PrayBinding binding, PrayInputConflict *conflict)
{
    for (const Entry *winner = maps.entries; winner < loser; winner++)
    {
        const PrayAction *winning = winner->isActive ? findHiding(&winner->map, binding) : NULL;
        if (winning != NULL)
        {
            *conflict = (PrayInputConflict){&winner->map, winning, &loser->map, losing, binding};
            return true;
        }
    }
    return false;
}

int prayInputFindConflicts(PrayInputConflict conflicts[], int capacity)
{
    int count = 0;
    for (int i = 0; i < maps.count; i++)
    {
        const Entry *loser = &maps.entries[i];
        for (int j = 0; loser->isActive && j < loser->map.count * PRAY_ACTION_MAX_BINDINGS; j++)
        {
            const PrayAction *losing = &loser->map.actions[j / PRAY_ACTION_MAX_BINDINGS];
            PrayInputConflict conflict;
            if (findConflict(loser, losing, losing->bindings[j % PRAY_ACTION_MAX_BINDINGS], &conflict))
            {
                if (count < capacity)
                {
                    conflicts[count] = conflict;
                }
                count++;
            }
        }
    }
    return count;
}

// Maps are turned on and off all the time, which shouldn't fill the log
static bool isNewConflict(const PrayInputConflict *conflict)
{
    for (int i = 0; i < maps.reportedCount; i++)
    {
        if (maps.reported[i].winning == conflict->winning && maps.reported[i].losing == conflict->losing)
        {
            return false;
        }
    }
    if (maps.reportedCount == MAX_REPORTED)
    {
        return false;
    }
    maps.reported[maps.reportedCount++] = (Reported){conflict->winning, conflict->losing};
    return true;
}

static void reportConflicts(void)
{
#define MOST_AT_ONCE 16
    if (!maps.hasChanged)
    {
        return;
    }
    maps.hasChanged = false;
    PrayInputConflict conflicts[MOST_AT_ONCE];
    int count = prayInputFindConflicts(conflicts, MOST_AT_ONCE);
    for (int i = 0; i < count && i < MOST_AT_ONCE; i++)
    {
        const PrayInputConflict *conflict = &conflicts[i];
        if (!isNewConflict(conflict))
        {
            continue;
        }
        const char *key = prayBindingText(conflict->binding);
        const char *winner = conflict->winner->name;
        const char *loser = conflict->loser->name;
        if (conflict->winner->layer == conflict->loser->layer)
        {
            lfLogError("%s is for \"%s\" of %s and \"%s\" of %s. Only the first one gets it",
                       key,
                       conflict->winning->name,
                       winner,
                       conflict->losing->name,
                       loser);
        }
        else
        {
            lfLogWarn("%s does \"%s\" of %s, which takes it from \"%s\" of %s",
                      key,
                      conflict->winning->name,
                      winner,
                      conflict->losing->name,
                      loser);
        }
    }
}

// ---------------------------------------------------------------- A frame

void prayInputMapsUpdate(void)
{
    for (int i = 0; i < maps.count; i++)
    {
        Entry *entry = &maps.entries[i];
        maps.hasChanged = maps.hasChanged || entry->isActive != entry->willBeActive;
        entry->isActive = entry->willBeActive;
    }
    reportConflicts();
}
