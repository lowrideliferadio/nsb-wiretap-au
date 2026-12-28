#include "PluginEditor.h"
#include "BinaryData.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {
const juce::Colour kPanelRecess (0xff0c0f14);
const juce::Colour kSteelBorder (0xff3c4656);
const juce::Colour kSteelHi     (0xff5a667a);
const juce::Colour kAmber       (0xfff5a62e);
const juce::Colour kEmerald     (0xff00e599);
const juce::Colour kCyan        (0xff38bdf8);
const juce::Colour kCrimson     (0xffff3a3a);
const juce::Colour kTextBright  (0xffeef3fa);
const juce::Colour kTextDim     (0xff8a96a8);

juce::Font monoFont(float size, bool bold = true)
{
    return juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), size, bold ? juce::Font::bold : juce::Font::plain));
}
juce::Font labelFont(float size)
{
    return juce::Font(juce::FontOptions(size).withStyle("Bold"));
}
} // namespace

// ============================================================================
NSBHwLookAndFeel::NSBHwLookAndFeel()
{
    knobSteelStrip = juce::ImageCache::getFromMemory(BinaryData::knob_steel_strip_65_png, BinaryData::knob_steel_strip_65_pngSize);
    knobGoldStrip  = juce::ImageCache::getFromMemory(BinaryData::knob_gold_strip_65_png, BinaryData::knob_gold_strip_65_pngSize);
    setColour(juce::ComboBox::backgroundColourId, kPanelRecess);
    setColour(juce::ComboBox::outlineColourId, kSteelBorder);
    setColour(juce::ComboBox::textColourId, kTextBright);
    setColour(juce::ComboBox::arrowColourId, kAmber);
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff12161d));
    setColour(juce::PopupMenu::textColourId, kTextBright);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, kAmber);
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
}

void NSBHwLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float rotaryStartAngle,
                                        float rotaryEndAngle, juce::Slider& slider)
{
    const float cx = x + width * 0.5f;
    const float cy = y + height * 0.5f;
    const float wellR = std::min(width, height) * 0.43f;
    const bool isGold = slider.getProperties().getWithDefault("isGold", false);
    const juce::Colour accent(static_cast<juce::uint32>(
        static_cast<int>(slider.getProperties().getWithDefault("accentColour", static_cast<int>(0xfff5a62e)))));
    const bool bipolar = slider.getProperties().getWithDefault("bipolar", false);

    g.setColour(juce::Colour(0xff07090c));
    g.fillEllipse(cx - wellR - 1.0f, cy - wellR - 1.0f, wellR * 2.0f + 2.0f, wellR * 2.0f + 2.0f);
    g.setColour(juce::Colour(0xff2e3644).withAlpha(0.85f));
    g.drawEllipse(cx - wellR, cy - wellR, wellR * 2.0f, wellR * 2.0f, 1.0f);

    constexpr int numTicks = 25;
    for (int i = 0; i < numTicks; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
        const bool major = (i % 6 == 0);
        const float r0 = wellR + 2.0f;
        const float r1 = wellR + (major ? 8.0f : 5.5f);
        bool lit;
        if (bipolar) lit = (t >= std::min(sliderPos, 0.6f) - 0.001f) && (t <= std::max(sliderPos, 0.6f) + 0.001f);
        else lit = (t <= sliderPos + 0.001f) && (sliderPos > 0.001f);
        g.setColour(lit ? accent.withAlpha(major ? 0.96f : 0.76f) : kSteelHi.withAlpha(major ? 0.80f : 0.45f));
        g.drawLine(cx + std::cos(a) * r0, cy + std::sin(a) * r0, cx + std::cos(a) * r1, cy + std::sin(a) * r1, major ? 1.5f : 1.0f);
    }

    constexpr int numArcSegs = 28;
    const float arcR = wellR - 2.0f;
    for (int i = 0; i < numArcSegs; ++i) {
        const float t0 = static_cast<float>(i) / static_cast<float>(numArcSegs);
        const float t1 = (static_cast<float>(i) + 0.72f) / static_cast<float>(numArcSegs);
        const float a0 = rotaryStartAngle + t0 * (rotaryEndAngle - rotaryStartAngle);
        const float a1 = rotaryStartAngle + t1 * (rotaryEndAngle - rotaryStartAngle);
        const float mid = (static_cast<float>(i) + 0.5f) / static_cast<float>(numArcSegs);
        bool lit;
        if (bipolar) lit = mid >= std::min(sliderPos, 0.6f) && mid <= std::max(sliderPos, 0.6f) && std::abs(sliderPos - 0.6f) > 0.005f;
        else lit = (mid <= sliderPos) && (sliderPos > 0.001f);
        juce::Path seg;
        seg.addCentredArc(cx, cy, arcR, arcR, 0.0f, a0, a1, true);
        if (lit) {
            g.setColour(accent.withAlpha(0.28f));
            g.strokePath(seg, juce::PathStrokeType(5.5f));
            g.setColour(accent);
            g.strokePath(seg, juce::PathStrokeType(2.8f));
        } else {
            g.setColour(juce::Colour(0xff1c222c));
            g.strokePath(seg, juce::PathStrokeType(2.4f));
        }
    }

    const auto& strip = isGold ? knobGoldStrip : knobSteelStrip;
    if (strip.isValid()) {
        const int frameW = strip.getWidth();
        const int frameH = strip.getHeight() / kNumKnobFrames;
        const int frameIdx = juce::jlimit(0, kNumKnobFrames - 1, static_cast<int>(std::round(sliderPos * static_cast<float>(kNumKnobFrames - 1))));
        const float drawSize = wellR * 1.78f;
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(strip, static_cast<int>(std::round(cx - drawSize * 0.5f)), static_cast<int>(std::round(cy - drawSize * 0.5f)),
                    static_cast<int>(std::round(drawSize)), static_cast<int>(std::round(drawSize)),
                    0, frameIdx * frameH, frameW, frameH);
    }
}

void NSBHwLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button&, const juce::Colour&, bool highlighted, bool down)
{
    auto r = g.getClipBounds().toFloat();
    juce::ColourGradient grad(down ? juce::Colour(0xff080a0e) : (highlighted ? juce::Colour(0xff232a35) : juce::Colour(0xff1a1f28)),
                              r.getX(), r.getY(), juce::Colour(0xff0b0e13), r.getX(), r.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRect(r);
    g.setColour(kSteelBorder);
    g.drawRect(r, 1.0f);
    g.setColour(kSteelHi.withAlpha(0.5f));
    g.drawHorizontalLine(static_cast<int>(r.getY()) + 1, r.getX() + 1.0f, r.getRight() - 1.0f);
}

void NSBHwLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox&)
{
    juce::ColourGradient grad(juce::Colour(0xff05070a), 0.0f, 0.0f, juce::Colour(0xff10151c), 0.0f, static_cast<float>(height), false);
    g.setGradientFill(grad);
    g.fillRect(0, 0, width, height);
    g.setColour(juce::Colour(0xff2c3442));
    g.drawRect(0, 0, width, height, 1);
    g.setColour(juce::Colours::black.withAlpha(0.6f));
    g.drawHorizontalLine(1, 1.0f, static_cast<float>(width - 1));
    // smoked glass sheen
    g.setColour(juce::Colours::white.withAlpha(0.025f));
    g.fillRect(1, 1, width - 2, height / 2);
    juce::Path arrow;
    const float ax = width - 15.0f;
    const float ay = height * 0.5f - 2.0f;
    arrow.addTriangle(ax - 4.0f, ay, ax + 4.0f, ay, ax, ay + 5.5f);
    g.setColour(kAmber);
    g.fillPath(arrow);
}

void NSBHwLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    g.setColour(juce::Colour(0xff11151c));
    g.fillRect(0, 0, width, height);
    g.setColour(kSteelBorder);
    g.drawRect(0, 0, width, height, 1);
}

void NSBHwLookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                                         bool isSeparator, bool isActive, bool isHighlighted,
                                         bool isTicked, bool, const juce::String& text,
                                         const juce::String&, const juce::Drawable*, const juce::Colour*)
{
    if (isSeparator) {
        g.setColour(kSteelBorder);
        g.fillRect(area.reduced(4, area.getHeight() / 2));
        return;
    }
    if (isHighlighted && isActive) {
        g.setColour(kAmber);
        g.fillRect(area);
        g.setColour(juce::Colours::black);
    } else {
        g.setColour(isTicked ? kAmber : kTextBright);
    }
    g.setFont(labelFont(12.5f));
    g.drawText(text, area.reduced(10, 0), juce::Justification::centredLeft, true);
}

// ============================================================================
// AnalogVUMeter
// ============================================================================
AnalogVUMeter::AnalogVUMeter(Mode m) : mode(m)
{
    if (mode == Mode::GainReduction) {
        bezelImage = juce::ImageCache::getFromMemory(BinaryData::vu_bezel_gr_png, BinaryData::vu_bezel_gr_pngSize);
        currentNorm = targetNorm = 0.68f;
    } else {
        bezelImage = juce::ImageCache::getFromMemory(BinaryData::vu_bezel_out_png, BinaryData::vu_bezel_out_pngSize);
        currentNorm = targetNorm = 0.0f;
    }
    glassOverlay = juce::ImageCache::getFromMemory(BinaryData::vu_glass_overlay_png, BinaryData::vu_glass_overlay_pngSize);
}

void AnalogVUMeter::setValueDb(float db)
{
    if (mode == Mode::GainReduction) {
        const float gr = std::clamp(db, 0.0f, 16.0f);
        targetNorm = 0.68f - (gr / 16.0f) * 0.68f;
    } else {
        const float clamped = std::clamp(db, -20.0f, 3.0f);
        targetNorm = (clamped + 20.0f) / 23.0f;
    }
    const float coeff = (std::abs(targetNorm - currentNorm) > 0.02f) ? 0.22f : 0.12f;
    currentNorm += coeff * (targetNorm - currentNorm);
    repaint();
}

void AnalogVUMeter::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds();
    const float w = static_cast<float>(bounds.getWidth());
    const float h = static_cast<float>(bounds.getHeight());
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    if (bezelImage.isValid())
        g.drawImage(bezelImage, bounds.toFloat());
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(bounds.reduced(15, 14));
        g.excludeClipRegion({ bounds.getCentreX() - 24, bounds.getBottom() - 24, 48, 24 });
        const float px = w * 0.5f;
        const float py = h * 1.38f;
        const float deg = -38.0f + currentNorm * 76.0f;
        const float rad = juce::degreesToRadians(deg - 90.0f);
        const float bx = px + std::cos(rad) * (h * 0.44f);
        const float by = py + std::sin(rad) * (h * 0.44f);
        const float tx = px + std::cos(rad) * (h * 1.18f);
        const float ty = py + std::sin(rad) * (h * 1.18f);
        g.setColour(juce::Colour(0xff140c04).withAlpha(0.38f));
        g.drawLine(bx + 3.5f, by + 4.5f, tx + 3.5f, ty + 4.5f, 3.2f);
        g.setColour(juce::Colour(0xff180e0a));
        g.drawLine(bx, by, tx, ty, 2.2f);
        g.setColour(juce::Colour(0xffd42218));
        g.drawLine(bx + (tx - bx) * 0.55f, by + (ty - by) * 0.55f, tx, ty, 1.4f);
    }
    if (glassOverlay.isValid())
        g.drawImage(glassOverlay, bounds.toFloat());
}

