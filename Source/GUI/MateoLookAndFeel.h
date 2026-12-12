#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace mateo
{
    struct Palette
    {
        static inline const juce::Colour pinkLight  { 0xffff9ccd };
        static inline const juce::Colour pink       { 0xfff2669f };
        static inline const juce::Colour pinkDeep   { 0xffc8407f };
        static inline const juce::Colour pinkGlow   { 0xffff4fa3 };
        static inline const juce::Colour ink        { 0xff2b0f1f };
        static inline const juce::Colour graphite   { 0xff19151a };
        static inline const juce::Colour graphite2  { 0xff2a2328 };
        static inline const juce::Colour textLight  { 0xffeee6ea };
        static inline const juce::Colour textDim    { 0xffa8979f };
    };

    juce::Font mateoFont (float height, bool bold = false);

    // Srebrne pokrętło 3D (wspólne dla wszystkich wtyczek Mateo)
    void drawSilverKnob (juce::Graphics& g, juce::Point<float> centre, float radius, float angle, bool highlighted);

    // Okrągłe logo "M"
    void drawMLogo (juce::Graphics& g, juce::Rectangle<float> area);

    void drawScrew (juce::Graphics& g, juce::Point<float> centre, float radius, float angle);

    class MateoLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        MateoLookAndFeel();

        void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                               float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;

        void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                           int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
        juce::Font getComboBoxFont (juce::ComboBox&) override;
        void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
        juce::Font getPopupMenuFont() override;

        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                                   bool isMouseOverButton, bool isButtonDown) override;
        juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;

        void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>& tip,
                         const juce::Rectangle<float>& body) override;
        juce::Font getSliderPopupFont (juce::Slider&) override;
        int getSliderPopupPlacement (juce::Slider&) override;

        void drawTooltip (juce::Graphics&, const juce::String& text, int width, int height) override;
        juce::Rectangle<int> getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos,
                                               juce::Rectangle<int> parentArea) override;
    };
}
