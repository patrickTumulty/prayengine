
/*
 * Tidewisp
 *
 * You are a small light drifting through the deep. You never stop moving: you
 * are always either floating up or sinking down, and your only control is to
 * flip between the two. Collect glowing motes, avoid the urchins, and stay away
 * from the stinging weed above and below.
 *
 * Everything runs in one scene. It shows custom components, systems, and
 * creating and destroying entities while the game runs.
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
#include "raylib.h"
#include "tmem.h"
#include <math.h>
#include <stdlib.h>
#include <time.h>

constexpr float WORLD_WIDTH = 960;
constexpr float WORLD_HEIGHT = 600;
constexpr float WEED_HEIGHT = 34;

constexpr float WISP_X = 220;
constexpr float WISP_RADIUS = 13;
constexpr float WISP_ACCELERATION = 1000;
constexpr float WISP_MAX_SPEED = 290;
constexpr int TRAIL_LENGTH = 18;

constexpr float START_SPEED = 210;
constexpr float MAX_SPEED = 430;
constexpr float SPEED_GAIN = 4; // Per second
constexpr float URCHIN_SPACING = 235;
constexpr float MOTE_RADIUS = 7;
constexpr int MOTE_POINTS = 10;
constexpr float PIXELS_PER_POINT = 100;

static const Color WATER_TOP = {24, 48, 84, 255};
static const Color WATER_BOTTOM = {8, 12, 34, 255};
static const Color WEED_COLOR = {122, 40, 92, 255};
static const Color WISP_COLOR = {255, 226, 150, 255};
static const Color MOTE_COLOR = {120, 240, 220, 255};
static const Color URCHIN_COLOR = {196, 72, 120, 255};

typedef struct
{
    float velocity;
    float direction; // -1 floats up, 1 sinks down
    float trail[TRAIL_LENGTH];
} Wisp;

DECLARE_TYPE(Wisp);
DEFINE_TYPE(Wisp);

typedef struct
{
    float radius;
    float centerY;
    float bobHeight;
    float bobSpeed;
    float phase;
} Urchin;

DECLARE_TYPE(Urchin);
DEFINE_TYPE(Urchin);

typedef struct
{
    float phase;
} Mote;

DECLARE_TYPE(Mote);
DEFINE_TYPE(Mote);

// Moves with the current, and is removed once it is off the left edge
typedef struct
{
    float speedScale;
} Drift;

DECLARE_TYPE(Drift);
DEFINE_TYPE(Drift);

typedef enum
{
    STATE_READY,
    STATE_PLAYING,
    STATE_OVER,
} GameState;

typedef struct
{
    GameState state;
    float speed;
    float distance;
    float nextSpawnDistance;
    float stateTime;
    int motes;
    int best;
} Game;

static Game game = {};

static int score()
{
    return (int) (game.distance / PIXELS_PER_POINT) + (game.motes * MOTE_POINTS);
}

static void initWisp(void *ptr)
{
    Wisp *wisp = ptr;
    wisp->direction = 1;
    for (int i = 0; i < TRAIL_LENGTH; i++)
    {
        wisp->trail[i] = WORLD_HEIGHT * 0.5f;
    }
}

static void spawnUrchin(float x)
{
    Entity *entity = spawnEntity(typeid(Transform2D), typeid(Urchin), typeid(Drift));
    auto urchin = getComponent(entity, Urchin);
    urchin->radius = randomFloat(24, 46);
    urchin->bobHeight = randomFloat(0, 90);
    urchin->bobSpeed = randomFloat(0.8f, 1.8f);
    urchin->phase = randomFloat(0, 2 * PI);
    float margin = WEED_HEIGHT + urchin->radius + urchin->bobHeight;
    urchin->centerY = randomFloat(margin, WORLD_HEIGHT - margin);
    getComponent(entity, Transform2D)->position = VEC2(x, urchin->centerY);
    getComponent(entity, Drift)->speedScale = 1;
}

static void spawnMotes(float x)
{
    // A short wave of motes
    float centerY = randomFloat(150, WORLD_HEIGHT - 150);
    float height = randomFloat(-70, 70);
    for (int i = 0; i < 4; i++)
    {
        Entity *entity = spawnEntity(typeid(Transform2D), typeid(Mote), typeid(Drift));
        getComponent(entity, Mote)->phase = (float) i;
        getComponent(entity, Drift)->speedScale = 1;
        getComponent(entity, Transform2D)->position =
            VEC2(x + ((float) i * 34), centerY + (height * sinf((float) i * 0.9f)));
    }
}

static void startRun(GameState state)
{
    exampleDestroyAllWith(typeid(Drift));
    exampleDestroyAllWith(typeid(Wisp));

    Entity *wisp = spawnEntity(typeid(Transform2D), typeid(Wisp));
    getComponent(wisp, Transform2D)->position = VEC2(WISP_X, WORLD_HEIGHT * 0.5f);

    game.state = state;
    game.stateTime = 0;
    game.speed = START_SPEED;
    game.distance = 0;
    game.nextSpawnDistance = 0;
    game.motes = 0;
}

static void endRun()
{
    game.state = STATE_OVER;
    game.stateTime = 0;
    game.best = MAX(game.best, score());
}

static bool flipPressed()
{
    return IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT) ||
           IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
}

static void updateGame()
{
    exampleFitCamera(WORLD_WIDTH, WORLD_HEIGHT);
    float dt = exampleFrameTime();
    game.stateTime += dt;

    switch (game.state)
    {
    case STATE_READY:
        if (flipPressed())
        {
            game.state = STATE_PLAYING;
        }
        break;
    case STATE_PLAYING:
        game.speed = MIN(MAX_SPEED, game.speed + (SPEED_GAIN * dt));
        game.distance += game.speed * dt;
        if (game.distance >= game.nextSpawnDistance)
        {
            spawnUrchin(WORLD_WIDTH + 60);
            if (randomInt(0, 2) == 0)
            {
                spawnMotes(WORLD_WIDTH + 60 + (URCHIN_SPACING * 0.35f));
            }
            game.nextSpawnDistance += URCHIN_SPACING;
        }
        break;
    case STATE_OVER:
        // Short pause so a late press doesn't skip the result
        if (game.stateTime > 0.5f && flipPressed())
        {
            startRun(STATE_PLAYING);
        }
        break;
    }
}

static void updateWisp()
{
    Entity *entity = prayEntityLookup(C(typeid(Wisp)), 1);
    auto wisp = getComponent(entity, Wisp);
    auto transform = getComponent(entity, Transform2D);
    if (wisp == nullptr || game.state == STATE_OVER)
    {
        return;
    }

    float dt = exampleFrameTime();

    for (int i = TRAIL_LENGTH - 1; i > 0; i--)
    {
        wisp->trail[i] = wisp->trail[i - 1];
    }
    wisp->trail[0] = transform->position.y;

    if (game.state == STATE_READY)
    {
        transform->position.y = (WORLD_HEIGHT * 0.5f) + (12 * sinf(game.stateTime * 2));
        return;
    }

    if (flipPressed())
    {
        wisp->direction = -wisp->direction;
    }

    wisp->velocity += wisp->direction * WISP_ACCELERATION * dt;
    wisp->velocity = CLAMP(wisp->velocity, -WISP_MAX_SPEED, WISP_MAX_SPEED);
    transform->position.y += wisp->velocity * dt;

    float y = transform->position.y;
    if (y < WEED_HEIGHT + WISP_RADIUS || y > WORLD_HEIGHT - WEED_HEIGHT - WISP_RADIUS)
    {
        endRun();
    }
}

static void updateDrift()
{
    if (game.state != STATE_PLAYING)
    {
        return;
    }

    float dt = exampleFrameTime();
    llist_t entities;
    prayEntityLookupAll(&entities, C(typeid(Drift), typeid(Transform2D)), 2);
    lnode_t *node = nullptr;
    while ((node = llist_pop_front(&entities)) != nullptr) // Popping makes it safe to destroy the entity
    {
        Entity *entity = LLIST_GET_ENTRY(node, Entity);
        auto transform = getComponent(entity, Transform2D);
        transform->position.x -= game.speed * getComponent(entity, Drift)->speedScale * dt;

        auto urchin = getComponent(entity, Urchin);
        if (urchin != nullptr)
        {
            urchin->phase += urchin->bobSpeed * dt;
            transform->position.y = urchin->centerY + (urchin->bobHeight * sinf(urchin->phase));
            transform->rotation += 25 * dt;
        }

        if (transform->position.x < -80)
        {
            exampleDestroyEntity(entity);
        }
    }
}

static void updateCollisions()
{
    if (game.state != STATE_PLAYING)
    {
        return;
    }

    Entity *wisp = prayEntityLookup(C(typeid(Wisp)), 1);
    Vector2 wispPosition = getComponent(wisp, Transform2D)->position;

    llist_t entities;
    lnode_t *node = nullptr;

    prayEntityLookupAll(&entities, C(typeid(Mote)), 1);
    while ((node = llist_pop_front(&entities)) != nullptr)
    {
        Entity *mote = LLIST_GET_ENTRY(node, Entity);
        // Motes are a little easier to grab than they look
        if (exampleCirclesTouch(
                wispPosition, WISP_RADIUS, getComponent(mote, Transform2D)->position, MOTE_RADIUS * 1.6f))
        {
            game.motes++;
            exampleDestroyEntity(mote);
        }
    }

    prayEntityLookupAll(&entities, C(typeid(Urchin)), 1);
    LLIST_FOR_EACH(&entities, node)
    {
        Entity *urchin = LLIST_GET_ENTRY(node, Entity);
        float radius = getComponent(urchin, Urchin)->radius;
        if (exampleCirclesTouch(wispPosition, WISP_RADIUS, getComponent(urchin, Transform2D)->position, radius))
        {
            endRun();
            return;
        }
    }
}

static void drawBackground()
{
    DrawRectangleGradientV(0, 0, (int) WORLD_WIDTH, (int) WORLD_HEIGHT, WATER_TOP, WATER_BOTTOM);

    // Two layers of far away specks, moving slower than the foreground
    for (int layer = 0; layer < 2; layer++)
    {
        float scroll = game.distance * (layer == 0 ? 0.15f : 0.35f);
        for (int i = 0; i < 30; i++)
        {
            float x = fmodf((float) (i * 197 + layer * 83) - scroll, WORLD_WIDTH);
            x = x < 0 ? x + WORLD_WIDTH : x;
            float y = (float) ((i * 131 + layer * 57) % (int) WORLD_HEIGHT);
            DrawCircleV(VEC2(x, y), layer == 0 ? 1.5f : 2.5f, Fade(MOTE_COLOR, layer == 0 ? 0.15f : 0.25f));
        }
    }

    // Stinging weed along both edges
    constexpr float spacing = 24;
    float scroll = fmodf(game.distance, spacing * 2);
    for (int i = -1; i < (int) (WORLD_WIDTH / spacing) + 4; i++)
    {
        float x = ((float) i * spacing) - scroll;
        float sway = 6 * sinf((game.stateTime * 2) + ((float) (i & 1) * PI));
        float height = (i & 1) ? WEED_HEIGHT : WEED_HEIGHT * 0.75f;
        DrawTriangle(VEC2(x - 14, 0), VEC2(x + sway, height), VEC2(x + 14, 0), WEED_COLOR);
        DrawTriangle(VEC2(x + 14, WORLD_HEIGHT),
                     VEC2(x + sway, WORLD_HEIGHT - height),
                     VEC2(x - 14, WORLD_HEIGHT),
                     WEED_COLOR);
    }
}

static void drawEntities()
{
    llist_t entities;
    lnode_t *node = nullptr;

    prayEntityLookupAll(&entities, C(typeid(Mote)), 1);
    LLIST_FOR_EACH(&entities, node)
    {
        Entity *entity = LLIST_GET_ENTRY(node, Entity);
        Vector2 position = getComponent(entity, Transform2D)->position;
        float pulse = 1 + (0.25f * sinf((game.stateTime * 5) + getComponent(entity, Mote)->phase));
        DrawCircleV(position, MOTE_RADIUS * 2 * pulse, Fade(MOTE_COLOR, 0.2f));
        DrawPoly(position, 4, MOTE_RADIUS, 0, MOTE_COLOR);
    }

    prayEntityLookupAll(&entities, C(typeid(Urchin)), 1);
    LLIST_FOR_EACH(&entities, node)
    {
        Entity *entity = LLIST_GET_ENTRY(node, Entity);
        auto transform = getComponent(entity, Transform2D);
        float radius = getComponent(entity, Urchin)->radius;
        for (int i = 0; i < 14; i++)
        {
            float angle = DEG2RAD * (transform->rotation + ((float) i * (360.0f / 14)));
            DrawLineEx(transform->position, prayCalcPointOnCircle(transform->position, angle, radius), 3, URCHIN_COLOR);
        }
        DrawCircleV(transform->position, radius * 0.68f, URCHIN_COLOR);
        DrawCircleV(transform->position, radius * 0.5f, prayColorDesaturate(URCHIN_COLOR, 0.5f));
    }

    Entity *entity = prayEntityLookup(C(typeid(Wisp)), 1);
    auto wisp = getComponent(entity, Wisp);
    Vector2 position = getComponent(entity, Transform2D)->position;
    Color color = game.state == STATE_OVER ? prayColorDesaturate(WISP_COLOR, 0.9f) : WISP_COLOR;
    for (int i = TRAIL_LENGTH - 1; i >= 0; i--)
    {
        float age = (float) i / TRAIL_LENGTH;
        DrawCircleV(VEC2(position.x - ((float) i * 6), wisp->trail[i]), WISP_RADIUS * (1 - age), Fade(color, 0.12f));
    }
    DrawCircleV(position, WISP_RADIUS * 2.2f, Fade(color, 0.18f));
    DrawCircleV(position, WISP_RADIUS, color);
    // The bright core leans the way the wisp is being pushed
    DrawCircleV(VEC2(position.x, position.y + (wisp->direction * 4)), WISP_RADIUS * 0.45f, WHITE);
}

static void drawHud()
{
    constexpr float centerX = WORLD_WIDTH * 0.5f;
    if (game.state == STATE_READY)
    {
        exampleDrawTextCentered("TIDEWISP", centerX, 130, 70, WISP_COLOR);
        exampleDrawTextCentered("Space or click: flip between floating and sinking", centerX, 400, 24, RAYWHITE);
        exampleDrawTextCentered("Gather the motes. Avoid everything else.", centerX, 435, 20, MOTE_COLOR);
        return;
    }

    exampleDrawTextCentered(TextFormat("%d", score()), centerX, 50, 48, RAYWHITE);

    if (game.state == STATE_OVER)
    {
        exampleDrawTextCentered("Your light went out", centerX, 200, 44, WISP_COLOR);
        exampleDrawTextCentered(TextFormat("Motes %d    Best %d", game.motes, game.best), centerX, 265, 26, RAYWHITE);
        exampleDrawTextCentered("Space or click to drift again", centerX, 310, 22, MOTE_COLOR);
    }
}

static void initScene(SystemsContext *systems, void *params)
{
    // Systems run in the order they are registered
    praySystemsRegister(systems, (System) {.name = "Wisp", .gameUpdate = updateWisp});
    praySystemsRegister(systems, (System) {.name = "Drift", .gameUpdate = updateDrift});
    praySystemsRegister(systems, (System) {.name = "Collisions", .gameUpdate = updateCollisions});
    praySystemsRegister(systems, (System) {.name = "Game", .gameUpdate = updateGame});
    praySystemsRegister(systems, (System) {.name = "Background", .renderUpdateWorldSpace = drawBackground});
    praySystemsRegister(systems, (System) {.name = "Entities", .renderUpdateWorldSpace = drawEntities});
    praySystemsRegister(systems, (System) {.name = "HUD", .renderUpdateWorldSpace = drawHud});

    startRun(STATE_READY);
}

int main()
{
    tMemInit();
    srandom((unsigned) time(nullptr));

    prayEngineInitWithSize("Tidewisp", (int) WORLD_WIDTH, (int) WORLD_HEIGHT);

    prayRegisterDefaultComponents();
    REGISTER_TYPE(Wisp);
    REGISTER_TYPE(Urchin);
    REGISTER_TYPE(Mote);
    REGISTER_TYPE(Drift);
    registerComponent(Wisp, initWisp, nullptr);
    registerComponent(Urchin, nullptr, nullptr);
    registerComponent(Mote, nullptr, nullptr);
    registerComponent(Drift, nullptr, nullptr);

    Scene *scene = praySceneNew("Tidewisp", (SceneCallbacks) {.init = initScene});
    prayEngineLoadScene(scene, nullptr);
    prayEngineRun();

    praySceneFree(scene);
    prayEngineDestroy();
    exampleReportMemory();
    tMemDestroy();
    return 0;
}
