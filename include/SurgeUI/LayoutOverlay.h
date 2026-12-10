#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <SurgeUI/Grid.h>
#include <SurgeUI/Theme.h>
#include <vector>
#include <utility>

namespace surge
{
/** Имя принадлежит СОДЕРЖИМОМУ панели: "panel.N.knob.0", но не "panel.N".
    Проверка по одной точке считала панель тоже содержимым, и блоки
    панелей пропадали из редактора раскладки. */
inline bool entersPanelArea (const juce::String& n)
{
    if (! n.startsWith ("panel.")) return false;
    return n.indexOfChar ('.') != n.lastIndexOfChar ('.');
}

class LayoutOverlay : public juce::Component
{
public:
    struct Item
    {
        juce::String name;
        juce::Component* c = nullptr;     // если задан, bounds двигают его
        juce::Rectangle<int>* rect = nullptr;  // прямоугольник-заглушку (ровно один из двух)
        bool resizable = true;
        juce::Rectangle<int> drawn;       // что рисовать; не пустое
        juce::Rectangle<int> r() const
        {
            if (c != nullptr) return c->getBounds();
            if (rect != nullptr) return *rect;
            return drawn;
        }
    };

    LayoutOverlay()
    {
        setInterceptsMouseClicks (true, false);
        setWantsKeyboardFocus (true);
    }

    std::function<std::vector<Item>()> getItems;
    std::function<void (const juce::String&, juce::Rectangle<int>, juce::Rectangle<int>)> onMove;
    std::function<void()> onExport;
    /** «Упаковать»: сдвигает именованные кнопки шапки вплотную к правому
        краю, закрывая дыры, оставшиеся от кнопок, которых в этой шапке нет.
        Отдельная кнопка, а не молчаливое поведение загрузки: раскладка не
        должна меняться под руками без команды. */
    std::function<void()> onPack;
    /** "Alt layout" button in the top bar: swaps the working layout with
        layout.alt.json, so blocks can be made compact without losing the
        reference layout. */
    std::function<void()> onSwapLayout;
    /** Leaves the editor: Close on the bar, any click on the bar, right click. */
    std::function<void()> onClose;
    /** Reports the pointer position so the owner can show the contents of
        the panel under it. */
    std::function<void (juce::Point<int>)> onHover;

