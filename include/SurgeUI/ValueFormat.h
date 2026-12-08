#pragma once

#include <juce_core/juce_core.h>

namespace surge
{
/** Value formatting: number -> UI text, with a stable table-width result. */
struct ValueFormat
{
    enum class Kind { Percent, Decibels, Hertz, Seconds, Milliseconds,
                      Division, Ratio, Note, Number };

    Kind kind = Kind::Number;
    int decimals = 1;
    juce::String suffix;      // " %", " dB", " Hz"
    double minValue = 0.0, maxValue = 1.0;

    static ValueFormat percent (double max = 100.0);
    static ValueFormat decibels();
    static ValueFormat hertz();
    static ValueFormat seconds();
    static ValueFormat division();
    static ValueFormat note();

    /** Displayed text for a parameter value. Always short, no trailing ".0". */
    juce::String format (double value) const;

    /** Parsed value from typed text; returns false when text is not a number. */
    bool parse (const juce::String& text, double& outValue) const;

    /** Rough width for LFO/oscilloscope readouts — keeps digits from jumping. */
    int maxChars() const;
};
} // namespace surge
