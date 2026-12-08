#include <juce_gui_extra/juce_gui_extra.h>
#include <map>
#include <algorithm>
#include <SurgeUI/SurgeLookAndFeel.h>
#include <SurgeUI/ParameterBinder.h>
#include <SurgeUI/AnimatedKnob.h>
#include <SurgeUI/Layout.h>
#include <SurgeUI/StateStore.h>
#include <SurgeUI/PianoKeyboard.h>
#include <SurgeUI/EqCurve.h>
#include <SurgeUI/ModulePanel.h>
#include <SurgeUI/Defaults.h>
#include <SurgeUI/CardOverlay.h>
#include <SurgeUI/DiceButton.h>
#include <SurgeUI/ABCompare.h>
#include <SurgeUI/SettingsButton.h>
#include <SurgeUI/Grid.h>
#include <SurgeUI/LayoutStore.h>
#include <SurgeUI/LayoutModel.h>
#include <set>
#include <SurgeUI/LayoutDefaults.h>
#include <SurgeUI/SurgeTabbedComponent.h>
#include <SurgeUI/SurgeHeader.h>

using namespace surge;

// ---------------------------------------------------------------------------
// Demo processor: parameters only, no audio.
// ---------------------------------------------------------------------------
class DemoProcessor : public juce::AudioProcessor
{
public:
    DemoProcessor()
        : juce::AudioProcessor (BusesProperties()), apvts (*this, &undo, "PARAMS", create())
    {}

    juce::AudioProcessorValueTreeState::ParameterLayout create()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        const juce::StringArray mods { "Trem", "Pan", "Dop" };
        static const char* names[] = { "Depth", "Rate", "Phase", "Width" };
        for (auto m : mods)
            for (auto n : names)
            {
                if (juce::String (n) == "Rate")
                {
                    // Rate is a real frequency: 0.01..20 Hz, log-scaled
                    juce::NormalisableRange<float> r (0.01f, 20.0f, 0.0f);
                    r.setSkewForCentre (2.0f);
                    l.add (std::make_unique<juce::AudioParameterFloat> (m + n, m + " " + n, r, 2.0f));
                }
                else
                {
                    l.add (std::make_unique<juce::AudioParameterFloat> (m + n, m + " " + n,
                            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 42.0f));
                }
            }
        l.add (std::make_unique<juce::AudioParameterFloat> ("wet", "Wet", 0.0f, 100.0f, 100.0f));
        l.add (std::make_unique<juce::AudioParameterFloat> ("inGain", "Input", -60.0f, 24.0f, -2.0f));
        l.add (std::make_unique<juce::AudioParameterFloat> ("outGain", "Output", -60.0f, 24.0f, 0.0f));
        l.add (std::make_unique<juce::AudioParameterBool> ("sync", "Sync", true));
        l.add (std::make_unique<juce::AudioParameterBool> ("tremOn", "Tremolo On", true));
        l.add (std::make_unique<juce::AudioParameterBool> ("panOn", "Auto-Pan On", true));
        l.add (std::make_unique<juce::AudioParameterBool> ("dopOn", "Doppler On", false));
        l.add (std::make_unique<juce::AudioParameterChoice> ("shape", "Waveform",
                juce::StringArray { "Sine", "Triangle", "Square", "Saw" }, 0));
        return l;
    }

    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "SurgeUI Demo"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}

    juce::UndoManager undo { 200 };
    juce::AudioProcessorValueTreeState apvts;
};

// ---------------------------------------------------------------------------
// Плашки демо = подклассы CardOverlay. Фраза, кадрирование и клик по карточке
// живут в базовом классе, здесь только содержимое.
// ---------------------------------------------------------------------------
class HelpCard : public CardOverlay
{
public:
    HelpCard() : CardOverlay ("Help")
    {
        title.setFont (Defaults::cardTitleFont());
        title.setText ("Help", juce::dontSendNotification);
        title.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (title);

        body.setFont (Defaults::cardBodyFont());
        body.setJustificationType (juce::Justification::topLeft);
        body.setText ("Knob: drag up/down; arrows step; PageUp/Down large step; R or double-click resets.\n"
                      "Toggle: click. Combo: click to choose. Slider: drag; double-click resets.\n"
                      "DICE: left click randomises, right click undoes the last roll.\n"
                      "A>B: click A or B to pick a slot, the arrow copies one into the other.\n"
                      "EQ: drag a node; double-click resets gain. Keyboard: click to play, right click marks.\n"
                      "Header title: About. ? : this help.",
                      juce::dontSendNotification);
        body.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (body);
    }

    void applyTheme (const Theme& t) override
    {
        CardOverlay::applyTheme (t);
        title.setColour (juce::Label::textColourId, t.text);
        body.setColour (juce::Label::textColourId, t.text);
    }

protected:
    void layoutContent (juce::Rectangle<int> a) override
    {
        title.setBounds (a.removeFromTop (28));
        a.removeFromTop (6);
        body.setBounds (a);
    }

private:
    juce::Label title, body;
};

class AboutCard : public CardOverlay
{
public:
    AboutCard() : CardOverlay ("About")
    {
        title.setFont (Defaults::cardTitleFont());
        title.setText ("SurgeUI", juce::dontSendNotification);
        title.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (title);

        info.setFont (Defaults::cardLinkFont());
        info.setJustificationType (juce::Justification::topLeft);
        info.setInterceptsMouseClicks (false, false);
        info.setText (juce::String ("Version: ") + "0.1.0\n"
                      "Author: Eoin Gairleog aka Omega9\n"
                      "Framework: JUCE " + juce::String (JUCE_MAJOR_VERSION) + "."
                          + juce::String (JUCE_MINOR_VERSION) + "." + juce::String (JUCE_BUILDNUMBER) + "\n"
                      "Vibcoded with GigaChat Reason", juce::dontSendNotification);
        addAndMakeVisible (info);

        link.setText ("omega9.web.app", juce::dontSendNotification);
        link.setFont (Defaults::cardLinkFont());
        link.setInterceptsMouseClicks (false, false);
        link.setColour (juce::Label::textColourId, Theme::defaultTheme().trem);
        addAndMakeVisible (link);
    }

    void applyTheme (const Theme& t) override
    {
        CardOverlay::applyTheme (t);
        title.setColour (juce::Label::textColourId, t.text);
        info.setColour (juce::Label::textColourId, t.text);
        link.setColour (juce::Label::textColourId, t.trem);
    }

    /** Клик по ссылке открывает сайт; карточка при этом остаётся открытой. */
    bool handleClick (const juce::Point<int>& p) override
    {
        if (link.getBounds().contains (p))
        {
            juce::URL ("https://omega9.web.app").launchInDefaultBrowser();
            return true;
        }
        return false;
    }

protected:
    void layoutContent (juce::Rectangle<int> a) override
    {
        title.setBounds (a.removeFromTop (40));
        a.removeFromTop (6);
        info.setBounds (a.removeFromTop (74));
        link.setBounds (a.removeFromTop (20).withTrimmedLeft (60));
    }

private:
    juce::Label title, info, link;
};

// ---------------------------------------------------------------------------
// ThemeSwatchStrip — палитра темы живыми образцами: вместо произвольного
// спектра ColourSelector, который приносил в интерфейс чужие цвета.
// ---------------------------------------------------------------------------
class ThemeSwatchStrip : public juce::Component, public ThemeAware
{
public:
    ThemeSwatchStrip() { ThemeManager::get().add (this); }
    ~ThemeSwatchStrip() override { ThemeManager::get().remove (this); }

    void applyTheme (const Theme& t) override { theme = t; repaint(); }

    void paint (juce::Graphics& g) override
    {
        const juce::Colour swatches[] =
        {
            theme.bg, theme.panel, theme.panelHi, theme.stroke, theme.btn, theme.btnHi,
            theme.metalLo, theme.metalHi, theme.text, theme.textDim,
            theme.trem, theme.pan, theme.dop, theme.warn, theme.ok, theme.info,
        };

        auto area = getLocalBounds().toFloat();
        const int n = (int) (sizeof (swatches) / sizeof (swatches[0]));
        const int cols = 8, rows = 2;
        const float cw = area.getWidth() / (float) cols;
        const float ch = area.getHeight() / (float) rows;

        for (int i = 0; i < n; ++i)
        {
            auto r = juce::Rectangle<float> (cw * (float) (i % cols), ch * (float) (i / cols),
                                             cw, ch).reduced (1.5f);
            g.setColour (swatches[i]);
            g.fillRoundedRectangle (r, 2.0f);
            g.setColour (theme.stroke);
            g.drawRoundedRectangle (r, 2.0f, 1.0f);
        }
    }

private:
    Theme theme = Theme::defaultTheme();
};

