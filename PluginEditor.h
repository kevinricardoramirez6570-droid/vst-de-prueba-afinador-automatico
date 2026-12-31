#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "WarmBrownLookAndFeel.h"
#include <array>

class CafeTuneAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                           private juce::Timer
{
public:
    explicit CafeTuneAudioProcessorEditor (CafeTuneAudioProcessor&);
    ~CafeTuneAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& event) override;

private:
    void timerCallback() override;
    void drawPitchMonitor (juce::Graphics& g, juce::Rectangle<float> area);
    void drawNoteBar (juce::Graphics& g, juce::Rectangle<float> area);
    void drawKnobLabels (juce::Graphics& g);

    CafeTuneAudioProcessor& audioProcessor;
    WarmBrownLookAndFeel lnf;

    // Controles (declarados ANTES de los attachments para destruccion segura)
    juce::ComboBox keyBox;
    juce::ComboBox scaleBox;
    juce::ComboBox voiceBox;
    juce::ToggleButton bypassButton;

    juce::Slider retuneSlider;
    juce::Slider humanizeSlider;
    juce::Slider vibratoSlider;
    juce::Slider warmthSlider;
    juce::Slider mixSlider;
    juce::Slider outputSlider;

    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;

    std::unique_ptr<ComboAttachment>  keyAttachment;
    std::unique_ptr<ComboAttachment>  scaleAttachment;
    std::unique_ptr<ComboAttachment>  voiceAttachment;
    std::unique_ptr<ButtonAttachment> bypassAttachment;

    std::unique_ptr<SliderAttachment> retuneAttachment;
    std::unique_ptr<SliderAttachment> humanizeAttachment;
    std::unique_ptr<SliderAttachment> vibratoAttachment;
    std::unique_ptr<SliderAttachment> warmthAttachment;
    std::unique_ptr<SliderAttachment> mixAttachment;
    std::unique_ptr<SliderAttachment> outputAttachment;

    // Historial de afinacion para grafica calmada
    std::array<float, 112> centsHistory {};
    size_t historyIndex = 0;

    float displayHz    = 0.0f;
    float displayCents = 0.0f;
    int   displayNote  = -1;
    float displayLevel = 0.0f;

    juce::Rectangle<float> noteBarArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CafeTuneAudioProcessorEditor)
};
