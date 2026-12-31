#include "PluginEditor.h"
#include <cmath>

namespace
{
    inline constexpr std::array<const char*, 12> kNoteNames {{
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    }};

    void setupKnob (juce::Slider& s, const juce::String& suffix, int decimals)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                               juce::MathConstants<float>::pi * 2.75f,
                               true);
        s.setMouseDragSensitivity (160);
        s.setTextValueSuffix (suffix);
        s.setNumDecimalPlacesToDisplay (decimals);
    }
}

CafeTuneAudioProcessorEditor::CafeTuneAudioProcessorEditor (CafeTuneAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&lnf);
    setResizable (false, false);
    setSize (760, 460); // Tamano exacto 1:1 con la preview web

    // Selectores superiores
    const juce::StringArray keys { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    keyBox.addItemList (keys, 1);
    addAndMakeVisible (keyBox);

    const juce::StringArray scales {
        "Cromatica", "Menor Natural", "Menor Armonica", "Menor Melodica",
        "Pentatonica Menor", "Blues", "Frigia (Modo)", "Dorica (Modo)",
        "Mixolidia (Modo)", "Lidia (Modo)", "Pentatonica Mayor", "Mayor (Jonica)"
    };
    scaleBox.addItemList (scales, 1);
    addAndMakeVisible (scaleBox);

    const juce::StringArray voices {
        "Soprano", "Alto / Tenor", "Tenor", "Baritono", "Low Male", "Rango Completo"
    };
    voiceBox.addItemList (voices, 1);
    addAndMakeVisible (voiceBox);

    addAndMakeVisible (bypassButton);

    // 6 perillas principales
    setupKnob (retuneSlider,   " ms", 0);
    setupKnob (humanizeSlider, " %",  0);
    setupKnob (vibratoSlider,  " %",  0);
    setupKnob (warmthSlider,   " %",  0);
    setupKnob (mixSlider,      " %",  0);
    setupKnob (outputSlider,   " dB", 1);

    retuneSlider.setDoubleClickReturnValue   (true, 35.0);
    humanizeSlider.setDoubleClickReturnValue (true, 30.0);
    vibratoSlider.setDoubleClickReturnValue  (true, 45.0);
    warmthSlider.setDoubleClickReturnValue   (true, 25.0);
    mixSlider.setDoubleClickReturnValue      (true, 100.0);
    outputSlider.setDoubleClickReturnValue   (true, 0.0);

    addAndMakeVisible (retuneSlider);
    addAndMakeVisible (humanizeSlider);
    addAndMakeVisible (vibratoSlider);
    addAndMakeVisible (warmthSlider);
    addAndMakeVisible (mixSlider);
    addAndMakeVisible (outputSlider);

    keyAttachment      = std::make_unique<ComboAttachment>  (audioProcessor.apvts, "key",      keyBox);
    scaleAttachment    = std::make_unique<ComboAttachment>  (audioProcessor.apvts, "scale",    scaleBox);
    voiceAttachment    = std::make_unique<ComboAttachment>  (audioProcessor.apvts, "voice",    voiceBox);
    bypassAttachment   = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "bypass",   bypassButton);

    retuneAttachment   = std::make_unique<SliderAttachment> (audioProcessor.apvts, "retune",   retuneSlider);
    humanizeAttachment = std::make_unique<SliderAttachment> (audioProcessor.apvts, "humanize", humanizeSlider);
    vibratoAttachment  = std::make_unique<SliderAttachment> (audioProcessor.apvts, "vibrato",  vibratoSlider);
    warmthAttachment   = std::make_unique<SliderAttachment> (audioProcessor.apvts, "warmth",   warmthSlider);
    mixAttachment      = std::make_unique<SliderAttachment> (audioProcessor.apvts, "mix",      mixSlider);
    outputAttachment   = std::make_unique<SliderAttachment> (audioProcessor.apvts, "output",   outputSlider);

    centsHistory.fill (0.0f);
    startTimerHz (30); // 30 FPS para mantener el consumo de CPU al minimo
}

