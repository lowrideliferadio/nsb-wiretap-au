#include "PluginEditor.h"
#include "BinaryData.h"
#include <algorithm>
#include <cmath>

namespace {
const juce::Colour kBgOuter     (0xff0a0c10);
const juce::Colour kPanelRecess (0xff0c0f14);
const juce::Colour kSteelBorder (0xff3c4656);
const juce::Colour kSteelHi     (0xff5a667a);
const juce::Colour kAmber       (0xfff5a62e);
const juce::Colour kEmerald     (0xff00e599);
const juce::Colour kCyan        (0xff38bdf8);
const juce::Colour kCrimson     (0xffff3a3a);
const juce::Colour kTextBright  (0xffeef3fa);
const juce::Colour kTextDim     (0xff8a96a8);
} // namespace

// ============================================================================
// NSBHwLookAndFeel (65-Frame 3D Blender Knobs + FL Studio Multi-Layer Shading)
// ============================================================================
NSBHwLookAndFeel::NSBHwLookAndFeel()
{
    knobSteelStrip = juce::ImageCache::getFromMemory(BinaryData::knob_steel_strip_65_png,
                                                     BinaryData::knob_steel_strip_65_pngSize);
    knobGoldStrip  = juce::ImageCache::getFromMemory(BinaryData::knob_gold_strip_65_png,
                                                     BinaryData::knob_gold_strip_65_pngSize);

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
        static_cast<int>(slider.getProperties().getWithDefault("accentColour",
            static_cast<int>(0xfff5a62e)))));

    // 1. Multi-layered recessed ambient occlusion knob well
    g.setColour(juce::Colour(0xff0a0c10));
    g.fillEllipse(cx - wellR, cy - wellR, wellR * 2.0f, wellR * 2.0f);
    g.setColour(juce::Colour(0xff2e3644).withAlpha(0.85f));
    g.drawEllipse(cx - wellR, cy - wellR, wellR * 2.0f, wellR * 2.0f, 1.0f);

    // 2. 25 precision engraved radial tick marks around knob perimeter
    constexpr int numTicks = 25;
    for (int i = 0; i < numTicks; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
        const bool major = (i % 6 == 0);
        const float r0 = wellR + 2.0f;
        const float r1 = wellR + (major ? 8.0f : 5.5f);
        const bool lit = (t <= sliderPos + 0.001f) && (sliderPos > 0.001f);
        g.setColour(lit ? accent.withAlpha(major ? 0.96f : 0.76f)
                        : kSteelHi.withAlpha(major ? 0.80f : 0.45f));
        g.drawLine(cx + std::cos(a) * r0, cy + std::sin(a) * r0,
                   cx + std::cos(a) * r1, cy + std::sin(a) * r1,
                   major ? 1.5f : 1.0f);
    }

    // 3. FL Studio-style 28-segment luminous LED value arc ring
    constexpr int numArcSegs = 28;
    const float arcR = wellR - 2.0f;
    for (int i = 0; i < numArcSegs; ++i) {
        const float t0 = static_cast<float>(i) / static_cast<float>(numArcSegs);
        const float t1 = (static_cast<float>(i) + 0.72f) / static_cast<float>(numArcSegs);
        const float a0 = rotaryStartAngle + t0 * (rotaryEndAngle - rotaryStartAngle);
        const float a1 = rotaryStartAngle + t1 * (rotaryEndAngle - rotaryStartAngle);
        const bool lit = ((static_cast<float>(i) + 0.5f) / static_cast<float>(numArcSegs) <= sliderPos) && (sliderPos > 0.001f);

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

    // 4. Draw genuine Blender Cycles 65-frame 3D fluted machined knob sprite
    const auto& strip = isGold ? knobGoldStrip : knobSteelStrip;
    if (strip.isValid()) {
        const int frameW = strip.getWidth();
        const int frameH = strip.getHeight() / kNumKnobFrames;
        const int frameIdx = juce::jlimit(0, kNumKnobFrames - 1,
                                          static_cast<int>(std::round(sliderPos * static_cast<float>(kNumKnobFrames - 1))));
        const float drawSize = wellR * 1.78f;
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(strip,
                    static_cast<int>(std::round(cx - drawSize * 0.5f)),
                    static_cast<int>(std::round(cy - drawSize * 0.5f)),
                    static_cast<int>(std::round(drawSize)),
                    static_cast<int>(std::round(drawSize)),
                    0, frameIdx * frameH, frameW, frameH);
    }
}

void NSBHwLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button&,
                                            const juce::Colour&, bool highlighted, bool down)
{
    // Sharp 0px square hardware step button (< / >)
    auto r = g.getClipBounds().toFloat();
    g.setColour(down ? juce::Colour(0xff080a0e) : (highlighted ? juce::Colour(0xff1a202a) : kPanelRecess));
    g.fillRect(r);
    g.setColour(kSteelBorder);
    g.drawRect(r, 1.0f);
    g.setColour(kSteelHi.withAlpha(0.45f));
    g.drawHorizontalLine(static_cast<int>(r.getY()) + 1, r.getX() + 1.0f, r.getRight() - 1.0f);
}

void NSBHwLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                    int, int, int, int, juce::ComboBox&)
{
    g.setColour(kPanelRecess);
    g.fillRect(0, 0, width, height);
    g.setColour(kSteelBorder);
    g.drawRect(0, 0, width, height, 1);
    g.setColour(kSteelHi.withAlpha(0.45f));
    g.drawHorizontalLine(1, 1.0f, static_cast<float>(width - 1));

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
    g.setFont(juce::Font(juce::FontOptions(12.5f).withStyle("Bold")));
    g.drawText(text, area.reduced(10, 0), juce::Justification::centredLeft, true);
}

// ============================================================================
// AnalogVUMeter (3D Backlit Housing + Shadowed Live Needle + Glass Overlay)
// ============================================================================
AnalogVUMeter::AnalogVUMeter(Mode m) : mode(m)
{
    if (mode == Mode::GainReduction) {
        bezelImage = juce::ImageCache::getFromMemory(BinaryData::vu_bezel_gr_png, BinaryData::vu_bezel_gr_pngSize);
        currentNorm = targetNorm = 0.68f; // 0 dB GR rest position
    } else {
        bezelImage = juce::ImageCache::getFromMemory(BinaryData::vu_bezel_out_png, BinaryData::vu_bezel_out_pngSize);
        currentNorm = targetNorm = 0.0f;
    }
    glassOverlay = juce::ImageCache::getFromMemory(BinaryData::vu_glass_overlay_png, BinaryData::vu_glass_overlay_pngSize);
}

void AnalogVUMeter::setValueDb(float db)
{
    if (mode == Mode::GainReduction) {
        // Positive grDb deflects needle leftward from 0 dB (norm 0.68) down to -16 dB (norm 0.0)
        const float gr = std::clamp(db, 0.0f, 16.0f);
        targetNorm = 0.68f - (gr / 16.0f) * 0.68f;
    } else {
        // Output VU range: -20 .. +3 VU
        const float clamped = std::clamp(db, -20.0f, 3.0f);
        targetNorm = (clamped + 20.0f) / 23.0f;
    }

    // Authentic mechanical VU ballistics at 60 Hz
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

    // 1. Draw 3D Blender-rendered recessed bezel + warm twin-tungsten backlit meter card
    if (bezelImage.isValid())
        g.drawImage(bezelImage, bounds.toFloat());

    // 2. Clip needle cleanly inside inner glass window and above 3D bottom pivot hood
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

        // Realistic soft offset drop shadow cast onto the paper card
        g.setColour(juce::Colour(0xff140c04).withAlpha(0.38f));
        g.drawLine(bx + 3.5f, by + 4.5f, tx + 3.5f, ty + 4.5f, 3.2f);

        // Tapered dark studio needle with crimson tip
        g.setColour(juce::Colour(0xff180e0a));
        g.drawLine(bx, by, tx, ty, 2.2f);
        g.setColour(juce::Colour(0xffd42218));
        g.drawLine(bx + (tx - bx) * 0.55f, by + (ty - by) * 0.55f, tx, ty, 1.4f);
    }

    // 3. Draw curved glossy glass reflection overlay ON TOP of the live needle
    if (glassOverlay.isValid())
        g.drawImage(glassOverlay, bounds.toFloat());
}

// ============================================================================
// VocalAnalyzerDisplay (FL Studio Parametric EQ 2 / Maximus Live Measurement)
// ============================================================================
VocalAnalyzerDisplay::VocalAnalyzerDisplay() {}

void VocalAnalyzerDisplay::updateState(float clean01, float deEss01, bool autoMode,
                                       float inDb, float outDb, float grDb,
                                       float deMudDb, float deEssGrDb, float noiseFloorDb,
                                       float autoLocked,
                                       float aiPeakGr, float aiHarshCut, float aiHarshFreq,
                                       float aiNasalCut, float aiAirBoost, float aiHpf, int aiAgentState)
{
    cleanNorm     = clean01;
    deEssNorm     = deEss01;
    autoOn        = autoMode;
    inLevelDb     = inDb;
    outLevelDb    = outDb;
    compGrDb      = grDb;
    mudCutDb      = deMudDb;
    sibilanceGrDb = deEssGrDb;
    floorDb       = noiseFloorDb;
    autoLock      = autoLocked;
    aiPeakGrDb    = aiPeakGr;
    aiHarshCutDb  = aiHarshCut;
    aiHarshFreqHz = aiHarshFreq;
    aiNasalCutDb  = aiNasalCut;
    aiAirBoostDb  = aiAirBoost;
    aiHpfHz       = aiHpf;
    aiState       = aiAgentState;
    animPhase += 0.08f;
    repaint();
}