    void paint (juce::Graphics& g) override
    {
        const auto& t = getTheme();
        for (int x = 0; x < getWidth(); x += Grid::cell)
        {
            g.setColour (t.stroke.withAlpha ((x % (Grid::cell * 4) == 0) ? 0.35f : 0.13f));
            g.drawVerticalLine (x, 0.0f, (float) getHeight());
        }
        for (int y = 0; y < getHeight(); y += Grid::cell)
        {
            g.setColour (t.stroke.withAlpha ((y % (Grid::cell * 4) == 0) ? 0.35f : 0.13f));
            g.drawHorizontalLine (y, 0.0f, (float) getWidth());
        }

        if (getItems)
            for (auto& it : getItems())
            {
                auto r = it.r();
                if (r.isEmpty()) continue;
                // Рамка рисуется там, где модель говорит: никаких фильтров
                // по «зоне шапки» — они прятали сам заголовок.
                if (r.getWidth() < Grid::cell || r.getHeight() < Grid::cell) continue;
                const bool bad = ! Grid::onGrid (r);
                // Заметная рамка: заливка по периметру + линия в 2 px.
                // Раньше была одна линия trem при 0.85 на почти чёрном фоне,
                // и на снимке экрана рамок не было видно вовсе.
                g.setColour ((bad ? t.warn : t.ok).withAlpha (0.10f));
                g.fillRect (r);
                g.setColour (bad ? t.warn : t.ok.withAlpha (0.9f));
                g.drawRect (r, 2.0f);
                g.setColour (bad ? t.warn : t.text);
                g.setFont (10.0f);
                g.drawText (juce::String (Grid::cells (r.getX())) + "," + juce::String (Grid::cells (r.getY()))
                                + "  " + juce::String (Grid::cells (r.getWidth())) + "x"
                                + juce::String (Grid::cells (r.getHeight())),
                            r.translated (0, -12), juce::Justification::centredLeft, false);

                const bool active = &it == activeItem();
                if (active) { g.setColour (t.ok); g.drawRect (r, 2.0f); }
                if (active && it.resizable)
                {
                    g.setColour (t.ok);
                    g.fillRect (resizeHandle (r));
                    g.setColour (t.text);
                    g.setFont (10.0f);
                    g.drawText (juce::String (Grid::cells (r.getWidth())) + "x"
                                    + juce::String (Grid::cells (r.getHeight())),
                                r.translated (0, r.getHeight() + 2), juce::Justification::topLeft, false);
                }
            }

        // The bar sits at the TOP: a bottom strip covered the very items the
        // editor exists to move, and a drag near the window edge hit it.
        auto bar = getLocalBounds().removeFromTop (barHeight).reduced (8, 0);
        g.setColour (t.panelHi.withAlpha (0.97f));
        g.fillRect (bar);
        g.setColour (t.stroke);
        g.drawRect (bar, 1.0f);
        g.setColour (t.text);
        g.setFont (11.0f);
        g.drawText ("Layout: drag a block, corner resizes, Alt+drag inside a block moves its controls, arrows nudge, Ctrl+Z undo, Ctrl+Shift+E or Esc exits",
                    bar.reduced (8, 0).withTrimmedRight (170), juce::Justification::centredLeft, false);
        packBtn = bar.removeFromRight (80).reduced (2, 4);
        g.setColour (t.btn.brighter (0.05f));
        g.fillRoundedRectangle (packBtn.toFloat(), 4.0f);
        g.setColour (t.stroke);
        g.drawRoundedRectangle (packBtn.toFloat(), 4.0f, 1.0f);
        g.setColour (t.text);
        g.drawText ("Pack", packBtn, juce::Justification::centred, false);

        exportBtn = bar.removeFromRight (80).reduced (2, 4);
        g.setColour (t.btn.brighter (0.08f));
        g.fillRoundedRectangle (exportBtn.toFloat(), 4.0f);
        g.setColour (t.stroke);
        g.drawRoundedRectangle (exportBtn.toFloat(), 4.0f, 1.0f);
        g.setColour (t.text);
        g.drawText ("Export", exportBtn, juce::Justification::centred, false);

        swapBtn = bar.removeFromRight (96).reduced (2, 4);
        g.setColour (t.btn.brighter (0.03f));
        g.fillRoundedRectangle (swapBtn.toFloat(), 4.0f);
        g.setColour (t.stroke);
        g.drawRoundedRectangle (swapBtn.toFloat(), 4.0f, 1.0f);
        g.setColour (t.textDim);
        g.drawText ("Alt layout", swapBtn, juce::Justification::centred, false);

        // The bar is the only place that always answers: a click here closes
        // the editor, so it never traps the mouse in a mode with no exit.
        closeBtn = bar.removeFromRight (72).reduced (2, 4);
        g.setColour (t.btn);
        g.fillRoundedRectangle (closeBtn.toFloat(), 4.0f);
        g.setColour (t.trem.withAlpha (0.7f));
        g.drawRoundedRectangle (closeBtn.toFloat(), 4.0f, 1.0f);
        g.setColour (t.text);
        g.drawText ("Close", closeBtn, juce::Justification::centred, false);
    }

    static constexpr int handleSize = 12;
    /** Height of the editor bar at the top of the window. */
    static constexpr int barHeight = 26;

    juce::Rectangle<int> resizeHandle (juce::Rectangle<int> r) const
    {
        return { r.getRight() - handleSize, r.getBottom() - handleSize, handleSize, handleSize };
    }

    /** True when the name belongs to the contents of a block. */
    static bool isInnerName (const juce::String& n) { return n.containsChar ('.'); }

