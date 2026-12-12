#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "MateoLookAndFeel.h"

namespace mateo
{
    // Pokrętło z tytułem, skalą wokół i okienkiem wartości
    class KnobUnit : public juce::Component
    {
    public:
        KnobUnit (const juce::String& title, juce::StringArray scaleLabels,
                  std::vector<float> labelPositions, std::vector<float> dotPositions);

        void paint (juce::Graphics&) override;
        void resized() override;

        juce::Slider slider;

        static constexpr float baseWidth  = 102.0f;
        static constexpr float baseHeight = 170.0f;

    private:
        juce::String title;
        juce::StringArray labels;
        std::vector<float> labelPos, dotPos;

        float u() const { return (float) getWidth() / baseWidth; }
        juce::Point<float> knobCentre() const { return { getWidth() * 0.5f, 86.0f * u() }; }
        static constexpr float knobRadius = 29.0f;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KnobUnit)
    };

    // Przełącznik dźwigniowy (LINK, SLAM)
    class LeverSwitch : public juce::Button
    {
    public:
        explicit LeverSwitch (const juce::String& plateText);
        void paintButton (juce::Graphics&, bool over, bool down) override;
    };

    // Podświetlany kwadratowy przycisk (IRON, COMPRESSOR, POWER)
    class IllumButton : public juce::Button
    {
    public:
        IllumButton (const juce::String& name, const juce::String& capText, bool isPower = false);
        void paintButton (juce::Graphics&, bool over, bool down) override;

    private:
        juce::String cap;
        bool power;
    };

    // Analogowy miernik redukcji wzmocnienia z podświetleniem
    class GRMeter : public juce::Component
    {
    public:
        void setGainReduction (float db);
        void paint (juce::Graphics&) override;

    private:
        float needle = 0.0f;   // dB (wygładzone)
        float readout = 0.0f;
    };

    // Miernik LED L/R (IN / OUT)
    class LevelMeter : public juce::Component
    {
    public:
        explicit LevelMeter (const juce::String& label);
        void pushLevels (float linL, float linR);
        void paint (juce::Graphics&) override;

    private:
        juce::String label;
        float level[2] { -60.0f, -60.0f };
        float hold[2]  { -60.0f, -60.0f };
        int   holdTicks[2] { 0, 0 };
    };

    // Przycisk AI z paskiem postępu
    class AIButton : public juce::Button
    {
    public:
        AIButton();
        void setProgress (float p, bool running, bool thinking);
        void paintButton (juce::Graphics&, bool over, bool down) override;

    private:
        float progress = 0.0f;
        bool  running = false, thinking = false;
        float pulse = 0.0f;
    };
}
