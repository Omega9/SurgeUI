#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <SurgeUI/Theme.h>

namespace surge
{
/** 5-band EQ display: draggable nodes on a log-frequency curve with gain. */
class EqCurve : public juce::Component,
                public juce::SettableTooltipClient,
                public ThemeAware
{
public:
    static constexpr int numBands = 5;

    struct Band
    {
        float freq = 1000.0f;   // Hz
        float gain = 0.0f;      // dB, -18..+18
        float q    = 0.7f;
        bool  on   = true;
    };

    EqCurve();

    Band& getBand (int i) noexcept { return bands[(size_t) juce::jlimit (0, numBands - 1, i)]; }
    const Band& getBand (int i) const noexcept { return bands[(size_t) juce::jlimit (0, numBands - 1, i)]; }

    void setRange (float minHz, float maxHz, float maxDb)
    { minFreq = minHz; maxFreq = maxHz; maxGain = maxDb; repaint(); }

    std::function<void (int band)> onChange;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    ~EqCurve() override;

    void applyTheme (const Theme&) override;

private:
    float toX (float hz) const;
    float fromX (float x) const;
    float toY (float db) const;
    float fromY (float y) const;
    int nodeAt (juce::Point<float>) const;
    float magnitudeDb (float hz) const;

    Theme theme = Theme::defaultTheme();
    std::array<Band, numBands> bands {};
    float minFreq = 20.0f, maxFreq = 20000.0f, maxGain = 18.0f;
    int dragging = -1;
};
} // namespace surge
