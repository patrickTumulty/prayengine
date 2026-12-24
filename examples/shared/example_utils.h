
#ifndef EXAMPLE_UTILS_H
#define EXAMPLE_UTILS_H

#include "common_type.h"
#include "pray_entity.h"
#include "raylib.h"

/*
 * Create an entity and add it to the registry. Example:
 *
 * Entity *entity = spawnEntity(typeid(Transform2D), typeid(Shape2D));
 */
#define spawnEntity(...) \
    exampleSpawnEntity((type_id[]) {__VA_ARGS__}, sizeof((type_id[]) {__VA_ARGS__}) / sizeof(type_id))

Entity *exampleSpawnEntity(const type_id *componentIDs, u32 componentIDsCount);
void exampleDestroyEntity(Entity *entity);
void exampleDestroyAllWith(type_id componentID);

void exampleFitCamera(float worldWidth, float worldHeight);
float exampleFrameTime(void);
bool exampleCirclesTouch(Vector2 p1, float r1, Vector2 p2, float r2);
void exampleDrawTextCentered(const char *text, float centerX, float y, int fontSize, Color color);
void exampleReportMemory(void);

#endif // EXAMPLE_UTILS_H
