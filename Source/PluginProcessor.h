#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include "Common/Settings.h"
#include "DSP/BusCompEngine.h"
#include "AI/AIAnalyzer.h"
#include "AI/AIAssistant.h"
#include "Presets/PresetManager.h"

class MateoBusCompressorAudioProcessor : public juce::AudioProcessor
{
public:
    MateoBusCompressorAudioProcessor();
    ~MateoBusCompressorAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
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

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState apvts;
    mateo::PresetManager presets { apvts };
    mateo::AIAnalyzer analyzer;

    // AI: obliczenia w tle (symulacja kompresora na nagranym fragmencie)
    void launchAISuggestion (mateo::AnalysisResult result, int target, int intensity);
    bool isAIThinking() const noexcept { return aiThinking.load(); }
    bool takeAISuggestion (mateo::AIAssistant::Suggestion& out);

    // mierniki (czytane przez GUI)
    std::atomic<float> meterGR { 0.0f };
    std::atomic<float> meterIn[2]  { { 0.0f }, { 0.0f } };
    std::atomic<float> meterOut[2] { { 0.0f }, { 0.0f } };

private:
    static void storeMax (std::atomic<float>& a, float v) noexcept;

    juce::ThreadPool aiPool { juce::ThreadPoolOptions{}.withNumberOfThreads (1).withThreadName ("Mateo AI") };
    juce::CriticalSection aiLock;
    mateo::AIAssistant::Suggestion aiSuggestion;
    std::atomic<bool> aiThinking { false }, aiReady { false };

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    mateo::BusCompEngine engine;
    int preparedChannels = 0;

    std::atomic<float>* pBlend = nullptr;
    std::atomic<float>* pThreshold = nullptr;
    std::atomic<float>* pRatio = nullptr;
    std::atomic<float>* pAttack = nullptr;
    std::atomic<float>* pRelease = nullptr;
    std::atomic<float>* pMakeup = nullptr;
    std::atomic<float>* pHpf = nullptr;
    std::atomic<float>* pLink = nullptr;
    std::atomic<float>* pSlam = nullptr;
    std::atomic<float>* pIron = nullptr;
    std::atomic<float>* pCompIn = nullptr;
    std::atomic<float>* pPower = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MateoBusCompressorAudioProcessor)
};
