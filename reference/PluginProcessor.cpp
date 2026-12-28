#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {
struct PresetDef {
    const char* name;
    bool autoMode;
    float clean;
    float gate;
    float deEss;
    float comp;
    float echo;
    float outDb;
};

constexpr PresetDef kPresets[] = {
    { "01 \xc2\xb7 Instant Clean",     true,  55.0f, 35.0f, 42.0f, 45.0f,  0.0f,  0.0f },
    { "02 \xc2\xb7 Raw Rap",           true,  68.0f, 52.0f, 38.0f, 64.0f,  0.0f,  1.0f },
    { "03 \xc2\xb7 Dark Grime Lead",   true,  74.0f, 46.0f, 44.0f, 58.0f, 14.0f,  0.8f },
    { "04 \xc2\xb7 Bright Hook",       true,  78.0f, 30.0f, 52.0f, 52.0f, 24.0f,  0.5f },
    { "05 \xc2\xb7 Heavy Room Rescue", true,  76.0f, 72.0f, 46.0f, 56.0f,  0.0f,  0.5f },
    { "06 \xc2\xb7 Bedroom Mic Fix",   true,  66.0f, 58.0f, 68.0f, 50.0f,  0.0f,  0.4f },
    { "07 \xc2\xb7 Ad-Lib Echo",       true,  72.0f, 48.0f, 50.0f, 60.0f, 48.0f,  0.0f },
    { "08 \xc2\xb7 Radio Ready",       true,  64.0f, 42.0f, 56.0f, 74.0f,  0.0f,  1.2f },
    { "09 \xc2\xb7 Silky Melodic",     true,  60.0f, 22.0f, 48.0f, 44.0f, 28.0f,  0.3f },
    { "10 \xc2\xb7 Late Night Slap",   true,  58.0f, 38.0f, 45.0f, 50.0f, 36.0f,  0.0f }
};
constexpr int kNumPresets = static_cast<int>(sizeof(kPresets) / sizeof(kPresets[0]));
} // namespace

const juce::StringArray& NSBVocalsAudioProcessor::getPresetNames()
{
    static const juce::StringArray names = [] {
        juce::StringArray arr;
        for (int i = 0; i < kNumPresets; ++i)
            arr.add(juce::String::fromUTF8(kPresets[i].name));
        return arr;
    }();
    return names;
}

juce::AudioProcessorValueTreeState::ParameterLayout NSBVocalsAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"autoMode", 1}, "Auto Mode", true));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"bypass", 1}, "Bypass", false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"clean", 1}, "Clean",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 55.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"gate", 1}, "Gate",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"deEss", 1}, "De-Ess",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 42.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"comp", 1}, "Comp",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 45.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"echo", 1}, "Echo",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"outDb", 1}, "Out",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    return { params.begin(), params.end() };
}

NSBVocalsAudioProcessor::NSBVocalsAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "NSBVocalsState", createParameterLayout())
{
    pAutoMode = apvts.getRawParameterValue("autoMode");
    pBypass   = apvts.getRawParameterValue("bypass");
    pClean    = apvts.getRawParameterValue("clean");
    pGate     = apvts.getRawParameterValue("gate");
    pDeEss    = apvts.getRawParameterValue("deEss");
    pComp     = apvts.getRawParameterValue("comp");
    pEcho     = apvts.getRawParameterValue("echo");
    pOutDb    = apvts.getRawParameterValue("outDb");
    setLatencySamples(0);
}

void NSBVocalsAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    dsp.prepare(sampleRate, samplesPerBlock);
    setLatencySamples(0);
}

void NSBVocalsAudioProcessor::releaseResources()
{
    dsp.reset();
}

void NSBVocalsAudioProcessor::reset()
{
    dsp.reset();
}

bool NSBVocalsAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto mainIn  = layouts.getMainInputChannelSet();
    const auto mainOut = layouts.getMainOutputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;
    if (mainIn != juce::AudioChannelSet::mono() && mainIn != juce::AudioChannelSet::stereo())
        return false;
    if (mainIn == juce::AudioChannelSet::stereo() && mainOut == juce::AudioChannelSet::mono())
        return false;

    return true;
}

void NSBVocalsAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numInCh  = getTotalNumInputChannels();
    const int numOutCh = getTotalNumOutputChannels();

    if (numSamples <= 0 || numOutCh <= 0)
        return;

    for (int ch = 2; ch < numOutCh; ++ch)
        buffer.clear(ch, 0, numSamples);

    nsb::Parameters params;
    params.autoMode = (pAutoMode != nullptr) ? (pAutoMode->load(std::memory_order_relaxed) > 0.5f) : true;
    params.bypass   = (pBypass   != nullptr) ? (pBypass->load(std::memory_order_relaxed) > 0.5f) : false;
    params.clean    = (pClean    != nullptr) ? (pClean->load(std::memory_order_relaxed) * 0.01f) : 0.55f;
    params.gate     = (pGate     != nullptr) ? (pGate->load(std::memory_order_relaxed) * 0.01f) : 0.35f;
    params.deEss    = (pDeEss    != nullptr) ? (pDeEss->load(std::memory_order_relaxed) * 0.01f) : 0.42f;
    params.comp     = (pComp     != nullptr) ? (pComp->load(std::memory_order_relaxed) * 0.01f) : 0.45f;
    params.echo     = (pEcho     != nullptr) ? (pEcho->load(std::memory_order_relaxed) * 0.01f) : 0.0f;
    params.outDb    = (pOutDb    != nullptr) ? pOutDb->load(std::memory_order_relaxed) : 0.0f;
    params.hostBpm  = 120.0f;

    if (auto* ph = getPlayHead()) {
        if (auto pos = ph->getPosition()) {
            if (auto bpm = pos->getBpm()) {
                if (*bpm > 20.0 && *bpm < 300.0)
                    params.hostBpm = static_cast<float>(*bpm);
            }
        }
    }

    float* ptrs[2] = {
        buffer.getWritePointer(0),
        (numOutCh >= 2) ? buffer.getWritePointer(1) : nullptr
    };

    dsp.process(ptrs, std::min(numInCh, 2), std::min(numOutCh, 2), numSamples, params);
}

int NSBVocalsAudioProcessor::getNumPrograms()
{
    return kNumPresets;
}

int NSBVocalsAudioProcessor::getCurrentProgram()
{
    return currentPresetIndex.load(std::memory_order_relaxed);
}

void NSBVocalsAudioProcessor::setCurrentProgram(int index)
{
    applyPreset(index);
}

const juce::String NSBVocalsAudioProcessor::getProgramName(int index)
{
    if (index >= 0 && index < kNumPresets)
        return juce::String::fromUTF8(kPresets[index].name);
    return {};
}

void NSBVocalsAudioProcessor::changeProgramName(int, const juce::String&) {}

void NSBVocalsAudioProcessor::applyPreset(int index)
{
    if (index < 0 || index >= kNumPresets)
        return;
    currentPresetIndex.store(index, std::memory_order_relaxed);
    const auto& pr = kPresets[index];

    auto setParam = [&](const char* id, float val) {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(val));
    };

    setParam("autoMode", pr.autoMode ? 1.0f : 0.0f);
    setParam("bypass", 0.0f);
    setParam("clean", pr.clean);
    setParam("gate", pr.gate);
    setParam("deEss", pr.deEss);
    setParam("comp", pr.comp);
    setParam("echo", pr.echo);
    setParam("outDb", pr.outDb);
}

void NSBVocalsAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("presetIndex", currentPresetIndex.load(std::memory_order_relaxed), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void NSBVocalsAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 0)
        return;
    if (auto xmlState = getXmlFromBinary(data, sizeInBytes)) {
        if (xmlState->hasTagName(apvts.state.getType())) {
            auto tree = juce::ValueTree::fromXml(*xmlState);
            if (tree.hasProperty("presetIndex"))
                currentPresetIndex.store(static_cast<int>(tree.getProperty("presetIndex")), std::memory_order_relaxed);
            apvts.replaceState(tree);
        }
    }
}

juce::AudioProcessorEditor* NSBVocalsAudioProcessor::createEditor()
{
    return new NSBVocalsAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NSBVocalsAudioProcessor();
}
