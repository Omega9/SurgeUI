# SurgeUI — the API on one screen

The library covers what TrePan and Discord Memory lacked: parameter binding,
formatting, layout, theme, state and animation. The look (LookAndFeel) is
carried over from TrePan unchanged.

## 1. Parameter binding — `SurgeUI/ParameterBinder.h`

```cpp
surge::ParameterBinder binder (apvts, "tremDepth");      // by parameter ID
binder.attach (knob);                                     // juce::Slider
binder.attach (knob, surge::ValueFormat::percent());      // with formatting
binder.attach (toggleButton);                             // juce::Button
binder.attach (combo, { "Sine", "Triangle", "Square" });  // juce::ComboBox
binder.resetToDefault();                                  // double-click / R
```

What it gives: two-way synchronisation, `beginChangeGesture`/`endChangeGesture`
for the host, text formatting in the field, parsing of the entered value, and
reset on double-click. A manual `setValueNotifyingHost` in the editor is no
longer needed.

## 2. Formatting — `SurgeUI/ValueFormat.h`

```cpp
ValueFormat::percent (100.0)   // "42 %"
ValueFormat::decibels()        // "-2.0 dB" / "+1.5 dB"
ValueFormat::hertz()           // "440.0 Hz" / "2.20 kHz"
ValueFormat::division()        // "1/8", "1/16", "8/1"
ValueFormat::note()            // "C#3"
```

`format(v)`, `parse(text, v)`, `maxChars()` — the last one keeps a numeric readout
from changing width as the value changes.

## 3. Theme — `SurgeUI/Theme.h`

```cpp
surge::ThemeManager::get().setTheme (surge::Theme::mineral());
surge::ThemeManager::get().setThemeByName ("A");          // A / B / C
surge::ThemeManager::get().add (myComponent);             // ThemeAware*
```

A component implements `surge::ThemeAware::applyTheme(const Theme&)` and
receives all 26 tokens. No constants in the code.

## 4. Layout — `SurgeUI/Layout.h`

```cpp
surge::ZoneLayout layout;
layout.setBaseSize (1180, 760);
layout.declare ("header", { 76, 76, 0 });          // min, max, weight
layout.declare ("stage",  { 110, 160, 0 });
layout.declare ("content",{ 0, 0, 1 });            // weight: takes the rest
layout.recompute (getLocalBounds());
auto r = layout["stage"];                           // Rectangle<int>
```

Zones are fixed, their contents use `juce::FlexBox`/`juce::Grid`.
`getScale()` returns the scale factor relative to the base size.

`surge::FocusGroup` — Tab order and arrow keys (step / PageUp-Down / R to reset).

## 5. State — `SurgeUI/StateStore.h`

```cpp
StateStore st = StateStore::fromValueTree (tree);   // with a schema version
st.setThemeName ("B · Mineral");
st.setSectionOpen (2, true);
auto tree = st.toValueTree();                        // into getStateInformation
```

Stores: theme, window size, expanded sections. Older files are read with
defaults, new fields are ignored by older code.

## 6. Animation — `SurgeUI/AnimatedKnob.h`

```cpp
AnimatedKnob knob;
knob.tick (1.0 / 30.0);            // from a 30 Hz Timer
knob.setAutomationAmount (1.0f);   // outer ring while the parameter is automated
```

The pointer glides to the value instead of jumping; there is a "touched" ring,
a focus frame and an outline while dragging.

## 7. LookAndFeel — `SurgeUI/SurgeLookAndFeel.h`

Paints the knob, toggle, button, combo box, tooltip and plate the way TrePan
does, but takes colours from the active theme. `Metrics` holds the shared sizes
(arc thickness, plate radius, header height).

## 7a. Template — `SurgeUI/Defaults.h`, `CardOverlay.h`, `DiceButton.h`, `ABCompare.h`

The demo is the sample for every next plugin. Header and title metrics live in
`Defaults` (`titleArea()`, `titleFontFor()`, `headerButton()`); plates inherit
`CardOverlay`; `DiceButton` and `ABCompare` are shared components, not demo
code. The full rules, the decision tree and the new-plugin checklist are in
`docs/TEMPLATE.md`.

## 8. Demo — `demo/Main.cpp`

A standalone window: three sections with knobs, toggles, combo boxes, sliders,
RESET/DICE/? buttons, a theme switcher, tooltips, an About window and a
keyboard.

Build and run:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/SurgeUIDemo_artefacts/Release/SurgeUIDemo
```

## 9. Tests

For regressions: formatting at the boundaries, two-way `ParameterBinder`
synchronisation and layout at given sizes — all runnable without a DAW.
Not implemented yet; the next step.
