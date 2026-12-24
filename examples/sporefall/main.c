
/*
 * Sporefall
 *
 * Wild seed pods are drifting down onto your garden. Fly the garden drone and
 * burst them before they take root. Big pods split into two small ones.
 *
 * This example uses two scenes (title and garden) and the event system: the
 * collision code only posts events, and scoring, splitting and sparks are done
 * by the event handlers.
 */

#include "common_random.h"
#include "common_type.h"
#include "common_utils.h"
#include "example_utils.h"
#include "linked_list.h"
#include "pray_default_components.h"
#include "pray_engine.h"
#include "pray_entity.h"
#include "pray_entity_registry.h"
#include "pray_utils.h"
#include "prayevents.h"
#include "raylib.h"
#include "tmem.h"
#include <math.h>
#include <stdlib.h>
#include <time.h>

constexpr float WORLD_WIDTH = 720;
constexpr float WORLD_HEIGHT = 800;
constexpr float GROUND_Y = 750;
constexpr float DRONE_TOP_Y = 480; // The drone can move freely below this line

constexpr float DRONE_RADIUS = 18;
constexpr float DRONE_SPEED = 380;
constexpr float DRONE_COOLDOWN = 0.2f;
constexpr float DRONE_SAFE_TIME = 1.5f;
constexpr int DRONE_SHIELDS = 4;
constexpr float DART_SPEED = 640;
constexpr float DART_RADIUS = 5;
constexpr float SPORE_SPEED = 190;
constexpr float SPORE_RADIUS = 6;
constexpr float BIG_POD_RADIUS = 27;
constexpr float SMALL_POD_RADIUS = 15;
constexpr float WAVE_BREAK = 1.6f;

static const Color SKY_TOP = {58, 36, 74, 255};
static const Color SKY_BOTTOM = {226, 132, 92, 255};
static const Color HILL_COLOR = {74, 52, 78, 255};
static const Color GROUND_COLOR = {44, 58, 52, 255};
static const Color DRONE_COLOR = {240, 236, 214, 255};
static const Color DART_COLOR = {160, 240, 255, 255};
static const Color BIG_POD_COLOR = {244, 190, 72, 255};
static const Color SMALL_POD_COLOR = {240, 110, 100, 255};
static const Color SPORE_COLOR = {255, 236, 160, 255};

typedef struct
{
    float cooldown;
    float safeTime;
    int shields;
} Drone;

DECLARE_TYPE(Drone);
DEFINE_TYPE(Drone);

typedef enum
{
    FORMATION_RING,
    FORMATION_WEAVE,
    FORMATION_GUST,
    FORMATION_COUNT,
} Formation;

typedef struct
{
    Formation formation;
    bool isBig;
    Vector2 anchor; // Drifts downwards. The pod moves around it
    float phase;
    float time;
    float fallSpeed;
    float sporeTimer;
} Pod;

DECLARE_TYPE(Pod);
DEFINE_TYPE(Pod);

typedef struct
{
    float unused;
} Dart;

DECLARE_TYPE(Dart);
DEFINE_TYPE(Dart);

typedef struct
{
    float unused;
} Spore;

DECLARE_TYPE(Spore);
DEFINE_TYPE(Spore);

typedef struct
{
    Vector2 velocity;
} Velocity;

DECLARE_TYPE(Velocity);
DEFINE_TYPE(Velocity);

/*
 * Everything that comes and goes has one of these. Systems set isDone instead of
 * destroying the entity, and the cleanup system destroys it at the end of the
 * update. That way no system is left holding a destroyed entity.
 */
typedef struct
{
    bool isDone;
    bool fades;
    float timeLeft; // Only used when fades is set
} Lifetime;

DECLARE_TYPE(Lifetime);
DEFINE_TYPE(Lifetime);

typedef enum : u32
{
    EVENT_POD_BURST,
    EVENT_DRONE_HIT,
} GameEvent;

typedef struct
{
    Vector2 position;
    bool isBig;
    float fallSpeed;
} PodBurstData;