// ---------------------------------------------------------------------------
// SettingsCard — окно настроек на той же почве, что About/Help.
// Плагин добавляет сюда свои секции; демо показывает выбор темы.
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// ControlsPage — «все элементы», страница внутри Settings.
// Вкладки, ползунки, выбор из списка, поле ввода, многострочное поле,
// лист с прокруткой, цвет, раскрывающееся дерево, строка поиска, меню,
// индикаторы и группы. Нужна, чтобы оценить вид контролов в текущей теме.
// ---------------------------------------------------------------------------
class ControlsPage : public juce::Component,
                    private juce::ListBoxModel,
                    public ThemeAware
{
public:
    ControlsPage()
    {
        ThemeManager::get().add (this);

        tabs = new SurgeTabbedComponent (juce::TabbedButtonBar::TabsAtTop);
        tabs->addTab ("STYLE",  ThemeManager::get().getTheme().panel, stylePage = new juce::Component(), true);
        tabs->addTab ("VALUES", ThemeManager::get().getTheme().panel, valuesPage = new juce::Component(), true);
        tabs->addTab ("CONTROLS", ThemeManager::get().getTheme().panel, controlsPage = new juce::Component(), true);

        // Важно: ControlsPage в этот момент ЕЩЁ НЕ добавлена в окно, поэтому
        // getLookAndFeel() по цепочке родителей не находит SurgeLookAndFeel и
        // возвращает глобальный дефолтный LookAndFeel_V4. Именно поэтому
        // слайдеры и прогресс были системно-синими, а смена темы до них не
        // доходила: они рисовались не нашим LookAndFeel.
        // Указываем его явно, когда страницы получат владельца.
        setPageLookAndFeel (nullptr);   // до добавления в окно ничего не ставим
        // Акцент модуля на активной вкладке: латунь / сталь / медь.
        tabs->setTabAccentIndex (0, 0);
        tabs->setTabAccentIndex (1, 1);
        tabs->setTabAccentIndex (2, 2);
        addAndMakeVisible (tabs);

        // --- Style: colour and choice widgets on the left ---------------
        styleLabel.setText ("Colour", juce::dontSendNotification);
        styleLabel.setFont (Defaults::cardLinkFont());
        styleLabel.setInterceptsMouseClicks (false, false);
        stylePage->addAndMakeVisible (styleLabel);

        // Цветовой спектр стандартного ColourSelector — радуга вне палитры.
        // Вместо него пара цветовых образцов темы: кнопка выбора и вывод.
        rgbButton = new juce::TextButton ("Pick colour...");
        rgbButton->onClick = [this]
        {
            const auto current = ThemeManager::get().getTheme().trem;
            auto picker = std::make_unique<juce::ColourSelector> (
                juce::ColourSelector::showColourAtTop
                | juce::ColourSelector::showSliders
                | juce::ColourSelector::showColourspace);
            picker->setCurrentColour (current);
            picker->setSize (320, 300);
            juce::DialogWindow::LaunchOptions lo;
            lo.content.setOwned (picker.release());
            lo.dialogTitle = "Colour";
            lo.dialogBackgroundColour = ThemeManager::get().getTheme().panel;
            lo.escapeKeyTriggersCloseButton = true;
            lo.useNativeTitleBar = true;
            lo.resizable = false;
            lo.launchAsync();
        };
        stylePage->addAndMakeVisible (rgbButton);

        // Палитра темы: живые образцы вместо произвольного спектра.
        paletteStrip = new ThemeSwatchStrip();
        stylePage->addAndMakeVisible (paletteStrip);

        shape = new juce::ComboBox();
        for (int i = 0; i < 6; ++i) shape->addItem ("Shape " + juce::String (i + 1), i + 1);
        shape->setSelectedId (1, juce::dontSendNotification);
        shape->setTooltip ("Combo box: closed and open states");
        stylePage->addAndMakeVisible (shape);

        choice = new juce::ComboBox();
        choice->addItem ("Radio style", 1);
        choice->addItem ("Root menu", 2);
        choice->setSelectedId (1, juce::dontSendNotification);
        stylePage->addAndMakeVisible (choice);

        // --- Values: sliders, text, lists -------------------------------
        auto makeSlider = [this] (double lo, double hi, double v, juce::String suffix)
        {
            auto* s = new juce::Slider (juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight);
            s->setRange (lo, hi);
            s->setValue (v);
            s->setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 18);
            s->setTextValueSuffix (suffix);
            valuesPage->addAndMakeVisible (s);
            return s;
        };
        linSlider = makeSlider (0.0, 100.0, 42.0, " %");
        freqSlider = makeSlider (20.0, 20000.0, 1000.0, " Hz");
        freqSlider->setSkewFactorFromMidPoint (1000.0);

        // A vertically oriented linear slider shows the same theme colours.
        vert = new juce::Slider (juce::Slider::LinearVertical, juce::Slider::TextBoxBelow);
        vert->setRange (0.0, 100.0);
        vert->setValue (65.0);
        valuesPage->addAndMakeVisible (vert);

        textOne = new juce::TextEditor();
        textOne->setText ("C2  0 4 7", juce::dontSendNotification);
        textOne->setTooltip ("Single-line text field");
        valuesPage->addAndMakeVisible (textOne);

        textMulti = new juce::TextEditor();
        textMulti->setMultiLine (true);
        textMulti->setReturnKeyStartsNewLine (true);
        textMulti->setText ("Line one\nLine two\nLine three");
        valuesPage->addAndMakeVisible (textMulti);

        list = new juce::ListBox ("slots", static_cast<juce::ListBoxModel*> (this));
        list->setColour (juce::ListBox::backgroundColourId, ThemeManager::get().getTheme().glass);
        list->setRowHeight (18);
        list->updateContent();
        valuesPage->addAndMakeVisible (list);

        search = new juce::TextEditor();
        search->setTextToShowWhenEmpty ("Search...", ThemeManager::get().getTheme().textDim);
        valuesPage->addAndMakeVisible (search);

        // Radio buttons and check boxes sit under the sliders.
        for (int i = 0; i < 3; ++i)
        {
            auto* r = new juce::ToggleButton ("Radio " + juce::String (i + 1));
            r->setRadioGroupId (7);
            r->setToggleState (i == 0, juce::dontSendNotification);
            valuesPage->addAndMakeVisible (r);
            radios[(size_t) i] = r;
        }
        for (int i = 0; i < 2; ++i)
        {
            auto* c = new juce::ToggleButton ("Option " + juce::String (i + 1));
            c->setToggleState (i == 0, juce::dontSendNotification);
            valuesPage->addAndMakeVisible (c);
            checks[(size_t) i] = c;
        }

        progress = new juce::ProgressBar (progressValue);
        valuesPage->addAndMakeVisible (progress);

        applyTheme (ThemeManager::get().getTheme());
    }

    ~ControlsPage() override { ThemeManager::get().remove (this); }

    void applyTheme (const Theme& t) override
    {
        theme = t;
        if (tabs != nullptr) tabs->juce::TabbedComponent::setColour (juce::TabbedComponent::backgroundColourId, t.panel);
        repaint();
    }

    /** Ставит страницам вкладок LookAndFeel окна. Вызывается редактором
        после addAndMakeVisible(controlsPanel), когда родитель уже есть. */
    void setPageLookAndFeel (juce::LookAndFeel* lf)
    {
        if (stylePage)    stylePage->setLookAndFeel (lf);
        if (valuesPage)   valuesPage->setLookAndFeel (lf);
        if (controlsPage) controlsPage->setLookAndFeel (lf);
        repaint();
    }

    void resized() override
    {
        auto a = getLocalBounds();
        tabs->setBounds (a);

        if (stylePage != nullptr)
        {
            auto p = stylePage->getLocalBounds().reduced (12);
            styleLabel.setBounds (p.removeFromTop (18));
            p.removeFromTop (4);
            paletteStrip->setBounds (p.removeFromTop (56));
            p.removeFromTop (8);
            rgbButton->setBounds (p.removeFromTop (26).removeFromLeft (160));
            p.removeFromTop (8);
            shape->setBounds (p.removeFromTop (26).removeFromLeft (p.getWidth() / 2));
            p.removeFromTop (8);
            choice->setBounds (p.removeFromTop (26).removeFromLeft (p.getWidth() / 2));
        }

        if (valuesPage != nullptr)
        {
            auto p = valuesPage->getLocalBounds().reduced (12);
            const int half = (p.getWidth() - 12) / 2;
            auto left = p.removeFromLeft (half);
            p.removeFromLeft (12);
            auto right = p;

            linSlider->setBounds (left.removeFromTop (24));
            left.removeFromTop (8);
            freqSlider->setBounds (left.removeFromTop (24));
            left.removeFromTop (8);
            textOne->setBounds (left.removeFromTop (26));
            left.removeFromTop (8);
            search->setBounds (left.removeFromTop (26));
            left.removeFromTop (8);
            textMulti->setBounds (left);
            vert->setBounds (right.removeFromLeft (36));
            right.removeFromLeft (10);
            auto row = right.removeFromTop (22);
            for (auto* r : radios) { r->setBounds (row.removeFromLeft (90)); }
            right.removeFromTop (6);
            auto row2 = right.removeFromTop (22);
            for (auto* c : checks) { c->setBounds (row2.removeFromLeft (90)); }
            right.removeFromTop (8);
            progress->setBounds (right.removeFromTop (18));
            right.removeFromTop (8);
            list->setBounds (right);
        }
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (theme.panel);
    }

    int getNumRows() override { return 24; }
    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override
    {
        g.setColour (selected ? theme.trem.withAlpha (0.25f) : juce::Colours::transparentBlack);
        g.fillRect (0, 0, w, h);
        g.setColour (selected ? theme.text : theme.textDim);
        g.setFont (11.0f);
        g.drawText ("C" + juce::String (2 + row / 12) + "  slot " + juce::String (row + 1)
                        + "    0 4 7 11",
                    6, 0, w - 12, h, juce::Justification::centredLeft, false);
    }

private:
    Theme theme = Theme::defaultTheme();
    SurgeTabbedComponent* tabs = nullptr;
    juce::Component* stylePage = nullptr;
    juce::Component* valuesPage = nullptr;
    juce::Component* controlsPage = nullptr;
    juce::Label styleLabel;
    juce::TextButton* rgbButton = nullptr;
    ThemeSwatchStrip* paletteStrip = nullptr;
    juce::ComboBox* shape = nullptr;
    juce::ComboBox* choice = nullptr;
    juce::Slider* linSlider = nullptr;
    juce::Slider* freqSlider = nullptr;
    juce::Slider* vert = nullptr;
    juce::TextEditor* textOne = nullptr;
    juce::TextEditor* textMulti = nullptr;
    juce::ListBox* list = nullptr;
    juce::TextEditor* search = nullptr;
    std::array<juce::ToggleButton*, 3> radios {};
    std::array<juce::ToggleButton*, 2> checks {};
    double progressValue = 0.55;
    juce::ProgressBar* progress = nullptr;
};

class SettingsCard : public CardOverlay
{
public:
    SettingsCard() : CardOverlay ("Settings")
    {
        title.setFont (Defaults::cardTitleFont());
        title.setText ("Settings", juce::dontSendNotification);
        title.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (title);

        themeLabel.setText ("Theme", juce::dontSendNotification);
        themeLabel.setFont (Defaults::cardLinkFont());
        themeLabel.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (themeLabel);

        themeBox = new juce::ComboBox(); addAndMakeVisible (themeBox);
        rebuildThemeList();
        // Берём тему по ИНДЕКСУ ПУНКТА, а не getSelectedItemIndex():
        // после первого переключения onChange молчал, потому что индекс
        // считался по уже очищенному/пересобранному списку.
        themeBox->onChange = [this]
        {
            const auto id = themeBox->getSelectedId();
            juce::Logger::writeToLog ("theme pick: id=" + juce::String (id)
                                      + " text=" + themeBox->getText());
            if (id <= 0) return;

            const auto& all = ThemeManager::get().getThemes();
            const auto index = id - 1;   // itemId = index + 1
            if (index < 0 || index >= all.size()) return;

            const auto chosen = all[index].name;
            juce::Logger::writeToLog ("theme -> " + chosen);
            ThemeManager::get().setThemeByName (chosen);

            // Перерисовываем целиком: часть контролов кэширует цвета сама.
            if (auto* top = getTopLevelComponent())
            {
                top->sendLookAndFeelChange();
                top->repaint();
            }
            repaint();
        };

        layoutLabel.setText ("Layout editor", juce::dontSendNotification);
        layoutLabel.setFont (Defaults::cardLinkFont());
        layoutLabel.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (layoutLabel);

        // A switch, not a text row: the caption sat to the right of a long
        // bar and stretched it across the card. 36x18 is the same switch the
        // module panels use, only smaller.
        layoutSwitch = new juce::ToggleButton();
        layoutSwitch->setButtonText ({});
        // ToggleButton would flip its own state first; the editor owns the
        // real mode and mirrors it back, so the switch shows what is true.
        layoutSwitch->setClickingTogglesState (false);
        layoutSwitch->onClick = [this] { if (onLayoutSwitch) onLayoutSwitch(); };
        layoutSwitch->setTooltip ("Layout editor: a click here works everywhere. "
                                  "The keyboard shortcut (Ctrl+Shift+E) only works when "
                                  "layout.json sits next to the app or plugin.");
        addAndMakeVisible (layoutSwitch);

        layoutHint.setText ("Ctrl+Shift+E toggles the editor too, but only while layout.json "
                            "is next to the program.",
                            juce::dontSendNotification);
        layoutHint.setFont (Defaults::cardBodyFont());
        layoutHint.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (layoutHint);

        hint.setText ("Settings are the template for every plugin: theme lives here.",
                      juce::dontSendNotification);
        hint.setFont (Defaults::cardBodyFont());
        hint.setColour (juce::Label::textColourId, Theme::defaultTheme().textDim);
        hint.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (hint);
    }

    /** Список тем собирается из каталогов: default + всё, что найдено
        в themesRoot(). Порядок и имена — как на диске. */
    void rebuildThemeList()
    {
        const auto current = ThemeManager::get().getTheme().name;
        themeBox->clear (juce::dontSendNotification);

        // Перечитываем каталоги: тема могла появиться или измениться.
        ThemeManager::get().rescan();
        const auto& all = ThemeManager::get().getThemes();
        for (int i = 0; i < all.size(); ++i)
        {
            themeBox->addItem (all[i].name, i + 1);
            if (all[i].name == current)
                themeBox->setSelectedId (i + 1, juce::dontSendNotification);
        }
    }

    void applyTheme (const Theme& t) override
    {
        CardOverlay::applyTheme (t);
        title.setColour (juce::Label::textColourId, t.text);
        themeLabel.setColour (juce::Label::textColourId, t.text);
        layoutLabel.setColour (juce::Label::textColourId, t.text);
        layoutHint.setColour (juce::Label::textColourId, t.textDim);
        layoutSwitch->setColour (juce::ToggleButton::textColourId, t.text);
    }

protected:
    void layoutContent (juce::Rectangle<int> a) override
    {
        title.setBounds (a.removeFromTop (36));
        a.removeFromTop (10);
        auto row = a.removeFromTop (28);
        themeLabel.setBounds (row.removeFromLeft (80));
        themeBox->setBounds (row.removeFromLeft (220));
        a.removeFromTop (12);
        auto lrow = a.removeFromTop (24);
        layoutLabel.setBounds (lrow.removeFromLeft (80));
        layoutSwitch->setBounds (lrow.removeFromLeft (36).withSizeKeepingCentre (36, 18));
        a.removeFromTop (4);
        layoutHint.setBounds (a.removeFromTop (32));
        a.removeFromTop (10);
        hint.setBounds (a.removeFromTop (22));
        a.removeFromTop (8);
    }

public:
    /** Set by the editor; a click here toggles the layout editor. */
    std::function<void()> onLayoutToggle;
    /** Opens the controls page, where every widget is shown in the theme. */
    std::function<void()> onShowControls;
    /** Called when the layout switch is clicked. */
    std::function<void()> onLayoutSwitch;
    void mirrorLayoutState (bool on)
    {
        if (layoutSwitch != nullptr && layoutSwitch->getToggleState() != on)
            layoutSwitch->setToggleState (on, juce::dontSendNotification);
    }

    /** A build shipped without layout.json keeps the switch but tells the
        user why it does nothing. */
    void setLayoutAllowed (bool allowed)
    {
        layoutAllowed = allowed;
        if (layoutSwitch != nullptr) layoutSwitch->setEnabled (true);
        if (! allowed)
            layoutHint.setText ("No layout.json next to the program: "
                                "the editor starts after the file is exported.",
                                juce::dontSendNotification);
    }

private:
    juce::Label title, themeLabel, hint, layoutLabel, layoutHint;
    juce::ComboBox* themeBox = nullptr;
    juce::ToggleButton* layoutSwitch = nullptr;
    bool layoutAllowed = true;
    /** Set by the editor; the switch calls it so the editor decides. */
};

// ---------------------------------------------------------------------------
// ---------------------------------------------------------------------------
// LayoutOverlay — прозрачный слой поверх редактора. В режиме раскладки
// получает ВСЮ мышь, рисует сетку, двигает и растягивает любые
// зарегистрированные элементы с квантованием по Grid::cell и по Export
// отдаёт json. Редактор только включает/выключает слой и передаёт список.
// ---------------------------------------------------------------------------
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

