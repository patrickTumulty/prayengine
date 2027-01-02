---
name: prayengine-development
description: Architecture, conventions and design rules of prayengine, a general-purpose C11 game engine with an entity component system on top of raylib. Use this for any work in this repository - adding or changing engine features, components, systems, scenes, timing, events, cameras, stats, containers, tests, examples or build files, designing or reviewing an engine API, fixing engine bugs, or deciding whether something a game needs belongs in the engine - even if the request only names a file or a symptom.
---

# prayengine

prayengine is a general-purpose engine in C11: an entity component system, scenes and a main loop on top of raylib. Games
of any genre are built on it, in 2D and 3D, usually with this repository as a submodule.

**It is still in development and hasn't reached 1.0.** What it covers is open, and its API may break. The version is in
`project()` in the main `CMakeLists.txt`. Check it, because the rules for changing the API depend on it (see "Changing a
public API").

`README.md` introduces the features, and the headers in `libs/*/include` are the reference. This file is about the
decisions behind them. Look for an existing mechanism there before adding one.

## What belongs in the engine

**The engine isn't limited to what it does today.** If it makes sense for the engine to handle something, expand it, even
into an area that it has nothing for yet. "It doesn't do that" describes the present and is never a reason against an
idea. The only question is whether it is useful beyond one game:

**Would games that have little in common, say a puzzle game and a flight simulator, both want this?** If they would, but
not in the form that one game needs it, find the general form.

- **The engine provides mechanisms**: entity lifetime, time, scenes, events, cameras, drawing helpers, profiling.
- **Games provide rules and content**: health, weapons, enemies, scores, levels, file formats of their own.

The line is between mechanism and content, and not between what exists and what doesn't. Take the menus of a game.
`prayui` is for tools with a mouse, so there is nothing for them yet: fonts, focus and moving through a menu with a
gamepad are the same in every game, so they would fit. What a particular menu says and what its buttons do is up to the game. The same thinking applies to
any other area, such as audio, input, physics, animation or saving. If an area is new, propose a new library for it when
none of the existing ones is the right place.

When a game asks for a feature, find the mechanism behind it. "Pause while the menu is open" is a time scale. "A missile
that follows its target" is a handle that notices when an entity is gone. The engine has both, and neither knows about
pausing for menus or about missiles.

- Name things after what they do in any game. A value that depends on the game is a parameter or an option.
- One game's need is a good reason to add something, but weak evidence for the shape of its API. Before settling on one,
  sketch how two different games would call it. If no second game comes to mind, it probably belongs in the game.
- Leave policy to the game. The engine can offer a stats overlay, but the game picks the key that shows it.
- A new dependency reaches every game. Ask the user before adding one.

## Libraries

Each one only uses those above it. crox, a submodule, has the base types, array lists, linked lists and logging.

| Library | For | raylib |
| --- | --- | --- |
| `common` | `type(T)`, return codes, containers, hashes, random numbers, `tmem`, undo | no |
| `prayevents` | Posting events to handlers, delayed callbacks. The other libraries don't use it | no |
| `praystats` | Measuring CPU and GPU time, counters | no |
| `prayfields` | Describing the fields of a struct: defaults, limits, TOML | no |
| `prayecs` | Components, entities, the registry, `System` | no |
| `praygcdb` | Gamepad mappings | yes |
| `prayinput` | Named actions with bindings, which maps of them are in use, the last device that was used | yes |
| `praycore` | Window, scenes, plugins, main loop, cameras, time, default 2D components, stats overlay | yes |
| `praytools` | For editors: fly camera, picking with rays, handles | yes |
| `prayui` | Panels on top of raygui, also made from fields | yes |

Put code into the lowest library that works. What doesn't need raylib stays out of `praycore`, so that games can use it
in tests and tools without a window. `prayecs` in particular must never depend on raylib.

`libs/prayphysics` is an unfinished stub that isn't built, and neither is `mem_arena.c` in `common`. Don't build on them
without asking.

## How the engine behaves

Games are written around this, and breaking it by accident often causes no compiler error. Any of it can be changed on
purpose, if that makes the engine better.

**Entities**

- An entity and its components are one allocation, and an array access finds a component. So components are fixed when
  the entity is created. Adding or removing them later needs a redesign, and is not a small feature.
- Components start as zeros, and then the optional init function runs. The deinit function runs before the memory is
  freed.
- Only registered entities are found by loops and lookups.
- `prayEntityDestroy` hides an entity from lookups right away, but its memory stays valid until the end of the frame.
- `EntityHandle` is for remembering an entity longer than that. `{0}` is no entity.
- `prayForEach` loops can be nested, and their body can create and destroy entities. New ones aren't visited.
- `typeid(T)` is a hash of the type's name and ends up in save files. A test has fixed values for it. Runtime ids change
  between runs.

**Frames**

- Order: `gameUpdate`, `fixedUpdate` (0 or more times), `lateUpdate`, `renderPrepare`, `renderUpdateWorldSpace`,
  `renderUpdateScreenSpace`. Within each, systems run in the order they were registered.
- `fixedUpdate` always covers `prayTimeFixedDelta`. A slow frame counts as 0.1 seconds at most, so that it doesn't cause
  even more steps.
- `prayTimeSetScale` in `gameUpdate` affects the same frame.
- A scene's `init` runs on every visit. When the scene ends, its systems are cleared and all entities are destroyed.
- A callback that is left out is skipped, and doesn't show up in the stats.
- Plugins update before the scene and draw after it. `renderPostProcess` is between world space and screen space.
- While a plugin holds the scene, its `gameUpdate`, `fixedUpdate` and `lateUpdate` don't run, and `prayTimeDelta` is 0.
- A plugin's `init` and `destroy` run once per program, and its `start` and `stop` with every scene.

**Input**

- `prayInputUpdate` runs at the start of every frame. A second call in the same frame loses presses of sticks and triggers.
- Of active maps with the same key, the higher layer gets it, and within a layer the one that was registered first.
- Actions in a map that isn't active are never pressed, even if nothing else uses their keys.
- `prayInputSetActive` counts from the next frame on, so that the order of calls within a frame doesn't matter.
- `prayInputCapture` keeps keys from all maps except those in `PRAY_INPUT_UI`.

**Events and timers**

- Handlers run immediately inside `prayEventsPostEvent`, in the order they were registered, until one consumes the event.
- Events are reused, so their data can still hold old values. Whoever posts one fills in all of it.
- `praytimer` uses the real clock. It ignores the time scale, so its timers keep running while a game is paused.

## Writing engine code

- **C11 only.** That means `NULL`, `(void)` for no parameters and `{0}`. No `nullptr`, `constexpr`, `auto`, empty `{}`
  initializers or `[[attributes]]`. Games may use a newer standard, so public headers have to compile as C11 and as C23.
- **GCC on Linux and Windows (MinGW).** Use pthreads, not `threads.h`. `PRIu64` and similar for printing sizes.
- **Names:** public functions start with `pray` and their topic, like `prayTimeSetScale` and `prayEntityDestroy`, and
  headers are `pray_topic.h`. Everything else in a source file is `static`. Some of `common` has older prefixes, like
  `pmap` and `plist`: follow the file you are in.
- **Errors:** functions that can fail return `rc_t`. Use the codes of crox and `common_types.h`, and `RETURN_IF_ERROR`.
  The engine doesn't end the program. That is up to the game.
- **Memory:** use `tmemcalloc`, `tmemmalloc` and `tmemfree`. Debug builds count them, and tests use that to find leaks.
- **Options:** if a function would need many settings, take a struct in which 0 means a good default, as
  `StatsOverlayOptions` does. Games can then set only what they care about.
- **Lists of types:** a macro for callers (`prayEntityNew(...)`), and a function ending in `Types` that takes an array and
  a length, for lists that are built while running. `PRAY_TYPES` connects them.
- **Documentation:** a header says what a caller has to know, with a short example if the use isn't obvious. Functions in
  source files that need more have a Doxygen comment that lists the return codes.
- **Speed:** lookups, loops and the stats functions run many times per frame. Don't allocate or log in them. Measure with
  `praystats` before making something more complicated to make it faster.
- Format with `.clang-format`.

## Changing a public API

**Before 1.0**, which is now, a better API is worth more than a stable one:

- Rename, reshape and remove freely. Don't keep old names, wrappers or deprecated versions around, and don't bend a
  design to avoid breaking something.
- Change everything in this repository along with it: the other libraries, the tests, the examples and
  `README.md`. The examples are also the best place to see whether the new API is pleasant to use.
- If the same code still compiles but now behaves differently, mention it in the summary, because no compiler will. If
  there is a choice, make the old use fail to compile.

**From 1.0 on**, the API is frozen, and it only breaks in a version that documents the change:

- Always call out a breaking change to the user before making it, with what games have to change. This includes changes
  in behavior, and not only in declarations.
- Prefer adding a function, or an option that does nothing at 0.
- A break needs a new major version, and a description of the change and how to adapt to it.

## Tests

Tests use CUnit, in `libs/<library>/tests`. The tests of `prayecs` are in `libs/praycore/tests`. A new test file also has to
be added to the library's `CMakeLists.txt`, with a `register...Tests` function that `main.c` calls. So does a new source
file.

Tests run without a window. If logic can only be tested with one, separate it from the drawing: `prayTimeAdvance` takes
the length of a frame as a parameter for this reason. After freeing everything, check that `tMemGetStats().current` is 0.

```sh
cmake -S . -B build
cmake --build build --parallel --target common_test prayevents_test praystats_test prayfields_test \
    praycore_test prayinput_test praytools_test praygcdb prayui flappy_prayer block_builder
ctest --test-dir build --output-on-failure
```

Naming the targets skips raylib's own examples. CI fails on any warning, and runs the tests with Valgrind and with
sanitizers. To find those problems first, use a second build folder:

```sh
cmake -S . -B build/sanitize -DCMAKE_BUILD_TYPE=Debug \
    "-DCMAKE_C_FLAGS_DEBUG=-g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all"
```

`-DWARNINGS_AS_ERRORS=ON` does the same for warnings, but not together with the sanitizers, which can cause false ones.
Drawing isn't tested, so say what the user should look at, and in which example.
