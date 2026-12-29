
/*
 * Flappy Prayer
 *
 * A pair of praying hands flaps through a chapel at night. Fly between the
 * candles and the banners. Every candle you pass lights up and scores a point,
 * and every ten candles the windows change color and the chapel gets harder.
 *
 * Shows custom components, systems, and creating and destroying entities while
 * the game runs.
 */

#include "common_random.h"
#include "common_type.h"
#include "common_utils.h"
#include "logging_facade.h"
#include "pray_camera.h"
#include "pray_default_components.h"
#include "pray_engine.h"
#include "pray_entity.h"
#include "pray_entity_registry.h"
#include "pray_stats_overlay.h"
#include "pray_utils.h"
#include "raylib.h"
#include "tmem.h"
#include <inttypes.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

#define TARGET_FPS 60

static const float WORLD_WIDTH = 540;
static const float WORLD_HEIGHT = 760;
static const float FLOOR_Y = 690;

static const float HANDS_X = 160;
static const float HANDS_RADIUS = 19; // Slightly smaller than the drawing, to be forgiving
static const float GRAVITY = 1500;
static const float FLAP_SPEED = -440;
static const float MAX_FALL_SPEED = 620;

static const float SCROLL_SPEED = 175;
static const float GATE_SPACING = 265;
static const float GATE_WIDTH = 66;
static const float START_GAP = 205;
static const float MIN_GAP = 160;
static const float FLAME_HEIGHT = 30; // Decoration only, it can't be hit
#define CANDLES_PER_HOUR 10

static const Color WALL_TOP = {30, 26, 48, 255};
static const Color WALL_BOTTOM = {58, 44, 66, 255};
static const Color STONE = {84, 72, 92, 255};
static const Color STONE_DARK = {46, 38, 56, 255};
static const Color WAX = {238, 226, 200, 255};
static const Color WAX_SHADE = {206, 188, 158, 255};
static const Color BANNER = {132, 36, 58, 255};
static const Color GILT = {232, 184, 88, 255};
static const Color INK = {44, 26, 40, 255};
static const Color SKIN = {255, 204, 64, 255};
static const Color SKIN_SHADE = {240, 164, 40, 255};
static const Color SKIN_LINE = {176, 98, 24, 255};
static const Color SLEEVE = {74, 144, 216, 255};
static const Color SLEEVE_SHADE = {44, 100, 172, 255};

// Each part of the night has a name and a window color
typedef struct
{
    const char *name;
    Color glass;
} Hour;

static const Hour HOURS[] = {
    {"Vespers", {214, 120, 80, 255}},
    {"Compline", {92, 104, 190, 255}},
    {"Matins", {70, 160, 150, 255}},
    {"Lauds", {214, 130, 170, 255}},
    {"Prime", {240, 200, 110, 255}},
};
#define HOURS_COUNT ((int)(sizeof(HOURS) / sizeof(HOURS[0])))

typedef struct
{
    float velocity;
    float flapTime; // Seconds left of the flap animation
} Hands;

DECLARE_TYPE(Hands);
DEFINE_TYPE(Hands);

// A candle below and a banner above, with a gap in between
typedef struct
{
    float gapHeight;
    float centerY;
    float swayHeight; // How far the gap moves up and down
    float phase;
    bool isLit;
} Gate;

DECLARE_TYPE(Gate);
DEFINE_TYPE(Gate);

typedef enum
{
    STATE_READY,
    STATE_PLAYING,
    STATE_FALLING,
    STATE_OVER,
} GameState;

typedef struct
{
    GameState state;
    float stateTime;
    float distance;
    float nextGateDistance;
    int score;
    int best;
} Game;

static Game game = {0};
static Entity *handsEntity = NULL; // Lives as long as the Hands system

// ---------------------------------------------------------------- Helpers

static float frameTime(void)
{
    // Limited so that a stall doesn't make everything jump
    return MIN(GetFrameTime(), 1.0f / 30.0f);
}

static bool flapPressed(void)
{
    return IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_UP) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT) ||
           IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
}

static void setState(GameState state)
{
    game.state = state;
    game.stateTime = 0;
}

static void addToWorld(Entity *entity)
{
    if (entity == NULL || prayEntityRegister(entity) != RC_OK)
    {
        lfLogError("Unable to create entity");
        exit(EXIT_FAILURE);
    }
}

static Rectangle bannerRectangle(Vector2 position, const Gate *gate)
{
    return (Rectangle){position.x - (GATE_WIDTH * 0.5f), -400, GATE_WIDTH, position.y - (gate->gapHeight * 0.5f) + 400};
}

