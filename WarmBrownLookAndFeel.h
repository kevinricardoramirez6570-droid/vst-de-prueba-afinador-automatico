#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

// Paleta exacta 1:1 con la preview web de CafeTune
namespace CafePalette
{
    inline const juce::Colour chassisTop    { 0xFF33251D };
    inline const juce::Colour chassisMid    { 0xFF281D16 };
    inline const juce::Colour chassisBottom { 0xFF241913 };
    inline const juce::Colour panel         { 0xFF32241C };
    inline const juce::Colour panelHover    { 0xFF3A2A21 };
    inline const juce::Colour well          { 0xFF1F1611 };
    inline const juce::Colour wellInner     { 0xFF19110D };
    inline const juce::Colour border        { 0xFF4C382B };
    inline const juce::Colour borderStrong  { 0xFF664C3B };
    inline const juce::Colour accent        { 0xFFC89B72 };
    inline const juce::Colour latte         { 0xFFE4CBB2 };
    inline const juce::Colour cream         { 0xFFF2E9E1 };
    inline const juce::Colour hazelnut      { 0xFFAE9785 };
    inline const juce::Colour mutedText     { 0xFF8A7463 };
    inline const juce::Colour locked        { 0xFF9EB08A };
    inline const juce::Colour drift         { 0xFFD4A373 };
    inline const juce::Colour knobBody      { 0xFF3B2B22 };
    inline const juce::Colour knobRim       { 0xFF553F31 };
}

class WarmBrownLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    WarmBrownLookAndFeel()
    {
        setColour (juce::PopupMenu::backgroundColourId, CafePalette::panel);
        setColour (juce::PopupMenu::textColourId, CafePalette::cream);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, CafePalette::borderStrong);
        setColour (juce::PopupMenu::highlightedTextColourId, CafePalette::cream);

        setColour (juce::ComboBox::backgroundColourId, CafePalette::well);
        setColour (juce::ComboBox::outlineColourId, CafePalette::border);
        setColour (juce::ComboBox::textColourId, CafePalette::cream);
        setColour (juce::ComboBox::arrowColourId, CafePalette::accent);
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool,
                       int, int, int, int, juce::ComboBox& box) override
    {
        const auto bounds = juce::Rectangle<float> (0.5f, 0.5f, width - 1.0f, height - 1.0f);
        g.setColour (box.isEnabled() ? CafePalette::well : CafePalette::wellInner);
        g.fillRoundedRectangle (bounds, 6.0f);

        g.setColour (box.isPopupActive() ? CafePalette::accent : CafePalette::border);
        g.drawRoundedRectangle (bounds, 6.0f, 1.0f);

        // Flecha calmada a la derecha
        const float cx = static_cast<float> (width) - 14.0f;
        const float cy = static_cast<float> (height) * 0.5f;
        juce::Path arrow;
        arrow.startNewSubPath (cx - 4.0f, cy - 2.0f);
        arrow.lineTo (cx, cy + 2.5f);
        arrow.lineTo (cx + 4.0f, cy - 2.0f);
        g.setColour (CafePalette::accent);
        g.strokePath (arrow, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override
    {
        return juce::Font (juce::FontOptions ("Segoe UI", 12.5f, juce::Font::plain));
    }

    juce::Font getPopupMenuFont() override
    {
        return juce::Font (juce::FontOptions ("Segoe UI", 12.5f, juce::Font::plain));
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (10, 1, box.getWidth() - 28, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
        label.setJustificationType (juce::Justification::centredLeft);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        const float size   = static_cast<float> (juce::jmin (width, height));
        const float cx     = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
        const float cy     = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
        const float radius = size * 0.42f;
        const float arcR   = radius + 5.5f;
        const float angle  = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // Pista de fondo del arco
        juce::Path track;
        track.addCentredArc (cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (CafePalette::border);
        g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Arco activo color caramelo
        juce::Path valueArc;
        valueArc.addCentredArc (cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (slider.isEnabled() ? CafePalette::accent : CafePalette::mutedText);
        g.strokePath (valueArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Sombra suave bajo el knob
        g.setColour (juce::Colours::black.withAlpha (0.28f));
        g.fillEllipse (cx - radius, cy - radius + 2.5f, radius * 2.0f, radius * 2.0f);

        // Cuerpo mate color moca/cafe
        juce::ColourGradient bodyGrad (CafePalette::knobBody.brighter (0.12f), cx, cy - radius,
                                       CafePalette::well, cx, cy + radius, false);
        g.setGradientFill (bodyGrad);
        g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        g.setColour (CafePalette::knobRim);
        g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.2f);

        // Anillo interior sutil
        const float innerR = radius * 0.78f;
        g.setColour (CafePalette::cream.withAlpha (0.04f));
        g.drawEllipse (cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, 1.0f);

        // Marca indicadora color crema
        const float ix1 = cx + std::sin (angle) * (radius * 0.30f);
        const float iy1 = cy - std::cos (angle) * (radius * 0.30f);
        const float ix2 = cx + std::sin (angle) * (radius * 0.78f);
        const float iy2 = cy - std::cos (angle) * (radius * 0.78f);

        g.setColour (CafePalette::cream);
        g.drawLine (ix1, iy1, ix2, iy2, 2.2f);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted, bool) override
    {
        const bool isBypassed = button.getToggleState();
        const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);

        g.setColour (isBypassed ? CafePalette::well : CafePalette::panel);
        g.fillRoundedRectangle (bounds, 6.0f);

        g.setColour (shouldDrawButtonAsHighlighted ? CafePalette::accent
                   : (isBypassed ? CafePalette::border : CafePalette::accent.withAlpha (0.55f)));
        g.drawRoundedRectangle (bounds, 6.0f, 1.0f);

        g.setFont (juce::Font (juce::FontOptions ("Segoe UI", 11.5f, juce::Font::bold)));
        g.setColour (isBypassed ? CafePalette::mutedText : CafePalette::cream);
        g.drawText (isBypassed ? "Bypass" : "Activo", bounds, juce::Justification::centred, false);
    }
};