// ---------------------------------------------------------------------------
// ModuleList — образец списка внутри блока: несколько строк-слотов,
// выделение по теме. Живая модель у каждого блока своя.
// ---------------------------------------------------------------------------
class ModuleList : public juce::ListBoxModel
{
public:
    explicit ModuleList (int moduleId) : id (moduleId) {}
    int getNumRows() override { return 4; }
    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override
    {
        const auto& t = ThemeManager::get().getTheme();
        g.setColour (selected ? t.accentFor (id).withAlpha (0.28f) : juce::Colours::transparentBlack);
        g.fillRect (0, 0, w, h);
        g.setColour (selected ? t.text : t.textDim);
        g.setFont (10.0f);
        g.drawText ("slot " + juce::String (row + 1), 6, 0, w - 12, h,
                    juce::Justification::centredLeft, false);
    }
private:
    int id;
};

// ---------------------------------------------------------------------------
// Demo editor
// ---------------------------------------------------------------------------
/** Тексты шапки. Одно место для всех окон и плагинов на этой библиотеке. */
static constexpr const char* kAppTitle = "SurgeUI";
static constexpr const char* kAppSubtitle = "TREMOLO  -  AUTO-PAN  -  DOPPLER";

class DemoEditor : public juce::AudioProcessorEditor,
                   private juce::Timer,
                   private ThemeAware
{
public:
    explicit DemoEditor (DemoProcessor& p)
        : juce::AudioProcessorEditor (&p), proc (p), lnf()
    {
        setLookAndFeel (&lnf);
        ThemeManager::get().add (this);

        // Настройки: шестерёнка открывает окно SettingsCard, как About/Help.
        settingsButton = new SettingsButton(); addAndMakeVisible (settingsButton);
        settingsButton->onClick = [this] { toggleSettings(); };
        settingsCard = new SettingsCard(); addChildComponent (settingsCard);
        settingsCard->onClose = [this] { hideSettings(); };

        // Панель со всеми контролами — часть главного окна, а не плашки.
        controlsPanel = new ControlsPage();
        addAndMakeVisible (controlsPanel);
        // Теперь у панели есть родитель, а у него — SurgeLookAndFeel окна.
        // Только сейчас страницы вкладок можно на него перевести: раньше
        // getLookAndFeel() поднимался по пустой цепочке и отдавал дефолтный
        // LookAndFeel_V4, из-за чего слайдеры и прогресс были системными.
        controlsPanel->setPageLookAndFeel (&lnf);

        helpButton = new juce::TextButton ("?"); addAndMakeVisible (helpButton);
        helpButton->setTooltip ("Help: gestures and controls");
        helpButton->onClick = [this] { toggleHelp(); };
        // Кнопка ? поднимается выше заголовка: клик по ней не должен
        // одновременно попадать в titleArea и закрывать только что открытую плашку.
        helpButton->setAlwaysOnTop (false);
        aboutCard = new AboutCard(); addChildComponent (aboutCard);
        aboutCard->onClose = [this] { hideAbout(); };
        tooltip = new juce::TooltipWindow (this, 600);

        static const juce::StringArray kLabels { "DEPTH", "RATE", "PHASE", "WIDTH" };

        // three module panels with four knobs each + a toggle + combo on first
        for (int m = 0; m < 3; ++m)
        {
            auto& g = modules[(size_t) m];
            for (int k = 0; k < 4; ++k)
            {
                auto* knob = g.knobs[k] = new AnimatedKnob();
                knob->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
                knob->setName (juce::StringArray { "Depth", "Rate", "Phase", "Width" }[k]);
                auto* lbl = g.labels[k] = new juce::Label();
                lbl->setFont (juce::Font (juce::FontOptions (10.0f)));
                lbl->setJustificationType (juce::Justification::centred);
                lbl->setText (kLabels[k], juce::dontSendNotification);
                lbl->setColour (juce::Label::textColourId, theme.textDim);
            }
            const juce::String title = juce::StringArray { "TREMOLO", "AUTO-PAN", "DOPPLER" }[m];
            auto* panel = g.panel = new ModulePanel (title, theme.accentFor (m));
            addAndMakeVisible (panel);
            for (int k = 0; k < 4; ++k)
            {
                panel->addAndMakeVisible (g.knobs[k]);
                panel->addAndMakeVisible (g.labels[k]);
            }
            g.onSwitch = &panel->getToggleButton();
            auto* combo = g.shape = new juce::ComboBox();
            // пункты добавляет только ParameterBinder::attach(ComboBox, items)
            panel->addAndMakeVisible (combo);

            // Список строк и горизонтальный слайдер — образцы контролов
            // внутри блока для страницы «все элементы» и галереи.
            auto* lst = g.list = new juce::ListBox();
            g.listModel = new ModuleList (m);
            lst->setModel (g.listModel);
            lst->setRowHeight (16);
            lst->setColour (juce::ListBox::backgroundColourId, ThemeManager::get().getTheme().glass);
            lst->setColour (juce::ListBox::outlineColourId, ThemeManager::get().getTheme().stroke);
            panel->addAndMakeVisible (lst);
            auto* ls = g.levelSlider = new juce::Slider (juce::Slider::LinearHorizontal,
                                                          juce::Slider::NoTextBox);
            ls->setRange (0.0, 1.0);
            ls->setValue (0.35);
            panel->addAndMakeVisible (ls);
        }

        // piano keyboard + EQ
        keyboard = new PianoKeyboard();
        keyboard->setVisibleKeys (36);
        keyboard->setLowestKey (36);
        keyboard->setTooltip ("Click to play, right-click to mark an F-key, drag to glide; left/right arrows shift octave");
        keyboard->isMarked = [this] (int n) { return markedKeys[(size_t) n]; };
        keyboard->onNotePlayed = [this] (int n, bool on)
        {
            if (on) heldNotes.setBit (n); else heldNotes.clearBit (n);
            repaint();
        };
        keyboard->onKeyMarked = [this] (int n)
        {
            markedKeys[(size_t) n] = ! markedKeys[(size_t) n];
        };
        addAndMakeVisible (keyboard);

        eq = new EqCurve();
        eq->setRange (20.0f, 20000.0f, 18.0f);
        eq->setTooltip ("Drag a node to move it; double-click resets gain");
        addAndMakeVisible (eq);

        addAndMakeVisible (eqLabel = new juce::Label ({}, "EQ"));
        eqLabel->setFont (juce::Font (juce::FontOptions (10.0f)));
        addAndMakeVisible (kbLabel = new juce::Label ({}, "KEYBOARD"));
        kbLabel->setFont (juce::Font (juce::FontOptions (10.0f)));

        // bottom row
        for (auto*& s : sliders)
        {
            s = new juce::Slider (juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight);
            addAndMakeVisible (s);
        }
        syncSwitch = new juce::ToggleButton ("SYNC"); addAndMakeVisible (syncSwitch);
        syncSwitch->setTitle ("Sync to host tempo");
        // Шапка: символы вместо надписей — ↺ (U+21BA), ↶ (U+21B6), ↷ (U+21B7).
        // Юникод-коды, а не литералы: исходник остаётся чистым ASCII.
        resetButton = new juce::TextButton (juce::CharPointer_UTF8 ("\xe2\x86\xba"));
        resetButton->setTitle ("Reset all parameters");
        resetButton->setTooltip ("Reset all parameters to their defaults"); addAndMakeVisible (resetButton);
        resetButton->onClick = [this] { resetAll(); updateUndoState(); };
        // Обычные иконки отмены/повтора: изогнутая стрелка над дугой (↶ / ↷),
        // а не прямые стрелки, которые читаются как «в лево / в право».
        undoButton = new juce::TextButton (juce::CharPointer_UTF8 ("\xe2\x86\xb6"));
        undoButton->setTitle ("Undo");
        undoButton->setTooltip ("Undo the last parameter change"); addAndMakeVisible (undoButton);
        undoButton->onClick = [this] { proc.undo.undo(); refreshAll(); updateUndoState(); };
        redoButton = new juce::TextButton (juce::CharPointer_UTF8 ("\xe2\x86\xb7"));
        redoButton->setTitle ("Redo");
        redoButton->setTooltip ("Redo the last undone change"); addAndMakeVisible (redoButton);
        redoButton->onClick = [this] { proc.undo.redo(); refreshAll(); updateUndoState(); };
        abButton = new ABCompare(); addAndMakeVisible (abButton);
        abButton->onSelect = [this] (int slot)
        {
            selectSlot (slot);
            abButton->setTooltip (slot == 0 ? "Slot A is active. The arrow copies A into B"
                                            : "Slot B is active. The arrow copies B into A");
        };
        abButton->onCopy   = [this]
        {
            copyActiveToOther();
            abButton->setTooltip (activeSlot == 0 ? "Slot A is active. The arrow copies A into B"
                                                  : "Slot B is active. The arrow copies B into A");
        };
        abButton->setTooltip ("A>B: click A or B to pick a slot; the arrow copies the active slot into the other one");
        randomButton = new DiceButton(); addAndMakeVisible (randomButton);
        randomButton->onClick = [this] { randomize(); };

        // Проверка упаковки шапки: переменная окружения прячет DICE и AB,
        // код кнопок остаётся рабочим. Сургейные плагины с другим набором
        // кнопок скрыли бы их так же — компонент есть, в шапке его нет.
        // Проверка упаковки шапки при разном наборе кнопок. Код кнопок
        // остаётся рабочим, компоненты просто не видны в шапке — так же,
        // как в плагине, где такого действия нет.
        //   dice       — скрыть только DICE
        //   ab         — скрыть только AB
        //   both / 1   — скрыть обе (прежнее поведение)
        //   0 / пусто  — полная шапка
        const auto headerVariant = juce::SystemStats::getEnvironmentVariable ("SURGEUI_HEADER_MINIMAL", "0");
        const bool hideDice = headerVariant == "1" || headerVariant == "both" || headerVariant == "dice";
        const bool hideAb   = headerVariant == "1" || headerVariant == "both" || headerVariant == "ab";

        if (hideDice) randomButton->setVisible (false);
        if (hideAb)   abButton->setVisible (false);

        if (hideDice || hideAb)
            juce::Logger::writeToLog ("header minimal: "
                                      + juce::String (hideDice ? "dice " : "")
                                      + juce::String (hideAb ? "ab " : "")
                                      + "hidden");
        randomButton->onCancel = [this] { cancelDice(); };


        // bindings
        static const char* ids[] = { "Depth", "Rate", "Phase", "Width" };
        static const char* mods[] = { "Trem", "Pan", "Dop" };
        for (int m = 0; m < 3; ++m)
        {
            auto& g = modules[(size_t) m];
            for (int k = 0; k < 4; ++k)
            {
                auto* b = new ParameterBinder (proc.apvts, juce::String (mods[m]) + ids[k]);
                b->attach (*g.knobs[k], k == 1 ? ValueFormat::hertz() : ValueFormat::percent());
                binders.add (b);
                // Подпись под ручкой — имя параметра, значение показывает тултип.
                auto* kk = g.knobs[k];
                auto* bptr = b;
                b->onValueChanged = [kk, bptr] (double v)
                {
                    kk->setTooltip (bptr->getFormat().format (v));
                };
            }
            auto* sb = new ParameterBinder (proc.apvts, juce::String (mods[m]) + "On");
            sb->attach (*g.onSwitch);
            binders.add (sb);
            // Как в TrePan: жесты делает сам attachment, панель только
            // перерисовывает полосу, когда состояние параметра меняется.
            auto* panelPtr = g.panel;
            g.panel->onEnabledChanged = [panelPtr] (bool) { panelPtr->repaint(); };
            auto* cb = new ParameterBinder (proc.apvts, "shape");
            cb->attach (*g.shape, { "Sine", "Triangle", "Square", "Saw" });
            binders.add (cb);
        }
        auto add = [this] (const char* id, juce::Slider* s, ValueFormat f)
        {
            auto* b = new ParameterBinder (proc.apvts, id);
            b->attach (*s, f);
            binders.add (b);
        };
        add ("wet", sliders[0], ValueFormat::percent());
        add ("inGain", sliders[1], ValueFormat::decibels());
        add ("outGain", sliders[2], ValueFormat::decibels());
        auto* ss = new ParameterBinder (proc.apvts, "sync");
        ss->attach (*syncSwitch);
        binders.add (ss);

        slots[0] = proc.apvts.copyState();
        slots[1] = slots[0].createCopy();
        abButton->setActive (0);

        overlay = std::make_unique<LayoutOverlay>();
        addChildComponent (*overlay);
        overlay->getItems = [this] { return layoutItems(); };
        overlay->onMove = [this] (const juce::String& n, juce::Rectangle<int> r, juce::Rectangle<int> start)
        { moveLayoutItem (n, r, start); };
        overlay->onExport = [this] { exportLayout(); };
        overlay->onPack   = [this] { packHeader(); };
        overlay->onSwapLayout = [this] { swapAlternateLayout(); };
        overlay->onClose = [this] { if (layoutMode) toggleLayoutMode(); };
        overlay->onHover = [this] (juce::Point<int> p)
        {
            lastMouse = p;
            if (overlay) overlay->repaint();
        };
        overlay->setBounds (getLocalBounds());

        // Compiled defaults first, then layout.json if it is next to the app.
        // The file wins for every item it names; the rest stays default.
        initialLayoutSize = { LayoutDefaults::baseWidth, LayoutDefaults::baseHeight };
        if (auto f = LayoutStore::findExisting(); f.existsAsFile())
        {
            layout.setFile (f);
            layoutFileLoaded = layout.load();
            // Все узлы файла — в модель. Дети пишутся после родителей:
            // модель обрезает ребёнка по ещё не добавленному родителю.
            for (int pass = 0; pass < 2; ++pass)
                for (const auto& it : layout.items())
                {
                    const bool isChild = it.name.containsChar ('.');
                    if (isChild != (pass == 1)) continue;
                    LayoutNode n;
                    n.name = it.name;
                    n.parent = isChild ? it.name.upToLastOccurrenceOf (".", false, false)
                                       : juce::String();
                    n.rect = { Grid::px (it.cells.getX()), Grid::px (it.cells.getY()),
                               Grid::px (it.cells.getWidth()), Grid::px (it.cells.getHeight()) };
                    model.set (n);
                }

            // Файл с одной шапкой (или вообще без блоков) не описывает
            // окно: тогда видна только шапка, а сцена, панели, EQ и
            // клавиатура не создаются вовсе. Такой файл игнорируем и
            // строим раскладку по умолчанию.
            if (! model.has ("panel.0") || ! model.has ("stage"))
            {
                juce::Logger::writeToLog ("layout.json incomplete (no stage/panels): using defaults");
                layoutFileLoaded = false;
                model.clear();
            }

            // Заголовок — всегда в модели. Файл прошлой версии мог его не
            // содержать, и titleArea оставался нулевым: paint() рисует в 0x0
            // и заголовок «исчезает».
            if (! model.has ("title"))
                putNode ("title", Defaults::titleArea(), {}, 4, 4);

            // Файл может содержать только блоки (старые версии): тогда
            // содержимого панели в модели нет. Достраиваем его из блока,
            // чтобы панель не осталась без ручек и combo.
            for (int m = 0; m < 3; ++m)
            {
                const auto key = "panel." + juce::String (m);
                const auto* block = model.find (key);
                if (block == nullptr) continue;
                if (model.has (key + ".knob.0")) continue;   // дети уже есть
                const auto rect = block->rect;
                buildPanelContents (m, rect);
            }

            juce::Logger::writeToLog (juce::String (layoutFileLoaded ? "layout.json loaded: "
                                                                     : "layout.json unreadable: ")
                                      + f.getFullPathName());
            // Раскладка из файла становится рабочей сразу: зоны читаются в
            // resized() через resolved(), а после создания всех компонентов
            // нужно один раз перестроить окно, чтобы она встала на место.
            applyStoredLayoutPending = layoutFileLoaded;
        }

        settingsCard->onLayoutToggle = [this] { toggleLayoutMode(); };
        settingsCard->onLayoutSwitch = [this] { toggleLayoutMode(); };
        settingsCard->setLayoutAllowed (true);
        settingsCard->onShowControls = [this] { showControls(); };
        settingsCard->mirrorLayoutState (false);

        if (applyStoredLayoutPending)
        {
            resized();
            applyStoredLayoutPending = false;
        }

        setResizable (true, true);
        setResizeLimits (880, 600, 1900, 1200);
        setSize (1180, 760);
        setWantsKeyboardFocus (true);
        startTimerHz (30);
        applyTheme (ThemeManager::get().getTheme());
    }

    ~DemoEditor() override
    {
        ThemeManager::get().remove (this);
        for (auto* b : binders) b->detach();
        binders.clear (true);
        setLookAndFeel (nullptr);
    }

    void applyTheme (const Theme& t) override
    {
        theme = t;
        if (aboutCard) aboutCard->toFront (false);
        getLookAndFeel().setColour (juce::PopupMenu::backgroundColourId, t.panelHi);
        getLookAndFeel().setColour (juce::PopupMenu::textColourId, t.text);
        getLookAndFeel().setColour (juce::TooltipWindow::backgroundColourId, t.panelHi);
        getLookAndFeel().setColour (juce::TooltipWindow::textColourId, t.text);
        getLookAndFeel().setColour (juce::TooltipWindow::outlineColourId, t.stroke);
        for (int m = 0; m < 3; ++m)
        {
            auto& g = modules[(size_t) m];
            if (g.panel) g.panel->setAccent (t.accentFor (m));
            for (auto* k : g.knobs)
                if (k) k->setColour (juce::Slider::rotarySliderFillColourId, t.accentFor (m));
        }
        repaint();
    }


    // --- Режим раскладки (L) -------------------------------------------------
    /** Writes every current rectangle into the store, so Export and the
        alternate layout start from what is on screen, not from a stale file. */
    void captureCurrentLayout()
    {
        for (auto* c : headerComponents())
            if (c != nullptr) layout.set (headerNameFor (c), c->getBounds());
        layout.set ("stage",  stageArea);
        layout.set ("eq",     eqArea);
        layout.set ("kb",     kbArea);
        layout.set ("bottom", bottomArea);
        for (int m = 0; m < 3; ++m)
            layout.set ("panel." + juce::String (m), panelAreas[(size_t) m]);
    }


    /** Layout editor top bar action: swaps the working layout with an
        alternate one saved next to layout.json (layout.alt.json). It is the
        quick way to try a compact block layout without losing the reference
        one: whatever is on screen now is saved first, so nothing is lost. */
    void swapAlternateLayout()
    {
        captureCurrentLayout();

        auto primary = layout.getFile();
        if (primary == juce::File())
            primary = LayoutStore::findOrCreatePath();
        layout.setFile (primary);

        auto alt = primary.getSiblingFile ("layout.alt.json");
        LayoutStore other (alt.getFileName());
        other.setFile (alt);

        if (alt.existsAsFile() && other.load())
        {
            // Both files exist: swap them, so the action is reversible.
            LayoutStore current (primary.getFileName());
            current.setFile (primary);
            current.load();
            current.save();
            alt.moveFileTo (primary.getSiblingFile ("layout.swap.tmp"));
            current.save();
            juce::ignoreUnused (current);

            for (const auto& it : other.items())
                layout.set (it.name, { Grid::px (it.cells.getX()), Grid::px (it.cells.getY()),
                                       Grid::px (it.cells.getWidth()), Grid::px (it.cells.getHeight()) });
        }
        else
        {
            // No alternate yet: save the current one, then lay out defaults.
            layout.save();
            LayoutStore fresh (alt.getFileName());
            fresh.setFile (alt);
            LayoutDefaults::apply (fresh, getLocalBounds());
            fresh.save();
            for (const auto& it : fresh.items())
                layout.set (it.name, { Grid::px (it.cells.getX()), Grid::px (it.cells.getY()),
                                       Grid::px (it.cells.getWidth()), Grid::px (it.cells.getHeight()) });
        }

        applyStoredLayout();
        repaint();
    }

    /** layout.json cells are written for the template window (1180x760).
        A window of another size gets the same rhythm scaled to its size, so
        the reference file looks the same on a resized window. */
    juce::Rectangle<int> resolved (const juce::String& name, juce::Rectangle<int> fallback) const
    {
        // Cells are absolute pixels (grid 8): the file describes the template
        // window, a 230-cell row is 1840 px wide in every window. Scaling them
        // with the window size made blocks overflow and controls spill out of
        // their panels.
        //
        // Правый/нижний якорь считаем в СИСТЕМЕ МОДЕЛИ, а не окна. Модель
        // живёт в базе 1840x1056 и целиком умножается на lastScale в
        // placeFromModel(), поэтому и шапке нужно то же самое: x от края
        // модели, а не от края окна. С шириной окна шапка уезжала вправо
        // от тела — отсюда зазор на растянутом окне.
        if (! layout.has (name)) return fallback;
        // Ширина — в системе модели, которую теперь тянет scW: правый край
        // шапки = правый край растянутого тела, зазора до края окна нет.
        return layout.get (name, fallback, modelExtent().getX(), modelExtent().getY());
    }

    /** Правая и нижняя границы модели в её собственных координатах.
        Та же величина, по которой считается lastScale (maxX/maxY), поэтому
        правый якорь шапки и тело оказываются в одной системе. */
    juce::Point<int> modelExtent() const
    {
        int maxX = 0, maxY = 0;
        for (auto& n : model.all())
            if (n.parent.isEmpty())
            {
                maxX = juce::jmax (maxX, n.rect.getRight());
                maxY = juce::jmax (maxY, n.rect.getBottom());
            }
        return { maxX, maxY };
    }

    /** Pushes the store into components and zone rectangles. Used after any
        wholesale layout change (file load, swap, defaults). */
    void applyStoredLayout()
    {
        for (auto* c : headerComponents())
        {
            if (c == nullptr) continue;
            const auto name = headerNameFor (c);
            if (layout.has (name)) c->setBounds (resolved (name, c->getBounds()));
        }

        auto apply = [this] (const juce::String& name, juce::Rectangle<int>& dst)
        {
            if (layout.has (name))
            {
                dst = layout.get (name, dst);
            }
        };
        auto applyBottom = [this] (const juce::String& name, juce::Rectangle<int>& dst)
        {
            if (! layout.has (name)) return;
            dst = layout.get (name, dst, getWidth(), getHeight());
        };

        apply ("stage",  stageArea);
        apply ("eq",     eqArea);

        // Нижние блоки живут у нижней кромки: на растянутом окне они не
        // должны уезжать в середину, поэтому их ячейки мерятся снизу.
        applyBottom ("kb",     kbArea);
        applyBottom ("bottom", bottomArea);
        for (int m = 0; m < 3; ++m)
        {
            apply ("panel." + juce::String (m), panelAreas[(size_t) m]);
            modules[(size_t) m].panel->setBounds (panelAreas[(size_t) m]);
        }
        eq->setBounds (eqArea.reduced (10, 8).withTrimmedTop (16));
        keyboard->setBounds (kbArea.reduced (10, 6).withTrimmedTop (12));
        resized();
    }


    /** Все контролы видны в главном окне: панель Controls стоит между
        блоками и EQ. Вызов лишь переводит её на первый план и даёт фокус,
        чтобы пользователь сразу понял, куда смотреть. */
    void showControls()
    {
        closeAllCards();
        if (controlsPanel != nullptr && ! controlsArea.isEmpty())
        {
            controlsPanel->toFront (false);
            controlsPanel->grabKeyboardFocus();
        }
    }

    void toggleLayoutMode()
    {
        layoutMode = ! layoutMode;
        if (settingsCard) settingsCard->mirrorLayoutState (layoutMode);
        juce::Logger::writeToLog (juce::String ("layout mode: ") + (layoutMode ? "ON" : "OFF"));
        setTitle (layoutMode ? "SurgeUIDemo LAYOUT" : "SurgeUIDemo");

        if (layoutMode)
        {
            // The card that switched the mode must not stay on top of the grid.
            closeAllCards();
            if (settingsButton != nullptr) settingsButton->setCardOpen (false);

            applyHeaderFromLayout();

            overlay->setBounds (getLocalBounds());
            overlay->setVisible (true);
            overlay->toFront (true);
            overlay->grabKeyboardFocus();
        }
        else
        {
            if (overlay) overlay->setVisible (false);
            grabKeyboardFocus();
        }
        repaint();
    }

    /** Перенос/растягивание любого элемента: overlay передаёт имя и bounds.
        Для компонентов — setBounds; для прямоугольников-заглушек (panel.*,
        stage, bottom, eq, keyboard) — поле; затем repaint. */
    struct Module
    {
        std::array<AnimatedKnob*, 4> knobs {};
        std::array<juce::Label*, 4> labels {};
        std::array<juce::Label*, 4> values {};
        juce::ToggleButton* onSwitch = nullptr;
        juce::ComboBox* shape = nullptr;
        juce::ListBox* list = nullptr;
        ModuleList* listModel = nullptr;
        juce::Slider* levelSlider = nullptr;
        ModulePanel* panel = nullptr;
    };

    /** Панель по имени "panel.N" (для переноса её содержимого). */
    ModulePanel* findPanelFor (const juce::String& parentName)
    {
        if (! parentName.startsWith ("panel.")) return nullptr;
        const int i = parentName.fromFirstOccurrenceOf (".", false, false).getIntValue();
        if (i < 0 || i >= (int) modules.size()) return nullptr;
        return modules[(size_t) i].panel;
    }

    /** Сдвиг содержимого панели: компонент получает local в координатах панели,
        сдвиг запоминается в panelShift и применяется после ресайза. */
    void movePanelContent (const juce::String& parentName, const juce::String& name,
                           juce::Rectangle<int> local)
    {
        auto* c = innerComponentAt (parentName, name);
        if (c == nullptr)
        {
            juce::Logger::writeToLog ("movePanelContent: NOT FOUND " + name);
            return;
        }
        const auto before = c->getBounds();
        c->setBounds (Grid::snap (local));
        juce::Logger::writeToLog ("movePanelContent " + name + " before=" + before.toString()
                                  + " local=" + Grid::snap (local).toString()
                                  + " after=" + c->getBounds().toString());
        const auto d = c->getBounds().getPosition() - before.getPosition();
        const auto leaf = innerLeaf (parentName, name);
        auto& sh = panelShift[parentName][leaf];
        sh += juce::Point<int> (d.x, d.y);
    }

    /** Компонент внутри панели по суффиксу узла: knob.0, label.0, shape… */
    /** Родитель содержимого: "panel.N" из "panel.N.knob.0".
        upToLastOccurrenceOf(".") для "panel.0.knob.0" даёт "panel.0.knob" —
        и разбор вида ломался, поэтому кнобы и подписи не двигались. */
    static juce::String panelParentOf (const juce::String& name)
    {
        if (! name.startsWith ("panel.")) return {};
        const int firstDot = name.indexOfChar ('.');
        const int secondDot = name.indexOfChar (firstDot + 1, '.');
        if (secondDot < 0) return name;                 // это сама панель
        return name.substring (0, secondDot);
    }

    /** Часть имени после "panel.N.": "knob.3", "shape", "level".
        Раньше здесь стоял fromFirstOccurrenceOf("."), и от "panel.0.knob.3"
        оставалось "0.knob.3": вид читался как "0", совпадений не было,
        функция возвращала nullptr — и перетаскивание содержимого молча
        ничего не делало. */
    static juce::String innerLeaf (const juce::String& parentName, const juce::String& name)
    {
        const auto prefix = parentName + ".";
        if (name.startsWith (prefix)) return name.substring (prefix.length());
        return name.fromFirstOccurrenceOf (".", false, false);
    }

    juce::Component* innerComponentAt (const juce::String& parentName, const juce::String& name)
    {
        if (! parentName.startsWith ("panel.")) return nullptr;
        const int m = parentName.fromFirstOccurrenceOf (".", false, false).getIntValue();
        if (m < 0 || m >= (int) modules.size()) return nullptr;
        auto& mod = modules[(size_t) m];
        const auto leaf = innerLeaf (parentName, name);
        const auto kind = leaf.upToFirstOccurrenceOf (".", false, false);
        const int idx = leaf.containsChar ('.') ? leaf.fromFirstOccurrenceOf (".", false, false).getIntValue() : -1;

        if (kind == "knob"  && idx >= 0 && idx < 4) return mod.knobs[(size_t) idx];
        if (kind == "label" && idx >= 0 && idx < 4) return mod.labels[(size_t) idx];
        if (kind == "shape") return mod.shape;
        if (kind == "switch") return mod.onSwitch;
        if (kind == "level") return mod.levelSlider;
        if (kind == "list")  return mod.list;
        return nullptr;
    }

    /** Раскладка по умолчанию: ровная сетка на весь экран.

        Шапка, сцена, три блока, панель всех контролов, EQ, клавиатура и
        нижняя строка делят высоту пропорционально, без пустых полос:
        демо существует только чтобы показывать компоненты. */
    void buildDefaultModel()
    {
        model.clear();
        const int W = getWidth();
        const int pad = Defaults::headerPadding;
        const int gap = 10;
        const int innerW = W - pad * 2;

        putNode ("title", Defaults::titleArea(), {}, 4, 4);

        int y = Defaults::headerHeight + gap;

        // Сцена — узкая полоса состояния.
        const int stageH = juce::jlimit (64, 88, getHeight() / 12);
        putNode ("stage", { pad, y, innerW, stageH }, {}, 20, 8);
        y += stageH + gap;

        // Нижняя строка и клавиатура фиксированы от низа окна.
        const int bottomH = 44;
        const int kbH = juce::jlimit (56, 76, getHeight() / 12);
        const int bottomY = getHeight() - pad - bottomH;
        const int kbY = bottomY - gap - kbH;

        // Остаток между сценой и клавиатурой делят блоки, Controls и EQ.
        const int remain = juce::jmax (120, kbY - gap - y);

        const int panelH = juce::jmax (170, (int) (remain * 0.34f));
        const int eqH    = juce::jmax (80,  (int) (remain * 0.18f));
        const int ctlH   = juce::jmax (140, remain - panelH - eqH - gap * 2);

        const int colGap = 12;
        const int panelW = (innerW - colGap * 2) / 3;
        for (int m = 0; m < 3; ++m)
        {
            const auto block = juce::Rectangle<int> (pad + m * (panelW + colGap), y, panelW, panelH);
            putNode ("panel." + juce::String (m), block, {}, 20, 20);
            buildPanelContents (m, block);
        }
        y += panelH + gap;

        putNode ("controls", { pad, y, innerW, ctlH }, {}, 20, 20);
        y += ctlH + gap;

        putNode ("eq",     { pad, y,    innerW, eqH },     {}, 20, 8);
        putNode ("kb",     { pad, kbY,  innerW, kbH },     {}, 20, 8);
        putNode ("bottom", { pad, bottomY, innerW, bottomH }, {}, 20, 6);
    }

    /** Узел модели: обрезка по родителю и привязка к сетке — в LayoutModel. */
    void putNode (const juce::String& name, juce::Rectangle<int> r,
                  const juce::String& parent, int minW, int minH, bool resizable = true)
    {
        LayoutNode n;
        n.name = name;
        n.parent = parent;
        n.rect = r;
        n.minW = minW;
        n.minH = minH;
        n.resizable = resizable;
        model.set (n);
    }

    /** Содержимое панели: четыре ручки с подписями и нижняя строка.
        Это ОБЫЧНЫЕ узлы модели — редактор двигает их как блоки, и никакой
        каскад их больше не пересчитывает. */
    /** Содержимое панели: размеры детей фиксированы в ЯЧЕЙКАХ.

        Ручка 8 cells, подпись 2 cells, строка 5 cells, отступы 1 cell.
        Масштабирование — только вниз, когда панель не вмещает сумму.
        Поэтому сдвиг панели не меняет вид содержимого: раньше размеры
        считались от пиксельного остатка и давали 16x16 / 17x17 / 18x2. */
    void buildPanelContents (int m, juce::Rectangle<int> block)
    {
        const auto key = "panel." + juce::String (m);
        const auto inner = block.reduced (16, 12).withTrimmedTop (30);
        if (inner.getWidth() < 4 * Grid::cell || inner.getHeight() < 6 * Grid::cell)
            return;

        const int cols = 4;
        const int gap = Grid::cell;
        const int colW = (inner.getWidth() - gap * (cols - 1)) / cols;

        // Содержимое центрируется по вертикали: пустой остаток делится
        // поровну сверху и снизу, а не сваливается вниз панели.
        int avail = inner.getHeight();
        int want = 8 + 2 + 1 + 5;                      // ручка, подпись, зазор, строка
        const int minTotal = 2 + 1 + 1 + 2;
        int knobCells = 8, labelCells = 2, rowCells = 5;
        if (avail / Grid::cell < want)
        {
            const int total = juce::jmax (minTotal, avail / Grid::cell);
            knobCells = juce::jmax (2, total * 8 / want);
            labelCells = juce::jmax (1, total * 2 / want);
            rowCells  = juce::jmax (2, total * 5 / want);
        }

        const int knobH = knobCells * Grid::cell;
        const int labelH = labelCells * Grid::cell;
        const int rowH = rowCells * Grid::cell;
        const int contentH = knobH + labelH + gap + rowH;

        const int top = inner.getY() + juce::jmax (0, (inner.getHeight() - contentH) / 2);
        const int knobTop = top;
        const int labelTop = knobTop + knobH;
        const int rowTop = labelTop + labelH + gap;

        for (int i = 0; i < cols; ++i)
        {
            const int cellX = inner.getX() + i * (colW + gap);
            const int side = juce::jmax (Grid::cell, juce::jmin (knobH, colW));
            const auto knob = juce::Rectangle<int> (cellX + (colW - side) / 2, knobTop, side, side);

            putNode (key + ".knob." + juce::String (i), knob, key, 1, 1);
            putNode (key + ".label." + juce::String (i),
                     { cellX, labelTop, colW, labelH }, key, 1, 1, false);
        }

        auto row = juce::Rectangle<int> (inner.getX(), rowTop, inner.getWidth(), rowH);
        const int comboW = juce::jlimit (2 * Grid::cell, row.getWidth(),
                                         (row.getWidth() * 42 / 100 / Grid::cell) * Grid::cell);
        putNode (key + ".shape", row.withWidth (comboW), key, 1, 1);

        auto rest = row.withTrimmedLeft (comboW + gap);
        const int levelH = juce::jmax (Grid::cell, juce::jmin (2 * Grid::cell, rest.getHeight() / 2));
        putNode (key + ".level", rest.removeFromTop (levelH), key, 1, 1);
        rest.removeFromTop (juce::jmin (gap, rest.getHeight()));
        putNode (key + ".list", rest, key, 1, 1);
    }

    void layoutPanelContentsLocal (int m, juce::Rectangle<int> win)
    {
        auto& mod = modules[(size_t) m];
        // Отступы кратны сетке: иначе половина содержимого панели стоит
        // между линиями и редактор помечает её красным («не на сетке»).
        auto inner = win.withZeroOrigin().reduced (14, 10).withTrimmedTop (28);
        if (inner.getWidth() < 4 * Grid::cell || inner.getHeight() < 6 * Grid::cell)
        {
            for (auto* k : mod.knobs) if (k) k->setVisible (false);
            for (auto* l : mod.labels) if (l) l->setVisible (false);
            if (mod.shape) mod.shape->setVisible (false);
            if (mod.levelSlider) mod.levelSlider->setVisible (false);
            if (mod.list) mod.list->setVisible (false);
            return;
        }

        const int cols = 4;
        int colW = juce::jmax (Grid::cell, inner.getWidth() / cols);
        colW = (colW / Grid::cell) * Grid::cell;

        int avail = ((inner.getHeight() - Grid::cell) / Grid::cell) * Grid::cell;
        int knobCells = 8, labelCells = 2, rowCells = 5;
        const int want = knobCells + labelCells + rowCells + 1;
        if (avail / Grid::cell < want)
        {
            const int total = juce::jmax (6, avail / Grid::cell);
            knobCells = juce::jmax (2, total * 8 / want);
            labelCells = juce::jmax (1, total * 2 / want);
            rowCells  = juce::jmax (2, total * 5 / want);
        }

        const int knobH = knobCells * Grid::cell;
        const int labelH = labelCells * Grid::cell;
        const int rowH = rowCells * Grid::cell;

        const int knobTop = inner.getY();
        const int labelTop = knobTop + knobH;
        const int rowTop = labelTop + labelH + Grid::cell;

        for (int i = 0; i < cols; ++i)
        {
            const int cellX = inner.getX() + i * colW;
            const int cellW = juce::jmin (colW, inner.getRight() - cellX);
            const int side = juce::jmax (Grid::cell, juce::jmin (knobH, cellW - 2 * Grid::cell));
            mod.knobs[i]->setBounds (cellX + (cellW - side) / 2, knobTop, side, side);
            mod.knobs[i]->setVisible (true);
            mod.labels[i]->setBounds (cellX, labelTop, cellW, labelH);
            mod.labels[i]->setVisible (true);
        }

        auto row = juce::Rectangle<int> (inner.getX(), rowTop, inner.getWidth(),
                                         juce::jmin (rowH, inner.getBottom() - rowTop));
        if (row.getHeight() < Grid::cell) return;

        const int comboW = juce::jlimit (2 * Grid::cell, row.getWidth(),
                                         (row.getWidth() * 45 / 100 / Grid::cell) * Grid::cell);
        mod.shape->setBounds (row.withWidth (comboW));
        mod.shape->setVisible (true);

        auto rest = row.withTrimmedLeft (juce::jmin (row.getWidth(), comboW + Grid::cell));
        const int levelH = juce::jmax (Grid::cell, juce::jmin (2 * Grid::cell, rest.getHeight() / 2));
        mod.levelSlider->setBounds (rest.removeFromTop (levelH));
        mod.levelSlider->setVisible (true);
        rest.removeFromTop (juce::jmin (Grid::cell, rest.getHeight()));
        mod.list->setBounds (rest);
        mod.list->setVisible (rest.getHeight() >= Grid::cell);

        juce::Logger::writeToLog ("panel." + juce::String (m)
                                  + " win=" + win.toString()
                                  + " inner=" + inner.toString()
                                  + " knob0=" + mod.knobs[0]->getBounds().toString()
                                  + " shape=" + mod.shape->getBounds().toString());
    }

    void placeFromModel()
    {
        // Нет узла в модели — компонент не показывается. Иначе он остаётся
        // с координатами, которых в модели нет: это и было «пустыми
        // панелями» после загрузки старого файла.
        // Дети модели хранят АБСОЛЮТНЫЕ координаты окна, а setBounds у
        // компонента внутри Panel — ЛОКАЛЬНЫЕ. Без вычитания позиции панели
        // все ручки и подписи уезжали на (panel.x, panel.y): именно этот
        // сдвиг виден на скриншоте, где рамки по сетке, а ручки ниже.
        // Пропорциональное уменьшение: ЕДИНЫЙ коэффициент на обе оси,
        // иначе панели (по ширине) и EQ/клавиатура (по высоте) сжимались
        // по-разному и налезали друг на друга.
        int maxX = 0, maxY = 0;
        for (auto& n : model.all())
            if (n.parent.isEmpty())
            {
                maxX = juce::jmax (maxX, n.rect.getRight());
                maxY = juce::jmax (maxY, n.rect.getBottom());
            }
        const float availW = (float) juce::jmax (1, getWidth());
        const float availH = (float) juce::jmax (1, getHeight());
        // Раздельные коэффициенты по осям. Раньше был один jmin(W, H) и на
        // окне с другим соотношением сторон часть места оставалась пустой
        // по «запасной» оси: модель не доходила до правого края, и шапка,
        // привязанная к правому краю МОДЕЛИ, отрывалась от тела.
        //
        // Теперь ширина тянется до правого края окна, а высота — до нижнего.
        // XY-независимость безопасна только для БЛОКОВ: контролы (ручки,
        // кнопки) сохраняют единый min(scW, scH), иначе круглые ручки
        // становились бы овалами. Она и раньше так и рисовалась — через
        // квадратную область в paint.
        const float scW = juce::jlimit (0.35f, 2.0f, maxX > 0 ? availW / (float) maxX : 1.0f);
        const float scH = juce::jlimit (0.35f, 2.0f, maxY > 0 ? availH / (float) maxY : 1.0f);
        const float sc  = juce::jmin (scW, scH);   // общий — для контролов

        // Выставляем один раз, чтобы редактор и placeFromModel использовали
        // одинаковые координаты (иначе рамки в L стояли на модели, а не на экране).
        lastScale = sc;
        lastScaleW = scW;
        lastScaleH = scH;

        auto scaled = [sc] (juce::Rectangle<int> r)
        {
            return juce::Rectangle<int> (juce::roundToInt (r.getX() * sc),
                                         juce::roundToInt (r.getY() * sc),
                                         juce::jmax (1, juce::roundToInt (r.getWidth() * sc)),
                                         juce::jmax (1, juce::roundToInt (r.getHeight() * sc)));
        };

        // Блок: ширина считается по scW, высота по scH — тянется до краёв.
        // Блок растягивается до краёв окна, но с тем же полем, что у
        // flex-ряда панелей: иначе панели кончаются за 24 px от края, а
        // stage/eq/kb/bottom/controls упираются в него вплотную — ряд
        // выглядит несобранным по правому краю.
        const int blockPad = juce::roundToInt ((float) Defaults::headerPadding * sc);
        auto scaledBlock = [this, scW, scH, blockPad] (juce::Rectangle<int> r)
        {
            // Правый край блока — до поля окна, а не до самой кромки.
            // Дошло бы до кромки: right = maxX*scW = W и поле 0.
            const int left  = juce::roundToInt ((float) r.getX() * scW);
            const int right = juce::jmin (getWidth() - blockPad,
                                          juce::roundToInt ((float) r.getRight() * scW));
            return juce::Rectangle<int> (left,
                                         juce::roundToInt (r.getY() * scH),
                                         juce::jmax (1, right - left),
                                         juce::jmax (1, juce::roundToInt (r.getHeight() * scH)));
        };

        auto applyScaled = [this, &scaled] (const juce::String& name, juce::Component* c)
        {
            if (c == nullptr) return;
            if (const auto* n = model.find (name))
            {
                c->setBounds (scaled (n->rect));
                c->setVisible (true);
            }
            else c->setVisible (false);
        };

        if (const auto* n = model.find ("title"))  titleArea  = scaled (n->rect);
        // Кнопки шапки живут в модели в базовых координатах. Сюда же
        // приходят правки из layout.json и из редактора.
        {
            const std::array<std::pair<const char*, juce::Component*>, 7> hdr {{
                { "header.settings", settingsButton }, { "header.help", helpButton },
                { "header.dice",     randomButton },   { "header.undo", undoButton },
                { "header.redo",     redoButton },     { "header.ab",   abButton },
                { "header.reset",    resetButton } }};
            for (const auto& [name, c] : hdr)
                if (c != nullptr)
                    if (const auto* n = model.find (name))
                        c->setBounds (scaled (n->rect));
        }
        // Блоки тянутся по осям раздельно: панели доходят до правого края,
        // клавиатура и нижняя панель — до нижнего.
        if (const auto* n = model.find ("stage"))  stageArea  = scaledBlock (n->rect);
        if (const auto* n = model.find ("eq"))     eqArea     = scaledBlock (n->rect);
        if (const auto* n = model.find ("kb"))     kbArea     = scaledBlock (n->rect);
        if (const auto* n = model.find ("bottom")) bottomArea = scaledBlock (n->rect);

        // Нижняя строка больше не оставляет полосы под собой: её низ
        // прижимается к кромке окна, высота берётся из модели только как
        // минимальная. Иначе в сжатом окне под панелью висел фон.
        if (! bottomArea.isEmpty())
        {
            const int margin = juce::roundToInt (Defaults::headerPadding * sc);
            const int newBottom = getHeight() - margin;
            if (newBottom > bottomArea.getY() + Grid::cell)
                bottomArea = bottomArea.withBottom (newBottom);
        }

        if (const auto* n = model.find ("controls"))
        {
            // Блок, а не контрол: тянется по осям до края окна, иначе
            // STYLE-панель оставалась уже остальных блоков.
            controlsArea = scaledBlock (n->rect);
            if (controlsPanel != nullptr)
            {
                controlsPanel->setBounds (controlsArea);
                controlsPanel->setVisible (true);
            }
        }

        eqLabel->setBounds (eqArea.getX() + 12, eqArea.getY() + 6, 120, 14);
        eq->setBounds (eqArea.reduced (10, 8).withTrimmedTop (16));
        kbLabel->setBounds (kbArea.getX() + 12, kbArea.getY() + 4, 120, 12);
        keyboard->setBounds (kbArea.reduced (10, 6).withTrimmedTop (12));

        // --- Ряд панелей модулей на juce::FlexBox -----------------------
        // Только горизонталь этого ряда берётся у FlexBox: он делит свободное
        // место по flexGrow, а мы задаём flexGrow из ШИРИНЫ В МОДЕЛИ, то
        // есть из того, что пользователь уже настроил в layout.json. Так
        // панели доходят до правого края и не растягивают содержимое: ручки
        // внутри остаются на sc, искажается только рамка.
        //
        // Остальные блоки (stage, eq, kb, bottom) не тронуты.
        {
            juce::FlexBox row;
            row.flexDirection = juce::FlexBox::Direction::row;
            row.justifyContent = juce::FlexBox::JustifyContent::flexStart;
            row.alignItems = juce::FlexBox::AlignItems::stretch;

            // Поле ряда — те же левое/правое поля модели в масштабе контента.
            float areaL = 0.0f, areaR = (float) getWidth();
            float modelW = 0.0f;

            struct PanelPlan { int index; juce::Rectangle<int> rect; float flex; };
            std::vector<PanelPlan> plan;

            for (int m = 0; m < 3; ++m)
            {
                const auto* n = model.find ("panel." + juce::String (m));
                if (n == nullptr) continue;

                const auto r = n->rect;
                // Левое поле ряда в пикселях: левый край первой панели.
                if (plan.empty())
                    areaL = r.getX() * sc;

                plan.push_back ({ m, r, (float) juce::jmax (1, r.getWidth()) });
                modelW += (float) juce::jmax (1, r.getWidth());
            }

            if (! plan.empty())
            {
                // Зазор между панелями — в модели (слева от panel.1 минус
                // правый край panel.0), переведён в пиксели содержимого.
                const int gapPx = juce::jmax (0, juce::roundToInt (
                    ((float) (plan.size() > 1 ? plan[1].rect.getX() - plan[0].rect.getRight() : 4)
                     ) * sc));

                // Отступ ставим только МЕЖДУ панелями: правый Margin
                // последнего элемента FlexBox оставляет внутри ряда и он
                // съедает поле до края окна (проверено: 16 вместо 24).
                for (size_t i = 0; i < plan.size(); ++i)
                {
                    const float ratio = plan[i].flex / modelW;
                    const bool last = i + 1 == plan.size();
                    row.items.add (juce::FlexItem()
                                       .withFlex (ratio * 1000.0f)
                                       .withMargin (juce::FlexItem::Margin (0.0f, last ? 0.0f : (float) gapPx,
                                                                           0.0f, 0.0f)));
                }

                // Высота ряда и его левый край берутся из модели, а не из flex:
                // вертикаль остаётся как была.
                const int rowY = juce::roundToInt ((float) plan[0].rect.getY() * sc);
                const int rowH = juce::roundToInt ((float) plan[0].rect.getHeight() * sc);

                // Правое поле ряда = левому: раньше здесь стояла жёсткая
                // 24·sc (17 px при 1600), и ряд упирался в край окна.
                // Симметрия читается как рамка, а не как обрезка.
                const int leftPad  = juce::roundToInt (areaL);

                // Поле справа — то же, что слева. Ряд кончается там, где
                // начинается это поле, поэтому последняя панель упирается
                // ровно в него, а не в край окна.
                const int rightPad = leftPad;

                juce::Rectangle<int> rowArea (leftPad, rowY,
                                              juce::jmax (1, getWidth() - leftPad - rightPad),
                                              rowH);
                row.performLayout (rowArea);

                for (size_t i = 0; i < plan.size(); ++i)
                {
                    const auto& p = plan[i];
                    auto win = row.items[i].currentBounds.toNearestInt();
                    win.setHeight (rowH);
                    win.setY (rowY);
                    panelAreas[(size_t) p.index] = win;
                }

                juce::Logger::writeToLog ("flex row: area=" + rowArea.toString()
                                          + " modelW=" + juce::String (modelW, 1)
                                          + " gap=" + juce::String (gapPx)
                                          + " p0=" + panelAreas[0].toString()
                                          + " p2=" + panelAreas[2].toString());
            }
        }

        for (int m = 0; m < 3; ++m)
        {
            auto& mod = modules[(size_t) m];
            const auto key = "panel." + juce::String (m);
            const auto* n = model.find (key);
            if (n == nullptr) { mod.panel->setVisible (false); continue; }

            // Блок берёт рамку из flex-ряда, если она там посчитана.
            auto win = panelAreas[(size_t) m].isEmpty() ? scaledBlock (n->rect)
                                                        : panelAreas[(size_t) m];
            panelAreas[(size_t) m] = win;
            mod.panel->setBounds (win);
            mod.panel->setVisible (true);

            // Содержимое раскладывается ОТ ЛОКАЛЬНОГО прямоугольника панели
            // и ставится компонентам напрямую. В модель дети не пишутся:
            // модель хранит их в координатах окна и клампит по старому
            // родителю, из-за чего на сжатом окне всё налезало друг на друга.
            layoutPanelContentsLocal (m, win);

            // Ручные сдвиги содержимого (Alt+drag в редакторе) переживают
            // ресайз: без этого всё возвращалось через 30 мс по таймеру.
            const auto pkey = "panel." + juce::String (m);
            if (auto psh = panelShift.find (pkey); psh != panelShift.end())
                for (const auto& [leaf, d] : psh->second)
                    if (auto* c = innerComponentAt (pkey, pkey + "." + leaf))
                        c->setBounds (c->getBounds().translated (d.x, d.y));
        }

        auto bb = bottomArea;
        const int sw = juce::jmax (80, (bb.getWidth() - 400) / 3);
        for (auto* s2 : sliders)
            s2->setBounds (bb.removeFromLeft (sw).withTrimmedRight (10));
        auto right = bb.removeFromLeft (juce::jmin (330, juce::jmax (0, bb.getWidth())));
        auto btnRow = right.withSizeKeepingCentre (right.getWidth(), juce::jmin (26, right.getHeight()));
        syncSwitch->setBounds (btnRow.removeFromLeft (juce::jmin (60, btnRow.getWidth())).reduced (2, 8));
    }

    void moveLayoutItem (const juce::String& name, juce::Rectangle<int> r,
                         juce::Rectangle<int> /*startRect*/)
    {
        // Узел ищется только для блоков: содержимое панели живёт вне
        // модели, и ранний return по nullptr делал Alt+drag мёртвым.
        auto* node = const_cast<LayoutNode*> (model.find (name));

        // Редактор отдаёт r в ЭКРАННЫХ координатах (рамки умножены на
        // lastScale), а модель хранит координаты базового размера 1840x1056.
        // Без обратного деления при сжатом окне запись падала в кламп
        // родителя и элемент возвращался на место — «ничего не двигается».
        const float s = (lastScale > 0.01f ? lastScale : 1.0f);
        juce::Rectangle<int> base;
        if (! entersPanelArea (name))
        {
            base = juce::Rectangle<int> (juce::roundToInt (r.getX() / s),
                                         juce::roundToInt (r.getY() / s),
                                         juce::roundToInt (r.getWidth() / s),
                                         juce::roundToInt (r.getHeight() / s));
        }
        else
        {
            // Дети панели по решению раскладки живут ЛОКАЛЬНО панели
            // (layoutPanelContentsLocal), узлы модели для них не источник.
            // Поэтому двигаем компоненты напрямую и запоминаем сдвиг.
            const auto parentName = panelParentOf (name);
            auto* parent = findPanelFor (parentName);
            if (parent == nullptr) return;
            // r — экранные координаты, parent->getX() — тоже экранные, а
            // setBounds у ребёнка принимает локальные пиксели. Поэтому только
            // вычитание: деление на масштаб давало рамку меньше компонента
            // и при перетаскивании размер «скакал».
            auto local = juce::Rectangle<int> (r.getX() - parent->getX(),
                                               r.getY() - parent->getY(),
                                               r.getWidth(),
                                               r.getHeight());
            movePanelContent (parentName, name, local);
            repaint();
            return;
        }

        if (node == nullptr) return;
        node->rect = Grid::snap (base);
        model.set (*node);
        layout.set (name, node->rect);
        placeFromModel();
        repaint();
    }

    /** Набор для редактора: всё, что лежит в модели. */
    std::vector<LayoutOverlay::Item> layoutItems()
    {
        std::vector<LayoutOverlay::Item> out;

        // Порядок отображения — порядок отрисовки: раньше всех крупные
        // контейнеры, затем шапка, затем их содержимое. itemIndexAt идёт
        // с конца и берёт первый попавшийся, поэтому блоки должны стоять
        // РАНЬШЕ мелочей, иначе блок под ручкой не выбрать.
        auto rank = [] (const juce::String& n) -> int
        {
            if (n == "stage" || n == "eq" || n == "kb" || n == "bottom") return 0;
            if (n.startsWith ("panel.") && n.indexOfChar ('.') == n.lastIndexOfChar ('.')) return 1;
            if (n.startsWith ("panel.")) return 3;
            return 2;   // title, header.*
        };

        std::vector<const LayoutNode*> ordered;
        for (auto& n : model.all()) ordered.push_back (&n);
        std::stable_sort (ordered.begin(), ordered.end(),
                          [&rank] (const LayoutNode* a, const LayoutNode* b)
                          { return rank (a->name) < rank (b->name); });

        // Содержимое панелей в модели ОТСУТСТВУЕТ: его ставит
        // layoutPanelContentsLocal() локально, и в узлы оно не пишется.
        // Без отдельного прохода по живым компонентам дети в редакторе
        // не попадали в список вовсе — их рамок не было, и Alt+drag
        // не находил цель.
        auto addPanelChildren = [this, &out] (int m)
        {
            const auto pkey = "panel." + juce::String (m);
            auto* parent = findPanelFor (pkey);
            if (parent == nullptr) return;
            auto add = [&] (const juce::String& leaf, juce::Component* c, bool resizable)
            {
                if (c == nullptr || ! c->isVisible()) return;
                LayoutOverlay::Item it;
                it.name = pkey + "." + leaf;
                it.resizable = resizable;
                // Экранные координаты: c->getBounds() локальны панели.
                it.drawn = c->getBounds().translated (parent->getX(), parent->getY());
                out.push_back (it);
            };
            for (int i = 0; i < 4; ++i)
            {
                add ("knob."  + juce::String (i), modules[(size_t) m].knobs[(size_t) i], true);
                add ("label." + juce::String (i), modules[(size_t) m].labels[(size_t) i], false);
            }
            add ("shape", modules[(size_t) m].shape, true);
            add ("switch", modules[(size_t) m].onSwitch, false);
            add ("level", modules[(size_t) m].levelSlider, true);
            add ("list",  modules[(size_t) m].list, true);
        };

        for (auto* np : ordered)
        {
            const auto& n = *np;
            // Рамки рисуются в координатах ЭКРАНА: при сжатом окне модель
            // остаётся 1840 px, а компоненты уменьшены — без масштаба рамка
            // стояла в одном месте, а ручка в другом.
            LayoutOverlay::Item it;
            it.name = n.name;
            it.resizable = n.resizable;

            // isInnerName() проверяет наличие точки, а "panel.0" тоже её
            // содержит — из-за этого блоки панелей уходили в ветку детей,
            // не находились (детей в модели нет) и молча пропускались.
            // Это и было «вокруг блоков рамок нет» и «не двигается».
            if (entersPanelArea (n.name))
            {
                // Дети панели живут НЕ в модели: их ставит
                // layoutPanelContentsLocal() плюс ручные сдвиги panelShift.
                // Рамку берём с живого компонента — иначе в L рамки стояли
                // по старым узлам модели, а ручки уже были сдвинуты.
                const auto parentName = panelParentOf (n.name);
                auto* parent = findPanelFor (parentName);
                auto* c = innerComponentAt (parentName, n.name);
                if (parent == nullptr || c == nullptr) continue;
                it.drawn = c->getBounds().translated (parent->getX(), parent->getY());
            }
            else
            {
                it.drawn = juce::Rectangle<int> (juce::roundToInt (n.rect.getX() * lastScale),
                                                 juce::roundToInt (n.rect.getY() * lastScale),
                                                 juce::jmax (1, juce::roundToInt (n.rect.getWidth() * lastScale)),
                                                 juce::jmax (1, juce::roundToInt (n.rect.getHeight() * lastScale)));
            }
            out.push_back (it);
        }

        for (int m = 0; m < 3; ++m)
            addPanelChildren (m);

        return out;
    }

    std::array<juce::Component*, 7> headerComponents() const
    {
        return { settingsButton, helpButton, randomButton, undoButton, redoButton, abButton, resetButton };
    }

    juce::Component* headerItemAt (juce::Point<int> p) const
    {
        for (auto* c : headerComponents())
            if (c != nullptr && c->getBounds().contains (p)) return c;
        return nullptr;
    }

    juce::String headerNameFor (juce::Component* c) const
    {
        if (c == settingsButton) return "header.settings";
        if (c == helpButton)     return "header.help";
        if (c == randomButton)   return "header.dice";
        if (c == undoButton)     return "header.undo";
        if (c == redoButton)     return "header.redo";
        if (c == abButton)       return "header.ab";
        if (c == resetButton)    return "header.reset";
        return {};
    }

    /** Applies the stored header rects exactly as they are. The buttons are
        laid out right to left, so they are applied in that order: applying in
        declaration order let a later button overwrite the previous one and
        the saved order collapsed back to the default. */
    void applyHeaderFromLayout()
    {
        struct Pair { int x; juce::Component* c; juce::String name; };
        std::vector<Pair> order;
        for (auto* c : headerComponents())
        {
            if (c == nullptr) continue;
            const auto n = headerNameFor (c);
            if (! layout.has (n)) continue;
            order.push_back ({ layout.get (n, c->getBounds()).getX(), c, n });
        }
        std::sort (order.begin(), order.end(),
                   [] (const Pair& a, const Pair& b) { return a.x > b.x; });
        for (auto& p : order)
            p.c->setBounds (layout.get (p.name, p.c->getBounds()));
    }

    void setLayoutRect (const juce::String& name, juce::Rectangle<int> r)
    {
        auto snapped = Grid::snap (r);
        layout.set (name, snapped);
        for (auto* c : headerComponents())
            if (c != nullptr && headerNameFor (c) == name) c->setBounds (snapped);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (theme.bg);
        // Шапка рисуется тем же кодом, что и у любого плагина на SurgeUI:
        // геометрия и пиксели приходят из HIG, а не из этого файла.
        SurgeHeader::drawChrome (g, { 0, 0, getWidth(), HIG::headerHeight },
                                 theme, kAppTitle, kAppSubtitle);

        // stage
        auto s = stageArea.toFloat();
        g.setColour (theme.glass.withAlpha (0.95f));
        g.fillRoundedRectangle (s, 8.0f);
        g.setColour (theme.stroke); g.drawRoundedRectangle (s, 8.0f, 1.0f);
        g.setColour (theme.textDim); g.setFont (10.0f);
        g.drawText ("STAGE", s.reduced (14, 8), juce::Justification::topLeft);
        const auto cy = s.getCentreY();
        g.setColour (theme.stroke.withAlpha (0.7f));
        g.drawLine (s.getX() + 40, cy, s.getRight() - 40, cy);
        const auto x = s.getCentreX() + std::sin (stagePhase * 2 * juce::MathConstants<float>::pi) * s.getWidth() * 0.4f;
        g.setColour (theme.text); g.fillEllipse (x - 8, cy - 8, 16, 16);
        g.setColour (theme.text.withAlpha (0.25f)); g.drawEllipse (x - 14, cy - 14, 28, 28, 2.0f);

        // panels are ModulePanel components — they draw their own strip
        // EQ panel + keyboard panel
        auto e = eqArea.toFloat();
        g.setColour (theme.panel);
        g.fillRoundedRectangle (e, 9.0f);
        g.setColour (theme.stroke); g.drawRoundedRectangle (e.reduced (0.5f), 9.0f, 1.0f);
        auto k = kbArea.toFloat();
        g.setColour (theme.panel);
        g.fillRoundedRectangle (k, 9.0f);
        g.setColour (theme.stroke); g.drawRoundedRectangle (k.reduced (0.5f), 9.0f, 1.0f);
        // сыгранные ноты — подсветка точки на сцене
        g.setColour (theme.info.withAlpha (heldNotes.countNumberOfSetBits() > 0 ? 0.9f : 0.0f));
        g.fillEllipse (stageArea.toFloat().getCentreX() - 18, stageArea.toFloat().getY() + 12, 8, 8);

        // bottom
        auto b = bottomArea.toFloat();
        g.setColour (theme.panel);
        g.fillRoundedRectangle (b, 9.0f);
        g.setColour (theme.stroke); g.drawRoundedRectangle (b.reduced (0.5f), 9.0f, 1.0f);

    }

    void resized() override
    {
        if (overlay) overlay->setBounds (getLocalBounds());

        // Порядок важен: buildDefaultModel() чистит модель, поэтому шапка
        // дописывает свои узлы ПОСЛЕ неё. Раньше buildHeader() вызывался
        // первым, model.clear() стирал header.*, и кнопки исчезали.
        if (! layoutFileLoaded || model.empty())
            buildDefaultModel();
        buildHeader();
        placeFromModel();

    }

    void timerCallback() override
    {
        // Alt changes while the mouse is still: poll, because keyStateChanged
        // is not delivered when the overlay does not own the focus.
        if (layoutMode && overlay != nullptr) overlay->pollAlt();

        // animate knobs
        for (auto& g : modules)
            for (auto* k : g.knobs) k->tick (1.0 / 30.0);

        // fake automation on Doppler depth to show the automation ring.
        // Важно: обновляем контролы только когда пользователь их не трогает,
        // и никогда не во время перетаскивания — иначе значение «прыгает».
        if (auto* param = proc.apvts.getParameter ("DopDepth"))
        {
            static float t = 0.0f;
            t += 1.0f / 30.0f;
            if (! modules[2].knobs[0]->isMouseButtonDown())
            {
                const float v = 0.5f + 0.5f * std::sin (t * 0.9f);
                param->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, v));
                modules[2].knobs[0]->setAutomationAmount (1.0f);
            }
            for (auto* b : binders)
                if (auto* s2 = b->getSliderIfAny(); s2 == nullptr || ! s2->isMouseButtonDown())
                    b->refreshFromParameter();
        }
        stagePhase += 0.004f;
        if (stagePhase > 1.0f) stagePhase -= 1.0f;
        repaint (stageArea);
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (isAnyCardOpen())
        {
            closeAllCards();
            return;
        }

        if (titleArea.contains (e.getPosition()))
            toggleAbout();
    }

    bool isAnyCardOpen() const
    {
        return aboutCard->isVisible() || settingsCard->isVisible()
            || (helpCard != nullptr && helpCard->isVisible());
    }

    void closeAllCards()
    {
        hideAbout();
        hideHelp();
        hideSettings();
    }

    void toggleSettings()
    {
        if (settingsCard->isVisible()) { hideSettings(); return; }
        showSettings();
    }

    void showSettings()
    {
        closeAllCards();
        // Высота считается из раскладки: заголовок 36, тема 28, переключатель
        // 24, подсказки 32 и 22, кнопка Controls 26, плюс отступы и поля
        // плашки. Жёсткие 200 px обрезали кнопку «Show all controls»,
        // и плашку Controls нельзя было открыть вовсе.
        settingsCard->showIn (*this, -1, 372);
        settingsButton->setCardOpen (true);
    }

    void hideSettings()
    {
        settingsCard->setVisible (false);
        settingsButton->setCardOpen (false);
    }

    /** Раскладка шапки по сетке: справа налево от правого края окна.
        Кнопки занимают 5 cells, зазор — 1 cell, разрыв группы — 2 cells. */
    /** Шапка — часть масштабируемой модели: кнопки и заголовок в базовых
        координатах, затем умножаются на lastScale вместе с блоками. Иначе
        при сжатом окне заголовок и группа кнопок жили в своём масштабе и
        наезжали друг на друга. */
    void buildHeader()
    {
        const auto win = headerBaseRect();
        const int size = Defaults::buttonSize;
        const int gap  = Defaults::buttonGap;
        const int inset = Defaults::buttonInsetY;

        auto place = [&] (const juce::String& name, juce::Component*, int w)
            {
                auto r = juce::Rectangle<int> (headerCursorX - w, inset, w, size);
                putNode (name, r, {}, 0, 0, false);
                headerCursorX = r.getX() - gap;
            };

        // Заголовок и подзаголовок — узлы модели, чтобы редактор их видел и
        // чтобы они масштабировались вместе со всем остальным. Exists() —
        // чтобы правка из layout.json не перезаписывалась при ресайзе.
        if (! model.has ("title"))
            putNode ("title", Defaults::titleArea(), {}, 4, 4, false);

        headerCursorX = win.getWidth() - Defaults::headerPadding;
        headerCursorX = (headerCursorX / Grid::cell) * Grid::cell;

        place ("header.settings", settingsButton, size);
        place ("header.help",     helpButton,     size);
        place ("header.dice",     randomButton,   size);

        headerCursorX -= Defaults::groupGap - gap;
        place ("header.undo", undoButton, size);
        place ("header.redo", redoButton, size);
        headerCursorX -= Defaults::groupGap - gap;

        // AB — три квадрата подряд: A, стрелка, B. Ширина считается из тех
        // же size/gap, что и у одиночных кнопок, поэтому ряд ровный.
        const int abW = size * 3 + gap * 2;
        {
            auto r = juce::Rectangle<int> (headerCursorX - abW, inset, abW, size);
            putNode ("header.ab", r, {}, 0, 0, false);
            headerCursorX = r.getX() - Defaults::groupGap;
        }

        place ("header.reset", resetButton, size);
    }

    int headerCursorX = 0;

    /** Базовый прямоугольник шапки в координатах модели (без масштаба). */
    juce::Rectangle<int> headerBaseRect() const
    {
        const float s = (lastScale > 0.01f ? lastScale : 1.0f);
        return { 0, 0, juce::roundToInt ((float) getWidth() / s),
                 juce::roundToInt ((float) getHeight() / s) };
    }

    bool keyPressed (const juce::KeyPress& k) override
    {
        // Layout editor shortcut: Ctrl+Alt+L (Command on macOS). A bare L was
        // too easy to hit — a stray keypress switched the whole UI into an
        // editing state. This combination collides with nothing here: arrows
        // move values, Ctrl+Z undoes, R resets, space/Return press buttons.
        // In a build without layout.json beside the program the shortcut is
        // off: the editor is then reachable only from Settings.
        // Ctrl+Shift+E: Ctrl+Alt+L is the desktop's screen lock and never
        // reaches the app. E for "edit", free here: arrows move values,
        // Ctrl+Z undoes, R resets, Space/Return press buttons.
        {
            // Горячая клавиша живёт только там, где лежит layout.json:
            // в релизе без файла редактор сворачивается в плашку настроек.
            const auto mods = k.getModifiers();
            if (k.getKeyCode() == 'E' && mods.isCtrlDown() && mods.isShiftDown()
                && ! mods.isAltDown())
            { toggleLayoutMode(); return true; }
        }
        if (k.getTextCharacter() == '?') { toggleHelp(); return true; }
        if (k == juce::KeyPress::escapeKey && layoutMode) { toggleLayoutMode(); return true; }
        if (k == juce::KeyPress::escapeKey && isAnyCardOpen()) { closeAllCards(); return true; }
        return false;
    }

    /** Упаковка ряда шапки: существующие кнопки идут в том же порядке
        справа налево, но без промежутков на месте тех, которых в этой шапке
        нет. Раскладка меняется только по команде Pack, поэтому сама
        загрузка файла ничего не переставляет под руками.

        Порядок — от правого края к левому, как он нарисован в шапке. */
    void packHeader()
    {
        struct Slot { const char* name; juce::Component* c; };
        const Slot order[] = {
            { "header.settings", settingsButton },
            { "header.help",     helpButton },
            { "header.dice",     randomButton },
            { "header.undo",     undoButton },
            { "header.redo",     redoButton },
            { "header.ab",       abButton },
            { "header.reset",    resetButton },
        };

        // Только те кнопки, что реально есть в шапке: код кнопок не трогаем,
        // отсутствие компонента — это и есть «в этой шапке её нет».
        std::vector<Slot> present;
        for (const auto& s : order)
            if (s.c != nullptr && s.c->isVisible())
                present.push_back (s);

        if (present.empty()) return;

        const int winW   = headerBaseRect().getWidth();
        const int inset  = Defaults::buttonInsetY;
        const int gap    = Defaults::buttonGap;
        const int groupG = Defaults::groupGap;

        // Группы ряда: одиночки (settings, help, dice), затем undo/redo,
        // затем AB, затем reset. Групповой зазор ставится на границе групп,
        // и это единственное место, где он задан — иначе при пропуске
        // кнопки-разделителя зазор терялся и ряд «слипался».
        auto groupOf = [] (const juce::String& n) -> int
        {
            if (n == "header.undo" || n == "header.redo") return 1;
            if (n == "header.ab")   return 2;
            if (n == "header.reset") return 3;
            return 0;
        };

        // Отсчёт от правого края, ровно как в buildHeader(): те же поля и
        // зазоры, поэтому после упаковки ряд совпадает с дефолтным.
        int cursor = (winW - Defaults::headerPadding) / Grid::cell * Grid::cell;

        for (size_t i = 0; i < present.size(); ++i)
        {
            const auto& s = present[i];
            const juce::String name (s.name);
            const int w = s.c->getWidth() > 0 ? s.c->getWidth() : Defaults::buttonSize;

            if (i > 0)
            {
                const int gPrev = groupOf (juce::String (present[i - 1].name));
                const int gHere = groupOf (name);
                cursor -= (gHere != gPrev) ? (groupG - gap) : 0;
            }

            const juce::Rectangle<int> r (cursor - w, inset, w, Defaults::buttonSize);
            if (layout.has (name))
                layout.set (name, r, layout.anchorOf (name), winW);
            else
                layout.set (name, r, LayoutItem::Anchor::topRight, winW);

            s.c->setBounds (r);
            cursor = r.getX() - gap;
        }

        juce::Logger::writeToLog ("header packed: " + juce::String ((int) present.size())
                                  + " buttons from the right edge");
        repaint();
    }

    void exportLayout()
    {
        for (auto* c : headerComponents())
            if (c != nullptr) layout.set (headerNameFor (c), c->getBounds());

        const auto off = layout.offGridItems();
        // Write back where the file was loaded from, or beside the program.
        auto path = layout.getFile();
        if (path == juce::File() || ! path.getParentDirectory().isDirectory())
            path = LayoutStore::findOrCreatePath();
        layout.setFile (path);
        const bool ok = layout.save();
        juce::Logger::writeToLog (ok ? ("layout.json saved: " + path.getFullPathName())
                                       + (off.isEmpty() ? "" : ", off grid: " + off.joinIntoString (", "))
                                     : "layout.json could not be written");
        repaint();
    }

    void cancelDice()
    {
        if (! hasDiceSave) return;
        proc.apvts.replaceState (savedForDice.createCopy());
        for (auto* b : binders) b->refreshFromParameter();
        hasDiceSave = false;
    }

    void refreshAll()
    {
        for (auto* b : binders) b->refreshFromParameter();
        repaint();
    }

    /** Показать слот 0 (A) или 1 (B), предварительно сохранив текущие правки. */
    void selectSlot (int slot)
    {
        saveActiveSlot();
        activeSlot = juce::jlimit (0, 1, slot);
        proc.apvts.replaceState (slots[activeSlot].createCopy());
        abButton->setActive (activeSlot);
        refreshAll();
    }

    /** Скопировать активный слот в другой и переключиться на него. */
    void copyActiveToOther()
    {
        saveActiveSlot();
        const int other = 1 - activeSlot;
        slots[(size_t) other] = slots[(size_t) activeSlot].createCopy();
        activeSlot = other;
        proc.apvts.replaceState (slots[(size_t) activeSlot].createCopy());
        abButton->setActive (activeSlot);
        refreshAll();
    }

    void saveActiveSlot()
    {
        slots[(size_t) activeSlot] = proc.apvts.copyState();
    }

    /** Кнопки undo/redo показывают, когда действие недоступно. */
    void updateUndoState()
    {
        if (undoButton) undoButton->setEnabled (proc.undo.canUndo());
        if (redoButton) redoButton->setEnabled (proc.undo.canRedo());
    }

    void resetAll()
    {
        for (auto* b : binders) b->resetToDefault();
    }

    void randomize()
    {
        // запоминаем состояние для undo и отмены кубика
        savedForDice = proc.apvts.copyState();
        hasDiceSave = true;
        if (randomButton != nullptr) randomButton->roll();
        juce::Random r;
        for (auto* b : binders)
            if (auto* p = b->getParameter())
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost (r.nextFloat());
                p->endChangeGesture();
                b->refreshFromParameter();
            }

    }

    void toggleHelp()
    {
        if (helpCard != nullptr && helpCard->isVisible()) { helpCard->setVisible (false); return; }
        showHelp();
    }

    void showHelp()
    {
        if (aboutCard->isVisible()) hideAbout();
        if (helpCard == nullptr)
        {
            helpCard = new HelpCard();
            helpCard->onClose = [this] { hideHelp(); };
            addChildComponent (helpCard);
        }
        helpCard->showIn (*this, -1, 240);
    }

    void toggleAbout()
    {
        if (aboutCard->isVisible()) hideAbout(); else showAbout();
    }

    void showAbout()
    {
        if (helpCard != nullptr && helpCard->isVisible()) hideHelp();
        aboutCard->showIn (*this, -1, 210);
    }

    void hideAbout() { aboutCard->setVisible (false); }
    void hideHelp()  { if (helpCard) helpCard->setVisible (false); }