typedef struct
{
    int score;
    int best;
    int wave;
    float breakTime;
    bool isOver;
    float overTime;
} Game;

static Game game = {};
static Scene *titleScene = nullptr;
static Scene *gardenScene = nullptr;

static float podRadius(const Pod *pod)
{
    return pod->isBig ? BIG_POD_RADIUS : SMALL_POD_RADIUS;
}

// ---------------------------------------------------------------- Spawning

static Entity *spawnMoving(type_id tag, Vector2 position, Vector2 velocity, float radius, Color color)
{
    Entity *entity = spawnEntity(typeid(Transform2D), typeid(Shape2D), typeid(Velocity), typeid(Lifetime), tag);
    getComponent(entity, Transform2D)->position = position;
    getComponent(entity, Velocity)->velocity = velocity;
    *getComponent(entity, Shape2D) = (Shape2D) {
        .shapeType = SHAPE_TYPE_CIRCLE,
        .color = color,
        .circle.radius = radius,
    };
    return entity;
}

static void spawnSparks(Vector2 position, Color color, int count)
{
    for (int i = 0; i < count; i++)
    {
        Vector2 velocity = prayCalcPointOnCircle(VEC2_ZERO, randomFloat(0, 2 * PI), randomFloat(40, 220));
        Entity *spark = spawnMoving(typeid(Lifetime), position, velocity, randomFloat(2, 5), color);
        auto lifetime = getComponent(spark, Lifetime);
        lifetime->fades = true;
        lifetime->timeLeft = randomFloat(0.25f, 0.6f);
    }
}

static void spawnPod(Formation formation, bool isBig, Vector2 anchor, float phase, float fallSpeed)
{
    Entity *entity = spawnEntity(typeid(Transform2D), typeid(Pod), typeid(Lifetime));
    getComponent(entity, Transform2D)->position = anchor;
    *getComponent(entity, Pod) = (Pod) {
        .formation = formation,
        .isBig = isBig,
        .anchor = anchor,
        .phase = phase,
        .fallSpeed = fallSpeed,
        .sporeTimer = randomFloat(1.5f, 6),
    };
}

static void spawnWave(int wave)
{
    Formation formation = (wave - 1) % FORMATION_COUNT;
    int count = MIN(5 + wave, 12);
    float fallSpeed = MIN(20 + ((float) wave * 3), 55);

    for (int i = 0; i < count; i++)
    {
        float t = (float) i / (float) count;
        bool isBig = i % 3 == 0;
        switch (formation)
        {
        case FORMATION_RING:
            spawnPod(formation, isBig, VEC2(WORLD_WIDTH * 0.5f, -130), t * 2 * PI, fallSpeed);
            break;
        case FORMATION_WEAVE:
            spawnPod(formation, isBig, VEC2(WORLD_WIDTH * 0.5f, -40 - ((float) i * 48)), t * PI, fallSpeed * 1.5f);
            break;
        default:
            // Gusts drift in from random places at random speeds
            spawnPod(formation,
                     isBig,
                     VEC2(randomFloat(90, WORLD_WIDTH - 90), randomFloat(-420, -30)),
                     randomFloat(0, 2 * PI),
                     fallSpeed * randomFloat(1.2f, 2));
            break;
        }
    }
}

// ---------------------------------------------------------------- Events

static void postPodBurst(Vector2 position, const Pod *pod)
{
    Event *event = prayEventsGetEvent(EVENT_POD_BURST, sizeof(PodBurstData));
    if (event == nullptr)
    {
        return;
    }
    *(PodBurstData *) event->eventData = (PodBurstData) {
        .position = position,
        .isBig = pod->isBig,
        .fallSpeed = pod->fallSpeed,
    };
    prayEventsPostEvent(event);
}

static void postDroneHit()
{
    Event *event = prayEventsGetEvent(EVENT_DRONE_HIT, 0);
    if (event != nullptr)
    {
        prayEventsPostEvent(event);
    }
}

