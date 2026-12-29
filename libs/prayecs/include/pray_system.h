
#ifndef SYSTEM_H
#define SYSTEM_H

#include "array_list.h"
#include "common_utils.h"

typedef struct
{
    char name[50];
    Callback init;
    Callback start;
    Callback stop;
    Callback destroy;
    Callback gameUpdate;              // Once per frame, before the other updates. For input.
    Callback fixedUpdate;             // In steps of equal time, so any number of times per frame. See pray_time.h.
    Callback lateUpdate;              // Once per frame, after the steps. For what follows something, like cameras.
    Callback renderPrepare;           // Before the other two and without a camera, to draw to textures like shadow maps
    Callback renderUpdateWorldSpace;  // Through the 2D or 3D camera, depending on the scene
    Callback renderUpdateScreenSpace; // In pixels of the window, on top of the world. For the UI.
} System;

typedef struct
{
    array_list_t systems;
} SystemsContext;

void praySystemNoop(void);

SystemsContext *praySystemsContextNew(void);
void praySystemsContextInit(SystemsContext *context);
void praySystemsContextDestroy(SystemsContext *context);
void praySystemsContextClear(SystemsContext *context);
void praySystemsContextFree(SystemsContext *context);

rc_t praySystemsRegister(SystemsContext *context, System system);

void praySystemsRunInit(SystemsContext *context);
void praySystemsRunDestroy(SystemsContext *context);
void praySystemsRunStart(SystemsContext *context);
void praySystemsRunStop(SystemsContext *context);
void praySystemsRunGameUpdate(SystemsContext *context);
void praySystemsRunFixedUpdate(SystemsContext *context);
void praySystemsRunLateUpdate(SystemsContext *context);
void praySystemsRunRenderPrepare(SystemsContext *context);
void praySystemsRunRenderUpdateWorldSpace(SystemsContext *context);
void praySystemsRunRenderUpdateScreenSpace(SystemsContext *context);

#endif
