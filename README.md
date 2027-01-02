<h1 align="center">
  🙏 Pray Engine 🙏
</h1>

The `prayengine` is a hobbyist project. Built on top of [raylib](https://github.com/raysan5/raylib), `prayengine` is written in C11 and provides an entity component system (ECS) for structuring and organizing your game project.  

## Getting Started

Submodules live in `extern/`:

| Submodule | Used for |
| --- | --- |
| [raylib](https://github.com/raysan5/raylib) | Window, input and drawing |
| [crox](https://github.com/patrickTumulty/crox) | Base types, array lists, linked lists and logging |
| [raygui](https://github.com/raysan5/raygui) | The controls of `prayui` |
| [tomlc17](https://github.com/cktan/tomlc17) | Reading TOML |
| [SDL_GameControllerDB](https://github.com/mdqinc/SDL_GameControllerDB) | Gamepad mappings |

```sh
git submodule update --init
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

The tests need [CUnit](https://cunit.sourceforge.net/). Turn them off with `-DBUILD_TESTS=OFF`.

On Windows, build with GCC from [MSYS2](https://www.msys2.org/) (the UCRT64 environment). MSVC isn't supported, because the engine uses POSIX threads and clocks.

If you cloned before the submodules moved to `extern/`, run `git submodule update --init` after pulling.

## Components and Types

Engine functions take type handles, written `type(T)`:

```c
Entity *entity = prayEntityNew(type(Transform2D), type(Sprite2D));
prayEntityRegister(entity);

prayForEach(other, type(Transform2D), type(Sprite2D))
{
    Transform2D *transform = getComponent(other, Transform2D);
}

prayEntityDestroy(entity);
```

Loops can be nested, and it is safe to create and destroy entities inside them. A destroyed entity is no longer found by lookups, but pointers to it stay valid until the end of the frame. The end of a scene destroys all of its entities.

To remember an entity for longer than a frame, keep a handle instead of a pointer. It notices when the entity is gone:

```c
missile->target = prayEntityGetHandle(entity);

Entity *target = prayEntityFromHandle(missile->target); // NULL if it was destroyed
```

To make your own component, use `DECLARE_TYPE(T)` in a header and `DEFINE_TYPE(T)` in a source file, then register it at startup with an optional init and deinit function:

```c
registerComponent(Player, NULL, NULL);
```

To identify a component in a save file, write `typeid(T)`. It is a hash of the type's name, so it is the same on every run. When loading, `prayComponentFindByTypeId` turns it back into a type handle. Types also have a runtime ID, which the engine uses for fast lookups. It can change between runs, so never save it.

## Updates and Time

Every frame, the engine calls these for all systems, in this order, and then draws:

| Callback | Used for |
| --- | --- |
| `gameUpdate` | Input, and anything that doesn't need fixed steps |
| `fixedUpdate` | Physics and game rules. Each call covers the same amount of time, `prayTimeFixedDelta()`, so it runs any number of times per frame |
| `lateUpdate` | What follows something that moved, like a camera |

There are 60 steps per second, unless the scene sets another rate:

```c
praySceneSetFixedRate(scene, 120);
```

Steps rarely end exactly when a frame is drawn. For smooth movement, draw things between their last two positions, at `prayTimeStepProgress()`. `prayTimeSetScale` slows the game down, and 0 pauses it. `prayTimeDelta()` is how long the frame is at that speed.

## Drawing in 2D and 3D

To draw a frame, the engine calls these for all systems, in this order:

| Callback | Used for |
| --- | --- |
| `renderPrepare` | Drawing to textures that the scene needs, like shadow maps. There is no camera yet |
| `renderUpdateWorldSpace` | The game world, seen through the camera |
| `renderUpdateScreenSpace` | The UI, in pixels of the window and on top of the world |

Scenes are 2D, and use `prayGetCamera()`. To make one 3D, set its mode, and move `prayGetCamera3D()` in an update:

```c
Scene *scene = praySceneNew("Level", (SceneCallbacks){.init = initLevel});
praySceneSetMode(scene, SCENE_3D);
```

Each scene has its own mode, so a 2D menu can load a 3D level.

In large worlds, distant surfaces that are close to each other flicker. `praySceneSetDepthMode(scene, SCENE_DEPTH_REVERSED)` prevents it, and removes the far plane. It needs OpenGL 4.5 or `GL_ARB_clip_control`, and falls back to standard depth without it.

`prayEngineSetAntialiasing(4)` smooths the edges of everything, in 2D and 3D. At high resolutions it is a lot faster than raylib's `FLAG_MSAA_4X_HINT`, so use only one of them.

## Fields: Defaults, Files and Panels

Describe the fields of a struct once, with `pray_fields.h`:

```c
static const PrayField LAMP_FIELDS[] = {
    PRAY_FIELD_FLOATS(Lamp, position, .hint = "Meters"),
    PRAY_FIELD_COLOR(Lamp, color, .numbers = {255, 214, 170}), // The default
    PRAY_FIELD_FLOAT(Lamp, strength, .numbers = {1}, .limits = PRAY_RANGE(0, 10)),
    PRAY_FIELD_BOOL(Lamp, isOn, .numbers = {true}),
};
static const PrayFieldList LAMP = PRAY_FIELD_LIST(LAMP_FIELDS);
```

Limits can also have one end only, with `PRAY_MIN` or `PRAY_MAX`. A field whose type doesn't fit its macro doesn't compile.

That is enough to set defaults, to save and load it as TOML, and to edit it in a panel:

```c
prayFieldsSetDefaults(&LAMP, &lamp);
prayFieldsLoadFile(&LAMP, &lamp, sizeof(lamp), "lamp.toml");
prayUiFields(&LAMP, &lamp);
```

Mistakes in a file are logged with their line, all of them at once, and the object then keeps its values. Saving doesn't keep comments, so use it for files that only the program writes.

## Input Actions

With `pray_input.h`, a game asks for actions instead of keys:

```c
static const PrayAction UNDO = {"undo", {PRAY_KEY_WITH(KEY_Z, PRAY_CTRL)}};
static const PrayAction JUMP = {"jump", {PRAY_KEY(KEY_SPACE), PRAY_PAD(GAMEPAD_BUTTON_RIGHT_FACE_DOWN)}};

if (prayActionPressed(&JUMP)) jump();
```

The engine notices whether the player uses the keyboard or a gamepad, so that `prayActionHint` can name the right button. Sticks and triggers can be bound too, with `PRAY_PAD_AXIS`, and `prayActionAmount` says how far they are pressed.

Register each list of actions while it is in use:

```c
PrayInputMapId map = prayInputRegister((PrayInputMap){"Level", actions, ACTION_COUNT, PRAY_INPUT_SCENE});
prayInputSetActive(map, !isMenuOpen);
prayInputUnregister(map);
```

Then the engine knows all keys that are in use. If two active maps have the same one, only the map in the higher layer gets it, or within a layer the one that was registered first, and the log names both. `prayInputMapAt` lists the active maps, to show players what every key does, and `prayInputFindConflicts` is for a screen where they choose keys.

## Panels and Editors

`pray_ui.h` is a layer over raygui for tools, editors and settings: panels that scroll, rows, lists, numbers to drag or type, colors and dialogs. While the mouse or the keyboard belongs to the UI, actions stay quiet, so a click on a panel doesn't also select what is behind it. Colors and the shape of corners come from a `PrayUiTheme`, and `fontPath` in `PrayUiOptions` replaces raylib's font. `prayUiSetTheme` changes the look later. Several parts of a program can each draw a UI in the same frame, such as a scene and a plugin, and what is drawn last is on top.

To edit things in a scene, there is `pray_fly_camera.h`, `pray_picking.h` to find what is under the mouse, `pray_gizmo.h` with handles to move, turn and scale, and `undo_history.h`, which remembers any block of memory. The **block builder** puts all of this together in one file:

```sh
build/examples/block_builder
```

## Plugins

A plugin works in all scenes without them knowing about it, such as a console, a panel for developers, or effects over the picture. It has the callbacks of a system, a list of actions, and some of its own:

```c
prayEngineRegisterPlugin((PrayPlugin){
    .system = {.name = "Console", .gameUpdate = update, .renderUpdateScreenSpace = draw},
    .input = {"Console", actions, ACTION_COUNT},
    .holdsScene = isOpen, // The scene stands still meanwhile
});
```

Plugins update before the scene and draw after it. `isWanted` picks the scenes that they are in. `renderPostProcess` runs between the world and the UI, for shaders over the whole picture, which `pray_full_screen.h` makes short:

```c
prayDrawFullScreen(prayFrameCopy(), vignetteShader);
```

The vignette of the block builder is a plugin like that.

## Performance Stats

An optional overlay shows how long everything takes: the frame rate, how long a frame takes to process, a graph of the last frames to spot spikes with, CPU and GPU times for every system, draw calls, triangles and entities. It is a plugin, so it works in every scene. Register it after all other plugins, so that it is drawn on top:

```c
prayEngineRegisterPlugin(prayStatsOverlayPlugin((StatsOverlayOptions){.toggleKey = KEY_F3}));
```

It stays shown or hidden when the scene changes. To have it in one scene only, register it as the last system of that scene instead:

```c
prayRegisterStatsOverlay(systems, (StatsOverlayOptions){.toggleKey = KEY_F3});
```

While it is hidden, a hint in the corner says which key shows it: "Press F3 to show stats". It follows `toggleKey`, also when `prayStatsOverlaySetToggleKey` changes it later. Set `hidesHint` to leave the hint out. The text grows with the window, or set `textSize` to choose it yourself. `opacity` sets how much of the game shows through the background.

`windowSeconds` sets how much time the graph and the slowest times cover, up to 30 seconds. It is 5 by default. Set `windowKey` to switch between 2, 5, 10 and 30 seconds while playing.

Add your own sections and values with `praystats.h`. Sections can be nested, and show up under the system that they are in:

```c
prayStatsBegin("Pathfinding");
findPaths();
prayStatsEnd();

prayStatsBeginGpu("Shadows"); // Also measures the GPU
drawShadows();
prayStatsEnd();

prayStatsAdd("Paths found", 1);         // Counts up during a frame
prayStatsSet("Enemies alive", enemies); // The last one in a frame counts
```

Nothing is measured until the overlay is shown, or `prayStatsSetEnabled(true)` is called. The results can also be read without the overlay, with `prayStatsGetFrame`, `prayStatsGetSections` and `prayStatsGetValues`.

Some things to know when reading them:

- The max FPS is an estimate of the frame rate without waiting for the display. It is based on the frame processing time, or the GPU time if that is longer.
- The graph shows the processing time, and each bar is the slowest frame of its moment, so spikes stand out even when they still fit in a frame. The number in its corner is the time at the top. Yellow and red frames took longer than the target in total, and the white line is that target, once the graph reaches it.
- "Present and wait" includes waiting for the display. "Frame processing" at the top leaves it out, and is the time that the CPU works on one frame.
- Averages are of the last half second. "Slowest", "highest" and the 99% are of the whole window.
- GPU times need desktop OpenGL with timestamps, which macOS doesn't have.
- The memory values only show up in debug builds, where `tmem` keeps track of allocations.

## Example

**Flappy Prayer**: flap a pair of praying hands through a chapel at night. Each candle you pass lights up.

```sh
build/examples/flappy_prayer
```

Press Space, or click, to flap. F3 shows the performance stats. The example is built by default. Turn it off with `-DBUILD_EXAMPLES=OFF`.