private:
    DemoProcessor& proc;
    SurgeLookAndFeel lnf;
    Theme theme = Theme::defaultTheme();

    juce::Rectangle<int> titleArea;
    juce::ValueTree savedForDice;
    std::array<juce::ValueTree, 2> slots;
    int activeSlot = 0;
    bool hasDiceSave = false;
    juce::Rectangle<int> helpButtonArea, diceButtonArea;
    juce::TextButton* helpButton = nullptr;
    SettingsButton* settingsButton = nullptr;
    juce::TooltipWindow* tooltip = nullptr;
    HelpCard* helpCard = nullptr;
    ControlsPage* controlsPanel = nullptr;
    juce::Rectangle<int> controlsArea;

    // Режим раскладки: сетка поверх, элементы шапки тянутся мышью,
    // координаты квантуются по Grid::cell и пишутся в layout.json.
    LayoutStore layout { "layout.json" };
    LayoutModel model;
    float lastScale = 1.0f;
    float lastScaleW = 1.0f;
    float lastScaleH = 1.0f;
    /** Сдвиги содержимого панелей, сделанные мышью в редакторе:
        "panel.N" -> "knob.0" -> смещение. Переживают resized(). */
    std::map<juce::String, std::map<juce::String, juce::Point<int>>> panelShift;
    /** Последний размер панели: содержимое пересобирается только при смене. */
    std::array<juce::Point<int>, 3> lastPanelSize {};
    std::unique_ptr<LayoutOverlay> overlay;
    /** Группы, которые пользователь передвинул вручную: каскад их не трогает. */
    bool layoutMode = false;
    /** Inner rects dragged by hand, keyed "panel.N.knob.I" and so on. They
        survive resized(), which rebuilds everything else. */

    /** Last pointer position in editor coordinates, for layoutItems(). */
    juce::Point<int> lastMouse { -10000, -10000 };
    /** True when layout.json was read on start. Only then the editor is a
        production-capable feature; without the file it stays in demo builds
        behind the Settings switch and the shortcut. */
    bool layoutFileLoaded = false;
    bool applyStoredLayoutPending = false;
    /** Size the layout was resolved for; resized() re-applies at another one. */
    juce::Point<int> initialLayoutSize { 0, 0 };
    SettingsCard* settingsCard = nullptr;
    juce::TextButton* undoButton = nullptr, *redoButton = nullptr;
    ABCompare* abButton = nullptr;

    std::array<Module, 3> modules {};
    juce::Rectangle<int> stageArea, bottomArea, eqArea, kbArea;
    std::array<juce::Rectangle<int>, 3> panelAreas;

    std::array<juce::Slider*, 3> sliders {};
    juce::ToggleButton* syncSwitch = nullptr;
    juce::TextButton* resetButton = nullptr;
    DiceButton* randomButton = nullptr;
    AboutCard* aboutCard = nullptr;
    juce::OwnedArray<ParameterBinder> binders;
    PianoKeyboard* keyboard = nullptr;
    EqCurve* eq = nullptr;
    juce::Label* eqLabel = nullptr;
    juce::Label* kbLabel = nullptr;
    std::array<bool, 128> markedKeys {};
    juce::BigInteger heldNotes;

    float stagePhase = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DemoEditor)
};

juce::AudioProcessorEditor* DemoProcessor::createEditor() { return new DemoEditor (*this); }

// ---------------------------------------------------------------------------
class DemoApp : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "SurgeUIDemo"; }
    const juce::String getApplicationVersion() override { return "0.1.0"; }
    bool moreThanOneInstanceAllowed() override { return true; }

    void initialise (const juce::String&) override
    {
        processor = std::make_unique<DemoProcessor>();
        window = std::make_unique<MainWindow> (getApplicationName(),
                                               std::make_unique<DemoEditor> (*processor));
    }
    void shutdown() override { window.reset(); processor.reset(); }
    void systemRequestedQuit() override { quit(); }

    class MainWindow : public juce::DocumentWindow
    {
    public:
        MainWindow (juce::String name, std::unique_ptr<juce::Component> c)
            : DocumentWindow (name, juce::Colour (0xff111110), juce::DocumentWindow::closeButton)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (c.release(), true);
            setResizable (true, true);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }
        void closeButtonPressed() override { JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

private:
    std::unique_ptr<DemoProcessor> processor;
    std::unique_ptr<MainWindow> window;
};

START_JUCE_APPLICATION (DemoApp)
