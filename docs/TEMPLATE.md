# SurgeUI — template rules

The demo is not a separate application: it is the sample every next plugin
starts from. Everything visible in the demo (header, title, buttons, plates)
must come from the library, not be copied into a new project.

## 1. Where the numbers come from — `SurgeUI/Defaults.h`

Every metric of the header and the plates lives in one place. A plugin editor
must not contain magic numbers such as `24`, `40`, `28`.

| What | Value |
|---|---|
| Header height `headerHeight` | 96 |
| Header padding `headerPadding` | 24 |
| Square button `buttonSize` × `buttonGap` | 40 × 8 |
| Vertical button inset `buttonInsetY` | 28 |
| Title block `titleX, titleY, titleWidth, titleHeight` | 24, 4, 380, 88 |
| Title font `titleFontFor()` | DejaVu Serif Bold, `clamp(30, 50, h·0.72)` |
| Subtitle | 12 pt, 16 line box, pinned 26 px above the header bottom |
| Plate `cardWidth` / `cardMinWidth` | 460 / 360 |

```cpp
titleArea = surge::Defaults::titleArea();
g.setFont (surge::Defaults::titleFontFor (titleArea.getHeight()));
helpButton->setBounds (surge::Defaults::headerButton (getWidth(), 0));
diceButton->setBounds (surge::Defaults::headerButton (getWidth(), 1));
```

The right edge of the header is measured from the window edge: index 0 is the
button closest to the edge, every next step is `buttonSize + buttonGap`.
Header buttons are always square and of one size (`DICE` and `?` included).

## 1a. Settings — `SurgeUI/SettingsButton.h`

Every plugin setting (theme, modes, diagnostics) lives in one gear menu in the
right corner of the header. The button paints a metal gear through
`SurgeLookAndFeel::buttonPlate()` and owns only the menu; the contents and the
reaction belong to the plugin.

```cpp
auto* gear = new surge::SettingsButton();
gear->fillMenu = [this] (juce::PopupMenu& m) { m.addSubMenu ("Theme", themeItems); };
gear->onResult = [this] (int id) { applySetting (id); };
gear->setBounds (surge::Defaults::headerButton (getWidth(), 0));
```

Header order from right to left: **gear (0), `?` (1), DICE (2), A>B (3)**.
A>B sits in the header and is two buttons wide: `buttonSize * 2 + buttonGap`.

## 2. Plates — `SurgeUI/CardOverlay.h`

Any plate (About, Help, future ones) is a `CardOverlay` subclass. The base
class paints the frame from the theme, keeps the inner padding and handles
clicks.

```cpp
class HelpCard : public surge::CardOverlay
{
public:
    HelpCard() : CardOverlay ("Help") { /* labels, setInterceptsMouseClicks(false) */ }

protected:
    void layoutContent (juce::Rectangle<int> area) override { /* inner layout */ }
    bool handleClick (const juce::Point<int>& p) override
    {
        if (link.getBounds().contains (p)) { openUrl(); return true; }
        return false;
    }
};
```

The rules are the same for all of them:

1. A click on the card closes it (`onClose`) unless `handleClick` swallowed it.
2. A click outside the card is the editor's business: `mouseUp` calls
   `closeAllCards()`, so a card can never "flash and stay".
3. While any card is open the editor ignores its own clicks such as the title;
   `Esc` closes any card.
4. Showing — only through `card->showIn (editor, -1, height)`; sizes and
   centring are never duplicated in the plugin.
5. Text inside is a `juce::Label` with `setInterceptsMouseClicks (false, false)`,
   otherwise the label eats the click and the card will not close.

## 3. DICE button — `SurgeUI/DiceButton.h`

One class for every plugin: left click = a new roll (the owner randomises,
`DiceButton` only shows the face), right click = cancel the last roll through
`onCancel`. The face looks the same everywhere.

```cpp
auto* dice = new surge::DiceButton();
dice->onClick    = [this] { randomise(); dice->roll(); };
dice->onCancel   = [this] { undoLlastRandomise(); };
```

## 4. A/B — `SurgeUI/ABCompare.h`

