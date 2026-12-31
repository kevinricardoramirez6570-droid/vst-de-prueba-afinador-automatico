#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PitchDSP.h"
#include <atomic>

class CafeTuneAudioProcessor final : public juce::AudioProcessor
{
public:
    CafeTuneAudioProcessor();
    ~CafeTuneAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    void resetNoteMaskToScale (int keyIndex, int scaleIndex) noexcept;
    void toggleNote (int pitchClass) noexcept;
    uint16_t getNoteMask() const noexcept { return noteMask.load (std::memory_order_relaxed); }

    float getDetectedHz() const noexcept  { return dsp.detectedHz.load (std::memory_order_relaxed); }
    float getTargetHz() const noexcept    { return dsp.targetHz.load (std::memory_order_relaxed); }
    float getCentsError() const noexcept  { return dsp.centsError.load (std::memory_order_relaxed); }
    int   getActiveNote() const noexcept  { return dsp.activeNote.load (std::memory_order_relaxed); }
    float getSignalLevel() const noexcept { return dsp.signalLevel.load (std::memory_order_relaxed); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    CafeDSP::LowCpuPitchEngine dsp;

    std::atomic<uint16_t> noteMask { 0b010110101101u };
    int lastKey   = 0;
    int lastScale = 1;

    std::atomic<float>* keyParam      = nullptr;
    std::atomic<float>* scaleParam    = nullptr;
    std::atomic<float>* voiceParam    = nullptr;
    std::atomic<float>* bypassParam   = nullptr;
    std::atomic<float>* retuneParam   = nullptr;
    std::atomic<float>* humanizeParam = nullptr;
    std::atomic<float>* vibratoParam  = nullptr;
    std::atomic<float>* warmthParam   = nullptr;
    std::atomic<float>* mixParam      = nullptr;
    std::atomic<float>* outputParam   = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CafeTuneAudioProcessor)
};