static void scorePodBurst(Event *event)
{
    PodBurstData *data = event->eventData;
    game.score += data->isBig ? 15 : 25;
    game.best = MAX(game.best, game.score);
}

static void splitPod(Event *event)
{
    PodBurstData *data = event->eventData;
    spawnSparks(data->position, data->isBig ? BIG_POD_COLOR : SMALL_POD_COLOR, 12);
    if (!data->isBig)
    {
        return;
    }
    for (int side = -1; side <= 1; side += 2)
    {
        Vector2 anchor = VEC2(CLAMP(data->position.x + ((float) side * 45), 80, WORLD_WIDTH - 80), data->position.y);
        spawnPod(FORMATION_GUST, false, anchor, side < 0 ? PI : 0, data->fallSpeed * 1.3f);
    }
}

static void handleDroneHit(Event *event)
{
    Entity *entity = prayEntityLookup(C(typeid(Drone)), 1);
    auto drone = getComponent(entity, Drone);
    if (drone == nullptr || drone->safeTime > 0 || game.isOver)
    {
        return;
    }
    drone->shields--;
    drone->safeTime = DRONE_SAFE_TIME;
    spawnSparks(getComponent(entity, Transform2D)->position, DRONE_COLOR, 20);
    if (drone->shields <= 0)
    {
        game.isOver = true;
        game.overTime = 0;
    }
}

// ---------------------------------------------------------------- Update systems

static void updateDrone()
{
    exampleFitCamera(WORLD_WIDTH, WORLD_HEIGHT);
    if (game.isOver)
    {
        return;
    }

    float dt = exampleFrameTime();
    Entity *entity = prayEntityLookup(C(typeid(Drone)), 1);
    auto drone = getComponent(entity, Drone);
    auto transform = getComponent(entity, Transform2D);

    Vector2 direction = VEC2_ZERO;
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) direction.x -= 1;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) direction.x += 1;
    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) direction.y -= 1;
    if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) direction.y += 1;
    if (direction.x != 0 && direction.y != 0)
    {
        direction = VEC2_MULT_VALUE(direction, 0.7071f); // Same speed on diagonals
    }

    Vector2 position = prayVector2Add(transform->position, VEC2_MULT_VALUE(direction, DRONE_SPEED * dt));
    position.x = CLAMP(position.x, DRONE_RADIUS * 2, WORLD_WIDTH - (DRONE_RADIUS * 2));
    position.y = CLAMP(position.y, DRONE_TOP_Y, GROUND_Y - DRONE_RADIUS);
    transform->position = position;
    transform->rotation = direction.x * 14;

    drone->safeTime = MAX(0, drone->safeTime - dt);
    drone->cooldown = MAX(0, drone->cooldown - dt);
    if (IsKeyDown(KEY_SPACE) && drone->cooldown <= 0)
    {
        drone->cooldown = DRONE_COOLDOWN;
        spawnMoving(
            typeid(Dart), VEC2(position.x, position.y - DRONE_RADIUS), VEC2(0, -DART_SPEED), DART_RADIUS, DART_COLOR);
    }
}