CafeTuneAudioProcessorEditor::~CafeTuneAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void CafeTuneAudioProcessorEditor::resized()
{
    // Fila superior (Header: 64px de alto)
    keyBox.setBounds       (184, 17, 74,  30);
    scaleBox.setBounds     (268, 17, 178, 30);
    voiceBox.setBounds     (456, 17, 162, 30);
    bypassButton.setBounds (644, 17, 92,  30);

    // Barra de notas interactiva (y = 242..294)
    noteBarArea = { 24.0f, 244.0f, 712.0f, 50.0f };

    // 6 perillas en la seccion inferior (y = 324..404)
    const int knobSize = 74;
    const int startX   = 44;
    const int stepX    = 119;
    const int knobY    = 322;

    retuneSlider.setBounds   (startX + stepX * 0, knobY, knobSize, knobSize);
    humanizeSlider.setBounds (startX + stepX * 1, knobY, knobSize, knobSize);
    vibratoSlider.setBounds  (startX + stepX * 2, knobY, knobSize, knobSize);
    warmthSlider.setBounds   (startX + stepX * 3, knobY, knobSize, knobSize);
    mixSlider.setBounds      (startX + stepX * 4, knobY, knobSize, knobSize);
    outputSlider.setBounds   (startX + stepX * 5, knobY, knobSize, knobSize);
}

void CafeTuneAudioProcessorEditor::mouseDown (const juce::MouseEvent& event)
{
    if (noteBarArea.contains (event.position))
    {
        const float slotW = noteBarArea.getWidth() / 12.0f;
        const int idx = std::clamp (static_cast<int> ((event.position.x - noteBarArea.getX()) / slotW), 0, 11);
        audioProcessor.toggleNote (idx);
        repaint (noteBarArea.toNearestInt().expanded (2));
    }
}

void CafeTuneAudioProcessorEditor::timerCallback()
{
    const float hz    = audioProcessor.getDetectedHz();
    const float cents = audioProcessor.getCentsError();
    const int note    = audioProcessor.getActiveNote();
    const float level = audioProcessor.getSignalLevel();

    displayHz    = hz;
    displayCents = displayCents * 0.65f + cents * 0.35f;
    displayNote  = note;
    displayLevel = displayLevel * 0.72f + level * 0.28f;

    centsHistory[historyIndex] = (hz > 20.0f) ? std::clamp (cents, -50.0f, 50.0f) : 0.0f;
    historyIndex = (historyIndex + 1) % centsHistory.size();

    repaint();
}

void CafeTuneAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Fondo chasis mate color cafe espresso
    juce::ColourGradient bg (CafePalette::chassisTop, 0.0f, 0.0f,
                             CafePalette::chassisBottom, 0.0f, static_cast<float> (getHeight()), false);
    g.setGradientFill (bg);
    g.fillAll();

    // Borde sutil exterior
    g.setColour (CafePalette::border);
    g.drawRect (getLocalBounds(), 1);

    // Linea divisoria bajo header
    g.setColour (CafePalette::border.withAlpha (0.85f));
    g.drawHorizontalLine (64, 24.0f, 736.0f);

    // Marca CafeTune a la izquierda
    g.setFont (juce::Font (juce::FontOptions ("Georgia", 20.0f, juce::Font::plain)));
    g.setColour (CafePalette::cream);
    g.drawText (juce::String ("Caf") + juce::String::charToString (0x00e9) + "Tune", 24, 14, 140, 24, juce::Justification::centredLeft, false);

    g.setFont (juce::Font (juce::FontOptions ("Segoe UI", 10.5f, juce::Font::plain)));
    g.setColour (CafePalette::hazelnut);
    g.drawText (juce::String ("Vocal Tuner ") + juce::String::charToString (0x00b7) + " VST3", 25, 36, 140, 16, juce::Justification::centredLeft, false);

    // Monitor central de afinacion
    drawPitchMonitor (g, { 24.0f, 82.0f, 712.0f, 144.0f });

    // Barra interactiva de notas (12 teclas)
    drawNoteBar (g, noteBarArea);

    // Divisor sobre las perillas
    g.setColour (CafePalette::border.withAlpha (0.7f));
    g.drawHorizontalLine (310, 24.0f, 736.0f);

    // Etiquetas y valores de las 6 perillas
    drawKnobLabels (g);
}

