#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <SurgeUI/ValueFormat.h>

namespace surge
{
/** One binding per control: parameter <-> control, with undo, default and
    formatting handled once. Replaces hand-written attachments. */
class ParameterBinder : private juce::Slider::Listener,
                        private juce::Button::Listener,
                        private juce::ComboBox::Listener
{
public:
    ParameterBinder (juce::AudioProcessorValueTreeState& state, const juce::String& paramID);

    void attach (juce::Slider&, ValueFormat fmt = {});
    void attach (juce::Button&);
    void attach (juce::ComboBox&, juce::StringArray items);
    void detach();

    /** Called by the host, automation or a preset: updates the control. */
    void refreshFromParameter();

    std::function<void (double)> onValueChanged;

    juce::RangedAudioParameter* getParameter() const noexcept { return param; }
    juce::Slider* getSliderIfAny() const noexcept { return slider; }
    juce::Button* getButtonIfAny() const noexcept { return button; }
    ValueFormat getFormat() const { return format; }

    /** Resets the bound control to the parameter default (double-click). */
    void resetToDefault();

private:
    void sliderValueChanged (juce::Slider*) override;
    void buttonClicked (juce::Button*) override;
    void comboBoxChanged (juce::ComboBox*) override;
    void pushToParameter (float normalised);
    void refreshControl();

    juce::AudioProcessorValueTreeState& apvts;
    juce::RangedAudioParameter* param = nullptr;
    ValueFormat format;
    /** The parameter range with its stored curve. Needed so the curve maps
        control <-> parameter without jumps on logarithmic ranges. */
    juce::NormalisableRange<double> boundRange { 0.0, 1.0 };

    juce::Slider* slider = nullptr;
    juce::Button* button = nullptr;
    juce::ComboBox* combo = nullptr;
    bool updating = false;
};
} // namespace surge