static Rectangle candleRectangle(Vector2 position, const Gate *gate)
{
    float top = position.y + (gate->gapHeight * 0.5f);
    return (Rectangle){position.x - (GATE_WIDTH * 0.5f), top, GATE_WIDTH, FLOOR_Y - top};
}

static void spawnGate(void)
{
    int hour = game.score / CANDLES_PER_HOUR;
    Entity *entity = prayEntityNew(type(Transform2D), type(Gate));
    addToWorld(entity);
    Gate *gate = getComponent(entity, Gate);
    gate->gapHeight = MAX(MIN_GAP, START_GAP - ((float)hour * 12));
    gate->swayHeight = MIN(45, (float)hour * 15); // Gaps hold still during the first hour
    gate->phase = randomFloat(0, 2 * PI);
    float margin = (gate->gapHeight * 0.5f) + gate->swayHeight + 70;
    gate->centerY = randomFloat(margin, FLOOR_Y - margin);
    getComponent(entity, Transform2D)->position = VEC2(WORLD_WIDTH + GATE_WIDTH, gate->centerY);
}

static void startRun(GameState state)
{
    prayForEach(entity, type(Gate))
    {
        prayEntityDestroy(entity);
    }

    getComponentRef(handsEntity, Hands) = (Hands){0};
    getComponentRef(handsEntity, Transform2D) = (Transform2D){.position = VEC2(HANDS_X, WORLD_HEIGHT * 0.45f)};

    game.distance = 0;
    game.nextGateDistance = 120;
    game.score = 0;
    setState(state);
}

// ---------------------------------------------------------------- Update systems

static void gameSystemStart(void)
{
    startRun(STATE_READY);
}

static void gameSystemUpdate(void)
{
    // Scale the world to fit the window
    Camera2D *camera = prayGetCamera();
    camera->target = VEC2(WORLD_WIDTH * 0.5f, WORLD_HEIGHT * 0.5f);
    camera->offset = VEC2((float)GetScreenWidth() * 0.5f, (float)GetScreenHeight() * 0.5f);
    camera->zoom = MIN((float)GetScreenWidth() / WORLD_WIDTH, (float)GetScreenHeight() / WORLD_HEIGHT);

    game.stateTime += frameTime();

    if (game.state == STATE_READY && flapPressed())
    {
        setState(STATE_PLAYING);
    }
    else if (game.state == STATE_OVER && game.stateTime > 0.4f && flapPressed())
    {
        startRun(STATE_READY);
    }
}

static void handsSystemInit(void)
{
    handsEntity = prayEntityNew(type(Transform2D), type(Hands));
    addToWorld(handsEntity);
}

static void handsSystemDestroy(void)
{
    prayEntityDestroy(handsEntity);
    handsEntity = NULL;
}

static void handsSystemUpdate(void)
{
    Hands *hands = getComponent(handsEntity, Hands);
    Transform2D *transform = getComponent(handsEntity, Transform2D);
    float dt = frameTime();

    hands->flapTime = MAX(0, hands->flapTime - dt);

    if (game.state == STATE_READY)
    {
        transform->position.y = (WORLD_HEIGHT * 0.45f) + (10 * sinf(game.stateTime * 3));
        return;
    }
    if (game.state == STATE_OVER)
    {
        return;
    }

    if (game.state == STATE_PLAYING && flapPressed())
    {
        hands->velocity = FLAP_SPEED;
        hands->flapTime = 0.25f;
    }

    hands->velocity = MIN(MAX_FALL_SPEED, hands->velocity + (GRAVITY * dt));
    transform->position.y += hands->velocity * dt;
    transform->position.y = MAX(transform->position.y, HANDS_RADIUS);

    // Point up while rising, and tip forward while falling
    float target = hands->velocity < 0 ? 10 : 10 + (95 * (hands->velocity / MAX_FALL_SPEED));
    transform->rotation += (target - transform->rotation) * MIN(1, 12 * dt);

    if (transform->position.y >= FLOOR_Y - HANDS_RADIUS)
    {
        transform->position.y = FLOOR_Y - HANDS_RADIUS;
        game.best = MAX(game.best, game.score);
        setState(STATE_OVER);
    }
}