void VocalAnalyzerDisplay::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds();
    const int x0 = 2, y0 = 2, x1 = b.getWidth() - 2, y1 = b.getHeight() - 2;

    // Deep obsidian smoked-glass interior
    g.setColour(juce::Colour(0xff070a0e));
    g.fillRect(x0, y0, x1 - x0, y1 - y0);

    // Top telemetry header bar
    const int hdrH = 22;
    g.setColour(juce::Colour(0xff0c1017));
    g.fillRect(x0, y0, x1 - x0, hdrH);
    g.setColour(juce::Colour(0xff222a38));
    g.drawHorizontalLine(y0 + hdrH, static_cast<float>(x0), static_cast<float>(x1));

    g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
    g.setColour(juce::Colour(0xff56c6ee));
    g.drawText("VOCAL AI ANALYZER", x0 + 8, y0, 130, hdrH,
               juce::Justification::centredLeft, false);

    // Crisp top-right AI AGENT live diagnostic line
    juce::String stateStr = "MANUAL";
    if (autoOn) {
        if (aiState >= 3 || autoLock > 0.5f) stateStr = "LOCKED";
        else if (aiState == 2)               stateStr = "ACTIVE";
        else                                 stateStr = "SCANNING";
    }
    juce::String harshK = juce::String(aiHarshFreqHz / 1000.0f, 1) + "kHz";
    juce::String aiTelem;
    if (autoOn) {
        aiTelem = "AI AGENT: " + stateStr
                + "  |  PEAKS -" + juce::String(aiPeakGrDb, 1) + "dB"
                + "  |  HARSH " + harshK + " -" + juce::String(aiHarshCutDb, 1) + "dB"
                + "  |  MUD -" + juce::String(mudCutDb, 1) + "dB"
                + "  |  SIB -" + juce::String(sibilanceGrDb, 1) + "dB";
    } else {
        aiTelem = "AI AGENT: MANUAL  |  IN " + juce::String(inLevelDb, 1) + "dB"
                + "  |  GR -" + juce::String(compGrDb, 1) + "dB"
                + "  |  OUT " + juce::String(outLevelDb, 1) + "dB"
                + "  |  FLOOR " + juce::String(static_cast<int>(std::round(floorDb))) + "dB";
    }
    g.setColour(autoOn ? kAmber : juce::Colour(0xff8fa0b8));
    g.drawText(aiTelem, x0 + 132, y0, x1 - x0 - 140, hdrH, juce::Justification::centredRight, false);

    // Plot area
    const float gx0 = 28.0f;
    const float gy0 = static_cast<float>(y0 + hdrH + 5);
    const float gx1 = static_cast<float>(x1 - 12);
    const float gy1 = static_cast<float>(y1 - 16);
    const float gw  = gx1 - gx0;
    const float gh  = gy1 - gy0;

    auto freqToX = [&](float f) {
        const float t = (std::log10(f) - std::log10(30.0f)) / (std::log10(20000.0f) - std::log10(30.0f));
        return gx0 + t * gw;
    };
    auto dbToY = [&](float db) {
        const float t = std::clamp((12.0f - db) / 36.0f, 0.0f, 1.0f);
        return gy0 + t * gh;
    };

    // Precision Hz & dB gridlines
    g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
    struct FreqMark { float hz; const char* lbl; };
    const FreqMark fMarks[] = { {80.f, "80Hz"}, {250.f, "250Hz"}, {1000.f, "1k"}, {3200.f, "3.2k"}, {7000.f, "7k"}, {12000.f, "12k"} };
    for (const auto& m : fMarks) {
        const float fx = freqToX(m.hz);
        g.setColour(juce::Colour(0xff1a222e));
        g.drawVerticalLine(static_cast<int>(fx), gy0, gy1);
        g.setColour(juce::Colour(0xff707e92));
        g.drawText(m.lbl, static_cast<int>(fx - 18), static_cast<int>(gy1 + 2), 36, 12,
                   juce::Justification::centred, false);
    }

    const float dbVals[] = { 12.f, 0.f, -12.f, -24.f };
    const char* dbStrs[] = { "+12", "0", "-12", "-24" };
    for (int i = 0; i < 4; ++i) {
        const float fy = dbToY(dbVals[i]);
        g.setColour(dbVals[i] == 0.0f ? juce::Colour(0xff364254) : juce::Colour(0xff181f2a));
        g.drawHorizontalLine(static_cast<int>(fy), gx0, gx1);
        g.setColour(juce::Colour(0xff707e92));
        g.drawText(dbStrs[i], 2, static_cast<int>(fy - 6), 22, 12, juce::Justification::centredRight, false);
    }

    // Live vocal cleanup EQ transfer curve (with AI HPF, Nasal, Harshness & Air)
    const float mudDepth = std::max(cleanNorm * 5.0f, mudCutDb);
    const float presLift = cleanNorm * 3.8f * (autoOn ? std::clamp(1.0f - aiHarshCutDb * 0.14f, 0.25f, 1.0f) : 1.0f);
    const float airLift  = cleanNorm * 2.6f + (autoOn ? aiAirBoostDb : 0.0f);
    const float deEssDip = std::max(deEssNorm * 4.5f, sibilanceGrDb);
    const float harshDip = autoOn ? aiHarshCutDb : 0.0f;
    const float nasalDip = autoOn ? aiNasalCutDb : 0.0f;
    const float hpfCut   = autoOn ? aiHpfHz : 85.0f;
    const float sigAct   = std::clamp((outLevelDb + 54.0f) / 48.0f, 0.08f, 1.0f);

    auto evalEqDb = [&](float freq) {
        const float hpf   = -24.0f / (1.0f + std::pow(freq / hpfCut, 3.6f));
        const float demud = -mudDepth * std::exp(-std::pow(std::log2(freq / 260.0f) / 0.55f, 2.0f));
        const float nasal = -nasalDip * std::exp(-std::pow(std::log2(freq / 1300.0f) / 0.30f, 2.0f));
        const float harsh = -harshDip * std::exp(-std::pow(std::log2(freq / aiHarshFreqHz) / 0.26f, 2.0f));
        const float pres  =  presLift * std::exp(-std::pow(std::log2(freq / 3200.0f) / 0.72f, 2.0f));
        const float deess = -deEssDip * std::exp(-std::pow(std::log2(freq / 6800.0f) / 0.28f, 2.0f));
        const float air   =  airLift  / (1.0f + std::pow(9500.0f / freq, 2.6f));
        return std::clamp(hpf + demud + nasal + harsh + pres + deess + air, -23.5f, 11.5f);
    };

    juce::Path eqPath, eqFill, preSpec, postSpec;
    const float yZero = dbToY(0.0f);
    eqFill.startNewSubPath(gx0, yZero);
    preSpec.startNewSubPath(gx0, gy1);
    postSpec.startNewSubPath(gx0, gy1);

    constexpr int nPts = 148;
    for (int i = 0; i < nPts; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(nPts - 1);
        const float freq = 30.0f * std::pow(20000.0f / 30.0f, t);
        const float x = gx0 + t * gw;
        const float eqDb = evalEqDb(freq);
        const float ey   = dbToY(eqDb);

        if (i == 0) eqPath.startNewSubPath(x, ey);
        else        eqPath.lineTo(x, ey);
        eqFill.lineTo(x, ey);

        const float env = -22.0f + sigAct * (
            14.0f * std::exp(-std::pow(std::log2(freq / 190.0f) / 0.65f, 2.0f))
          + 10.5f * std::exp(-std::pow(std::log2(freq / 520.0f) / 0.70f, 2.0f))
          +  9.0f * std::exp(-std::pow(std::log2(freq / 1850.0f) / 0.80f, 2.0f))
          +  7.0f * std::exp(-std::pow(std::log2(freq / 5800.0f) / 0.65f, 2.0f))
          +  1.2f * std::sin(t * 36.0f + animPhase));
        const float preDb  = std::clamp(env + sigAct * 4.0f * std::exp(-std::pow(std::log2(freq / 240.0f) / 0.55f, 2.0f)), -23.5f, 9.0f);
        const float postDb = std::clamp(env + eqDb * 0.40f, -23.5f, 9.0f);

        preSpec.lineTo(x, dbToY(preDb));
        postSpec.lineTo(x, dbToY(postDb));
    }

    eqFill.lineTo(gx1, yZero);
    eqFill.closeSubPath();
    preSpec.lineTo(gx1, gy1);
    preSpec.closeSubPath();
    postSpec.lineTo(gx1, gy1);
    postSpec.closeSubPath();

    // Draw pre-clean ghost spectrum + post-clean live spectrum
    g.setColour(juce::Colour(0xff4480c6).withAlpha(0.18f));
    g.fillPath(preSpec);
    g.setColour(kEmerald.withAlpha(0.22f));
    g.fillPath(postSpec);
    g.setColour(kEmerald.withAlpha(0.55f));
    g.strokePath(postSpec, juce::PathStrokeType(1.0f));

    // Draw multi-layer glowing vocal EQ transfer curve
    g.setColour(kAmber.withAlpha(0.14f));
    g.fillPath(eqFill);
    g.setColour(kAmber.withAlpha(0.32f));
    g.strokePath(eqPath, juce::PathStrokeType(5.5f));
    g.setColour(juce::Colour(0xffffce62));
    g.strokePath(eqPath, juce::PathStrokeType(2.0f));

    // Dynamic HARSH red/magenta glow node + square callout tag on curve
    if (autoOn) {
        const float hx = freqToX(aiHarshFreqHz);
        const float hy = dbToY(evalEqDb(aiHarshFreqHz));
        const juce::Colour kHarshCol(0xffff2e63);
        const float glowA = (harshDip > 0.25f) ? 0.55f : 0.22f;

        g.setColour(kHarshCol.withAlpha(glowA * 0.45f));
        g.fillEllipse(hx - 11.0f, hy - 11.0f, 22.0f, 22.0f);
        g.setColour(kHarshCol.withAlpha(glowA));
        g.fillEllipse(hx - 6.0f, hy - 6.0f, 12.0f, 12.0f);
        g.setColour(juce::Colour(0xffff8ca8));
        g.fillEllipse(hx - 3.0f, hy - 3.0f, 6.0f, 6.0f);

        // Crisp 0px square callout badge for HARSH node
        const int bx = static_cast<int>(hx - 106.0f);
        const int by = static_cast<int>(std::clamp(hy - 18.0f, gy0 + 2.0f, gy1 - 18.0f));
        g.setColour(juce::Colour(0xd9180a12));
        g.fillRect(bx, by, 96, 15);
        g.setColour(kHarshCol.withAlpha(0.85f));
        g.drawRect(bx, by, 96, 15, 1);
        g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
        g.setColour(juce::Colour(0xffff7597));
        g.drawText("HARSH " + juce::String(aiHarshFreqHz / 1000.0f, 1) + "k -" + juce::String(harshDip, 1) + "dB",
                   bx + 3, by, 90, 15, juce::Justification::centred, false);

        // Crisp 0px square AI PEAK CATCHER & diagnostic summary badge in top-right of plot
        juce::String diagSummary = "AI VOCAL LOCK";
        if (harshDip > 1.0f && aiPeakGrDb > 1.0f)
            diagSummary = "TAMING " + juce::String(aiHarshFreqHz / 1000.0f, 1) + "kHz HARSH + PEAKS";
        else if (harshDip > 1.0f)
            diagSummary = "TAMING " + juce::String(aiHarshFreqHz / 1000.0f, 1) + "kHz HARSHNESS";
        else if (aiPeakGrDb > 1.0f)
            diagSummary = "CATCHING TRANSIENT PEAKS";
        else if (mudCutDb > 2.5f)
            diagSummary = "CLEANING LOW-MID MUD";

        const int pw = 182;
        const int px = static_cast<int>(gx1) - pw - 2;
        const int py = static_cast<int>(gy0) + 2;
        g.setColour(juce::Colour(0xcc0b111a));
        g.fillRect(px, py, pw, 16);
        g.setColour(juce::Colour(0xff2e4058));
        g.drawRect(px, py, pw, 16, 1);
        g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
        g.setColour(juce::Colour(0xff56c6ee));
        g.drawText(diagSummary, px + 4, py, pw - 8, 16, juce::Justification::centredRight, false);
    }

    // Subtle glass reflection glare
    juce::Path glare;
    glare.startNewSubPath(static_cast<float>(x0), static_cast<float>(y0 + hdrH));
    glare.lineTo(static_cast<float>(x0 + 240), static_cast<float>(y0 + hdrH));
    glare.lineTo(static_cast<float>(x0 + 160), static_cast<float>(y1));
    glare.lineTo(static_cast<float>(x0), static_cast<float>(y1));
    glare.closeSubPath();
    g.setColour(juce::Colours::white.withAlpha(0.035f));
    g.fillPath(glare);
}

