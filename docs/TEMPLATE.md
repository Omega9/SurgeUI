# SurgeUI — правила шаблона

Демо — не отдельное приложение, а образец, от которого начинается каждый
следующий плагин. Всё, что видно в демо (шапка, заголовок, кнопки, плашки),
должно браться из библиотеки, а не копироваться в новый проект.

## 1. Откуда брать цифры — `SurgeUI/Defaults.h`

Все метрики шапки и плашек живут в одном месте. В редакторе плагина не
должно быть магических чисел вида `24`, `40`, `28`.

| Что | Значение |
|---|---|
| Высота шапки `headerHeight` | 96 |
| Отступ шапки `headerPadding` | 24 |
| Квадратная кнопка `buttonSize` × `buttonGap` | 40 × 8 |
| Вертикальный отступ кнопок `buttonInsetY` | 28 |
| Блок заголовка `titleX, titleY, titleWidth, titleHeight` | 24, 4, 380, 88 |
| Шрифт заголовка `titleFontFor()` | DejaVu Serif Bold, `clamp(30, 50, h·0.72)` |
| Подзаголовок | 12 pt, строка 16, прижат к низу шапки минус 26 |
| Плашка `cardWidth` / `cardMinWidth` | 460 / 360 |

```cpp
titleArea = surge::Defaults::titleArea();
g.setFont (surge::Defaults::titleFontFor (titleArea.getHeight()));
helpButton->setBounds (surge::Defaults::headerButton (getWidth(), 0));
diceButton->setBounds (surge::Defaults::headerButton (getWidth(), 1));
```

Правый край шапки считается от правого края окна: индекс 0 — ближайшая
к краю кнопка, каждый следующий шаг — `buttonSize + buttonGap`. Кнопки в
шапке всегда квадратные и одного размера (`DICE` и `?` в том числе).

## 1a. Настройки — `SurgeUI/SettingsButton.h`

Все настройки плагина (тема, режимы, диагностика) живут в одном меню
шестерёнки в правом углу шапки. Кнопка рисует металлическую шестерню
через `SurgeLookAndFeel::buttonPlate()` и владеет только меню; содержимое
и реакция — у плагина.

```cpp
auto* gear = new surge::SettingsButton();
gear->fillMenu = [this] (juce::PopupMenu& m) { m.addSubMenu ("Theme", themeItems); };
gear->onResult = [this] (int id) { applySetting (id); };
gear->setBounds (surge::Defaults::headerButton (getWidth(), 0));
```

Порядок шапки справа налево: **шестерёнка (0), `?` (1), DICE (2), A>B (3)**.
A>B стоит в шапке и шире на две кнопки: `buttonSize * 2 + buttonGap`.

## 2. Плашки — `SurgeUI/CardOverlay.h`

Любая плашка (About, Help, будущие) — подкласс `CardOverlay`. Базовый
класс рисует рамку по теме, держит внутренние отступы и обрабатывает клик.

```cpp
class HelpCard : public surge::CardOverlay
{
public:
    HelpCard() : CardOverlay ("Help") { /* метки, setInterceptsMouseClicks(false) */ }

protected:
    void layoutContent (juce::Rectangle<int> area) override { /* раскладка внутри */ }
    bool handleClick (const juce::Point<int>& p) override
    {
        if (link.getBounds().contains (p)) { openUrl(); return true; }
        return false;
    }
};
```

Правила одинаковы для всех:

1. Клик по карточке закрывает её (`onClose`), если `handleClick` не поглотил клик.
2. Клик вне карточки — забота редактора: `mouseUp` вызывает `closeAllCards()`,
   поэтому карточка не может «вспыхнуть и остаться».
3. Пока открыта любая карточка, редактор не реагирует на свои клики вроде
   заголовка; `Esc` закрывает любую карточку.
4. Показ — только через `card->showIn (editor, -1, height)`; размеры и
   центровка не дублируются в плагине.
5. Текст внутри — `juce::Label` с `setInterceptsMouseClicks (false, false)`,
   иначе метка съест клик и карточка не закроется.

## 3. Кнопка DICE — `SurgeUI/DiceButton.h`

Один класс на все плагины: левый клик = новый бросок (владелец рандомит,
`DiceButton` только показывает грань), правый клик = отмена последнего
броска через `onCancel`. Внешний вид грани совпадает везде.

```cpp
auto* dice = new surge::DiceButton();
dice->onClick    = [this] { randomise(); dice->roll(); };
dice->onCancel   = [this] { undoLlastRandomise(); };
```

## 4. A/B — `SurgeUI/ABCompare.h`

