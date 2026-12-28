#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class NSBHwLookAndFeel : public juce::LookAndFeel_V4
{
public:
    NSBHwLookAndFeel();
    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&,
                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    void drawComboBox(juce::Graphics&, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void drawPopupMenuBackground(juce::Graphics&, int width, int height) override;
    void drawPopupMenuItem(juce::Graphics&, const juce::Rectangle<int>& area,
                           bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
                           bool hasSubMenu, const juce::String& text, const juce::String& shortcutKeyText,
                           const juce::Drawable* icon, const juce::Colour* textColour) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override { return juce::Font(juce::FontOptions(13.0f).withStyle("Bold")); }
private:
    juce::Image knobSteelStrip, knobGoldStrip;
    static constexpr int kNumKnobFrames = 65;
};

class AnalogVUMeter : public juce::Component
{
public:
    enum class Mode { GainReduction, OutputLevel };
    explicit AnalogVUMeter(Mode m);
    void setValueDb(float db);
    void paint(juce::Graphics&) override;
private:
    Mode mode;
    juce::Image bezelImage, glassOverlay;
    float currentNorm = 0.0f, targetNorm = 0.0f;
};

// Smoked-glass telemetry bay: live output spectrum + 16 vocoder band bars + model + signal
class WiretapDisplay : public juce::Component
{
public:
    WiretapDisplay() { setInterceptsMouseClicks(false, false); }
    void update(nsb::Telemetry& t, int model, float air, float voc, float mix);
    void paint(juce::Graphics&) override;
private:
    std::array<float, nsb::kSpecBins> spec{};
    std::array<float, nsb::kNumBands> bands{};
    std::array<float, nsb::kNumBands> peaks{};
    int model = 0;
    float signal = 0, gate = 0, squelch = 0, staticGate = 0, air = 0, voc = 0, mix = 1;
    float inDb = -100, outDb = -100;
    float scan = 0;
};

class SegmentedLEDMeter : public juce::Component
{
public:
    SegmentedLEDMeter();
    void setLevelDb(float db);
    void paint(juce::Graphics&) override;
private:
    juce::Image housingImage;
    float levelDb = -60.0f, peakHoldDb = -60.0f;
    int peakHoldFrames = 0;
};

// 3D Blender-rendered square phone-model selector key with LED strip
class PhoneKeyButton : public juce::Button
{
public:
    PhoneKeyButton(const juce::String& label, int index);
    void paintButton(juce::Graphics&, bool highlighted, bool down) override;
    int index;
private:
    juce::Image keyOn, keyOff;
};

class HardwareToggleButton : public juce::Button
{
public:
    explicit HardwareToggleButton(const juce::String& name);
    void paintButton(juce::Graphics&, bool highlighted, bool down) override;
private:
    juce::Image imgOn, imgOff;
};

class NSBWiretapAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit NSBWiretapAudioProcessorEditor(NSBWiretapAudioProcessor&);
    ~NSBWiretapAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void stepPreset(int delta);
    void drawJewel(juce::Graphics& g, int cx, int cy, float intensity, const juce::Image& lit, juce::Colour glow);

    NSBWiretapAudioProcessor& processorRef;
    NSBHwLookAndFeel hwLnf;

    juce::Image chassisBg, nsbzLogo, jewelOff, jewelGreen, jewelAmber, jewelCyan;

    juce::TextButton prevPresetBtn { "<" }, nextPresetBtn { ">" };
    juce::ComboBox presetBox;
    HardwareToggleButton bypassButton { "BYPASS" };

    AnalogVUMeter vuAgc { AnalogVUMeter::Mode::GainReduction };
    AnalogVUMeter vuOut { AnalogVUMeter::Mode::OutputLevel };
    WiretapDisplay display;
    SegmentedLEDMeter ledIn, ledOut;

    std::array<std::unique_ptr<PhoneKeyButton>, 6> phoneKeys;
    std::unique_ptr<juce::ParameterAttachment> modelAttachment;

    struct KnobSlot {
        juce::Slider slider;
        juce::Label titleLabel;
        juce::Label valueLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    std::array<KnobSlot, 7> knobs;

    float uiSignal = 0, uiGate = 0, uiSquelch = 0, uiStatic = 0;
    float demoPhase = 0.0f;
    int snapshotTicks = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NSBWiretapAudioProcessorEditor)
};
