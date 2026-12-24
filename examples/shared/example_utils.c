
#include "example_utils.h"
#include "common_utils.h"
#include "linked_list.h"
#include "logging_facade.h"
#include "pray_camera.h"
#include "pray_entity_registry.h"
#include "tmem.h"
#include <inttypes.h>
#include <stdlib.h>

Entity *exampleSpawnEntity(const type_id *componentIDs, u32 componentIDsCount)
{
    Entity *entity = prayEntityNew(componentIDs, componentIDsCount);
    if (entity == nullptr || prayEntityRegister(entity) != RC_OK)
    {
        lfLogError("Unable to create entity");
        exit(EXIT_FAILURE);
    }
    return entity;
}

void exampleDestroyEntity(Entity *entity)
{
    prayEntityUnregister(entity);
    prayEntityFree(entity);
}

void exampleDestroyAllWith(type_id componentID)
{
    llist_t entities;
    prayEntityLookupAll(&entities, &componentID, 1);
    lnode_t *node = nullptr;
    while ((node = llist_pop_front(&entities)) != nullptr)
    {
        exampleDestroyEntity(LLIST_GET_ENTRY(node, Entity));
    }
}

/**
 * @brief Scale and center the world so that all of it is visible at any window size
 */
void exampleFitCamera(float worldWidth, float worldHeight)
{
    float width = (float) GetScreenWidth();
    float height = (float) GetScreenHeight();
    Camera2D *camera = prayGetCamera();
    camera->target = (Vector2) {worldWidth * 0.5f, worldHeight * 0.5f};
    camera->offset = (Vector2) {width * 0.5f, height * 0.5f};
    camera->zoom = MIN(width / worldWidth, height / worldHeight);
}

/**
 * @brief Seconds since the last frame, limited so that a stall (for example
 * dragging the window) doesn't make everything jump
 */
float exampleFrameTime(void)
{
    return MIN(GetFrameTime(), 1.0f / 20.0f);
}

bool exampleCirclesTouch(Vector2 p1, float r1, Vector2 p2, float r2)
{
    float dx = p1.x - p2.x;
    float dy = p1.y - p2.y;
    float r = r1 + r2;
    return (dx * dx) + (dy * dy) <= r * r;
}

void exampleDrawTextCentered(const char *text, float centerX, float y, int fontSize, Color color)
{
    int width = MeasureText(text, fontSize);
    DrawText(text, (int) (centerX - ((float) width * 0.5f)), (int) y, fontSize, color);
}

/**
 * @brief Call after shutting the engine down. Debug builds track memory, so
 * this points out anything that was left behind.
 */
void exampleReportMemory(void)
{
#ifdef TMEM_TRACK
    TMemStats stats = tMemGetStats();
    lfLogInfo("%" PRIu64 " allocations, %" PRIu64 " bytes still in use", stats.allocations, stats.current);
#endif
}