// ============================================================================
// WiretapDisplay — smoked glass CRT/LCD telemetry bay
// ============================================================================
void WiretapDisplay::update(nsb::Telemetry& t, int m, float airAmt, float vocAmt, float mixAmt)
{
    for (int k = 0; k < nsb::kSpecBins; ++k) {
        const float v = t.spectrum[static_cast<size_t>(k)].load(std::memory_order_relaxed);
        auto& s = spec[static_cast<size_t>(k)];
        s = v > s ? v : s + (v - s) * 0.25f;
    }
    for (int b = 0; b < nsb::kNumBands; ++b) {
        const float v = t.bands[static_cast<size_t>(b)].load(std::memory_order_relaxed);
        auto& s = bands[static_cast<size_t>(b)];
        s = v > s ? s + (v - s) * 0.6f : s + (v - s) * 0.18f;
        auto& p = peaks[static_cast<size_t>(b)];
        p = std::max(s, p - 0.012f);
    }
    model = m;
    signal = t.signalStrength.load(std::memory_order_relaxed);
    gate = t.voiceGate.load(std::memory_order_relaxed);
    squelch = t.squelch.load(std::memory_order_relaxed);
    staticGate = t.staticGate.load(std::memory_order_relaxed);
    inDb = t.inputPeakDb.load(std::memory_order_relaxed);
    outDb = t.outputPeakDb.load(std::memory_order_relaxed);
    air = airAmt; voc = vocAmt; mix = mixAmt;
    scan += 0.012f; if (scan > 1.0f) scan -= 1.0f;
    repaint();
}

