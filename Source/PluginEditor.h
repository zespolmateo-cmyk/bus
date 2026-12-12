#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "GUI/MateoLookAndFeel.h"
#include "GUI/Components.h"
#include "AI/AIAssistant.h"

class MateoBusCompressorAudioProcessorEditor : public juce::AudioProcessorEditor,
                                               private juce::Timer
{
public:
    explicit MateoBusCompressorAudioProcessorEditor (MateoBusCompressorAudioProcessor&);
    ~MateoBusCompressorAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int baseWidth  = 1400;
    static constexpr int baseHeight = 470;

private:
    // Panel z opisem działania AI
    class InfoPanel : public juce::Component
    {
    public:
        void setText (const juce::String& t) { text = t; repaint(); }
        void paint (juce::Graphics&) override;
    private:
        juce::String text;
    };

    void timerCallback() override;
    void renderBackground();
    void layoutAt (juce::Component& c, float x, float y, float w, float h);

    void refreshPresetList();
    void onPresetChosen();
    void stepPreset (int delta);
    void savePreset();
    void loadPresetFile();
    void toggleAB();

    void startOrStopAI();
    void handleAIResult (const mateo::AIAssistant::Suggestion& sug);
    void undoAI();

    MateoBusCompressorAudioProcessor& proc;
    mateo::MateoLookAndFeel lnf;
    juce::Image background;
    float scale = 1.0f;

    // panel główny
    mateo::KnobUnit blend, threshold, ratio, attack, release, makeup, schpf;
    mateo::LeverSwitch link { "LINK" }, slam { "SLAM" };
    mateo::IllumButton iron { "IRON", "IN" }, compIn { "COMPRESSOR", "IN" }, power { "POWER", "ON", true };
    mateo::GRMeter grMeter;
    mateo::LevelMeter inMeter { "IN" }, outMeter { "OUT" };

    // nagłówek - presety
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE" }, loadButton { "LOAD" }, abButton { "A/B" };
    juce::ComboBox presetBox;

    // AI
    juce::ComboBox aiTarget, aiIntensity;
    mateo::AIButton aiButton;
    juce::TextButton undoButton { "UNDO" }, initButton { "INIT" };
    InfoPanel aiInfo;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<ButtonAttachment>> buttonAttachments;

    std::unique_ptr<juce::FileChooser> chooser;
    juce::TooltipWindow tooltipWindow { this, 700 };

    mateo::CompSettings undoSettings, abSlot, aiLastSettings;
    juce::String undoName, aiLastName;
    bool hasUndo = false, abInitialised = false, hasAiPreset = false, wasRunning = false;

    static constexpr int aiPresetId = 900;
    static constexpr int userPresetBaseId = 1001;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MateoBusCompressorAudioProcessorEditor)
};