// ============================================================================
// SegmentedLEDMeter (32 Beveled Smoked-Glass LED Segments + Radial Bloom)
// ============================================================================
SegmentedLEDMeter::SegmentedLEDMeter()
{
    housingImage = juce::ImageCache::getFromMemory(BinaryData::led_housing_png, BinaryData::led_housing_pngSize);
}

void SegmentedLEDMeter::setLevelDb(float db)
{
    const float clamped = std::clamp(db, -54.0f, 0.0f);
    if (clamped > levelDb)
        levelDb = clamped;
    else
        levelDb = std::max(clamped, levelDb - 0.9f);

    if (clamped >= peakHoldDb) {
        peakHoldDb = clamped;
        peakHoldFrames = 45;
    } else if (peakHoldFrames > 0) {
        --peakHoldFrames;
    } else {
        peakHoldDb = std::max(-54.0f, peakHoldDb - 0.45f);
    }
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
        if (frac >= 0.90f) {
            onCol  = kCrimson;
            offCol = juce::Colour(0xff220c0e);
        } else if (frac >= 0.72f) {
            onCol  = kAmber;
            offCol = juce::Colour(0xff22180c);
        } else {
            onCol  = kEmerald;
            offCol = juce::Colour(0xff0a1e18);
        }

        const bool isLit = (frac <= lvlNorm && levelDb > -53.5f) || (i == pkSeg && peakHoldDb > -53.5f);
        if (isLit) {
            g.setColour(onCol.withAlpha(0.28f));
            g.fillRect(x0 - 2.0f, sy0 - 1.5f, segW + 4.0f, segH + 3.0f);
            g.setColour(onCol);
            g.fillRect(x0, sy0, segW, segH);
            // Hot bright LED diode center core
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
// HardwareToggleButton (3D Beveled Illuminated Square Switch PNGs)
// ============================================================================
HardwareToggleButton::HardwareToggleButton(const juce::String& name,
                                           const void* onPngData, int onPngSize,
                                           const void* offPngData, int offPngSize)
    : juce::ToggleButton(name)
{
    imgOn  = juce::ImageCache::getFromMemory(onPngData, onPngSize);
    imgOff = juce::ImageCache::getFromMemory(offPngData, offPngSize);
}

void HardwareToggleButton::paintButton(juce::Graphics& g, bool highlighted, bool)
{
    const auto& img = getToggleState() ? imgOn : imgOff;
    if (img.isValid()) {
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(img, getLocalBounds().toFloat());
    }
    if (highlighted) {
        g.setColour(juce::Colours::white.withAlpha(0.06f));
        g.fillRect(getLocalBounds());
    }
}

// ============================================================================
// NSBVocalsAudioProcessorEditor (960 x 620 Boutique Rack UI)
// ============================================================================
NSBVocalsAudioProcessorEditor::NSBVocalsAudioProcessorEditor(NSBVocalsAudioProcessor& p)
    : AudioProcessorEditor(&p),
      processorRef(p),
      autoButton("AUTO MODE", BinaryData::btn_auto_on_png, BinaryData::btn_auto_on_pngSize,
                 BinaryData::btn_auto_off_png, BinaryData::btn_auto_off_pngSize),
      bypassButton("BYPASS", BinaryData::btn_bypass_on_png, BinaryData::btn_bypass_on_pngSize,
                   BinaryData::btn_bypass_off_png, BinaryData::btn_bypass_off_pngSize)
{
    setLookAndFeel(&hwLnf);
    setSize(960, 620);

    chassisBg  = juce::ImageCache::getFromMemory(BinaryData::chassis_bg_png,  BinaryData::chassis_bg_pngSize);
    nsbzLogo   = juce::ImageCache::getFromMemory(BinaryData::nsbz_logo_png,   BinaryData::nsbz_logo_pngSize);
    jewelOff   = juce::ImageCache::getFromMemory(BinaryData::jewel_off_png,   BinaryData::jewel_off_pngSize);
    jewelGreen = juce::ImageCache::getFromMemory(BinaryData::jewel_green_png, BinaryData::jewel_green_pngSize);
    jewelAmber = juce::ImageCache::getFromMemory(BinaryData::jewel_amber_png, BinaryData::jewel_amber_pngSize);
    jewelCyan  = juce::ImageCache::getFromMemory(BinaryData::jewel_cyan_png,  BinaryData::jewel_cyan_pngSize);

    // 10-Preset selector + Prev/Next square hardware buttons
    prevPresetBtn.setColour(juce::TextButton::textColourOffId, kAmber);
    nextPresetBtn.setColour(juce::TextButton::textColourOffId, kAmber);
    prevPresetBtn.onClick = [this] { stepPreset(-1); };
    nextPresetBtn.onClick = [this] { stepPreset(+1); };
    addAndMakeVisible(prevPresetBtn);
    addAndMakeVisible(nextPresetBtn);

    const auto& names = NSBVocalsAudioProcessor::getPresetNames();
    for (int i = 0; i < names.size(); ++i)
        presetBox.addItem(names[i], i + 1);
    presetBox.setSelectedId(processorRef.getCurrentPresetIndex() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0) {
            processorRef.applyPreset(idx);
            repaint(374, 6, 260, 18);
        }
    };
    addAndMakeVisible(presetBox);

    addAndMakeVisible(autoButton);
    addAndMakeVisible(bypassButton);
    autoAttach   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processorRef.apvts, "autoMode", autoButton);
    bypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processorRef.apvts, "bypass", bypassButton);

    addAndMakeVisible(vuGR);
    addAndMakeVisible(vuOut);
    addAndMakeVisible(analyzerDisplay);
    addAndMakeVisible(ledIn);
    addAndMakeVisible(ledOut);

    auto initKnob = [&](KnobSlot& slot, const char* paramId, const char* title,
                        bool isDb, bool isGold, juce::uint32 accentHex) {
        slot.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slot.slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slot.slider.setRotaryParameters(juce::degreesToRadians(225.0f),
                                        juce::degreesToRadians(495.0f), true);
        slot.slider.getProperties().set("isGold", isGold);
        slot.slider.getProperties().set("accentColour", static_cast<int>(accentHex));
        addAndMakeVisible(slot.slider);

        slot.titleLabel.setText(title, juce::dontSendNotification);
        slot.titleLabel.setJustificationType(juce::Justification::centred);
        slot.titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xffe0e8f4));
        slot.titleLabel.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        addAndMakeVisible(slot.titleLabel);

        slot.valueLabel.setJustificationType(juce::Justification::centred);
        slot.valueLabel.setColour(juce::Label::backgroundColourId, juce::Colour(0xff07090d));
        slot.valueLabel.setColour(juce::Label::outlineColourId, juce::Colour(0xff343c4a));
        slot.valueLabel.setColour(juce::Label::textColourId, juce::Colour(accentHex));
        slot.valueLabel.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        addAndMakeVisible(slot.valueLabel);

        slot.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processorRef.apvts, paramId, slot.slider);

        auto updateTxt = [&slot, isDb] {
            const double v = slot.slider.getValue();
            if (isDb) {
                const juce::String sign = (v > 0.05) ? "+" : "";
                slot.valueLabel.setText(sign + juce::String(v, 1) + " dB", juce::dontSendNotification);
            } else {
                slot.valueLabel.setText(juce::String(static_cast<int>(std::round(v))) + "%", juce::dontSendNotification);
            }
        };
        slot.slider.onValueChange = updateTxt;
        updateTxt();
    };

    initKnob(kClean, "clean", "CLEAN",  false, true,  0xfff5a62e);
    initKnob(kGate,  "gate",  "GATE",   false, false, 0xff00e599);
    initKnob(kDeEss, "deEss", "DE-ESS", false, false, 0xfff5a62e);
    initKnob(kComp,  "comp",  "COMP",   false, false, 0xff00e599);
    initKnob(kEcho,  "echo",  "ECHO",   false, true,  0xff38bdf8);
    initKnob(kOut,   "outDb", "OUT",    true,  false, 0xfff5a62e);

    startTimerHz(60);
}