void WiretapDisplay::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float W = b.getWidth(), H = b.getHeight();

    // smoked glass base with deep green-black phosphor tint
    juce::ColourGradient bg(juce::Colour(0xff07100d), 0, 0, juce::Colour(0xff020504), 0, H, false);
    g.setGradientFill(bg);
    g.fillRect(b);

    // fine scanlines
    g.setColour(juce::Colour(0xff00e599).withAlpha(0.035f));
    for (float y = 0; y < H; y += 3.0f)
        g.drawHorizontalLine(static_cast<int>(y), 0.0f, W);

    // header strip
    g.setColour(juce::Colour(0xff0b1512));
    g.fillRect(0.0f, 0.0f, W, 20.0f);
    g.setColour(kEmerald.withAlpha(0.35f));
    g.drawHorizontalLine(20, 0.0f, W);
    g.setFont(monoFont(10.5f));
    g.setColour(kEmerald.withAlpha(0.9f));
    g.drawText("SPECTRUM + 16 VOCODER BANDS", 8, 0, 200, 20, juce::Justification::centredLeft);
    g.setColour(kAmber);
    g.drawText(juce::String("LINE: ") + nsb::modelSpec(model).name, static_cast<int>(W) - 170, 0, 162, 20, juce::Justification::centredRight);

    const float plotTop = 28.0f, plotBot = H - 58.0f;
    const float plotL = 30.0f, plotR = W - 10.0f;

    auto fx = [&](float f) {
        const float t = std::log(f / 80.0f) / std::log(10000.0f / 80.0f);
        return plotL + t * (plotR - plotL);
    };

    // grid
    g.setFont(monoFont(8.5f, false));
    for (float f : { 100.0f, 250.0f, 500.0f, 1000.0f, 2000.0f, 3400.0f, 5000.0f, 8000.0f }) {
        const float x = fx(f);
        g.setColour(juce::Colour(0xff1d3a30).withAlpha(0.8f));
        g.drawVerticalLine(static_cast<int>(x), plotTop, plotBot);
        g.setColour(kTextDim.withAlpha(0.8f));
        juce::String lab = f >= 1000.0f ? juce::String(f / 1000.0f, f == 3400.0f ? 1 : 0) + "k" : juce::String(static_cast<int>(f));
        g.drawText(lab, static_cast<int>(x) - 16, static_cast<int>(plotBot) + 1, 32, 11, juce::Justification::centred);
    }
    for (int i = 1; i < 4; ++i) {
        const float y = plotTop + (plotBot - plotTop) * static_cast<float>(i) / 4.0f;
        g.setColour(juce::Colour(0xff1d3a30).withAlpha(0.55f));
        g.drawHorizontalLine(static_cast<int>(y), plotL, plotR);
    }

    // telephone passband shading (300 Hz - 3.4 kHz classic)
    {
        const auto& ms = nsb::modelSpec(model);
        const float x0 = fx(ms.hp), x1 = fx(ms.lp);
        g.setColour(kAmber.withAlpha(0.07f));
        g.fillRect(x0, plotTop, x1 - x0, plotBot - plotTop);
        g.setColour(kAmber.withAlpha(0.45f));
        g.drawVerticalLine(static_cast<int>(x0), plotTop, plotBot);
        g.drawVerticalLine(static_cast<int>(x1), plotTop, plotBot);
    }

    // 16 vocoder band bars (square segments)
    {
        const float bw = (fx(nsb::WiretapDSP::bandFreq(1)) - fx(nsb::WiretapDSP::bandFreq(0))) * 0.62f;
        for (int i = 0; i < nsb::kNumBands; ++i) {
            const float x = fx(nsb::WiretapDSP::bandFreq(i));
            const float v = std::clamp(bands[static_cast<size_t>(i)], 0.0f, 1.0f);
            const float bh = v * (plotBot - plotTop) * 0.92f;
            const int segs = 14;
            const float segH = (plotBot - plotTop) * 0.92f / segs;
            for (int s = 0; s < segs; ++s) {
                const float sy1 = plotBot - s * segH;
                const bool lit = (static_cast<float>(s) + 0.5f) / segs <= v * 0.92f / 0.92f * 1.0f && bh > 0.5f;
                juce::Colour c = s > 11 ? kAmber : kEmerald;
                g.setColour(lit ? c.withAlpha(0.35f + 0.6f * voc) : juce::Colour(0xff0c1a15));
                g.fillRect(x - bw * 0.5f, sy1 - segH + 1.2f, bw, segH - 2.0f);
            }
            const float pk = std::clamp(peaks[static_cast<size_t>(i)], 0.0f, 1.0f);
            if (pk > 0.02f) {
                g.setColour(kAmber.withAlpha(0.85f));
                g.fillRect(x - bw * 0.5f, plotBot - pk * (plotBot - plotTop) * 0.92f - 1.5f, bw, 1.5f);
            }
        }
    }

    // spectrum trace
    {
        juce::Path p, fill;
        for (int k = 0; k < nsb::kSpecBins; ++k) {
            const float x = fx(nsb::WiretapDSP::specFreq(k));
            const float y = plotBot - std::clamp(spec[static_cast<size_t>(k)], 0.0f, 1.0f) * (plotBot - plotTop) * 0.95f;
            if (k == 0) { p.startNewSubPath(x, y); fill.startNewSubPath(x, plotBot); fill.lineTo(x, y); }
            else { p.lineTo(x, y); fill.lineTo(x, y); }
        }
        fill.lineTo(fx(nsb::WiretapDSP::specFreq(nsb::kSpecBins - 1)), plotBot);
        fill.closeSubPath();
        juce::ColourGradient fg(kCyan.withAlpha(0.22f), 0, plotTop, kCyan.withAlpha(0.0f), 0, plotBot, false);
        g.setGradientFill(fg);
        g.fillPath(fill);
        g.setColour(kCyan.withAlpha(0.25f));
        g.strokePath(p, juce::PathStrokeType(4.0f));
        g.setColour(juce::Colour(0xffb8ecff));
        g.strokePath(p, juce::PathStrokeType(1.4f));
    }

    // sweeping scan beam
    {
        const float sx = plotL + scan * (plotR - plotL);
        juce::ColourGradient sg(kEmerald.withAlpha(0.0f), sx - 30.0f, 0, kEmerald.withAlpha(0.10f), sx, 0, false);
        g.setGradientFill(sg);
        g.fillRect(sx - 30.0f, plotTop, 30.0f, plotBot - plotTop);
    }

    // footer telemetry
    const float fy = H - 40.0f;
    g.setColour(juce::Colour(0xff08110e));
    g.fillRect(0.0f, fy, W, 40.0f);
    g.setColour(kEmerald.withAlpha(0.3f));
    g.drawHorizontalLine(static_cast<int>(fy), 0.0f, W);

    g.setFont(monoFont(10.0f));
    auto cell = [&](float x, const juce::String& k, const juce::String& v, juce::Colour vc) {
        g.setColour(kTextDim);
        g.drawText(k, static_cast<int>(x), static_cast<int>(fy) + 4, 70, 14, juce::Justification::centredLeft);
        g.setColour(vc);
        g.drawText(v, static_cast<int>(x), static_cast<int>(fy) + 19, 80, 16, juce::Justification::centredLeft);
    };
    cell(8, "IN", juce::String(inDb, 1) + " dB", kTextBright);
    cell(78, "OUT", juce::String(outDb, 1) + " dB", kTextBright);
    cell(150, "AIR", juce::String(static_cast<int>(std::round(air * 100))) + "%", kCyan);
    cell(212, "VOC", juce::String(static_cast<int>(std::round(voc * 100))) + "%", kEmerald);
    cell(268, "MIX", juce::String(static_cast<int>(std::round(mix * 100))) + "%", kAmber);

    // signal strength bars (square)
    g.setColour(kTextDim);
    g.drawText("SIGNAL", static_cast<int>(W) - 140, static_cast<int>(fy) + 4, 60, 14, juce::Justification::centredLeft);
    for (int i = 0; i < 8; ++i) {
        const float bh = 5.0f + i * 2.6f;
        const float x = W - 86.0f + i * 9.5f;
        const bool lit = signal * 8.0f > static_cast<float>(i) + 0.3f;
        juce::Colour c = i >= 6 ? kAmber : kEmerald;
        if (lit) {
            g.setColour(c.withAlpha(0.3f));
            g.fillRect(x - 1.5f, fy + 36.0f - bh - 1.5f, 9.0f, bh + 3.0f);
        }
        g.setColour(lit ? c : juce::Colour(0xff14241e));
        g.fillRect(x, fy + 36.0f - bh, 6.0f, bh);
    }

    // glass reflection
    juce::Path glare;
    glare.startNewSubPath(0, 0);
    glare.lineTo(W * 0.55f, 0);
    glare.lineTo(W * 0.30f, H);
    glare.lineTo(0, H);
    glare.closeSubPath();
    g.setColour(juce::Colours::white.withAlpha(0.03f));
    g.fillPath(glare);
    g.setColour(juce::Colours::white.withAlpha(0.10f));
    g.drawRect(b, 1.0f);
}

// ============================================================================
SegmentedLEDMeter::SegmentedLEDMeter()
{
    housingImage = juce::ImageCache::getFromMemory(BinaryData::led_housing_png, BinaryData::led_housing_pngSize);
}

void SegmentedLEDMeter::setLevelDb(float db)
{
    const float clamped = std::clamp(db, -54.0f, 0.0f);
    if (clamped > levelDb) levelDb = clamped;
    else levelDb = std::max(clamped, levelDb - 0.9f);
    if (clamped >= peakHoldDb) { peakHoldDb = clamped; peakHoldFrames = 45; }
    else if (peakHoldFrames > 0) --peakHoldFrames;
    else peakHoldDb = std::max(-54.0f, peakHoldDb - 0.45f);
    repaint();
}