static void updatePods()
{
    float dt = exampleFrameTime();
    Entity *drone = prayEntityLookup(C(typeid(Drone)), 1);
    Vector2 dronePosition = getComponent(drone, Transform2D)->position;

    llist_t pods;
    lnode_t *node = nullptr;
    prayEntityLookupAll(&pods, C(typeid(Pod)), 1);

    if (pods.size == 0 && !game.isOver)
    {
        game.breakTime -= dt;
        if (game.breakTime <= 0)
        {
            game.breakTime = WAVE_BREAK;
            spawnWave(++game.wave);
        }
        return;
    }

    LLIST_FOR_EACH(&pods, node)
    {
        Entity *entity = LLIST_GET_ENTRY(node, Entity);
        auto pod = getComponent(entity, Pod);
        auto transform = getComponent(entity, Transform2D);

        pod->time += dt;
        pod->anchor.y += pod->fallSpeed * dt;

        Vector2 offset = VEC2_ZERO;
        switch (pod->formation)
        {
        case FORMATION_RING:
            // The ring slowly opens and closes as it turns
            offset = prayCalcPointOnCircle(
                VEC2_ZERO, pod->phase + (pod->time * 0.8f), 130 + (50 * sinf(pod->time * 0.7f)));
            offset.x *= 1.6f;
            break;
        case FORMATION_WEAVE:
            offset.x = 270 * sinf((pod->time * 0.9f) + pod->phase);
            break;
        default:
            offset.x = 45 * sinf((pod->time * 1.7f) + pod->phase);
            break;
        }
        transform->position = prayVector2Add(pod->anchor, offset);
        transform->rotation += 40 * dt;

        pod->sporeTimer -= dt;
        if (pod->isBig && pod->sporeTimer <= 0 && !game.isOver)
        {
            pod->sporeTimer = randomFloat(3, 6);
            if (transform->position.y > 0 && transform->position.y < DRONE_TOP_Y)
            {
                float angle = DEG2RAD * prayCalcAngle(dronePosition, transform->position);
                Vector2 velocity = prayCalcPointOnCircle(VEC2_ZERO, angle, SPORE_SPEED);
                spawnMoving(typeid(Spore), transform->position, velocity, SPORE_RADIUS, SPORE_COLOR);
            }
        }

        if (transform->position.y > GROUND_Y - podRadius(pod))
        {
            // Taking root costs a shield, unless the drone was only just hit
            getComponent(entity, Lifetime)->isDone = true;
            spawnSparks(transform->position, GREEN, 14);
            postDroneHit();
        }
    }
}

static void updateMoving()
{
    float dt = exampleFrameTime();
    llist_t entities;
    lnode_t *node = nullptr;
    prayEntityLookupAll(&entities, C(typeid(Velocity), typeid(Lifetime)), 2);
    LLIST_FOR_EACH(&entities, node)
    {
        Entity *entity = LLIST_GET_ENTRY(node, Entity);
        auto transform = getComponent(entity, Transform2D);
        auto lifetime = getComponent(entity, Lifetime);
        Vector2 step = VEC2_MULT_VALUE(getComponent(entity, Velocity)->velocity, dt);
        transform->position = prayVector2Add(transform->position, step);

        Vector2 p = transform->position;
        if (p.x < -20 || p.x > WORLD_WIDTH + 20 || p.y < -20 || p.y > GROUND_Y)
        {
            lifetime->isDone = true;
        }
        if (lifetime->fades)
        {
            lifetime->timeLeft -= dt;
            lifetime->isDone |= lifetime->timeLeft <= 0;
            getComponent(entity, Shape2D)->color.a = (u8) (255 * CLAMP(lifetime->timeLeft * 3, 0, 1));
        }
    }
}

static void updateCollisions()
{
    if (game.isOver)
    {
        return;
    }

    Entity *drone = prayEntityLookup(C(typeid(Drone)), 1);
    Vector2 dronePosition = getComponent(drone, Transform2D)->position;

    // These lists don't share any entities, so they can be used together
    llist_t pods;
    llist_t darts;
    llist_t spores;
    prayEntityLookupAll(&pods, C(typeid(Pod)), 1);
    prayEntityLookupAll(&darts, C(typeid(Dart)), 1);
    prayEntityLookupAll(&spores, C(typeid(Spore)), 1);

    lnode_t *podNode = nullptr;
    LLIST_FOR_EACH(&pods, podNode)
    {
        Entity *podEntity = LLIST_GET_ENTRY(podNode, Entity);
        auto pod = getComponent(podEntity, Pod);
        auto podLifetime = getComponent(podEntity, Lifetime);
        Vector2 podPosition = getComponent(podEntity, Transform2D)->position;
        if (podLifetime->isDone)
        {
            continue;
        }

        lnode_t *dartNode = nullptr;
        LLIST_FOR_EACH(&darts, dartNode)
        {
            Entity *dart = LLIST_GET_ENTRY(dartNode, Entity);
            auto dartLifetime = getComponent(dart, Lifetime);
            Vector2 dartPosition = getComponent(dart, Transform2D)->position;
            if (!dartLifetime->isDone && exampleCirclesTouch(podPosition, podRadius(pod), dartPosition, DART_RADIUS))
            {
                dartLifetime->isDone = true;
                podLifetime->isDone = true;
                postPodBurst(podPosition, pod);
                break;
            }
        }

        if (!podLifetime->isDone && exampleCirclesTouch(podPosition, podRadius(pod), dronePosition, DRONE_RADIUS))
        {
            podLifetime->isDone = true;
            postPodBurst(podPosition, pod);
            postDroneHit();
        }
    }

    lnode_t *sporeNode = nullptr;
    LLIST_FOR_EACH(&spores, sporeNode)
    {
        Entity *spore = LLIST_GET_ENTRY(sporeNode, Entity);
        Vector2 sporePosition = getComponent(spore, Transform2D)->position;
        if (exampleCirclesTouch(sporePosition, SPORE_RADIUS, dronePosition, DRONE_RADIUS))
        {
            getComponent(spore, Lifetime)->isDone = true;
            postDroneHit();
        }
    }
}