NSBVocalsAudioProcessorEditor::~NSBVocalsAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void NSBVocalsAudioProcessorEditor::stepPreset(int delta)
{
    const int n = processorRef.getNumPrograms();
    if (n <= 0) return;
    const int next = (processorRef.getCurrentPresetIndex() + delta + n) % n;
    processorRef.applyPreset(next);
    presetBox.setSelectedId(next + 1, juce::dontSendNotification);
    repaint(374, 6, 260, 18);
}

void NSBVocalsAudioProcessorEditor::drawJewelPilotLamp(juce::Graphics& g, int x, int cy,
                                                       const juce::String& label, float intensity,
                                                       const juce::Image& litJewel, juce::Colour glowCol)
{
    intensity = std::clamp(intensity, 0.0f, 1.0f);
    const bool isLit = intensity > 0.12f;

    if (isLit) {
        g.setColour(glowCol.withAlpha(0.28f * intensity));
        g.fillEllipse(static_cast<float>(x - 4), static_cast<float>(cy - 13), 26.0f, 26.0f);
    }

    const auto& jImg = isLit ? litJewel : jewelOff;
    if (jImg.isValid()) {
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(jImg, juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(cy - 9), 18.0f, 18.0f));
    }

    g.setColour(isLit ? kTextBright : kTextDim);
    g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
    g.drawText(label, x + 21, cy - 8, 84, 16, juce::Justification::centredLeft, false);
}

void NSBVocalsAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(kBgOuter);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);

    // 1. Draw 2x Retina 3D-shaded brushed anodized rack chassis + rack bolts + recessed panels
    if (chassisBg.isValid())
        g.drawImage(chassisBg, getLocalBounds().toFloat());

    // 2. Dizzy's exact distressed white Old English NSBZ logo in top-left header
    if (nsbzLogo.isValid())
        g.drawImageWithin(nsbzLogo, 38, 7, 110, 60, juce::RectanglePlacement::centred);

    // 3. Header engraved branding & preset bank counter
    g.setFont(juce::Font(juce::FontOptions(24.0f).withStyle("Bold")));
    g.setColour(juce::Colours::black.withAlpha(0.75f));
    g.drawText("VOCALS", 156, 14, 150, 28, juce::Justification::centredLeft, false);
    g.setColour(kTextBright);
    g.drawText("VOCALS", 156, 13, 150, 28, juce::Justification::centredLeft, false);

    g.setFont(juce::Font(juce::FontOptions(8.8f).withStyle("Bold")));
    g.setColour(kAmber);
    g.drawText("INSTANT VOCAL CLEANUP // AU", 157, 44, 210, 14, juce::Justification::centredLeft, false);

    const int prNum = processorRef.getCurrentPresetIndex() + 1;
    const juce::String prHdr = "PRESET BANK  [" + juce::String(prNum).paddedLeft('0', 2)
                             + " / " + juce::String(processorRef.getNumPrograms()).paddedLeft('0', 2) + "]";
    g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
    g.setColour(kTextDim);
    g.drawText(prHdr, 374, 9, 260, 12, juce::Justification::centredLeft, false);

    // 4. 3D Chrome-Bezel Jewel Pilot Lamp Strip (y: 374..410)
    const int jy = 392;
    drawJewelPilotLamp(g,  48, jy, "AUTO LOCK", uiAutoLocked, jewelGreen, kEmerald);
    drawJewelPilotLamp(g, 158, jy, "GATE OPEN", uiGateOpen,   jewelGreen, kEmerald);
    drawJewelPilotLamp(g, 264, jy, "DE-MUD",    uiDeMudDb / 5.0f,  jewelAmber, kAmber);
    drawJewelPilotLamp(g, 352, jy, "DE-ESS",    uiDeEssDb / 5.0f,  jewelAmber, kAmber);
    drawJewelPilotLamp(g, 440, jy, "COMP GR",   uiCompGrDb / 6.0f, jewelAmber, kAmber);
    drawJewelPilotLamp(g, 536, jy, "ECHO",      (uiEchoDb + 52.0f) / 38.0f, jewelCyan, kCyan);

    g.setColour(kSteelBorder);
    g.fillRect(618, 381, 1, 22);
    g.setColour(kTextDim);
    g.setFont(juce::Font(juce::FontOptions(8.8f).withStyle("Bold")));
    g.drawText("HPF 85Hz  //  0ms LATENCY", 624, 382, 152, 20, juce::Justification::centredRight, false);

    // 5. Right LED Meter Bay labels & precision center dB scale ticks
    g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
    g.setColour(juce::Colour(0xffbac6d6));
    g.drawText("IN",  808, 113, 36, 14, juce::Justification::centred, false);
    g.drawText("OUT", 878, 113, 36, 14, juce::Justification::centred, false);

    const float dbVals[] = { 0.f, -3.f, -6.f, -12.f, -18.f, -24.f, -36.f, -48.f };
    const char* dbStrs[] = { "0", "-3", "-6", "-12", "-18", "-24", "-36", "-48" };
    g.setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
    for (int i = 0; i < 8; ++i) {
        const float norm = std::clamp((dbVals[i] + 54.0f) / 54.0f, 0.0f, 1.0f);
        const int ly = 128 + 8 + static_cast<int>((1.0f - norm) * (462 - 16));
        g.setColour(kTextDim);
        g.drawText(dbStrs[i], 846, ly - 6, 30, 12, juce::Justification::centred, false);
        g.setColour(kSteelBorder);
        g.drawHorizontalLine(ly, 845.0f, 849.0f);
        g.drawHorizontalLine(ly, 873.0f, 877.0f);
    }
}

