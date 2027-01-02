/*
 * A small editor for a scene of blocks. Shows how the parts for editors work together: panels made from fields,
 * actions, the fly camera, picking, handles, undo, and saving. The vignette is a plugin: the editor doesn't know it.
 */

#include "pray_camera.h"
#include "pray_engine.h"
#include "pray_fields.h"
#include "pray_fly_camera.h"
#include "pray_full_screen.h"
#include "pray_gizmo.h"
#include "pray_input.h"
#include "pray_picking.h"
#include "pray_ui.h"
#include "raymath.h"
#include "tmem.h"
#include "undo_history.h"
#include <string.h>

#define MAX_BLOCKS 64
#define NOTHING (-1)
#define PANEL_WIDTH 190

typedef struct
{
    char name[24];
    Vector3 position;
    Vector3 size;
    u8 color[3];
    bool hasOutline;
} Block;

static const char *const AXIS_NAMES[] = {"X", "Y", "Z"};

static const PrayField BLOCK_FIELDS[] = {
    PRAY_FIELD_TEXT(Block, name, .text = "Block"),
    PRAY_FIELD_FLOATS(Block, position, .numbers = {0, 0.5f, 0}, .step = 0.05f, .numberNames = AXIS_NAMES),
    PRAY_FIELD_FLOATS(Block, size, .numbers = {1, 1, 1}, .limits = PRAY_RANGE(0.1f, 20), .numberNames = AXIS_NAMES),
    PRAY_FIELD_COLOR(Block, color, .numbers = {230, 150, 70}),
    PRAY_FIELD_BOOL(Block, hasOutline, .label = "outline", .numbers = {true}),
};
static const PrayFieldList BLOCK = PRAY_FIELD_LIST(BLOCK_FIELDS);

typedef struct
{
    int count;
    int selected;
    Block blocks[MAX_BLOCKS];
} Document;

enum
{
    ACTION_LOOK,
    ACTION_FORWARD,
    ACTION_BACK,
    ACTION_LEFT,
    ACTION_RIGHT,
    ACTION_SELECT,
    ACTION_UNDO,
    ACTION_REDO,
    ACTION_COUNT,
};

static PrayAction actions[ACTION_COUNT] = {
    [ACTION_LOOK] = {"look", {PRAY_MOUSE(MOUSE_BUTTON_RIGHT)}},
    [ACTION_FORWARD] = {"forward", {PRAY_KEY(KEY_W)}},
    [ACTION_BACK] = {"back", {PRAY_KEY(KEY_S)}},
    [ACTION_LEFT] = {"left", {PRAY_KEY(KEY_A)}},
    [ACTION_RIGHT] = {"right", {PRAY_KEY(KEY_D)}},
    [ACTION_SELECT] = {"select", {PRAY_MOUSE(MOUSE_BUTTON_LEFT)}},
    [ACTION_UNDO] = {"undo", {PRAY_KEY_WITH(KEY_Z, PRAY_CTRL)}},
    [ACTION_REDO] = {"redo", {PRAY_KEY_WITH(KEY_Y, PRAY_CTRL), PRAY_KEY_WITH(KEY_Z, PRAY_CTRL | PRAY_SHIFT)}},
};

static Document document;
static UndoHistory *history;
static PrayFlyCamera camera;
static PrayGizmo gizmo;
static PrayInputMapId inputMap;

static Block *selectedBlock(void)
{
    return document.selected == NOTHING ? NULL : &document.blocks[document.selected];
}

static void addBlock(void)
{
    if (document.count < MAX_BLOCKS)
    {
        document.selected = document.count++;
        prayFieldsSetDefaults(&BLOCK, selectedBlock());
    }
}

static void deleteSelected(void)
{
    document.count--;
    for (int i = document.selected; i < document.count; i++)
    {
        document.blocks[i] = document.blocks[i + 1];
    }
    document.selected = NOTHING;
}

static void restore(const void *state)
{
    if (state != NULL)
    {
        memcpy(&document, state, sizeof(document));
    }
}