static void updateCleanup()
{
    llist_t entities;
    lnode_t *node = nullptr;
    prayEntityLookupAll(&entities, C(typeid(Lifetime)), 1);
    while ((node = llist_pop_front(&entities)) != nullptr)
    {
        Entity *entity = LLIST_GET_ENTRY(node, Entity);
        if (getComponent(entity, Lifetime)->isDone)
        {
            exampleDestroyEntity(entity);
        }
    }

    if (game.isOver)
    {
        game.overTime += exampleFrameTime();
        if (game.overTime > 0.8f && IsKeyPressed(KEY_ENTER))
        {
            prayEngineLoadScene(titleScene, nullptr);
        }
    }
}

// ---------------------------------------------------------------- Drawing

static void drawBackground()
{
    DrawRectangleGradientV(0, 0, (int) WORLD_WIDTH, (int) GROUND_Y, SKY_TOP, SKY_BOTTOM);
    DrawCircleV(VEC2(560, 560), 70, Fade(SPORE_COLOR, 0.55f));
    DrawEllipse(160, (int) GROUND_Y + 20, 330, 130, HILL_COLOR);
    DrawEllipse(600, (int) GROUND_Y + 30, 300, 100, HILL_COLOR);
    DrawRectangle(0, (int) GROUND_Y, (int) WORLD_WIDTH, (int) (WORLD_HEIGHT - GROUND_Y), GROUND_COLOR);
    for (int i = 0; i < 24; i++)
    {
        float x = 15 + ((float) i * 30);
        float height = 10 + (float) ((i * 7) % 12);
        DrawLineEx(VEC2(x, GROUND_Y), VEC2(x, GROUND_Y - height), 3, GROUND_COLOR);
        DrawCircleV(VEC2(x, GROUND_Y - height), 4, i % 2 == 0 ? SMALL_POD_COLOR : BIG_POD_COLOR);
    }
}

static void drawPod(Vector2 position, float rotation, bool isBig)
{
    float radius = isBig ? BIG_POD_RADIUS : SMALL_POD_RADIUS;
    Color color = isBig ? BIG_POD_COLOR : SMALL_POD_COLOR;
    int petals = isBig ? 7 : 5;
    for (int i = 0; i < petals; i++)
    {
        float angle = DEG2RAD * (rotation + ((float) i * 360 / (float) petals));
        DrawCircleV(prayCalcPointOnCircle(position, angle, radius * 0.62f), radius * 0.38f, color);
    }
    DrawCircleV(position, radius * 0.62f, prayColorDesaturate(color, 0.35f));
    DrawCircleV(position, radius * 0.28f, HILL_COLOR);
}