void CafeTuneAudioProcessorEditor::drawPitchMonitor (juce::Graphics& g, juce::Rectangle<float> area)
{
    g.setColour (CafePalette::well);
    g.fillRoundedRectangle (area, 10.0f);
    g.setColour (CafePalette::border);
    g.drawRoundedRectangle (area, 10.0f, 1.0f);

    // Zona izquierda: Nota detectada + cents
    const auto leftZone = area.withWidth (168.0f).reduced (18.0f, 16.0f);

    g.setFont (juce::Font (juce::FontOptions ("Segoe UI", 11.0f, juce::Font::plain)));
    g.setColour (CafePalette::hazelnut);
    g.drawText ("Nota", static_cast<int> (leftZone.getX()), static_cast<int> (leftZone.getY()), 100, 14, juce::Justification::centredLeft, false);

    const juce::String noteStr = (displayNote >= 0)
        ? juce::String (kNoteNames[static_cast<size_t> (((displayNote % 12) + 12) % 12)]) + juce::String (displayNote / 12 - 1)
        : "--";

    g.setFont (juce::Font (juce::FontOptions ("Georgia", 46.0f, juce::Font::plain)));
    g.setColour (displayNote >= 0 ? CafePalette::cream : CafePalette::mutedText);
    g.drawText (noteStr, static_cast<int> (leftZone.getX()), static_cast<int> (leftZone.getY() + 18.0f), 140, 52, juce::Justification::centredLeft, false);

    const bool inTune = std::fabs (displayCents) < 8.0f && displayNote >= 0;
    const juce::String centsStr = (displayNote >= 0)
        ? ((displayCents >= 0.0f ? "+" : "") + juce::String (static_cast<int> (std::lround (displayCents))) + " cents")
        : "En espera";

    g.setFont (juce::Font (juce::FontOptions ("Consolas", 12.0f, juce::Font::plain)));
    g.setColour (displayNote < 0 ? CafePalette::mutedText : (inTune ? CafePalette::locked : CafePalette::drift));
    g.drawText (centsStr, static_cast<int> (leftZone.getX()), static_cast<int> (leftZone.getBottom() - 26.0f), 140, 18, juce::Justification::centredLeft, false);

    const juce::String hzStr = (displayHz > 20.0f) ? (juce::String (displayHz, 1) + " Hz") : "-- Hz";
    g.setColour (CafePalette::mutedText);
    g.drawText (hzStr, static_cast<int> (leftZone.getX()), static_cast<int> (leftZone.getBottom() - 8.0f), 140, 16, juce::Justification::centredLeft, false);

    // Divisor vertical sutil
    g.setColour (CafePalette::border.withAlpha (0.65f));
    g.drawVerticalLine (static_cast<int> (area.getX() + 174.0f), area.getY() + 16.0f, area.getBottom() - 16.0f);

    // Zona central: Grafica calmada de afinacion
    const auto graph = juce::Rectangle<float> (area.getX() + 194.0f, area.getY() + 20.0f, area.getWidth() - 238.0f, area.getHeight() - 40.0f);
    const float midY = graph.getCentreY();

    // Lineas guia horizontales (-50, 0, +50 cents)
    g.setColour (CafePalette::border.withAlpha (0.45f));
    g.drawHorizontalLine (static_cast<int> (graph.getY()), graph.getX(), graph.getRight());
    g.drawHorizontalLine (static_cast<int> (graph.getBottom()), graph.getX(), graph.getRight());

    g.setColour (CafePalette::accent.withAlpha (0.45f));
    g.drawHorizontalLine (static_cast<int> (midY), graph.getX(), graph.getRight());

    // Trazo suave de historial
    juce::Path trace;
    const size_t count = centsHistory.size();
    for (size_t i = 0; i < count; ++i)
    {
        const size_t idx = (historyIndex + i) % count;
        const float px = graph.getX() + (static_cast<float> (i) / static_cast<float> (count - 1)) * graph.getWidth();
        const float norm = std::clamp (centsHistory[idx] / 50.0f, -1.0f, 1.0f);
        const float py = midY - norm * (graph.getHeight() * 0.46f);
        if (i == 0)
            trace.startNewSubPath (px, py);
        else
            trace.lineTo (px, py);
    }

    g.setColour (displayNote >= 0 ? CafePalette::latte : CafePalette::borderStrong);
    g.strokePath (trace, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Medidor de nivel de entrada (vertical fino a la derecha)
    const auto meter = juce::Rectangle<float> (area.getRight() - 28.0f, area.getY() + 20.0f, 8.0f, area.getHeight() - 40.0f);
    g.setColour (CafePalette::wellInner);
    g.fillRoundedRectangle (meter, 4.0f);

    const float fillNorm = std::clamp (displayLevel * 3.2f, 0.0f, 1.0f);
    if (fillNorm > 0.01f)
    {
        const float fillH = meter.getHeight() * fillNorm;
        g.setColour (CafePalette::accent);
        g.fillRoundedRectangle (meter.getX(), meter.getBottom() - fillH, meter.getWidth(), fillH, 4.0f);
    }
}

void CafeTuneAudioProcessorEditor::drawNoteBar (juce::Graphics& g, juce::Rectangle<float> area)
{
    const uint16_t mask = audioProcessor.getNoteMask();
    const int activePc = (displayNote >= 0) ? ((displayNote % 12) + 12) % 12 : -1;
    const float gap = 6.0f;
    const float cellW = (area.getWidth() - gap * 11.0f) / 12.0f;

    g.setFont (juce::Font (juce::FontOptions ("Segoe UI", 12.5f, juce::Font::bold)));

    for (int i = 0; i < 12; ++i)
    {
        const float x = area.getX() + static_cast<float> (i) * (cellW + gap);
        const juce::Rectangle<float> cell (x, area.getY(), cellW, area.getHeight());
        const bool enabled = (mask & (1u << i)) != 0u;
        const bool isCurrent = (i == activePc);

        if (isCurrent && enabled)
            g.setColour (CafePalette::accent);
        else if (enabled)
            g.setColour (CafePalette::panel);
        else
            g.setColour (CafePalette::well);

        g.fillRoundedRectangle (cell, 7.0f);

        g.setColour (isCurrent ? CafePalette::latte : (enabled ? CafePalette::borderStrong : CafePalette::border.withAlpha (0.5f)));
        g.drawRoundedRectangle (cell, 7.0f, 1.0f);

        g.setColour (isCurrent ? CafePalette::wellInner : (enabled ? CafePalette::cream : CafePalette::mutedText));
        g.drawText (kNoteNames[static_cast<size_t> (i)], cell, juce::Justification::centred, false);
    }
}

void CafeTuneAudioProcessorEditor::drawKnobLabels (juce::Graphics& g)
{
    struct KnobMeta { const juce::Slider* slider; const char* label; juce::String value; };
    const std::array<KnobMeta, 6> items {{
        { &retuneSlider,   "Retune",   juce::String (static_cast<int> (std::lround (retuneSlider.getValue())))   + " ms" },
        { &humanizeSlider, "Humanize", juce::String (static_cast<int> (std::lround (humanizeSlider.getValue()))) + " %"  },
        { &vibratoSlider,  "Vibrato",  juce::String (static_cast<int> (std::lround (vibratoSlider.getValue())))  + " %"  },
        { &warmthSlider,   "Warmth",   juce::String (static_cast<int> (std::lround (warmthSlider.getValue())))   + " %"  },
        { &mixSlider,      "Mix",      juce::String (static_cast<int> (std::lround (mixSlider.getValue())))      + " %"  },
        { &outputSlider,   "Output",   juce::String (outputSlider.getValue(), 1) + " dB" }
    }};

    for (const auto& item : items)
    {
        const auto b = item.slider->getBounds();

        g.setFont (juce::Font (juce::FontOptions ("Segoe UI", 12.0f, juce::Font::bold)));
        g.setColour (CafePalette::cream);
        g.drawText (item.label, b.getX() - 10, b.getBottom() + 2, b.getWidth() + 20, 16, juce::Justification::centred, false);

        g.setFont (juce::Font (juce::FontOptions ("Consolas", 11.5f, juce::Font::plain)));
        g.setColour (CafePalette::hazelnut);
        g.drawText (item.value, b.getX() - 10, b.getBottom() + 19, b.getWidth() + 20, 15, juce::Justification::centred, false);
    }
}
