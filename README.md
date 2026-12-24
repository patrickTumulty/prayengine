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

## Examples

The example games are built by default. Turn them off with `-DBUILD_EXAMPLES=OFF`.

| Game | Run | Controls |
| --- | --- | --- |
| **Tidewisp**: a small light drifts through the deep, always floating or sinking | `build/examples/tidewisp` | Space or click to flip direction |
| **Sporefall**: burst drifting seed pods before they take root in your garden | `build/examples/sporefall` | Arrows or WASD to move, hold Space to shoot |

`tidewisp` is the simpler one: a single scene with custom components and systems. `sporefall` adds multiple scenes and events.
