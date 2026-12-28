#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "NSBVocalsDSP.h"

class NSBVocalsAudioProcessor : public juce::AudioProcessor
{
public:
    NSBVocalsAudioProcessor();
    ~NSBVocalsAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void reset() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    void applyPreset(int presetIndex);
    int getCurrentPresetIndex() const noexcept { return currentPresetIndex.load(std::memory_order_relaxed); }
    static const juce::StringArray& getPresetNames();

    juce::AudioProcessorValueTreeState apvts;
    nsb::Telemetry& getTelemetry() noexcept { return dsp.telemetry; }
    void requestReanalyze() noexcept { dsp.requestReanalyze(); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    nsb::VocalsDSP dsp;
    std::atomic<int> currentPresetIndex{0};

    std::atomic<float>* pAutoMode = nullptr;
    std::atomic<float>* pBypass   = nullptr;
    std::atomic<float>* pClean    = nullptr;
    std::atomic<float>* pGate     = nullptr;
    std::atomic<float>* pDeEss    = nullptr;
    std::atomic<float>* pComp     = nullptr;
    std::atomic<float>* pEcho     = nullptr;
    std::atomic<float>* pOutDb    = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NSBVocalsAudioProcessor)
};