static void drawDrone(Vector2 position, float tilt, bool isVisible)
{
    if (!isVisible)
    {
        return;
    }
    // Two rotors on an arm, with a round body underneath
    Vector2 arm = prayCalcPointOnCircle(VEC2_ZERO, DEG2RAD * tilt, 26);
    Vector2 left = VEC2(position.x - arm.x, position.y - arm.y - 6);
    Vector2 right = VEC2(position.x + arm.x, position.y + arm.y - 6);
    float spin = 16 * fabsf(sinf((float) GetTime() * 30));
    DrawLineEx(left, right, 5, HILL_COLOR);
    DrawEllipse((int) left.x, (int) left.y - 5, 4 + spin, 3, Fade(DRONE_COLOR, 0.8f));
    DrawEllipse((int) right.x, (int) right.y - 5, 4 + spin, 3, Fade(DRONE_COLOR, 0.8f));
    DrawCircleV(position, DRONE_RADIUS * 0.85f, DRONE_COLOR);
    DrawCircleV(VEC2(position.x, position.y - 3), 6, DART_COLOR);
}

static void drawGarden()
{
    drawBackground();

    llist_t entities;
    lnode_t *node = nullptr;

    // Darts, spores and sparks are plain shapes, so the engine can draw them
    prayEntityLookupAll(&entities, C(typeid(Shape2D)), 1);
    LLIST_FOR_EACH(&entities, node)
    {
        prayRenderShape2D(LLIST_GET_ENTRY(node, Entity));
    }

    prayEntityLookupAll(&entities, C(typeid(Pod)), 1);
    LLIST_FOR_EACH(&entities, node)
    {
        Entity *entity = LLIST_GET_ENTRY(node, Entity);
        auto transform = getComponent(entity, Transform2D);
        drawPod(transform->position, transform->rotation, getComponent(entity, Pod)->isBig);
    }

    Entity *entity = prayEntityLookup(C(typeid(Drone)), 1);
    auto drone = getComponent(entity, Drone);
    auto transform = getComponent(entity, Transform2D);
    bool blinkedOff = drone->safeTime > 0 && ((int) (drone->safeTime * 12) % 2) == 1;
    drawDrone(transform->position, transform->rotation, !blinkedOff && !game.isOver);

    DrawText(TextFormat("%d", game.score), 20, 16, 36, RAYWHITE);
    DrawText(TextFormat("Wave %d", game.wave), 20, 56, 20, SPORE_COLOR);
    for (int i = 0; i < DRONE_SHIELDS; i++)
    {
        Vector2 position = VEC2(WORLD_WIDTH - 30 - ((float) i * 30), 34);
        DrawPoly(position, 6, 11, 0, i < drone->shields ? DART_COLOR : Fade(DART_COLOR, 0.2f));
    }

    if (game.isOver)
    {
        exampleDrawTextCentered("The garden is overgrown", WORLD_WIDTH * 0.5f, 300, 44, RAYWHITE);
        exampleDrawTextCentered(
            TextFormat("Score %d    Best %d", game.score, game.best), WORLD_WIDTH * 0.5f, 360, 26, SPORE_COLOR);
        exampleDrawTextCentered("Press Enter", WORLD_WIDTH * 0.5f, 405, 22, RAYWHITE);
    }
}

static void updateTitle()
{
    exampleFitCamera(WORLD_WIDTH, WORLD_HEIGHT);
    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER))
    {
        prayEngineLoadScene(gardenScene, nullptr);
    }
}

static void drawTitle()
{
    constexpr float centerX = WORLD_WIDTH * 0.5f;
    float time = (float) GetTime();
    drawBackground();
    for (int i = 0; i < 6; i++)
    {
        float x = 110 + ((float) i * 100);
        drawPod(VEC2(x, 120 + (18 * sinf(time + (float) i))), (time * 30) + (float) (i * 20), i % 2 == 0);
    }
    exampleDrawTextCentered("SPOREFALL", centerX, 200, 76, RAYWHITE);
    exampleDrawTextCentered("Don't let the pods take root", centerX, 290, 26, SPORE_COLOR);
    exampleDrawTextCentered("Move: arrows or WASD     Shoot: hold Space", centerX, 400, 22, RAYWHITE);
    exampleDrawTextCentered("Press Space to start", centerX, 440, 22, RAYWHITE);
    if (game.best > 0)
    {
        exampleDrawTextCentered(TextFormat("Best %d", game.best), centerX, 490, 22, SPORE_COLOR);
    }
    drawDrone(VEC2(centerX, 630), 8 * sinf(time * 2), true);
}

