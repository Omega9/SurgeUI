#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <SurgeUI/Theme.h>

namespace surge
{
/** Радиоприёмник-шкала выбора гармоники фидбэка.

    Деления шкалы — номера гармоник 1..N, а не частоты: домен шкалы не
    зависит от текущей ноты, поэтому стрелка не «дёргается», когда гитарист
    меняет ноту. Реальная частота n*f0 выводится подписью под стрелкой и
    пересчитывается снаружи через setFundamental().

    Стрелка кодирует четыре состояния (см. DialState). Цвета берутся только
    из Theme; свечение — альфа-пульс поверх токена, без своих констант.

    Компонент не знает ни о параметрах, ни о собственном таймере: владелец
    вызывает tick() из своего 30 Гц тика вместе с AnimatedKnob. */
class HarmonicDial : public juce::Component,
                     public juce::SettableTooltipClient,
                     public ThemeAware
{
public:
    enum class State
    {
        Off,      // байпас: стрелка потемнела
        Idle,     // сигнала нет: обычная стрелка на выбранной гармонике
        Sing,     // идёт сигнал, фидбэк звучит: стрелка светится и пульсирует
        Frozen    // заморозка: стрелка замерла, светлеет и раскаляется
    };

    HarmonicDial();

    ~HarmonicDial() override;

    void applyTheme (const Theme&) override;
    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    /** True while the user owns the value: between mouseDown and the next
        frame after mouseUp. Host echo must not overwrite it in that window. */
    bool isUserDragging() const noexcept;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress&) override;

    /** 30 Гц тик: плавное доезжание стрелки и дыхание свечения.
        Состояние Off/Frozen анимируется здесь же, без отдельного таймера. */
    void tick (double dtSeconds);

    // --- значение -----------------------------------------------------------
    void setNumHarmonics (int n);
    int  getNumHarmonics() const noexcept { return numHarmonics; }

    /** Выбранная гармоника 1..N. Вызов идёт от владельца (мышь, CC, параметр). */
    void setHarmonic (int n, juce::NotificationType notify = juce::sendNotificationSync);
    /** The value the mouse last set. Not the animated needle position:
        during a drag the needle lags behind, and comparing against it made
        the owner think the parameter had not been updated. */
    int  getHarmonic() const noexcept { return juce::jlimit (1, numHarmonics, harmonic); }

    /** Snaps the needle without animation and without notifying the owner.
        Any external write (automation, host echo, preset) goes through here. */
    void showHarmonic (int n) noexcept { harmonic = juce::jlimit (1, numHarmonics, n); displayed = harmonic; repaint(); }

    /** Основной тон входа: задаёт подпись частоты под стрелкой.
        0 — неизвестен, подпись показывает только номер гармоники. */
    void setFundamental (double hz);
    double getFundamental() const noexcept { return fundamental; }

    void setState (State s);
    State getState() const noexcept { return state; }

    /** 0..1 — насколько сильно «живой» сигнал. Для Sing глушит/усиливает пульс. */
    void setLevel (float n) { level = juce::jlimit (0.0f, 1.0f, n); }

    /** Препятствие: деления выше найквиста для текущего f0 рисуются серыми. */
    void setMaxHarmonic (int n);

    /** Called on mouse-up / key change: time to commit the value (host
        parameter, preset). Fired once per gesture, never per pixel - writing
        a parameter on every drag step makes the host echo it back and fight
        the pointer. */
    std::function<void (int)> onHarmonicCommitted;

    /** Вызывается при выборе мышью/колесом/клавишей. */
    std::function<void (int)> onHarmonicChanged;

    /** Подсказка-чтение для тултипа и тестов. */
    juce::String valueText() const;

private:
    float xForHarmonic (double n) const;
    int   harmonicAt (float x) const;
    void  choose (int n);
    juce::Rectangle<float> scaleBounds() const;
    juce::Colour strokeColour() const;
    juce::Colour glowColour() const;

    Theme theme = Theme::defaultTheme();

    int    numHarmonics = 8;
    int    maxHarmonic  = 8;
    int    harmonic     = 1;     // выбранная гармоника (целая, не double)
    double displayed    = 1.0;   // анимированное положение стрелки
    double fundamental  = 0.0;
    float  level        = 0.0f;
    State  state        = State::Idle;

    double phase        = 0.0;   // фаза пульса свечения, 0..1
    double stateBlend   = 0.0;   // 0..1 кроссфейд между состояниями
    State  lastState    = State::Idle;

    bool   dragging     = false;
    bool   userActive   = false;
    int    hoverHarm    = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HarmonicDial)
};
} // namespace surge
