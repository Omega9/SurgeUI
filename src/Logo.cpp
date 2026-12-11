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
/** Вписывает картинку в область по аспекту, не искажая и не обрезая. */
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

    // Вектор: SVG разбирается в Drawable и масштабируется без потерь, поэтому
    // один файл годится и для 28 px в шапке, и для 60 px в About.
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

    // Растр с прозрачностью (PNG/WebP/JPEG): вписываем по аспекту.
    if (auto img = juce::ImageFileFormat::loadFrom (file); img.isValid())
        drawImageFitted (g, img, area);
}

void draw (juce::Graphics& g, juce::Rectangle<float> area, const Theme& t,
           const juce::Image& image)
{
    if (area.getWidth() < 2.0f || area.getHeight() < 2.0f) return;

    // 1. Картинка плагина (Autophony передаёт её из BinaryData).
    if (image.isValid())
    {
        drawImageFitted (g, image, area);
        return;
    }

    // 2. Картинка темы: `icons/logo.(png|webp|svg)`. SVG рисуется вектором.
    if (const auto file = t.imageFor ("logo"); file.existsAsFile())
    {
        drawFile (g, area, file);
        return;
    }

    // 3. Процедурный знак — квадрат по меньшей стороне.
    const auto r = fitted (area);

    // Процедурный знак: плитка с монограммой. Он же стоит в демо и в
    // плагине без графики — «семейное» чтение важнее картинки.
    const float radius = r.getWidth() * 0.24f;
    g.setColour (t.panelHi);
    g.fillRoundedRectangle (r, radius);
    g.setColour (t.stroke.interpolatedWith (t.metalHi, 0.55f));
    g.drawRoundedRectangle (r, radius, 1.0f);

    // Диагональ как «звуковая волна»: две дуги разной толщины.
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