void NSBVocalsAudioProcessorEditor::resized()
{
    // Header controls
    prevPresetBtn.setBounds(374, 24, 28, 34);
    presetBox.setBounds(404, 24, 204, 34);
    nextPresetBtn.setBounds(610, 24, 28, 34);
    autoButton.setBounds(652, 20, 144, 38);
    bypassButton.setBounds(806, 20, 114, 38);

    // Dual 3D backlit analog VU meters
    vuGR.setBounds(38, 86, 368, 144);
    vuOut.setBounds(418, 86, 368, 144);

    // FL Studio-style Live Measurement Display
    analyzerDisplay.setBounds(38, 240, 748, 126);

    // Dual 32-segment smoked-glass LED light meters
    ledIn.setBounds(808, 128, 36, 462);
    ledOut.setBounds(878, 128, 36, 462);

    // 6 machined 3D fluted knobs + recessed smoked-glass numeric readouts
    auto layoutKnob = [](KnobSlot& k, int cx) {
        k.titleLabel.setBounds(cx - 52, 447, 104, 16);
        k.slider.setBounds(cx - 54, 462, 108, 108);
        k.valueLabel.setBounds(cx - 32, 574, 64, 23);
    };

    layoutKnob(kClean, 100);
    layoutKnob(kGate,  222);
    layoutKnob(kDeEss, 344);
    layoutKnob(kComp,  480);
    layoutKnob(kEcho,  602);
    layoutKnob(kOut,   724);
}