Три зоны в одном фрейме `[A] [>] [B]`; `zonesFor()` общий для отрисовки
и мыши, поэтому попадания не расходятся с картинкой. `onSelect(slot)` —
выбор слота, `onCopy()` — перенос активного слота в другой.

## 5. Тема

Цвета берутся только из `ThemeManager::get().getTheme()`; компонент,
которому нужна перекраска на лету, реализует `ThemeAware`. В демо
выбрана `Theme::clinical()` — с неё начинается новый плагин.

## 5a. Сетка и layout.json — `SurgeUI/Grid.h`, `SurgeUI/LayoutStore.h`

Вся геометрия кратна сетке **8 px** (`Grid::cell`). В коде — `Grid::snap()`,
`Grid::cells()`, `Grid::onGrid()`; в файле — координаты **в ячейках**, чтобы
окно на любом DPI держало один ритм.

```cpp
surge::LayoutStore layout { "layout.json" };
layout.load();                                   // нет файла — берутся значения из кода
auto r = layout.get ("header.settings", defaultRect);
layout.set ("header.settings", r);
layout.save();                                   // пишет {"grid":8,"items":[{"name":…,"cells":[…]}]}
layout.offGridItems();                           // проверка перед экспортом и в тестах
```

Правила шапки на сетке: кнопка 5 cells (40), зазор 1 cell (8), разрыв
между группами 2 cells (16), правый край на линии сетки. Пара UNDO/REDO
идёт через 1 cell, от DICE — через 2 cells.

## 5b. HTML-редактор раскладки — `SurgeUI/LayoutHtml.h`

Стандартный способ проектировать интерфейс: страница в браузере из тех же
чисел, что читает `resized()`. Ничего устанавливать не нужно, плагин при
этом не обязан быть запущен.

```cpp
std::vector<surge::LayoutHtmlItem> items;

surge::LayoutHtmlItem it;
it.name = "scale";          // ключ модели
it.kind = "block";          // block | knob | label | tab | panel
it.caption = it.text = "scale";
it.fallback = dial.getBounds();   // реальные размеры из редактора
items.push_back (it);

surge::LayoutHtml::writeFile (path, items, { getWidth(), getHeight() },
                              surge::ThemeManager::get().getTheme(), "Autophony");
```

Что умеет страница:

- перетаскивать и **изменять размер** любого элемента, включая само окно
  (уголок в правом нижнем углу сцены);
- добавлять нефункциональные блоки, панели, вкладки и подписи —
  `+ block`, `+ panel`, `+ tabs`, `+ text`;
- менять текст любого элемента и его кегль: поле **Text** в панели;
- отдавать JSON (**Copy JSON**) и принимать его обратно (**Apply JSON**).

Обратный путь — тоже библиотечный:

```cpp
surge::LayoutHtmlResult r;
surge::LayoutHtml::parse (json, r);        // окно + все элементы с текстами
surge::LayoutHtml::apply (json, layout);   // пишет в LayoutStore, возвращает число
juce::String t = surge::LayoutHtml::textOf (r, "title");
```

`apply()` обновляет и `referenceWidth/Height` — окно, выставленное на
странице, становится базовым размером. Тексты приходят вместе с
геометрией, поэтому переименование заголовка на странице попадает в
программу. Сетка — та же 8 px: всё, что двигается, квантуется по `Grid::cell`.

В демо: **Ctrl+клик** по шестерёнке пишет `surgeui-layout.html`.
В Autophony — то же самое, `autophony-layout.html`.

### Режим раскладки в демо

`L` — включить/выключить. Поверх окна: сетка 8 px (мажорные линии через
4 cells), рамки элементов шапки с координатами в ячейках, красная рамка —
элемент не на сетке. Мышь тянет элементы шапки с квантованием по сетке,
`Ctrl+Z` отменяет перемещение, кнопка **Export** на нижней полосе пишет
`layout.json` в рабочий каталог демо.

Новый плагин берёт этот `layout.json` как заготовку: меняет имена/значения,
`resized()` читает файл, а тест проверяет `allOnGrid()` и отсутствие
пересечений.

## 6. Чек-лист нового плагина

- [ ] Шапка и заголовок — из `Defaults`, без своих чисел.
- [ ] Кнопки шапки — `Defaults::headerButton`, все квадратные.
- [ ] Randomise — `DiceButton`, отмена — правый клик.
- [ ] Сравнение состояний — `ABCompare`.
- [ ] Плашки — подкласс `CardOverlay`, закрытие через `closeAllCards()`.
- [ ] Цвета — только из `Theme`; метки внутри плашек сквозные для мыши.
- [ ] Все размеры и отступы кратны `Grid::cell`; раскладка проверена в режиме `L` и выгружена в `layout.json`.
