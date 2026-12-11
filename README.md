# SurgeUI — a UI library for JUCE plugins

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
