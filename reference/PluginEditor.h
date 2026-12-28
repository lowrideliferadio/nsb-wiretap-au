#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

// ============================================================================
// Sharp 0px Square-Cornered FL Studio + Boutique 3D Hardware LookAndFeel
// ============================================================================
class NSBHwLookAndFeel : public juce::LookAndFeel_V4
{
public:
    NSBHwLookAndFeel();

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override;
    void drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                           bool isSeparator, bool isActive, bool isHighlighted,
                           bool isTicked, bool hasSubMenu, const juce::String& text,
                           const juce::String& shortcutKeyText, const juce::Drawable* icon,
                           const juce::Colour* textColourToUse) override;

private:
    juce::Image knobSteelStrip;
    juce::Image knobGoldStrip;
    static constexpr int kNumKnobFrames = 65;
};

// ============================================================================
// 3D Recessed Backlit Analog VU Needle Meter with Cast Shadow & Glass Overlay
// ============================================================================
class AnalogVUMeter : public juce::Component
{
public:
    enum class Mode { GainReduction, OutputLevel };

    explicit AnalogVUMeter(Mode m);
    void setValueDb(float db);
    void paint(juce::Graphics& g) override;

private:
    Mode mode;
    juce::Image bezelImage;
    juce::Image glassOverlay;
    float currentNorm = 0.0f;
    float targetNorm  = 0.0f;
};

// ============================================================================
// FL Studio-Style Recessed Dark-Glass Live Vocal Transfer & Spectrum Display
// ============================================================================
class VocalAnalyzerDisplay : public juce::Component
{
public:
    VocalAnalyzerDisplay();

    void updateState(float clean01, float deEss01, bool autoMode,
                     float inDb, float outDb, float grDb,
                     float deMudDb, float deEssGrDb, float noiseFloorDb,
                     float autoLocked,
                     float aiPeakGr, float aiHarshCut, float aiHarshFreq,
                     float aiNasalCut, float aiAirBoost, float aiHpf, int aiAgentState);

    void paint(juce::Graphics& g) override;

private:
    float cleanNorm = 0.55f;
    float deEssNorm = 0.42f;
    bool  autoOn    = true;
    float inLevelDb = -60.0f;
    float outLevelDb = -60.0f;
    float compGrDb  = 0.0f;
    float mudCutDb  = 0.0f;
    float sibilanceGrDb = 0.0f;
    float floorDb   = -55.0f;
    float autoLock  = 0.0f;
    float aiPeakGrDb    = 0.0f;
    float aiHarshCutDb  = 0.0f;
    float aiHarshFreqHz = 3400.0f;
    float aiNasalCutDb  = 0.0f;
    float aiAirBoostDb  = 0.0f;
    float aiHpfHz       = 85.0f;
    int   aiState       = 1;
    float animPhase = 0.0f;
};

// ============================================================================
// Tall 32-Segment Smoked-Glass LED Bargraph Light Meter with Bloom & Peak Hold
// ============================================================================
class SegmentedLEDMeter : public juce::Component
{
public:
    SegmentedLEDMeter();
    void setLevelDb(float db);
    void paint(juce::Graphics& g) override;

private:
    juce::Image housingImage;
    float levelDb = -60.0f;
    float peakHoldDb = -60.0f;
    int peakHoldFrames = 0;
};

// ============================================================================
// 3D Beveled Illuminated Square Hardware Push-Button Switch (0px Corners)
// ============================================================================
class HardwareToggleButton : public juce::ToggleButton
{
public:
    HardwareToggleButton(const juce::String& name,
                         const void* onPngData, int onPngSize,
                         const void* offPngData, int offPngSize);
    void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted,
                     bool shouldDrawButtonAsDown) override;

private:
    juce::Image imgOn;
    juce::Image imgOff;
};

// ============================================================================
// Main N.S.B Vocals Boutique Hardware Rack Editor (960 x 620 Logical @ 2x)
// ============================================================================
class NSBVocalsAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit NSBVocalsAudioProcessorEditor(NSBVocalsAudioProcessor& p);
    ~NSBVocalsAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawJewelPilotLamp(juce::Graphics& g, int x, int cy, const juce::String& label,
                            float intensity, const juce::Image& litJewel, juce::Colour glowCol);
    void stepPreset(int delta);

    NSBVocalsAudioProcessor& processorRef;
    NSBHwLookAndFeel hwLnf;

    // 3D Blender-rendered hardware textures from BinaryData
    juce::Image chassisBg;
    juce::Image nsbzLogo;
    juce::Image jewelOff;
    juce::Image jewelGreen;
    juce::Image jewelAmber;
    juce::Image jewelCyan;

    // Header controls (10-preset bank + prev/next + illuminated hardware switches)
    juce::TextButton prevPresetBtn { "<" };
    juce::ComboBox presetBox;
    juce::TextButton nextPresetBtn { ">" };
    HardwareToggleButton autoButton;
    HardwareToggleButton bypassButton;

    // Dual 3D backlit analog VU meters
    AnalogVUMeter vuGR  { AnalogVUMeter::Mode::GainReduction };
    AnalogVUMeter vuOut { AnalogVUMeter::Mode::OutputLevel };

    // Live FL Studio-style vocal EQ & spectrum measurement display
    VocalAnalyzerDisplay analyzerDisplay;

    // Dual 32-segment smoked-glass LED light meters
    SegmentedLEDMeter ledIn;
    SegmentedLEDMeter ledOut;

    // 6 machined 3D fluted rotary knobs + smoked-glass digital readouts
    struct KnobSlot {
        juce::Slider slider;
        juce::Label titleLabel;
        juce::Label valueLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    KnobSlot kClean, kGate, kDeEss, kComp, kEcho, kOut;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttach;

    // Cached telemetry for 3D jewel pilot lamps
    float uiAutoLocked = 0.0f;
    float uiGateOpen   = 0.0f;
    float uiDeMudDb    = 0.0f;
    float uiDeEssDb    = 0.0f;
    float uiCompGrDb   = 0.0f;
    float uiEchoDb     = -60.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NSBVocalsAudioProcessorEditor)
};
