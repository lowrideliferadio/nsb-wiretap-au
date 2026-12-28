#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {
struct PresetDef {
    const char* name;
    int model;
    float air, vocoder, crunch, staticAmt, booth, mix, outDb;
};

// model, air, vocoder, crunch, static, booth, mix, out
constexpr PresetDef kPresets[] = {
    { "01 \xc2\xb7 Airy Adlib",           0, 72.0f, 18.0f, 22.0f, 14.0f, 12.0f, 100.0f, 0.0f },
    { "02 \xc2\xb7 90s Payphone Skit",    0, 30.0f,  0.0f, 55.0f, 42.0f, 38.0f, 100.0f, 0.5f },
    { "03 \xc2\xb7 Nextel Trap Adlib",    1, 58.0f, 35.0f, 48.0f, 22.0f, 10.0f, 100.0f, 0.5f },
    { "04 \xc2\xb7 Jail Collect Call",    2, 24.0f,  0.0f, 50.0f, 36.0f, 62.0f, 100.0f, 0.0f },
    { "05 \xc2\xb7 Phone Vocoder Ghost",  0, 64.0f, 88.0f, 20.0f, 16.0f, 30.0f, 100.0f, 0.0f },
    { "06 \xc2\xb7 Speakerphone Interlude", 3, 28.0f, 0.0f, 40.0f, 24.0f, 55.0f, 100.0f, 0.5f },
    { "07 \xc2\xb7 Police Scanner",       4, 46.0f,  8.0f, 52.0f, 30.0f, 14.0f, 100.0f, 0.0f },
    { "08 \xc2\xb7 Late Night Voicemail", 5, 40.0f,  0.0f, 34.0f, 38.0f, 26.0f, 100.0f, 0.0f },
    { "09 \xc2\xb7 Whisper Wiretap",      0, 100.0f, 26.0f, 12.0f, 20.0f, 18.0f, 100.0f, 1.0f },
    { "10 \xc2\xb7 Subtle Phone Layer",   0, 36.0f,  0.0f, 28.0f, 12.0f,  8.0f,  45.0f, 0.0f }
};
constexpr int kNumPresets = static_cast<int>(sizeof(kPresets) / sizeof(kPresets[0]));
} // namespace

const juce::StringArray& NSBWiretapAudioProcessor::getPresetNames()
{
    static const juce::StringArray names = [] {
        juce::StringArray arr;
        for (int i = 0; i < kNumPresets; ++i)
            arr.add(juce::String::fromUTF8(kPresets[i].name));
        return arr;
    }();
    return names;
}

const juce::StringArray& NSBWiretapAudioProcessor::getPhoneModelNames()
{
    static const juce::StringArray names { "90s LANDLINE", "2G CELL / NEXTEL", "JAIL COLLECT",
                                           "SPEAKERPHONE", "WALKIE / SCANNER", "VOICEMAIL TAPE" };
    return names;
}

juce::AudioProcessorValueTreeState::ParameterLayout NSBWiretapAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"phoneModel", 1}, "Phone Model", getPhoneModelNames(), 0));

    auto pct = [&](const char* id, const char* name, float def) {
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{id, 1}, name,
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), def,
            juce::AudioParameterFloatAttributes().withLabel("%")));
    };
    pct("air", "Air / Breath", 72.0f);
    pct("vocoder", "Vocoder", 18.0f);
    pct("crunch", "Crunch", 22.0f);
    pct("static", "Static", 14.0f);
    pct("booth", "Booth / Space", 12.0f);
    pct("mix", "Mix", 100.0f);

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"output", 1}, "Output",
        juce::NormalisableRange<float>(-18.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"bypass", 1}, "Bypass", false));
    return { params.begin(), params.end() };
}

NSBWiretapAudioProcessor::NSBWiretapAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "NSBWiretapState", createParameterLayout())
{
    pModel  = apvts.getRawParameterValue("phoneModel");
    pAir    = apvts.getRawParameterValue("air");
    pVoc    = apvts.getRawParameterValue("vocoder");
    pCrunch = apvts.getRawParameterValue("crunch");
    pStatic = apvts.getRawParameterValue("static");
    pBooth  = apvts.getRawParameterValue("booth");
    pMix    = apvts.getRawParameterValue("mix");
    pOut    = apvts.getRawParameterValue("output");
    pBypass = apvts.getRawParameterValue("bypass");
    setLatencySamples(0);
}

void NSBWiretapAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    dsp.prepare(sampleRate, samplesPerBlock);
    setLatencySamples(0);
}

void NSBWiretapAudioProcessor::releaseResources() { dsp.reset(); }
void NSBWiretapAudioProcessor::reset() { dsp.reset(); }

bool NSBWiretapAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    if (in != juce::AudioChannelSet::mono() && in != juce::AudioChannelSet::stereo()) return false;
    if (in == juce::AudioChannelSet::stereo() && out == juce::AudioChannelSet::mono()) return false;
    return true;
}

void NSBWiretapAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused(midi);
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numInCh  = getTotalNumInputChannels();
    const int numOutCh = getTotalNumOutputChannels();
    if (numSamples <= 0 || numOutCh <= 0) return;
    for (int ch = numInCh; ch < numOutCh; ++ch)
        buffer.clear(ch, 0, numSamples);
    for (int ch = 2; ch < numOutCh; ++ch)
        buffer.clear(ch, 0, numSamples);

    auto load = [](std::atomic<float>* p, float d) { return p != nullptr ? p->load(std::memory_order_relaxed) : d; };
    nsb::Parameters p;
    p.model     = static_cast<int>(std::lround(load(pModel, 0.0f)));
    p.air       = load(pAir, 72.0f) * 0.01f;
    p.vocoder   = load(pVoc, 18.0f) * 0.01f;
    p.crunch    = load(pCrunch, 22.0f) * 0.01f;
    p.staticAmt = load(pStatic, 14.0f) * 0.01f;
    p.booth     = load(pBooth, 12.0f) * 0.01f;
    p.mix       = load(pMix, 100.0f) * 0.01f;
    p.outDb     = load(pOut, 0.0f);
    p.bypass    = load(pBypass, 0.0f) > 0.5f;

    float* ptrs[2] = { buffer.getWritePointer(0), numOutCh >= 2 ? buffer.getWritePointer(1) : nullptr };
    dsp.process(ptrs, std::min(numInCh, 2), std::min(numOutCh, 2), numSamples, p);
}

int NSBWiretapAudioProcessor::getNumPrograms() { return kNumPresets; }
int NSBWiretapAudioProcessor::getCurrentProgram() { return currentPresetIndex.load(std::memory_order_relaxed); }
void NSBWiretapAudioProcessor::setCurrentProgram(int index) { applyPreset(index); }

const juce::String NSBWiretapAudioProcessor::getProgramName(int index)
{
    if (index >= 0 && index < kNumPresets)
        return juce::String::fromUTF8(kPresets[index].name);
    return {};
}

void NSBWiretapAudioProcessor::changeProgramName(int, const juce::String&) {}

void NSBWiretapAudioProcessor::applyPreset(int index)
{
    if (index < 0 || index >= kNumPresets) return;
    currentPresetIndex.store(index, std::memory_order_relaxed);
    const auto& pr = kPresets[index];
    auto setParam = [&](const char* id, float val) {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(val));
    };
    setParam("phoneModel", static_cast<float>(pr.model));
    setParam("air", pr.air);
    setParam("vocoder", pr.vocoder);
    setParam("crunch", pr.crunch);
    setParam("static", pr.staticAmt);
    setParam("booth", pr.booth);
    setParam("mix", pr.mix);
    setParam("output", pr.outDb);
    setParam("bypass", 0.0f);
}

void NSBWiretapAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("presetIndex", currentPresetIndex.load(std::memory_order_relaxed), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void NSBWiretapAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 0) return;
    if (auto xmlState = getXmlFromBinary(data, sizeInBytes)) {
        if (xmlState->hasTagName(apvts.state.getType())) {
            auto tree = juce::ValueTree::fromXml(*xmlState);
            if (tree.hasProperty("presetIndex"))
                currentPresetIndex.store(static_cast<int>(tree.getProperty("presetIndex")), std::memory_order_relaxed);
            apvts.replaceState(tree);
        }
    }
}

juce::AudioProcessorEditor* NSBWiretapAudioProcessor::createEditor()
{
    return new NSBWiretapAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NSBWiretapAudioProcessor();
}