static void init(void)
{
    prayUiInit((PrayUiOptions){0});
    inputMap = prayInputRegister((PrayInputMap){"Editor", actions, ACTION_COUNT, PRAY_INPUT_SCENE});
    camera = (PrayFlyCamera){.position = {5, 5, 8}, .speed = 6, .fovy = 60};
    prayFlyCameraLookAt(&camera, (Vector3){0});
    memset(&document, 0, sizeof(document));
    addBlock();
    history = undoHistoryNew(4 * 1024 * 1024);
}

static void destroy(void)
{
    history = undoHistoryFree(history);
    prayInputUnregister(inputMap);
    prayUiDestroy();
}

static void updateCamera(void)
{
    if (!prayActionDown(&actions[ACTION_LOOK]))
    {
        return;
    }
    PrayFlyInput input = {
        .look = GetMouseDelta(),
        .right = prayActionAxis(&actions[ACTION_LEFT], &actions[ACTION_RIGHT]),
        .forward = prayActionAxis(&actions[ACTION_BACK], &actions[ACTION_FORWARD]),
    };
    prayFlyCameraUpdate(&camera, &input, GetFrameTime());
}

static void selectAt(Ray ray)
{
    float closest = INFINITY;
    document.selected = NOTHING;
    for (int i = 0; i < document.count; i++)
    {
        const Block *block = &document.blocks[i];
        float distance;
        if (prayRayHitsBox(ray, block->position, QuaternionIdentity(), Vector3Scale(block->size, 0.5f), &distance) &&
            distance < closest)
        {
            closest = distance;
            document.selected = i;
        }
    }
}

static void updateSelection(void)
{
    Ray ray = GetScreenToWorldRay(GetMousePosition(), prayFlyCameraView(&camera));
    bool isPressed = prayActionPressed(&actions[ACTION_SELECT]);
    Block *block = selectedBlock();
    if (block != NULL)
    {
        PrayGizmoTarget target = {block->position, QuaternionIdentity(), block->size};
        PrayGizmoMouse mouse = {ray, isPressed, IsMouseButtonDown(MOUSE_BUTTON_LEFT)};
        prayGizmoUpdate(&gizmo, &target, mouse, camera.position);
        block->position = target.position;
        block->size = target.scale;
    }
    if (isPressed && gizmo.dragged == PRAY_HANDLE_NONE)
    {
        selectAt(ray);
    }
}

static void update(void)
{
    prayUiUpdate();
    updateCamera();
    updateSelection();
    u64 size;
    if (prayActionPressed(&actions[ACTION_UNDO]))
    {
        restore(undoHistoryUndo(history, &size));
    }
    if (prayActionPressed(&actions[ACTION_REDO]))
    {
        restore(undoHistoryRedo(history, &size));
    }
    if (!prayUiIsBusy() && gizmo.dragged == PRAY_HANDLE_NONE)
    {
        undoHistoryAdd(history, &document, sizeof(document));
    }
    *prayGetCamera3D() = prayFlyCameraView(&camera);
}

static void drawWorld(void)
{
    DrawGrid(20, 1);
    for (int i = 0; i < document.count; i++)
    {
        const Block *block = &document.blocks[i];
        DrawCubeV(block->position, block->size, (Color){block->color[0], block->color[1], block->color[2], 255});
        if (block->hasOutline)
        {
            DrawCubeWiresV(block->position, block->size, BLACK);
        }
    }
    const Block *block = selectedBlock();
    if (block != NULL)
    {
        DrawCubeWiresV(block->position, Vector3AddValue(block->size, 0.03f), WHITE);
        prayGizmoDraw(&gizmo,
                      &(PrayGizmoTarget){block->position, QuaternionIdentity(), block->size},
                      *prayGetCamera3D());
    }
}