static void gatesSystemUpdate(void)
{
    if (game.state != STATE_PLAYING)
    {
        return;
    }

    float dt = frameTime();
    game.distance += SCROLL_SPEED * dt;
    if (game.distance >= game.nextGateDistance)
    {
        game.nextGateDistance += GATE_SPACING;
        spawnGate();
    }

    Vector2 handsPosition = getComponent(handsEntity, Transform2D)->position;

    prayForEach(entity, type(Gate), type(Transform2D))
    {
        Gate *gate = getComponent(entity, Gate);
        Transform2D *transform = getComponent(entity, Transform2D);

        gate->phase += 1.6f * dt;
        transform->position.x -= SCROLL_SPEED * dt;
        transform->position.y = gate->centerY + (gate->swayHeight * sinf(gate->phase));

        if (CheckCollisionCircleRec(handsPosition, HANDS_RADIUS, bannerRectangle(transform->position, gate)) ||
            CheckCollisionCircleRec(handsPosition, HANDS_RADIUS, candleRectangle(transform->position, gate)))
        {
            getComponent(handsEntity, Hands)->velocity = 0;
            setState(STATE_FALLING);
            return;
        }

        if (!gate->isLit && transform->position.x < HANDS_X)
        {
            gate->isLit = true;
            game.score++;
        }

        if (transform->position.x < -GATE_WIDTH)
        {
            prayEntityDestroy(entity);
        }
    }
}

// ---------------------------------------------------------------- Drawing

static void chapelSystemRender(void)
{
    DrawRectangleGradientV(0, 0, (int)WORLD_WIDTH, (int)FLOOR_Y, WALL_TOP, WALL_BOTTOM);

    // Pointed windows, scrolling slower than the candles
    Color glass = HOURS[(game.score / CANDLES_PER_HOUR) % HOURS_COUNT].glass;
    const float spacing = 240;
    float scroll = fmodf(game.distance * 0.35f, spacing);
    for (int i = 0; i < 4; i++)
    {
        float x = 100 + ((float)i * spacing) - scroll;
        DrawCircleSector(VEC2(x - 48, 260), 104, -62.5f, 0, 24, STONE);
        DrawCircleSector(VEC2(x + 48, 260), 104, 180, 242.5f, 24, STONE);
        DrawRectangleRec((Rectangle){x - 56, 260, 112, 250}, STONE);
        DrawTriangle(VEC2(x, 180), VEC2(x - 44, 262), VEC2(x + 44, 262), Fade(glass, 0.75f));
        for (int row = 0; row < 4; row++)
        {
            float y = 266 + ((float)row * 59);
            DrawRectangleRec((Rectangle){x - 44, y, 42, 55}, Fade(glass, (row & 1) ? 0.45f : 0.65f));
            DrawRectangleRec((Rectangle){x + 2, y, 42, 55}, Fade(glass, (row & 1) ? 0.65f : 0.45f));
        }
    }
}

static void gatesSystemRender(void)
{
    prayForEach(entity, type(Gate))
    {
        Gate *gate = getComponent(entity, Gate);
        Vector2 position = getComponent(entity, Transform2D)->position;

        // Cloth banner with a swallowtail end and gold trim
        Rectangle banner = bannerRectangle(position, gate);
        float left = banner.x;
        float right = banner.x + banner.width;
        float bottom = banner.y + banner.height;
        DrawRectangleRec((Rectangle){left, banner.y, banner.width, banner.height - 22}, BANNER);
        DrawTriangle(VEC2(left, bottom - 22), VEC2(left, bottom), VEC2(position.x, bottom - 22), BANNER);
        DrawTriangle(VEC2(position.x, bottom - 22), VEC2(right, bottom), VEC2(right, bottom - 22), BANNER);
        DrawRectangleRec((Rectangle){left + 6, banner.y, 3, banner.height - 26}, GILT);
        DrawRectangleRec((Rectangle){right - 9, banner.y, 3, banner.height - 26}, GILT);
        DrawPoly(VEC2(position.x, bottom - 52), 4, 13, 45, GILT);
        DrawPoly(VEC2(position.x, bottom - 52), 4, 7, 45, BANNER);

        // Candle with wax running down the side
        Rectangle candle = candleRectangle(position, gate);
        DrawRectangleRec(candle, WAX);
        DrawRectangleRec((Rectangle){right - 16, candle.y, 16, candle.height}, WAX_SHADE);
        for (int i = 0; i < 3; i++)
        {
            float x = left + 10 + ((float)i * 21);
            float length = 16 + (float)((i * 17) % 23);
            DrawLineEx(VEC2(x, candle.y + 4), VEC2(x, candle.y + length), 9, WAX_SHADE);
            DrawCircleV(VEC2(x, candle.y + length), 5.5f, WAX_SHADE);
        }
        DrawRectangleRec((Rectangle){left - 8, FLOOR_Y - 16, GATE_WIDTH + 16, 16}, GILT);
        DrawLineEx(VEC2(position.x, candle.y), VEC2(position.x, candle.y - 9), 3, INK);
        if (gate->isLit)
        {
            float flicker = 2 * sinf((float)GetTime() * 14);
            Vector2 flame = VEC2(position.x, candle.y - 14);
            DrawCircleV(flame, 34 + flicker, Fade(GILT, 0.2f));
            DrawTriangle(VEC2(flame.x, flame.y - FLAME_HEIGHT + 12 - flicker),
                         VEC2(flame.x - 7, flame.y),
                         VEC2(flame.x + 7, flame.y),
                         ORANGE);
            DrawCircleV(flame, 7.5f, ORANGE);
            DrawCircleV(VEC2(flame.x, flame.y + 1), 4, WAX);
        }
    }

    // Checkered floor
    DrawRectangleRec((Rectangle){0, FLOOR_Y, WORLD_WIDTH, WORLD_HEIGHT - FLOOR_Y}, STONE_DARK);
    float scroll = fmodf(game.distance, 80);
    for (int i = 0; i < 9; i++)
    {
        float x = ((float)i * 80) - scroll;
        DrawRectangleRec((Rectangle){x, FLOOR_Y + 6, 40, 32}, STONE);
        DrawRectangleRec((Rectangle){x + 40, FLOOR_Y + 38, 40, 32}, STONE);
    }
    // Hide everything outside of the world when the window has another shape
    DrawRectangleRec((Rectangle){-2000, -2000, 2000, 5000}, INK);
    DrawRectangleRec((Rectangle){WORLD_WIDTH, -2000, 2000, 5000}, INK);
    DrawRectangleRec((Rectangle){0, -2000, WORLD_WIDTH, 2000}, INK);
    DrawRectangleRec((Rectangle){0, WORLD_HEIGHT, WORLD_WIDTH, 2000}, INK);
}