void SegmentedLEDMeter::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds();
    if (housingImage.isValid())
        g.drawImage(housingImage, b.toFloat());
    constexpr int numSegs = 32;
    const float x0 = 5.0f;
    const float segW = static_cast<float>(b.getWidth()) - 10.0f;
    const float yTop = 7.0f;
    const float yBot = static_cast<float>(b.getHeight()) - 7.0f;
    const float step = (yBot - yTop) / static_cast<float>(numSegs);
    const float segH = step - 2.4f;
    const float lvlNorm = std::clamp((levelDb + 54.0f) / 54.0f, 0.0f, 1.0f);
    const int pkSeg = static_cast<int>(std::round(std::clamp((peakHoldDb + 54.0f) / 54.0f, 0.0f, 1.0f) * (numSegs - 1)));
    for (int i = 0; i < numSegs; ++i) {
        const float frac = static_cast<float>(i) / static_cast<float>(numSegs - 1);
        const float sy1 = yBot - static_cast<float>(i) * step;
        const float sy0 = sy1 - segH;
        juce::Colour onCol, offCol;
        if (frac >= 0.90f)      { onCol = kCrimson; offCol = juce::Colour(0xff220c0e); }
        else if (frac >= 0.72f) { onCol = kAmber;   offCol = juce::Colour(0xff22180c); }
        else                    { onCol = kEmerald; offCol = juce::Colour(0xff0a1e18); }
        const bool isLit = (frac <= lvlNorm && levelDb > -53.5f) || (i == pkSeg && peakHoldDb > -53.5f);
        if (isLit) {
            g.setColour(onCol.withAlpha(0.28f));
            g.fillRect(x0 - 2.0f, sy0 - 1.5f, segW + 4.0f, segH + 3.0f);
            g.setColour(onCol);
            g.fillRect(x0, sy0, segW, segH);
            g.setColour(juce::Colour(0xfff5fffa).withAlpha(0.62f));
            g.fillRect(x0 + 3.0f, sy0 + 1.5f, segW - 6.0f, segH * 0.42f);
        } else {
            g.setColour(offCol);
            g.fillRect(x0, sy0, segW, segH);
            g.setColour(juce::Colours::white.withAlpha(0.06f));
            g.drawHorizontalLine(static_cast<int>(sy0), x0 + 1.0f, x0 + segW - 1.0f);
        }
    }
}

// ============================================================================
PhoneKeyButton::PhoneKeyButton(const juce::String& label, int idx) : juce::Button(label), index(idx)
{
    keyOn  = juce::ImageCache::getFromMemory(BinaryData::key_on_png, BinaryData::key_on_pngSize);
    keyOff = juce::ImageCache::getFromMemory(BinaryData::key_off_png, BinaryData::key_off_pngSize);
    setClickingTogglesState(false);
}

void PhoneKeyButton::paintButton(juce::Graphics& g, bool highlighted, bool down)
{
    const bool on = getToggleState();
    const auto& img = (on || down) ? keyOn : keyOff;
    auto r = getLocalBounds().toFloat();
    if (img.isValid()) {
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(img, r);
    }
    if (on) {
        g.setColour(kAmber.withAlpha(0.18f));
        g.drawRect(r.reduced(2.0f), 2.0f);
    }
    // engraved index + label
    auto textArea = r.reduced(r.getWidth() * 0.10f, 0.0f);
    textArea = textArea.withTrimmedTop(r.getHeight() * 0.40f).withTrimmedBottom(r.getHeight() * 0.08f);
    g.setFont(monoFont(9.0f));
    g.setColour(on ? juce::Colour(0xff2a1600).withAlpha(0.85f) : kAmber.withAlpha(0.75f));
    g.drawText("0" + juce::String(index + 1), textArea.removeFromTop(11.0f), juce::Justification::centred);
    g.setFont(labelFont(11.0f));
    if (on) g.setColour(juce::Colour(0xff1c0e00));
    else g.setColour(highlighted ? kTextBright : juce::Colour(0xffb9c2d0));
    g.drawFittedText(getButtonText(), textArea.toNearestInt(), juce::Justification::centred, 2);
}

HardwareToggleButton::HardwareToggleButton(const juce::String& name) : juce::Button(name)
{
    imgOn  = juce::ImageCache::getFromMemory(BinaryData::switch_on_png, BinaryData::switch_on_pngSize);
    imgOff = juce::ImageCache::getFromMemory(BinaryData::switch_off_png, BinaryData::switch_off_pngSize);
    setClickingTogglesState(true);
}

void HardwareToggleButton::paintButton(juce::Graphics& g, bool highlighted, bool)
{
    const bool on = getToggleState();
    const auto& img = on ? imgOn : imgOff;
    auto r = getLocalBounds().toFloat();
    if (img.isValid()) {
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(img, r);
    }
    g.setFont(labelFont(12.0f));
    g.setColour(on ? kCrimson : (highlighted ? kTextBright : kTextDim));
    g.drawText(getButtonText(), r.withTrimmedLeft(r.getWidth() * 0.22f), juce::Justification::centred);
}