static void drawPanels(void)
{
    static PrayUiPanel panel = {0};
    static const char *const FILE_NAME = "block.toml";
    prayUiBegin();
    prayUiPanelBegin(&panel, (Rectangle){0, 0, PANEL_WIDTH, prayUiHeight()}, "Block builder");
    prayUiRow(2);
    if (prayUiButton("Add"))
    {
        addBlock();
    }
    if (prayUiButtonIf(document.selected != NOTHING, "Delete"))
    {
        deleteSelected();
    }
    prayUiRow(2);
    if (prayUiToggle("Move", gizmo.mode == PRAY_GIZMO_MOVE))
    {
        gizmo.mode = PRAY_GIZMO_MOVE;
    }
    if (prayUiToggle("Size", gizmo.mode == PRAY_GIZMO_SCALE))
    {
        gizmo.mode = PRAY_GIZMO_SCALE;
    }
    prayUiHeading("Blocks");
    for (int i = 0; i < document.count; i++)
    {
        if (prayUiItem(document.blocks[i].name, i == document.selected))
        {
            document.selected = i;
        }
    }
    Block *block = selectedBlock();
    if (block != NULL)
    {
        prayUiHeading("Selected");
        prayUiFields(&BLOCK, block);
        prayUiRow(2);
        if (prayUiButton("Save"))
        {
            prayFieldsSaveFile(&BLOCK, block, FILE_NAME);
        }
        if (prayUiButton("Load"))
        {
            prayFieldsLoadFile(&BLOCK, block, sizeof(*block), FILE_NAME);
        }
    }
    prayUiSpace(6);
    prayUiHint("Hold the right mouse button to look around, and fly with W, A, S and D. Ctrl+Z is undo, and V "
               "turns the vignette on and off.");
    prayUiPanelEnd();
    prayUiEnd();
}

static void initScene(SystemsContext *systems, void *params)
{
    (void)params;
    praySystemsRegister(systems,
                        (System){
                            .name = "Editor",
                            .init = init,
                            .destroy = destroy,
                            .gameUpdate = update,
                            .renderUpdateWorldSpace = drawWorld,
                            .renderUpdateScreenSpace = drawPanels,
                        });
}

// ---------------------------------------------------------------- A plugin

static const char *const VIGNETTE_SHADER = "#version 330\n"
                                           "in vec2 fragTexCoord;\n"
                                           "uniform sampler2D texture0;\n"
                                           "out vec4 finalColor;\n"
                                           "void main()\n"
                                           "{\n"
                                           "    float fromMiddle = distance(fragTexCoord, vec2(0.5));\n"
                                           "    float light = 1.0 - 0.7 * smoothstep(0.3, 0.75, fromMiddle);\n"
                                           "    finalColor = vec4(texture(texture0, fragTexCoord).rgb * light, 1.0);\n"
                                           "}\n";

static const PrayAction TOGGLE_VIGNETTE[] = {{"vignette", {PRAY_KEY(KEY_V)}}};
static Shader vignetteShader;
static bool isVignetteOn = true;

static void loadVignette(void)
{
    vignetteShader = LoadShaderFromMemory(NULL, VIGNETTE_SHADER);
}

static void unloadVignette(void)
{
    UnloadShader(vignetteShader);
}

static void updateVignette(void)
{
    isVignetteOn ^= prayActionPressed(&TOGGLE_VIGNETTE[0]);
}

static void drawVignette(void)
{
    if (isVignetteOn)
    {
        prayDrawFullScreen(prayFrameCopy(), vignetteShader);
    }
}

static PrayPlugin vignettePlugin(void)
{
    return (PrayPlugin){
        .system = {.name = "Vignette", .init = loadVignette, .destroy = unloadVignette, .gameUpdate = updateVignette},
        .input = {"Vignette", TOGGLE_VIGNETTE, 1},
        .renderPostProcess = drawVignette,
    };
}

int main(void)
{
    tMemInit();
    prayEngineInitWithSize("Block builder", 1280, 720);
    prayEngineSetAntialiasing(4);
    prayEngineRegisterPlugin(vignettePlugin());
    Scene *scene = praySceneNew("Editor", (SceneCallbacks){.init = initScene});
    praySceneSetMode(scene, SCENE_3D);
    prayEngineLoadScene(scene, NULL);
    prayEngineRun();
    praySceneFree(scene);
    prayEngineDestroy();
    tMemDestroy();
    return 0;
}