typedef struct
{
    Vector2 origin;
    float rotation;
} Pose;

static Vector2 posePoint(Pose pose, float x, float y)
{
    float radians = DEG2RAD * pose.rotation;
    return VEC2(pose.origin.x + (x * cosf(radians)) - (y * sinf(radians)),
                pose.origin.y + (x * sinf(radians)) + (y * cosf(radians)));
}

// A rounded shape that changes from one radius to another along its length
static void drawTaper(Pose pose, Vector2 from, Vector2 to, float fromRadius, float toRadius, Color color)
{
    const int steps = 24;
    for (int i = 0; i <= steps; i++)
    {
        float t = (float)i / steps;
        Vector2 point = posePoint(pose, from.x + ((to.x - from.x) * t), from.y + ((to.y - from.y) * t));
        DrawCircleV(point, fromRadius + ((toRadius - fromRadius) * t), color);
    }
}

// One hand and its sleeve. The side is -1 for left and 1 for right
static void drawHand(Pose pose, float side, float spread, float grow, Color skin, Color sleeve)
{
    // The sleeve has flat ends, so it is a thick line instead of a rounded shape
    DrawLineEx(posePoint(pose, side * (10 - (grow * 0.4f)), 13 - grow),
               posePoint(pose, side * (17 + spread + (grow * 0.4f)), 29 - spread + grow),
               19 + (grow * 2),
               sleeve);
    drawTaper(pose, VEC2(side * 9.5f, 14), VEC2(side * 9.5f, 2), 7 + grow, 9 + grow, skin);    // Wrist
    drawTaper(pose, VEC2(side * 9.5f, 2), VEC2(side * 7, -13), 9 + grow, 7 + grow, skin);      // Palm
    drawTaper(pose, VEC2(side * 7, -13), VEC2(side * 4.2f, -29), 7 + grow, 4.2f + grow, skin); // Fingers
}

/*
 * Two mirrored hands pressed together. They are drawn in layers: a slightly
 * bigger outline, the shaded edge, and then the lit surface on top.
 */
static void drawPrayingHands(Pose pose, float flap)
{
    float spread = 7 * flap; // The sleeves swing out like wings during a flap
    for (int side = -1; side <= 1; side += 2)
    {
        drawHand(pose, (float)side, spread, 1.6f, SKIN_LINE, INK);
    }
    for (int side = -1; side <= 1; side += 2)
    {
        drawHand(pose, (float)side, spread, 0, SKIN_SHADE, SLEEVE_SHADE);
        drawHand(pose, (float)side, spread, -1.6f, SKIN, SLEEVE);
    }

    DrawLineEx(posePoint(pose, 0, -32), posePoint(pose, 0, 14), 2, SKIN_LINE);
    for (int side = -1; side <= 1; side += 2)
    {
        float s = (float)side;
        // The thumb's outline stops halfway down, where the thumb joins the palm
        drawTaper(pose, VEC2(s * 7.2f, 4), VEC2(s * 4.6f, -8), 5.6f, 4.4f, SKIN_SHADE);
        drawTaper(pose, VEC2(s * 8.4f, 9), VEC2(s * 4.6f, -8), 4.6f, 2.8f, SKIN);
    }
}

