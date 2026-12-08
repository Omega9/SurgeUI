#include <SurgeUI/ValueFormat.h>

namespace surge
{
ValueFormat ValueFormat::percent (double max) { ValueFormat f; f.kind = Kind::Percent; f.maxValue = max; f.suffix = " %"; return f; }
ValueFormat ValueFormat::decibels()           { ValueFormat f; f.kind = Kind::Decibels; f.decimals = 1; f.suffix = " dB"; f.minValue = -60; f.maxValue = 24; return f; }
ValueFormat ValueFormat::hertz()              { ValueFormat f; f.kind = Kind::Hertz; f.decimals = 2; f.suffix = " Hz"; f.minValue = 0.01; f.maxValue = 20000; return f; }
ValueFormat ValueFormat::seconds()            { ValueFormat f; f.kind = Kind::Seconds; f.decimals = 2; f.suffix = " s"; return f; }
ValueFormat ValueFormat::division()           { ValueFormat f; f.kind = Kind::Division; return f; }
ValueFormat ValueFormat::note()               { ValueFormat f; f.kind = Kind::Note; return f; }

juce::String ValueFormat::format (double v) const
{
    switch (kind)
    {
        case Kind::Percent:   return juce::String (juce::roundToInt (v)) + "%";
        case Kind::Decibels:  return (v > 0 ? "+" : "") + juce::String (v, decimals) + " dB";
        case Kind::Hertz:     return (v >= 1000.0 ? juce::String (v / 1000.0, 2) + " kHz"
                                                  : juce::String (v, v < 10 ? 2 : 1)) + " Hz";
        case Kind::Seconds:
        case Kind::Milliseconds:
            return (v < 1.0 ? juce::String (v * 1000.0, 0) + " ms" : juce::String (v, 2) + " s");
        case Kind::Division:
        {
            static const char* divs[] = { "8/1","4/1","2/1","1/1","1/2","1/4","1/8","1/16","1/32","1/64","1/128" };
            const int i = juce::jlimit (0, 10, juce::roundToInt (v));
            return divs[i];
        }
        case Kind::Ratio:     return juce::String (v, 2) + ":" + "1";
        case Kind::Note:
        {
            static const char* names[] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
            const int n = juce::jlimit (0, 127, juce::roundToInt (v));
            return juce::String (names[n % 12]) + juce::String (n / 12 - 1);
        }
        case Kind::Number:
        default: return juce::String (v, decimals);
    }
}

bool ValueFormat::parse (const juce::String& text, double& outValue) const
{
    auto t = text.trim().replaceCharacter (',', '.');
    if (kind == Kind::Decibels || kind == Kind::Hertz)
        t = t.replace ("dB", "").replace ("Hz", "").trim();
    const double v = t.retainCharacters ("+-0123456789.").getDoubleValue();
    if (v == 0.0 && t.indexOfAnyOf ("0123456789") < 0)
        return false;
    outValue = kind == Kind::Hertz ? v : v;
    return true;
}

int ValueFormat::maxChars() const
{
    switch (kind)
    {
        case Kind::Decibels: return 7;
        case Kind::Hertz:    return 9;
        case Kind::Division: return 5;
        case Kind::Note:     return 4;
        default:             return 6;
    }
}
} // namespace surge
