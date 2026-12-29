
#include "pray_default_systems.h"
#include "pray_default_components.h"
#include "pray_entity.h"
#include "pray_entity_registry.h"
#include "pray_system.h"
#include "pray_utils.h"
#include "raylib.h"

void prayRenderShape2D(Entity *entity)
{
    Shape2D *shape2D = getComponent(entity, Shape2D);
    Transform2D *transform = getComponent(entity, Transform2D);

    float rotation = 0;
    Vector2 position = VEC2_ZERO;

    if (shape2D == NULL)
    {
        return;
    }

    if (transform != NULL)
    {
        position = transform->position;
        rotation = transform->rotation;
    }

    switch (shape2D->shapeType)
    {
    case SHAPE_TYPE_CIRCLE:
        DrawCircleV(position, shape2D->circle.radius, shape2D->color);
        break;
    case SHAPE_TYPE_RECTANGLE: {
        Rectangle rec = {
            .x = position.x,
            .y = position.y,
            .height = shape2D->rectangle.height,
            .width = shape2D->rectangle.width,
        };
        Vector2 origin = VEC2(shape2D->rectangle.width * 0.5, shape2D->rectangle.height * 0.5);
        DrawRectanglePro(rec, origin, rotation, shape2D->color);
        break;
    }
    }
}

void prayRenderSprite2D(Entity *entity)
{
    Sprite2D *sprite2d = getComponent(entity, Sprite2D);
    Transform2D *transform = getComponent(entity, Transform2D);

    Vector2 position = {0, 0};
    float rotationDegrees = 0;

    if (sprite2d == NULL)
    {
        return;
    }

    if (transform != NULL)
    {
        position = transform->position;
        rotationDegrees = transform->rotation;
    }

    Rectangle source = sprite2d->source;

    if (sprite2d->shader != NULL)
    {
        BeginShaderMode(*sprite2d->shader);

        sprite2d->preShaderCallback(entity, sprite2d);
    }

    DrawTexturePro(sprite2d->texture,
                   sprite2d->source,
                   (Rectangle){position.x, position.y, source.width, source.height},
                   sprite2d->origin,
                   rotationDegrees + sprite2d->rotation,
                   WHITE);

    if (sprite2d->shader != NULL)
    {
        EndShaderMode();
    }
}

static void sprite2DSystemRender(void)
{
    prayForEach(entity, type(Sprite2D))
    {
        prayRenderSprite2D(entity);
    }
}

static void registerSprite2DSystem(SystemsContext *context)
{
    System sprite2dSystem = {
        .name = "Sprite 2D System",
        .renderUpdateWorldSpace = sprite2DSystemRender,
    };
    praySystemsRegister(context, sprite2dSystem);
}

void prayRegisterDefaultSystems(SystemsContext *context)
{
    registerSprite2DSystem(context);
}
