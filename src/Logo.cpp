#include "SurgeUI/Logo.h"

namespace surge
{
namespace Logo
{
juce::Rectangle<float> fitted (juce::Rectangle<float> box)
{
    const float side = juce::jmin (box.getWidth(), box.getHeight());
    return box.withSizeKeepingCentre (side, side);
}

bool hasImage (const Theme& t)
{
    return t.hasImage ("logo");
}

namespace
{
/** Fits a picture into an area by aspect, without stretching or cropping. */
void drawImageFitted (juce::Graphics& g, const juce::Image& img,
                      juce::Rectangle<float> area)
{
    if (! img.isValid() || area.getWidth() < 1.0f || area.getHeight() < 1.0f)
        return;

    const float aspect = (float) img.getWidth() / (float) juce::jmax (1, img.getHeight());
    float w = area.getHeight() * aspect;
    float h = area.getHeight();
    if (w > area.getWidth()) { w = area.getWidth(); h = w / juce::jmax (0.01f, aspect); }

    const juce::Rectangle<float> box (area.getCentreX() - w * 0.5f,
                                      area.getCentreY() - h * 0.5f, w, h);

    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (img, box, juce::RectanglePlacement::centred
                              | juce::RectanglePlacement::onlyReduceInSize, false);
}
} // namespace

void drawFile (juce::Graphics& g, juce::Rectangle<float> area, const juce::File& file)
{
    if (area.getWidth() < 2.0f || area.getHeight() < 2.0f || ! file.existsAsFile())
        return;

    // Vector: SVG is parsed into a Drawable and scales without loss, so one
    // file serves both 28 px in the header and 60 px in About.
    if (file.hasFileExtension ("svg"))
    {
        if (auto stream = std::unique_ptr<juce::FileInputStream> (file.createInputStream()))
            if (auto d = juce::Drawable::createFromImageDataStream (*stream))
            {
                d->drawWithin (g, area,
                               juce::RectanglePlacement::centred
                                   | juce::RectanglePlacement::onlyReduceInSize,
                               1.0f);
                return;
            }
    }

    // A raster with alpha (PNG/WebP/JPEG): fitted by aspect.
    if (auto img = juce::ImageFileFormat::loadFrom (file); img.isValid())
        drawImageFitted (g, img, area);
}

void draw (juce::Graphics& g, juce::Rectangle<float> area, const Theme& t,
           const juce::Image& image)
{
    if (area.getWidth() < 2.0f || area.getHeight() < 2.0f) return;

    // 1. The plugin's picture (Autophony passes it from BinaryData).
    if (image.isValid())
    {
        drawImageFitted (g, image, area);
        return;
    }

    // 2. The theme's picture: `icons/logo.(png|webp|svg)`. SVG is drawn as vector.
    if (const auto file = t.imageFor ("logo"); file.existsAsFile())
    {
        drawFile (g, area, file);
        return;
    }

    // 3. The procedural mark — a square by the smaller side.
    const auto r = fitted (area);

    // The procedural mark: a tile with a monogram. It is used in the demo and in
    // a plugin without artwork — the family reading matters more than a picture.
    const float radius = r.getWidth() * 0.24f;
    g.setColour (t.panelHi);
    g.fillRoundedRectangle (r, radius);
    g.setColour (t.stroke.interpolatedWith (t.metalHi, 0.55f));
    g.drawRoundedRectangle (r, radius, 1.0f);

    // A diagonal as a "sound wave": two arcs of different thickness.
    g.setColour (t.trem);
    const float cx = r.getCentreX(), cy = r.getCentreY();
    for (int i = 0; i < 2; ++i)
    {
        const float rr = r.getWidth() * (0.20f + 0.10f * (float) i);
        juce::Path arc;
        arc.addCentredArc (cx, cy, rr, rr, 0.0f,
                           -juce::MathConstants<float>::halfPi * 0.7f,
                           juce::MathConstants<float>::halfPi * 0.7f, true);
        g.strokePath (arc, juce::PathStrokeType (juce::jmax (1.2f, r.getWidth() * 0.055f),
                                                 juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    }
}
} // namespace Logo
} // namespace surge