Three zones in one frame `[A] [>] [B]`; `zonesFor()` is shared by painting and
hit testing, so clicks never disagree with the picture. `onSelect(slot)` picks
a slot, `onCopy()` moves the active slot into the other one.

## 5. Theme

Colours come only from `ThemeManager::get().getTheme()`; a component that needs
to repaint on a theme change implements `ThemeAware`. The demo uses
`Theme::clinical()` — a new plugin starts from it.

## 5a. Grid and layout.json — `SurgeUI/Grid.h`, `SurgeUI/LayoutStore.h`

All geometry is a multiple of the **8 px** grid (`Grid::cell`). In code:
`Grid::snap()`, `Grid::cells()`, `Grid::onGrid()`; in the file: coordinates
**in cells**, so the window keeps one rhythm at any DPI.

```cpp
surge::LayoutStore layout { "layout.json" };
layout.load();                                   // no file — the compiled values are used
auto r = layout.get ("header.settings", defaultRect);
layout.set ("header.settings", r);
layout.save();                                   // writes {"grid":8,"items":[{"name":…,"cells":[…]}]}
layout.offGridItems();                           // check before export and in tests
```

Header rules on the grid: a button is 5 cells (40), the gap is 1 cell (8), the
break between groups is 2 cells (16), the right edge sits on a grid line. The
UNDO/REDO pair is separated by 1 cell, from DICE by 2 cells.

## 5b. HTML layout editor — `SurgeUI/LayoutHtml.h`

The standard way to design the interface: a page in the browser built from the
same numbers `resized()` reads. Nothing to install, and the plugin does not
have to be running.

```cpp
std::vector<surge::LayoutHtmlItem> items;

surge::LayoutHtmlItem it;
it.name = "scale";          // model key
it.kind = "block";          // block | knob | label | tab | panel
it.caption = it.text = "scale";
it.fallback = dial.getBounds();   // real sizes taken from the editor
items.push_back (it);

surge::LayoutHtml::writeFile (path, items, { getWidth(), getHeight() },
                              surge::ThemeManager::get().getTheme(), "Autophony");
```

What the page can do:

- drag and **resize** any element, the window included (the handle in the
  bottom right corner of the stage);
- add non-functional blocks, panels, tabs and captions —
  `+ block`, `+ panel`, `+ tabs`, `+ text`;
- change the text of any element and its size: the **Text** field in the panel;
- hand out JSON (**Copy JSON**) and take it back (**Apply JSON**).

The way back is library code too:

```cpp
surge::LayoutHtmlResult r;
surge::LayoutHtml::parse (json, r);        // window + all elements with texts
surge::LayoutHtml::apply (json, layout);   // writes into LayoutStore, returns a count
juce::String t = surge::LayoutHtml::textOf (r, "title");
```

`apply()` also updates `referenceWidth/Height` — a window set on the page
becomes the base size. Texts travel with the geometry, so a title renamed on
the page reaches the program. The grid is the same 8 px: everything that moves
is quantised by `Grid::cell`.

In the demo: **Ctrl+click** on the gear writes `surgeui-layout.html`.
In Autophony the same thing writes `autophony-layout.html`.

### Layout mode in the demo

`L` toggles it. Over the window: an 8 px grid (major lines every 4 cells),
frames of the header elements with their coordinates in cells, a red frame
means the element is off the grid. The mouse drags header elements with grid
snapping, `Ctrl+Z` undoes a move, the **Export** button on the bottom strip
writes `layout.json` into the demo working directory.

A new plugin takes that `layout.json` as a starting point: renames names and
values, `resized()` reads the file, and the test checks `allOnGrid()` and the
absence of overlaps.

## 6. New plugin checklist

- [ ] Header and title come from `Defaults`, no numbers of your own.
- [ ] Header buttons use `Defaults::headerButton`, all square.
- [ ] Randomise uses `DiceButton`, cancel is a right click.
- [ ] State comparison uses `ABCompare`.
- [ ] Plates are `CardOverlay` subclasses, closing goes through `closeAllCards()`.
- [ ] Colours come only from `Theme`; labels inside plates are transparent to the mouse.
- [ ] Every size and gap is a multiple of `Grid::cell`; the layout is checked in `L` mode and exported to `layout.json`.