// ============================================================================
// Editor layout (960 x 620 logical)
// ============================================================================
namespace {
struct KnobDef { const char* id; const char* title; bool gold; juce::uint32 accent; bool bipolar; };
const KnobDef kKnobDefs[7] = {
    { "air",     "AIR / BREATH",  false, 0xff38bdf8, false },
    { "vocoder", "VOCODER",       true,  0xff00e599, false },
    { "crunch",  "CRUNCH",        false, 0xfff5a62e, false },
    { "static",  "STATIC",        false, 0xfff5a62e, false },
    { "booth",   "BOOTH / SPACE", true,  0xfff5a62e, false },
    { "mix",     "MIX",           false, 0xff00e599, false },
    { "output",  "OUTPUT",        true,  0xfff5a62e, true  },
};
const char* kPhoneLabels[6] = { "90s\nLANDLINE", "2G CELL\nNEXTEL", "JAIL\nCOLLECT", "SPEAKER-\nPHONE", "WALKIE\nSCANNER", "VOICEMAIL\nTAPE" };
} // namespace

NSBWiretapAudioProcessorEditor::NSBWiretapAudioProcessorEditor(NSBWiretapAudioProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    setLookAndFeel(&hwLnf);
    chassisBg  = juce::ImageCache::getFromMemory(BinaryData::chassis_bg_png, BinaryData::chassis_bg_pngSize);
    nsbzLogo   = juce::ImageCache::getFromMemory(BinaryData::nsbz_logo_png, BinaryData::nsbz_logo_pngSize);
    jewelOff   = juce::ImageCache::getFromMemory(BinaryData::jewel_off_png, BinaryData::jewel_off_pngSize);
    jewelGreen = juce::ImageCache::getFromMemory(BinaryData::jewel_green_png, BinaryData::jewel_green_pngSize);
    jewelAmber = juce::ImageCache::getFromMemory(BinaryData::jewel_amber_png, BinaryData::jewel_amber_pngSize);
    jewelCyan  = juce::ImageCache::getFromMemory(BinaryData::jewel_cyan_png, BinaryData::jewel_cyan_pngSize);

    addAndMakeVisible(prevPresetBtn);
    addAndMakeVisible(nextPresetBtn);
    prevPresetBtn.onClick = [this] { stepPreset(-1); };
    nextPresetBtn.onClick = [this] { stepPreset(1); };

    const auto& names = NSBWiretapAudioProcessor::getPresetNames();
    for (int i = 0; i < names.size(); ++i)
        presetBox.addItem(names[i], i + 1);
    presetBox.setSelectedId(processorRef.getCurrentPresetIndex() + 1, juce::dontSendNotification);
    presetBox.setJustificationType(juce::Justification::centred);
    presetBox.onChange = [this] {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0 && idx != processorRef.getCurrentPresetIndex())
            processorRef.applyPreset(idx);
    };
    addAndMakeVisible(presetBox);

    addAndMakeVisible(bypassButton);
    bypassButton.setToggleState(processorRef.apvts.getRawParameterValue("bypass")->load() > 0.5f, juce::dontSendNotification);
    bypassButton.onClick = [this] {
        if (auto* prm = processorRef.apvts.getParameter("bypass"))
            prm->setValueNotifyingHost(bypassButton.getToggleState() ? 1.0f : 0.0f);
    };

    addAndMakeVisible(vuAgc);
    addAndMakeVisible(vuOut);
    addAndMakeVisible(display);
    addAndMakeVisible(ledIn);
    addAndMakeVisible(ledOut);

    if (auto* mp = processorRef.apvts.getParameter("phoneModel")) {
        modelAttachment = std::make_unique<juce::ParameterAttachment>(*mp, [this](float v) {
            const int m = static_cast<int>(std::lround(v));
            for (int i = 0; i < 6; ++i)
                phoneKeys[static_cast<size_t>(i)]->setToggleState(i == m, juce::dontSendNotification);
        });
    }
    for (int i = 0; i < 6; ++i) {
        auto key = std::make_unique<PhoneKeyButton>(kPhoneLabels[i], i);
        key->onClick = [this, i] {
            if (modelAttachment) modelAttachment->setValueAsCompleteGesture(static_cast<float>(i));
        };
        addAndMakeVisible(*key);
        phoneKeys[static_cast<size_t>(i)] = std::move(key);
    }
    if (modelAttachment) modelAttachment->sendInitialUpdate();

    for (int i = 0; i < 7; ++i) {
        auto& k = knobs[static_cast<size_t>(i)];
        k.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        k.slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        k.slider.getProperties().set("isGold", kKnobDefs[i].gold);
        k.slider.getProperties().set("accentColour", static_cast<int>(kKnobDefs[i].accent));
        k.slider.getProperties().set("bipolar", kKnobDefs[i].bipolar);
        k.slider.setDoubleClickReturnValue(true, processorRef.apvts.getParameter(kKnobDefs[i].id)->convertFrom0to1(
            processorRef.apvts.getParameter(kKnobDefs[i].id)->getDefaultValue()));
        addAndMakeVisible(k.slider);
        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processorRef.apvts, kKnobDefs[i].id, k.slider);

        k.titleLabel.setText(kKnobDefs[i].title, juce::dontSendNotification);
        k.titleLabel.setJustificationType(juce::Justification::centred);
        k.titleLabel.setFont(labelFont(12.0f));
        k.titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xffc9d2df));
        k.titleLabel.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(k.titleLabel);

        k.valueLabel.setJustificationType(juce::Justification::centred);
        k.valueLabel.setFont(monoFont(12.0f));
        k.valueLabel.setColour(juce::Label::textColourId, juce::Colour(kKnobDefs[i].accent));
        k.valueLabel.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(k.valueLabel);
    }

    setSize(960, 620);
    startTimerHz(60);
}

NSBWiretapAudioProcessorEditor::~NSBWiretapAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void NSBWiretapAudioProcessorEditor::stepPreset(int delta)
{
    const int n = processorRef.getNumPrograms();
    int idx = (processorRef.getCurrentPresetIndex() + delta + n) % n;
    processorRef.applyPreset(idx);
    presetBox.setSelectedId(idx + 1, juce::dontSendNotification);
}

