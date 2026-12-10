# agent-gpui-lab

Minimal seed repository for a **data-oriented, GPU-rendered, agent-first desktop UI engine** experiment.

## Vision

- **Zero GUI editor:** 100% code-first source of truth in Git.
- **Data-oriented C++23:** `-fno-exceptions -fno-rtti`, flat `UiNode` arrays, zero OOP class hierarchies.
- **Agent-native semantic tree:** Instead of relying on screenshots as a crutch, the engine exposes a compact semantic + layout tree (refs like `@e1`, roles, state, actions, exact rects, and deterministic layout diagnostics such as `overflow` / `offscreen`).
- **Headless-first:** Every app can be driven and verified from CLI/stdin before plugging in a window or GPU renderer.

## Quick Start

### Build & Run (Linux / macOS)

```bash
make
./build/lab --demo
```

Or interactively (stdin/stdout agent protocol):

```bash
./build/lab
```

Commands:
- `snapshot` — print the compact semantic tree with refs, rects, state, and diagnostics
- `click @e<id>` — trigger click action on a node
- `type @e<id> <text>` — set text input value
- `resize <w> <h>` — resize viewport and recompute layout
- `quit` — exit

### Build (Windows, MSVC / Clang)

```powershell
clang++ -std=c++23 -fno-exceptions -fno-rtti -Wall -Wextra -Werror src/main.cpp -o lab.exe
.\lab.exe --demo
```

## Planned Stack

1. **Core:** Flat DOD UI/layout arena + semantic agent protocol (this seed)
2. **Layout:** `Clay` (`clay.h`) or custom flex arena
3. **Window & GPU:** `SDL3` (`SDL_GPU` + `SDL_shadercross`) with instanced uber-quad SDF pass
4. **Text:** `FreeType` + `HarfBuzz` (or `SDL3_ttf`)
5. **Visual fallback:** On-demand offscreen PNG render when visual inspection is actually needed