void NSBVocalsAudioProcessorEditor::timerCallback()
{
    auto& t = processorRef.getTelemetry();
    const float inPk   = t.inputPeakDb.load(std::memory_order_relaxed);
    const float outPk  = t.outputPeakDb.load(std::memory_order_relaxed);
    const float outRms = t.outputRmsDb.load(std::memory_order_relaxed);
    const float grDb   = t.gainReductionDb.load(std::memory_order_relaxed);

    ledIn.setLevelDb(inPk);
    ledOut.setLevelDb(outPk);

    vuGR.setValueDb(grDb);
    vuOut.setValueDb(outRms + 12.0f);

    uiAutoLocked = t.autoLocked.load(std::memory_order_relaxed);
    uiGateOpen   = t.gateOpen.load(std::memory_order_relaxed);
    uiDeMudDb    = t.deMudCutDb.load(std::memory_order_relaxed);
    uiDeEssDb    = t.deEssGrDb.load(std::memory_order_relaxed);
    uiCompGrDb   = grDb;
    uiEchoDb     = t.echoLevelDb.load(std::memory_order_relaxed);

    const float clean01 = static_cast<float>(kClean.slider.getValue()) * 0.01f;
    const float deEss01 = static_cast<float>(kDeEss.slider.getValue()) * 0.01f;
    const bool  autoOn  = autoButton.getToggleState();

    analyzerDisplay.updateState(clean01, deEss01, autoOn,
                                inPk, outPk, grDb,
                                uiDeMudDb, uiDeEssDb,
                                t.noiseFloorDb.load(std::memory_order_relaxed),
                                uiAutoLocked,
                                t.aiPeakGrDb.load(std::memory_order_relaxed),
                                t.aiHarshCutDb.load(std::memory_order_relaxed),
                                t.aiHarshFreqHz.load(std::memory_order_relaxed),
                                t.aiNasalCutDb.load(std::memory_order_relaxed),
                                t.aiAirBoostDb.load(std::memory_order_relaxed),
                                t.aiHpfHz.load(std::memory_order_relaxed),
                                t.aiState.load(std::memory_order_relaxed));

    // Repaint 3D jewel pilot lamp strip smoothly
    repaint(38, 374, 748, 36);
}