void NSBWiretapAudioProcessorEditor::resized()
{
    prevPresetBtn.setBounds(452, 22, 28, 30);
    presetBox.setBounds(482, 22, 236, 30);
    nextPresetBtn.setBounds(720, 22, 28, 30);
    bypassButton.setBounds(812, 19, 110, 36);

    vuAgc.setBounds(38, 86, 280, 192);
    display.setBounds(328, 86, 304, 192);
    vuOut.setBounds(642, 86, 280, 192);

    const int kx0 = 46, kw = 140, gap = 4;
    for (int i = 0; i < 6; ++i) {
        const int x = kx0 + i * (kw + gap) + (i * 144) % 1;
        phoneKeys[static_cast<size_t>(i)]->setBounds(x, 294, kw, 58);
    }
    // distribute evenly across 46..914
    for (int i = 0; i < 6; ++i) {
        const float x0 = 46.0f + i * (868.0f / 6.0f);
        phoneKeys[static_cast<size_t>(i)]->setBounds(static_cast<int>(x0) + 3, 294, static_cast<int>(868.0f / 6.0f) - 6, 58);
    }

    for (int i = 0; i < 7; ++i) {
        auto& k = knobs[static_cast<size_t>(i)];
        const float cx = 38.0f + (800.0f / 7.0f) * (static_cast<float>(i) + 0.5f);
        k.titleLabel.setBounds(static_cast<int>(cx - 56), 380, 112, 18);
        k.slider.setBounds(static_cast<int>(cx - 52), 400, 104, 104);
        k.valueLabel.setBounds(static_cast<int>(cx - 40), 512, 80, 22);
    }

    ledIn.setBounds(826, 404, 30, 180);
    ledOut.setBounds(884, 404, 30, 180);
}

void NSBWiretapAudioProcessorEditor::drawJewel(juce::Graphics& g, int cx, int cy, float intensity, const juce::Image& lit, juce::Colour glow)
{
    const bool on = intensity > 0.05f;
    if (on) {
        juce::ColourGradient gg(glow.withAlpha(0.45f * std::min(1.0f, intensity)), static_cast<float>(cx), static_cast<float>(cy),
                                glow.withAlpha(0.0f), static_cast<float>(cx) + 16.0f, static_cast<float>(cy), true);
        g.setGradientFill(gg);
        g.fillRect(cx - 16, cy - 16, 32, 32);
    }
    const auto& img = on ? lit : jewelOff;
    if (img.isValid())
        g.drawImage(img, juce::Rectangle<float>(static_cast<float>(cx - 9), static_cast<float>(cy - 9), 18.0f, 18.0f));
}

void NSBWiretapAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    if (chassisBg.isValid())
        g.drawImage(chassisBg, getLocalBounds().toFloat());
    else
        g.fillAll(juce::Colour(0xff0d0f13));

    // logo + title
    if (nsbzLogo.isValid())
        g.drawImage(nsbzLogo, juce::Rectangle<float>(40.0f, 8.0f, 86.0f, 56.0f), juce::RectanglePlacement::centred);
    g.setFont(juce::Font(juce::FontOptions(27.0f).withStyle("Bold")));
    g.setColour(juce::Colours::black.withAlpha(0.7f));
    g.drawText("N.S.B WIRETAP", 135, 12, 250, 30, juce::Justification::centredLeft);
    g.setColour(kTextBright);
    g.drawText("N.S.B WIRETAP", 134, 11, 250, 30, juce::Justification::centredLeft);
    g.setFont(labelFont(10.5f));
    g.setColour(kAmber);
    g.drawText("AIRY TELEPHONE VOCODER  //  AU", 135, 41, 260, 16, juce::Justification::centredLeft);

    g.setFont(labelFont(9.5f));
    g.setColour(kTextDim);
    g.drawText("PRESET BANK  [" + juce::String(processorRef.getCurrentPresetIndex() + 1).paddedLeft('0', 2) + " / 10]",
               452, 6, 296, 14, juce::Justification::centred);

    // section captions
    auto caption = [&](int x, int y, const juce::String& t, juce::Colour c) {
        g.setColour(c);
        g.fillRect(x, y + 3, 4, 12);
        g.setFont(labelFont(10.5f));
        g.setColour(juce::Colour(0xffaab4c4));
        g.drawText(t, x + 10, y, 300, 18, juce::Justification::centredLeft);
    };
    juce::ignoreUnused(caption);

    // knob deck header + jewel status strip
    const int sy = 548;
    struct Jewel { const char* label; float v; const juce::Image* img; juce::Colour c; };
    const Jewel jewels[4] = {
        { "VOICE DETECT", uiGate,    &jewelGreen, kEmerald },
        { "LINE ACTIVE",  uiSignal,  &jewelAmber, kAmber },
        { "STATIC GATE",  uiStatic,  &jewelCyan,  kCyan },
        { "SQUELCH TAIL", uiSquelch, &jewelAmber, kAmber },
    };
    for (int i = 0; i < 4; ++i) {
        const int cx = 62 + i * 150;
        drawJewel(g, cx, sy + 14, jewels[i].v, *jewels[i].img, jewels[i].c);
        g.setFont(labelFont(10.5f));
        g.setColour(jewels[i].v > 0.05f ? kTextBright : kTextDim);
        g.drawText(jewels[i].label, cx + 14, sy + 4, 120, 20, juce::Justification::centredLeft);
    }
    g.setFont(monoFont(10.0f));
    g.setColour(kTextDim);
    g.drawText("0 LATENCY  //  48k TELECOM DSP", 640, sy + 4, 190, 20, juce::Justification::centredRight);

    // LED meter labels
    g.setFont(labelFont(10.0f));
    g.setColour(kTextDim);
    g.drawText("IN", 826, 384, 30, 16, juce::Justification::centred);
    g.drawText("OUT", 884, 384, 30, 16, juce::Justification::centred);
    g.setFont(labelFont(10.0f));
    g.setColour(juce::Colour(0xffaab4c4));
    g.drawText("LEVEL", 812, 370, 110, 14, juce::Justification::centred);

    // knob value readouts (smoked glass windows drawn behind labels)
    for (int i = 0; i < 7; ++i) {
        auto& k = knobs[static_cast<size_t>(i)];
        auto vb = k.valueLabel.getBounds().toFloat();
        juce::ColourGradient grad(juce::Colour(0xff040608), vb.getX(), vb.getY(), juce::Colour(0xff0e1319), vb.getX(), vb.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRect(vb);
        g.setColour(juce::Colour(0xff2c3442));
        g.drawRect(vb, 1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.04f));
        g.fillRect(vb.withHeight(vb.getHeight() * 0.45f).reduced(1.0f));
        const double v = k.slider.getValue();
        juce::String txt = (i == 6) ? ((v > 0 ? "+" : "") + juce::String(v, 1) + " dB")
                                    : (juce::String(static_cast<int>(std::round(v))) + "%");
        k.valueLabel.setText(txt, juce::dontSendNotification);
    }
}

