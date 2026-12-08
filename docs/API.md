# SurgeUI — конспект API на один экран

Библиотека закрывает то, чего нет в TrePan и Discord Memory: привязку
параметров, форматирование, раскладку, тему, состояние и анимацию.
Внешний вид (LookAndFeel) перенесён из TrePan без изменений.

## 1. Привязка параметров — `SurgeUI/ParameterBinder.h`

```cpp
surge::ParameterBinder binder (apvts, "tremDepth");      // по ID параметра
binder.attach (knob);                                     // juce::Slider
binder.attach (knob, surge::ValueFormat::percent());      // с форматированием
binder.attach (toggleButton);                             // juce::Button
binder.attach (combo, { "Sine", "Triangle", "Square" });  // juce::ComboBox
binder.resetToDefault();                                  // double-click / R
```

Что даёт: двустороннюю синхронизацию, `beginChangeGesture`/`endChangeGesture`
для хоста, форматирование текста в поле, парсинг введённого значения,
откат по double-click. Ручной `setValueNotifyingHost` в редакторе больше не нужен.

## 2. Форматирование — `SurgeUI/ValueFormat.h`

```cpp
ValueFormat::percent (100.0)   // "42 %"
ValueFormat::decibels()        // "-2.0 dB" / "+1.5 dB"
ValueFormat::hertz()           // "440.0 Hz" / "2.20 kHz"
ValueFormat::division()        // "1/8", "1/16", "8/1"
ValueFormat::note()            // "C#3"
```

`format(v)`, `parse(text, v)`, `maxChars()` — последний нужен, чтобы цифровые
показания не «прыгали» по ширине.

## 3. Тема — `SurgeUI/Theme.h`

```cpp
surge::ThemeManager::get().setTheme (surge::Theme::mineral());
surge::ThemeManager::get().setThemeByName ("A");          // A / B / C
surge::ThemeManager::get().add (myComponent);             // ThemeAware*
```

Компонент реализует `surge::ThemeAware::applyTheme(const Theme&)` и получает
все 26 токенов. Никаких констант в коде.

## 4. Раскладка — `SurgeUI/Layout.h`

```cpp
surge::ZoneLayout layout;
layout.setBaseSize (1180, 760);
layout.declare ("header", { 76, 76, 0 });          // min, max, weight
layout.declare ("stage",  { 110, 160, 0 });
layout.declare ("content",{ 0, 0, 1 });            // вес: забирает остаток
layout.recompute (getLocalBounds());
auto r = layout["stage"];                           // Rectangle<int>
```

Зоны фиксированные, содержимое внутри — `juce::FlexBox`/`juce::Grid`.
`getScale()` даёт коэффициент масштаба от базового размера.

`surge::FocusGroup` — обход Tab и стрелки (шаг / PageUp-Down / R для сброса).

## 5. Состояние — `SurgeUI/StateStore.h`

```cpp
StateStore st = StateStore::fromValueTree (tree);   // с версией схемы
st.setThemeName ("B · Mineral");
st.setSectionOpen (2, true);
auto tree = st.toValueTree();                        // в getStateInformation
```

Хранит: тему, размер окна, раскрытые секции. Старые файлы читаются с
умолчаниями, новые поля игнорируются старым кодом.

## 6. Анимация — `SurgeUI/AnimatedKnob.h`

```cpp
AnimatedKnob knob;
knob.tick (1.0 / 30.0);            // из Timer ×30 Гц
knob.setAutomationAmount (1.0f);   // внешнее кольцо, когда параметр автоматизируется
```

Указатель доезжает до значения плавно, а не прыгает; есть кольцо
«touched», рамка фокуса и обводка при перетаскивании.

## 7. LookAndFeel — `SurgeUI/SurgeLookAndFeel.h`

Рисует ручку, тумблер, кнопку, комбобокс, тултип и пластину так же, как
TrePan, но цвета берёт из активной темы. `Metrics` — единые размеры
(толщина дуги, радиус пластины, высота шапки).

## 7a. Шаблон — `SurgeUI/Defaults.h`, `CardOverlay.h`, `DiceButton.h`, `ABCompare.h`

Демо — образец для всех следующих плагинов. Метрики шапки и заголовка
живут в `Defaults` (`titleArea()`, `titleFontFor()`, `headerButton()`);
плашки наследуют `CardOverlay`; `DiceButton` и `ABCompare` — общие
компоненты, а не код демо. Полные правила, дерево решений и чек-лист
нового плагина — в `docs/TEMPLATE.md`.

## 8. Демо — `demo/Main.cpp`

Standalone-окно: три секции с ручками, тумблерами, комбобоксами,
слайдерами, кнопками RESET/DICE/?, переключатель темы, тултипы,
окно About, клавиатура.

Сборка и запуск:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/SurgeUIDemo_artefacts/Release/SurgeUIDemo
```

## 9. Тесты

Для регрессий: проверка форматирования на границах, синхронизации
`ParameterBinder` в обе стороны и раскладки в заданных размерах —
всё запускается без DAW. Сейчас не реализовано; следующий шаг.