    /** `alt` = false: only top-level blocks are pickable.
        `alt` = true: only the contents of blocks are pickable, topmost first.
        Before, Alt was written into a flag nobody read, so Alt+drag did
        nothing at all. */
    int itemIndexAt (juce::Point<int> p, bool alt) const
    {
        if (! getItems) return -1;
        auto items = getItems();
        // Список приходит уже упорядоченным под ЭТОТ перебор: сначала
        // крупные блоки (rank 0), затем шапка, затем содержимое панелей.
        // Поэтому идём с начала: первый подходящий — самый крупный под
        // курсором. Обратный проход выбирал содержимое панели и мелочи,
        // а сам блок взять было невозможно.
        // Без Alt: сначала мелкие контролы (шапка, содержимое панелей),
        // затем крупные блоки. Иначе блок панели, накрывающий кноб целиком,
        // выигрывал всегда и кноб было не взять. С Alt — только содержимое.
        // Alt: только содержимое панелей, с первого прохода.
        if (alt)
        {
            for (int i = 0; i < (int) items.size(); ++i)
                if (! items[(size_t) i].r().isEmpty() && items[(size_t) i].r().contains (p)
                    && entersPanelArea (items[(size_t) i].name))
                    return i;
            return -1;
        }

        // Без Alt: проход 1 — мелкие контролы (содержимое панелей и шапка),
        // проход 2 — крупные блоки. Раньше здесь стоял return -1 на втором
        // проходе, и STAGE/EQ/KEYBOARD/нижняя панель перестали выбираться.
        for (int pass = 0; pass < 2; ++pass)
            for (int i = 0; i < (int) items.size(); ++i)
            {
                const auto& it = items[(size_t) i];
                if (it.r().isEmpty() || ! it.r().contains (p)) continue;
                const bool small = entersPanelArea (it.name) || it.name.startsWith ("header.");
                if ((pass == 0) != small) continue;
                return i;
            }
        return -1;
    }

    /** The bar belongs to the overlay itself, never to a movable item. */
    juce::Rectangle<int> barRect() const
    {
        return getLocalBounds().removeFromTop (barHeight);
    }

    const Item* activeItem() const
    {
        if (! getItems || activeIdx < 0) return nullptr;
        static thread_local std::vector<Item> copy;
        copy = getItems();
        if (activeIdx >= (int) copy.size()) return nullptr;
        return &copy[(size_t) activeIdx];
    }

    void pollAlt() { updateAlt (juce::ModifierKeys::getCurrentModifiersRealtime()); }

    void updateAlt (const juce::ModifierKeys& m)
    {
        // Alt только разрешает хватать содержимое блоков; набор элементов
        // от него не зависит и не перестраивается — это и давало прыжки.
        // e.mods from a mouse event can be stale for a key pressed after the
        // last move; the global state is the truth at click time.
        const bool now = m.isAltDown() || juce::ModifierKeys::getCurrentModifiers().isAltDown()
                      || juce::ModifierKeys::getCurrentModifiersRealtime().isAltDown();
        altDown = now;
    }

    /** Alt pressed while the mouse is still never fires mouseMove; this is
        the only callback JUCE gives for a bare modifier change. */
    bool keyStateChanged (bool) override
    {
        updateAlt (juce::ModifierKeys::getCurrentModifiersRealtime());
        return false;
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        updateAlt (e.mods);
        if (onHover) onHover (e.getPosition());
        const int idx = itemIndexAt (e.getPosition(), altDown);
        bool onHandle = false;
        if (idx >= 0 && getItems)
        {
            auto items = getItems();
            const auto& it = items[(size_t) idx];
            onHandle = e.getPosition().y > 60 && it.resizable
                    && resizeHandle (it.r()).contains (e.getPosition());
        }
        const bool over = idx >= 0 || exportBtn.contains (e.getPosition())
                       || packBtn.contains (e.getPosition());
        setMouseCursor (onHandle ? juce::MouseCursor::BottomRightCornerResizeCursor
                                 : over ? juce::MouseCursor::PointingHandCursor
                                        : juce::MouseCursor::NormalCursor);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        // Right click is the second way out: it never moves anything.
        if (e.mods.isPopupMenu()) { if (onClose) onClose(); return; }
        updateAlt (e.mods);
        grabKeyboardFocus();
        if (packBtn.contains (e.getPosition())) { if (onPack) onPack(); return; }
        if (exportBtn.contains (e.getPosition())) { if (onExport) onExport(); return; }
        if (swapBtn.contains (e.getPosition())) { if (onSwapLayout) onSwapLayout(); return; }
        if (closeBtn.contains (e.getPosition())) { if (onClose) onClose(); return; }
        if (barRect().contains (e.getPosition())) { if (onClose) onClose(); return; }
        activeIdx = itemIndexAt (e.getPosition(), altDown);
        juce::Logger::writeToLog ("down alt=" + juce::String (altDown ? 1 : 0)
                                  + " idx=" + juce::String (activeIdx)
                                  + (activeIdx >= 0 ? " name=" + getItems()[activeIdx].name : ""));
        if (activeIdx < 0) { repaint(); return; }

        auto items = getItems();
        const auto& it = items[(size_t) activeIdx];
        dragStart = it.r();
        downAt = e.getPosition();
        dragging = true;
        resizing = it.resizable && e.getPosition().y > 60
                && resizeHandle (it.r()).contains (e.getPosition());
        editing = true;
        setMouseCursor (resizing ? juce::MouseCursor::BottomRightCornerResizeCursor
                                 : juce::MouseCursor::DraggingHandCursor);
        repaint();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! editing || ! getItems) return;
        auto items = getItems();
        if (activeIdx < 0 || activeIdx >= (int) items.size()) return;
        const auto& it = items[(size_t) activeIdx];
        const auto delta = e.getPosition() - downAt;