void NSBWiretapAudioProcessorEditor::timerCallback()
{
    auto& t = processorRef.getTelemetry();
    auto pct = [&](const char* id) { return processorRef.apvts.getRawParameterValue(id)->load() * 0.01f; };
    const float airAmt = pct("air");
    static const bool demo = std::getenv("NSB_WIRETAP_DEMO") != nullptr;
    if (demo) {
        demoPhase += 0.045f;
        const float syll = 0.55f + 0.45f * std::sin(demoPhase * 1.7f) * std::sin(demoPhase * 0.6f + 1.0f);
        t.inputPeakDb.store(-9.0f + 5.0f * syll);
        t.outputPeakDb.store(-6.5f + 4.0f * syll);
        t.outputRmsDb.store(-15.5f + 3.0f * syll);
        t.signalStrength.store(std::clamp(0.62f + 0.3f * syll, 0.0f, 1.0f));
        t.voiceGate.store(0.9f);
        t.staticGate.store(0.8f);
        t.agcGrDb.store(-3.5f - 2.0f * syll);
        for (int k = 0; k < nsb::kSpecBins; ++k) {
            const float f = nsb::WiretapDSP::specFreq(k);
            float v = 0.95f * std::exp(-std::pow(std::log(f / 1100.0f) / 0.75f, 2.0f));
            v += 0.35f * std::exp(-std::pow(std::log(f / 2600.0f) / 0.25f, 2.0f));
            v += 0.30f * airAmt * std::exp(-std::pow(std::log(f / 4200.0f) / 0.35f, 2.0f));
            v *= 0.8f + 0.2f * std::sin(demoPhase * 2.0f + k * 0.7f);
            if (f < 250.0f) v *= 0.15f;
            t.spectrum[static_cast<size_t>(k)].store(std::clamp(v * syll + 0.08f, 0.0f, 1.0f));
        }
        for (int b = 0; b < nsb::kNumBands; ++b) {
            const float f = nsb::WiretapDSP::bandFreq(b);
            float v = 0.9f * std::exp(-std::pow(std::log(f / 1000.0f) / 0.8f, 2.0f)) + 0.4f * std::exp(-std::pow(std::log(f / 2500.0f) / 0.3f, 2.0f));
            v *= 0.75f + 0.25f * std::sin(demoPhase * 2.3f + b * 0.9f);
            t.bands[static_cast<size_t>(b)].store(std::clamp(v * syll, 0.0f, 1.0f));
        }
    }
    ledIn.setLevelDb(t.inputPeakDb.load(std::memory_order_relaxed));
    ledOut.setLevelDb(t.outputPeakDb.load(std::memory_order_relaxed));
    vuAgc.setValueDb(-t.agcGrDb.load(std::memory_order_relaxed));
    vuOut.setValueDb(t.outputRmsDb.load(std::memory_order_relaxed) + 12.0f);

    const int model = static_cast<int>(std::lround(processorRef.apvts.getRawParameterValue("phoneModel")->load()));
    display.update(t, model, airAmt, pct("vocoder"), pct("mix"));

    uiSignal = t.signalStrength.load(std::memory_order_relaxed);
    uiGate = t.voiceGate.load(std::memory_order_relaxed);
    uiSquelch = t.squelch.load(std::memory_order_relaxed);
    uiStatic = t.staticGate.load(std::memory_order_relaxed);

    const int preset = processorRef.getCurrentPresetIndex();
    if (presetBox.getSelectedId() != preset + 1)
        presetBox.setSelectedId(preset + 1, juce::dontSendNotification);
    const bool byp = processorRef.apvts.getRawParameterValue("bypass")->load() > 0.5f;
    if (bypassButton.getToggleState() != byp)
        bypassButton.setToggleState(byp, juce::dontSendNotification);

    repaint(38, 366, 884, 240);

    if (const char* snap = std::getenv("NSB_WIRETAP_SNAPSHOT")) {
        if (++snapshotTicks == 90) {
            juce::Image img(juce::Image::RGB, getWidth() * 2, getHeight() * 2, true);
            {
                juce::Graphics g(img);
                g.addTransform(juce::AffineTransform::scale(2.0f));
                paintEntireComponent(g, true);
            }
            juce::File f{juce::String(snap)};
            f.deleteFile();
            juce::FileOutputStream os(f);
            juce::PNGImageFormat png;
            png.writeImageToStream(img, os);
        }
    }
}
