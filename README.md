# SurgeUI — a UI library for JUCE plugins

> **Work in progress.** SurgeUI is a personal library, written for my own
> plugins. It is still being designed and changes shape as those plugins need
> it: the API is not frozen, themes and components are added or reworked, and
> stability is not something to expect yet. If you use it, pin the versions
> you depend on and expect to adapt the code.

Shared interface library: input handling, parameter binding, value formatting,
layout, theme, state, animations and a standalone demo.

| directory | what lives there |
|---|---|
| `include/SurgeUI/` | public header API |
| `src/` | implementation |
| `demo/` | standalone JUCE application demonstrating every element |
| `reference/` | TrePan and Discord Memory sources as the behaviour reference |
| `themes/` | palettes (A Clinical, B Mineral, C Lab) and the set generator |
| `brief/`, `palette/` | design briefs and the base palette |
| `docs/` | API notes and usage rules |

## Build

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/SurgeUIDemo_artefacts/Release/SurgeUIDemo
```

JUCE is taken from a local checkout or fetched with FetchContent
(see `CMakeLists.txt`).