        juce::Rectangle<int> r = dragStart;
        if (resizing)
            r = r.withSize (juce::jmax (Grid::cell, r.getWidth() + delta.x),
                            juce::jmax (Grid::cell, r.getHeight() + delta.y));
        else
            r = r.withPosition (r.getPosition() + delta);

        r = Grid::snap (r);
        juce::Logger::writeToLog ("drag " + it.name + " -> " + r.toString());
        if (onMove) onMove (it.name, r, dragStart);
        repaint();
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (editing && getItems && activeIdx >= 0)
        {
            auto items = getItems();
            if (activeIdx < (int) items.size())
            {
                const auto& it = items[(size_t) activeIdx];
                if (it.r() != dragStart)
                    undo.push_back ({ it.name, dragStart });
            }
        }
        dragging = resizing = editing = false;
        setMouseCursor (juce::MouseCursor::NormalCursor);
        repaint();
    }

    bool keyPressed (const juce::KeyPress& k) override
    {
        if ((k == juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0)) && ! undo.empty())
        {
            auto last = undo.back();
            undo.pop_back();
            if (onMove) onMove (last.first, last.second, last.second);
            repaint();
            return true;
        }

        // Стрелки — сдвиг на ячейку сетки, Shift ×4; Alt+стрелки меняют размер.
        const bool alt = k.getModifiers().isAltDown();
        const int step = (k.getModifiers().isShiftDown() ? 4 : 1) * Grid::cell;
        juce::Point<int> d { 0, 0 };
        if (k == juce::KeyPress::leftKey)  d.x = -step;
        else if (k == juce::KeyPress::rightKey) d.x = step;
        else if (k == juce::KeyPress::upKey)    d.y = -step;
        else if (k == juce::KeyPress::downKey)  d.y = step;
        else return false;

        if (! getItems) return true;
        auto items = getItems();
        if (activeIdx < 0 || activeIdx >= (int) items.size()) return true;
        const auto& it = items[(size_t) activeIdx];
        auto r = it.r();
        if (alt) r = r.withSize (juce::jmax (Grid::cell, r.getWidth() + d.x),
                                 juce::jmax (Grid::cell, r.getHeight() + d.y));
        else     r = r.withPosition (r.getPosition() + d);
        if (onMove) onMove (it.name, Grid::snap (r), it.r());
        repaint();
        return true;
    }

private:
    const Theme& getTheme() const { return ThemeManager::get().getTheme(); }

    int activeIdx = -1;
    juce::Rectangle<int> dragStart;
    juce::Point<int> downAt;
    bool dragging = false, resizing = false, editing = false;
    bool altDown = false;
    juce::Rectangle<int> exportBtn, packBtn, swapBtn, closeBtn;
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> undo;
};

} // namespace surge