// ---------------------------------------------------------------- Scenes

static void startGarden(SystemsContext *systems)
{
    game = (Game) {.best = game.best, .breakTime = WAVE_BREAK};

    Entity *drone = spawnEntity(typeid(Transform2D), typeid(Drone));
    getComponent(drone, Transform2D)->position = VEC2(WORLD_WIDTH * 0.5f, GROUND_Y - 60);
    getComponent(drone, Drone)->shields = DRONE_SHIELDS;

    prayEventsRegisterHandler(EVENT_POD_BURST, scorePodBurst);
    prayEventsRegisterHandler(EVENT_POD_BURST, splitPod);
    prayEventsRegisterHandler(EVENT_DRONE_HIT, handleDroneHit);
}

static void stopGarden(SystemsContext *systems)
{
    prayEventsUnregisterHandler(EVENT_POD_BURST, scorePodBurst);
    prayEventsUnregisterHandler(EVENT_POD_BURST, splitPod);
    prayEventsUnregisterHandler(EVENT_DRONE_HIT, handleDroneHit);

    exampleDestroyAllWith(typeid(Transform2D));
}

static void registerComponents()
{
    prayRegisterDefaultComponents();
    REGISTER_TYPE(Drone);
    REGISTER_TYPE(Pod);
    REGISTER_TYPE(Dart);
    REGISTER_TYPE(Spore);
    REGISTER_TYPE(Velocity);
    REGISTER_TYPE(Lifetime);
    registerComponent(Drone, nullptr, nullptr);
    registerComponent(Pod, nullptr, nullptr);
    registerComponent(Dart, nullptr, nullptr);
    registerComponent(Spore, nullptr, nullptr);
    registerComponent(Velocity, nullptr, nullptr);
    registerComponent(Lifetime, nullptr, nullptr);
}

int main()
{
    tMemInit();
    srandom((unsigned) time(nullptr));

    prayEngineInitWithSize("Sporefall", (int) WORLD_WIDTH, (int) WORLD_HEIGHT);
    prayEventsInit();
    registerComponents();

    /*
     * A scene's init callback runs every time the scene is loaded. These scenes
     * get loaded more than once, so their systems are registered here instead.
     */
    titleScene = praySceneNew("Title", (SceneCallbacks) {});
    praySystemsRegister(
        &titleScene->systemsContext,
        (System) {.name = "Title", .gameUpdate = updateTitle, .renderUpdateWorldSpace = drawTitle});

    gardenScene = praySceneNew("Garden", (SceneCallbacks) {.start = startGarden, .stop = stopGarden});
    SystemsContext *systems = &gardenScene->systemsContext;
    praySystemsRegister(systems, (System) {.name = "Drone", .gameUpdate = updateDrone});
    praySystemsRegister(systems, (System) {.name = "Pods", .gameUpdate = updatePods});
    praySystemsRegister(systems, (System) {.name = "Moving", .gameUpdate = updateMoving});
    praySystemsRegister(systems, (System) {.name = "Collisions", .gameUpdate = updateCollisions});
    praySystemsRegister(systems, (System) {.name = "Cleanup", .gameUpdate = updateCleanup});
    praySystemsRegister(systems, (System) {.name = "Garden", .renderUpdateWorldSpace = drawGarden});

    prayEngineLoadScene(titleScene, nullptr);
    prayEngineRun();

    praySceneFree(titleScene);
    praySceneFree(gardenScene);
    prayEventsDestroy();
    prayEngineDestroy();
    exampleReportMemory();
    tMemDestroy();
    return 0;
}
