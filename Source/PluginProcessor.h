#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "NSBWiretapDSP.h"

class NSBWiretapAudioProcessor : public juce::AudioProcessor
{
public:
    NSBWiretapAudioProcessor();
    ~NSBWiretapAudioProcessor() override = default;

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
    double getTailLengthSeconds() const override { return 0.8; }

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
    static const juce::StringArray& getPhoneModelNames();

    juce::AudioProcessorValueTreeState apvts;
    nsb::Telemetry& getTelemetry() noexcept { return dsp.telemetry; }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    nsb::WiretapDSP dsp;
    std::atomic<int> currentPresetIndex{0};

    std::atomic<float>* pModel  = nullptr;
    std::atomic<float>* pAir    = nullptr;
    std::atomic<float>* pVoc    = nullptr;
    std::atomic<float>* pCrunch = nullptr;
    std::atomic<float>* pStatic = nullptr;
    std::atomic<float>* pBooth  = nullptr;
    std::atomic<float>* pMix    = nullptr;
    std::atomic<float>* pOut    = nullptr;
    std::atomic<float>* pBypass = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NSBWiretapAudioProcessor)
};