static void handsSystemRender(void)
{
    Transform2D *transform = getComponent(handsEntity, Transform2D);
    float flap = getComponent(handsEntity, Hands)->flapTime / 0.25f;

    if (game.state == STATE_READY || game.state == STATE_PLAYING)
    {
        DrawCircleV(transform->position, 42 + (8 * flap), Fade(GILT, 0.12f + (0.15f * flap)));
    }
    float rotation = game.state == STATE_READY ? 10 : transform->rotation;
    drawPrayingHands((Pose){transform->position, rotation}, flap);
}

static void drawText(const char *text, float y, int fontSize, Color color)
{
    float x = (WORLD_WIDTH - (float)MeasureText(text, fontSize)) * 0.5f;
    int shadow = MAX(2, fontSize / 16);
    DrawText(text, (int)x + shadow, (int)y + shadow, fontSize, INK);
    DrawText(text, (int)x, (int)y, fontSize, color);
}

static void hudSystemRender(void)
{
    if (game.state == STATE_READY)
    {
        drawText("FLAPPY PRAYER", 110, 58, GILT);
        drawText("Space or click to flap", 480, 26, WAX);
        drawText("Light every candle", 516, 20, WAX_SHADE);
        return;
    }

    if (game.state == STATE_OVER)
    {
        DrawRectangleRounded((Rectangle){70, 220, 400, 250}, 0.1f, 8, Fade(INK, 0.9f));
        drawText("Amen.", 244, 56, GILT);
        drawText(TextFormat("Candles lit: %d", game.score), 324, 28, WAX);
        drawText(TextFormat("Best: %d", game.best), 362, 28, WAX);
        drawText("Space or click to try again", 420, 20, WAX_SHADE);
        return;
    }

    drawText(TextFormat("%d", game.score), 40, 60, WAX);
    drawText(HOURS[(game.score / CANDLES_PER_HOUR) % HOURS_COUNT].name, 102, 22, GILT);
}

// ---------------------------------------------------------------- Setup

static void initScene(SystemsContext *systems, void *params)
{
    // Systems run in the order they are registered. The game state goes first so
    // that the press that starts a run is also the first flap
    praySystemsRegister(systems,
                        (System){
                            .name = "Game",
                            .start = gameSystemStart,
                            .gameUpdate = gameSystemUpdate,
                        });
    praySystemsRegister(systems,
                        (System){
                            .name = "Hands",
                            .init = handsSystemInit,
                            .destroy = handsSystemDestroy,
                            .gameUpdate = handsSystemUpdate,
                        });
    praySystemsRegister(systems,
                        (System){
                            .name = "Gates",
                            .gameUpdate = gatesSystemUpdate,
                        });
    praySystemsRegister(systems,
                        (System){
                            .name = "Chapel",
                            .renderUpdateWorldSpace = chapelSystemRender,
                        });
    praySystemsRegister(systems,
                        (System){
                            .name = "Draw Gates",
                            .renderUpdateWorldSpace = gatesSystemRender,
                        });
    praySystemsRegister(systems,
                        (System){
                            .name = "Draw Hands",
                            .renderUpdateWorldSpace = handsSystemRender,
                        });
    praySystemsRegister(systems,
                        (System){
                            .name = "HUD",
                            .renderUpdateWorldSpace = hudSystemRender,
                        });
    prayRegisterStatsOverlay(systems, (StatsOverlayOptions){.toggleKey = KEY_F3});
}

int main(void)
{
    tMemInit();
    srand((unsigned)time(NULL));

    SetConfigFlags(FLAG_MSAA_4X_HINT); // Smooth edges
    prayEngineInitWithSize("Flappy Prayer", (int)WORLD_WIDTH, (int)WORLD_HEIGHT);
    SetTargetFPS(TARGET_FPS);

    prayRegisterDefaultComponents();
    registerComponent(Hands, NULL, NULL);
    registerComponent(Gate, NULL, NULL);

    Scene *scene = praySceneNew("Chapel", (SceneCallbacks){.init = initScene});
    prayEngineLoadScene(scene, NULL);
    prayEngineRun();

    praySceneFree(scene);
    prayEngineDestroy();

#ifdef TMEM_TRACK
    lfLogInfo("%" PRIu64 " bytes still in use", tMemGetStats().current);
#endif
    tMemDestroy();
    return 0;
}
