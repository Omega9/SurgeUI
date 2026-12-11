#include <SurgeUI/PresetCard.h>
#include <SurgeUI/Defaults.h>

namespace surge
{
PresetCard::PresetCard (PresetManager& manager)
    : CardOverlay ("Presets"), presets (manager)
{
    title.setText ("Presets", juce::dontSendNotification);
    title.setFont (Defaults::cardTitleFont());
    title.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (title);

    for (auto* b : { &save, &exportPreset })
        addAndMakeVisible (*b);

    addAndMakeVisible (box);

    addAndMakeVisible (step);
    step.setTooltip ("Previous / next preset");
    save.setTooltip ("Save the current sound as a user preset");
    exportPreset.setTooltip ("Write this preset as a .vstpreset for the host browser");

    step.onLeft  = [this] { presets.previous(); refresh(); };
    step.onRight = [this] { presets.next();     refresh(); };

    box.onChange = [this]
    {
        const int index = box.getSelectedId() - 1;
        if (index < 0) return;
        if (presets.load (index) && onPresetChosen)
            onPresetChosen (index);
    };

    save.onClick = [this]
    {
        if (onSaveRequested) { onSaveRequested(); return; }

        auto* aw = new juce::AlertWindow ("Save preset", "Name for this sound:",
                                          juce::MessageBoxIconType::NoIcon, this);
        aw->addTextEditor ("name", presets.getName (presets.getCurrent()), "Name:");
        aw->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        aw->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        aw->enterModalState (true, juce::ModalCallbackFunction::create ([this, aw] (int r)
        {
            if (r == 1)
            {
                presets.saveUser (aw->getTextEditorContents ("name"));
                refresh();
            }
        }), true);
    };

    exportPreset.onClick = [this] { if (onExportRequested) onExportRequested(); };

    presets.onChange = [this] (int) { refresh(); };
    applyTheme (ThemeManager::get().getTheme());
    refresh();
}

PresetCard::~PresetCard() = default;

void PresetCard::applyTheme (const Theme& t)
{
    CardOverlay::applyTheme (t);
    title.setColour (juce::Label::textColourId, t.text);
}

bool PresetCard::handleClick (const juce::Point<int>& p)
{
    // Only the controls keep the press; a click on the plate's own background
    // closes it, the same way every other card in the library behaves. The
    // blanket "true" here is why this plate felt stuck open.
    juce::Component* controls[] { &step, &save, &exportPreset, &box };
    for (auto* c : controls)
        if (c->isVisible() && c->getBounds().contains (p))
            return true;

    return false;
}

void PresetCard::refresh()
{
    box.clear (juce::dontSendNotification);

    for (int i = 0; i < presets.getNumPresets(); ++i)
    {
        const auto name = presets.getName (i);
        box.addItem ((presets.isFactory (i) ? "" : "* ") + name, i + 1);
    }

    if (presets.getCurrent() >= 0)
        box.setSelectedId (presets.getCurrent() + 1, juce::dontSendNotification);
    else if (presets.getNumPresets() > 0)
        box.setSelectedId (1, juce::dontSendNotification);

    repaint();
}

void PresetCard::layoutContent (juce::Rectangle<int> a)
{
    title.setBounds (a.removeFromTop (36));
    a.removeFromTop (10);

    // Row 1: [<] [ name ▾ ] [>]   SAVE
    auto row = a.removeFromTop (28);
    step.setBounds (row.removeFromLeft (60).reduced (0, 1));
    row.removeFromLeft (6);
    save.setBounds (row.removeFromRight (70).reduced (0, 1));
    row.removeFromRight (6);
    box.setBounds (row.reduced (0, 1));

    a.removeFromTop (14);

    // Row 2: the whole row is the export button.
    auto btnRow = a.removeFromTop (28);
    exportPreset.setBounds (btnRow);
}
} // namespace surge
