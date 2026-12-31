#include "PluginProcessor.h"
#include "PluginEditor.h"

CafeTuneAudioProcessor::CafeTuneAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    keyParam      = apvts.getRawParameterValue ("key");
    scaleParam    = apvts.getRawParameterValue ("scale");
    voiceParam    = apvts.getRawParameterValue ("voice");
    bypassParam   = apvts.getRawParameterValue ("bypass");
    retuneParam   = apvts.getRawParameterValue ("retune");
    humanizeParam = apvts.getRawParameterValue ("humanize");
    vibratoParam  = apvts.getRawParameterValue ("vibrato");
    warmthParam   = apvts.getRawParameterValue ("warmth");
    mixParam      = apvts.getRawParameterValue ("mix");
    outputParam   = apvts.getRawParameterValue ("output");

    resetNoteMaskToScale (0, 1); // C Natural Minor por defecto
}

juce::AudioProcessorValueTreeState::ParameterLayout CafeTuneAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    juce::StringArray keys { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    juce::StringArray scales {
        "Chromatic",
        "Natural Minor",
        "Harmonic Minor",
        "Melodic Minor",
        "Minor Pentatonic",
        "Blues",
        "Phrygian",
        "Dorian",
        "Mixolydian",
        "Lydian",
        "Major Pentatonic",
        "Major"
    };
    juce::StringArray voices {
        "Soprano",
        "Alto / Tenor",
        "Tenor",
        "Baritone",
        "Low Male",
        "Full Range"
    };

    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "key", 1 },   "Key",   keys,   0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "scale", 1 }, "Scale", scales, 1));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "voice", 1 }, "Voice", voices, 1));
    layout.add (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "bypass", 1 }, "Bypass", false));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "retune", 1 }, "Retune Speed",
        juce::NormalisableRange<float> (0.0f, 250.0f, 1.0f), 35.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "humanize", 1 }, "Humanize",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 30.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "vibrato", 1 }, "Vibrato",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 45.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "warmth", 1 }, "Warmth",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 25.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mix", 1 }, "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output", 1 }, "Output",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));

    return layout;
}

void CafeTuneAudioProcessor::resetNoteMaskToScale (int keyIndex, int scaleIndex) noexcept
{
    const int k = std::clamp (keyIndex, 0, 11);
    const int s = std::clamp (scaleIndex, 0, static_cast<int> (CafeDSP::kScales.size()) - 1);
    const uint16_t mask = CafeDSP::rotateScaleMask (CafeDSP::kScales[static_cast<size_t> (s)].mask, k);
    noteMask.store (mask, std::memory_order_relaxed);
    lastKey = k;
    lastScale = s;
}

void CafeTuneAudioProcessor::toggleNote (int pitchClass) noexcept
{
    if (pitchClass < 0 || pitchClass >= 12)
        return;

    const uint16_t bit = static_cast<uint16_t> (1u << pitchClass);
    const uint16_t current = noteMask.load (std::memory_order_relaxed);
    uint16_t updated = static_cast<uint16_t> (current ^ bit);
    if ((updated & 0x0FFFu) == 0u)
        updated = current; // Evita dejar todas las notas apagadas
    noteMask.store (updated, std::memory_order_relaxed);
}

void CafeTuneAudioProcessor::prepareToPlay (double sampleRate, int)
{
    dsp.prepare (sampleRate);
}

void CafeTuneAudioProcessor::releaseResources()
{
    dsp.reset();
}

bool CafeTuneAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainInputChannelSet() != out)
        return false;

    return true;
}

void CafeTuneAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused (midiMessages);

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = getTotalNumInputChannels();

    for (int ch = numChannels; ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    if (numSamples <= 0 || numChannels <= 0)
        return;

    const int curKey   = static_cast<int> (std::lround (keyParam->load (std::memory_order_relaxed)));
    const int curScale = static_cast<int> (std::lround (scaleParam->load (std::memory_order_relaxed)));

    if (curKey != lastKey || curScale != lastScale)
        resetNoteMaskToScale (curKey, curScale);

    CafeDSP::LowCpuPitchEngine::Params p;
    p.voiceIndex = static_cast<int> (std::lround (voiceParam->load (std::memory_order_relaxed)));
    p.noteMask   = noteMask.load (std::memory_order_relaxed);
    p.bypass     = bypassParam->load (std::memory_order_relaxed) > 0.5f;
    p.retuneMs   = retuneParam->load (std::memory_order_relaxed);
    p.humanize   = humanizeParam->load (std::memory_order_relaxed) * 0.01f;
    p.vibrato    = vibratoParam->load (std::memory_order_relaxed) * 0.01f;
    p.warmth     = warmthParam->load (std::memory_order_relaxed) * 0.01f;
    p.mix        = mixParam->load (std::memory_order_relaxed) * 0.01f;
    p.outputGain = std::pow (10.0f, outputParam->load (std::memory_order_relaxed) / 20.0f);

    float* left  = buffer.getWritePointer (0);
    float* right = (buffer.getNumChannels() > 1) ? buffer.getWritePointer (1) : nullptr;
    dsp.processBlock (left, right, numSamples, p);
}

void CafeTuneAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("customNoteMask", static_cast<int> (noteMask.load (std::memory_order_relaxed)), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CafeTuneAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            const int savedMask = static_cast<int> (vt.getProperty ("customNoteMask", -1));
            apvts.replaceState (vt);

            lastKey   = static_cast<int> (std::lround (keyParam->load (std::memory_order_relaxed)));
            lastScale = static_cast<int> (std::lround (scaleParam->load (std::memory_order_relaxed)));

            if (savedMask > 0 && savedMask <= 0x0FFF)
                noteMask.store (static_cast<uint16_t> (savedMask), std::memory_order_relaxed);
            else
                resetNoteMaskToScale (lastKey, lastScale);
        }
    }
}

juce::AudioProcessorEditor* CafeTuneAudioProcessor::createEditor()
{
    return new CafeTuneAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CafeTuneAudioProcessor();
}
