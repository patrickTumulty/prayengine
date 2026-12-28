<h1 align="center">
  🙏 Pray Engine 🙏
</h1>

The `prayengine` is a hobbyist project. Built on top of [raylib](https://github.com/raysan5/raylib), `prayengine` provides an entity component system (ECS) for structuring and organizing your game project.  

## Getting Started

Submodules live in `extern/`:

| Submodule | Used for |
| --- | --- |
| [raylib](https://github.com/raysan5/raylib) | Window, input and drawing |
| [crox](https://github.com/patrickTumulty/crox) | Base types, array lists, linked lists and logging |
| [SDL_GameControllerDB](https://github.com/mdqinc/SDL_GameControllerDB) | Gamepad mappings |

```sh
git submodule update --init
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

The tests need [CUnit](https://cunit.sourceforge.net/). Turn them off with `-DBUILD_TESTS=OFF`.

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

Loops can be nested, and it is safe to create and destroy entities inside them. A destroyed entity is no longer found by lookups, but pointers to it stay valid until the end of the frame.

To make your own component, use `DECLARE_TYPE(T)` in a header and `DEFINE_TYPE(T)` in a source file, then register it at startup with an optional init and deinit function:

```c
registerComponent(Player, nullptr, nullptr);
```

To identify a component in a save file, write `typeid(T)`. It is a hash of the type's name, so it is the same on every run. When loading, `prayComponentFindByTypeId` turns it back into a type handle. Types also have a runtime ID, which the engine uses for fast lookups. It can change between runs, so never save it.

## Performance Stats

An optional overlay shows how long everything takes: the frame rate, a graph of the last frames, CPU and GPU times for every system, draw calls, triangles and entities. Register it last, so that it is drawn on top:

```c
prayRegisterStatsOverlay(systems, (StatsOverlayOptions){.toggleKey = KEY_F3});
```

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

- "Present and wait" includes waiting for the display. The CPU total at the top leaves it out.
- GPU times need desktop OpenGL with timestamps, which macOS doesn't have.
- The memory values only show up in debug builds, where `tmem` keeps track of allocations.

## Example

**Flappy Prayer**: flap a pair of praying hands through a chapel at night. Each candle you pass lights up.

```sh
build/examples/flappy_prayer
```

Press Space, or click, to flap. F3 shows the performance stats. The example is built by default. Turn it off with `-DBUILD_EXAMPLES=OFF`.
