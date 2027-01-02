#ifndef PRAY_INPUT_MAPS_H
#define PRAY_INPUT_MAPS_H

#include "pray_input.h"

// What pray_input.c asks the registered maps. Everything else about them is in pray_input.h.

typedef struct
{
    const PrayInputMap *map; // NULL if the action isn't in one
    PrayInputMapId id;
    bool isAsleep; // It is only in maps that aren't active
} PrayInputOwner;

PrayInputOwner prayInputMapsOwner(const PrayAction *action);

// Whether another map gets a binding that is pressed now. isMatching compares the modifiers with those that are held.
bool prayInputMapsTake(PrayBinding binding, const PrayInputOwner *owner, bool (*isMatching)(PrayBinding binding));

// Logs new conflicts, if anything has changed since the last time
void prayInputMapsUpdate(void);

#endif // PRAY_INPUT_MAPS_H
