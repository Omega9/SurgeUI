# SurgeUI — библиотека UI для плагинов на JUCE

Общая библиотека интерфейса: контроль ввода, привязка параметров,
форматирование значений, раскладка, тема, состояние, анимации и standalone-демо.

| каталог | что там |
|---|---|
| `include/SurgeUI/` | публичный заголовочный API |
| `src/` | реализация |
| `demo/` | standalone JUCE-приложение для демонстрации всех элементов |
| `reference/` | исходники TrePan и Discord Memory как эталон поведения |
| `theme/` | палитры (A Clinical, B Mineral, C Lab) и генератор набора |
| `brief/`, `palette/` | брифы и базовая палитра |
| `docs/` | конспект API и правила использования |

## Сборка

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/SurgeUIDemo_artefacts/Release/SurgeUIDemo
```

JUCE берётся из локального проекта или скачивается FetchContent
(см. `CMakeLists.txt`).
