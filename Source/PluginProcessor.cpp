#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace mateo;

MateoBusCompressorAudioProcessor::MateoBusCompressorAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MateoBusCompressor", createParameterLayout())
{
    pBlend     = apvts.getRawParameterValue (ID::blend);
    pThreshold = apvts.getRawParameterValue (ID::threshold);
    pRatio     = apvts.getRawParameterValue (ID::ratio);
    pAttack    = apvts.getRawParameterValue (ID::attack);
    pRelease   = apvts.getRawParameterValue (ID::release);
    pMakeup    = apvts.getRawParameterValue (ID::makeup);
    pHpf       = apvts.getRawParameterValue (ID::hpf);
    pLink      = apvts.getRawParameterValue (ID::link);
    pSlam      = apvts.getRawParameterValue (ID::slam);
    pIron      = apvts.getRawParameterValue (ID::iron);
    pCompIn    = apvts.getRawParameterValue (ID::compIn);
    pPower     = apvts.getRawParameterValue (ID::power);

    apvts.state.setProperty ("presetName", "Default", nullptr);
    apvts.state.setProperty ("aiTarget", 0, nullptr);
    apvts.state.setProperty ("aiIntensity", 1, nullptr);
}

MateoBusCompressorAudioProcessor::~MateoBusCompressorAudioProcessor()
{
    aiPool.removeAllJobs (true, 10000);
}

void MateoBusCompressorAudioProcessor::launchAISuggestion (AnalysisResult result, int target, int intensity)
{
    aiReady.store (false);
    aiThinking.store (true);

    aiPool.addJob ([this, r = std::move (result), target, intensity]
    {
        auto sug = AIAssistant::suggest (r, target, intensity);
        {
            const juce::ScopedLock sl (aiLock);
            aiSuggestion = std::move (sug);
        }
        aiThinking.store (false);
        aiReady.store (true);
    });
}

bool MateoBusCompressorAudioProcessor::takeAISuggestion (AIAssistant::Suggestion& out)
{
    if (! aiReady.exchange (false))
        return false;

    const juce::ScopedLock sl (aiLock);
    out = aiSuggestion;
    return true;
}

juce::AudioProcessorValueTreeState::ParameterLayout MateoBusCompressorAudioProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto dbText = [] (float v, int) { return (v > 0.0f ? "+" : "") + String (v, 1) + " dB"; };

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ID::blend, 1 }, "Blend", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
        AudioParameterFloatAttributes().withLabel ("%")
            .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " %"; })));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ID::threshold, 1 }, "Threshold", NormalisableRange<float> (-15.0f, 15.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return (v > 0.0f ? "+" : "") + String (v, 1); })));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::ratio,   1 }, "Ratio",   ratioNames(),   2));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::attack,  1 }, "Attack",  attackNames(),  8));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::release, 1 }, "Release", releaseNames(), kReleaseAutoIndex));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ID::makeup, 1 }, "Make-Up", NormalisableRange<float> (0.0f, 20.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (dbText)));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::hpf, 1 }, "S-C Filter", hpfNames(), 0));

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ID::link,   1 }, "Link",       true));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ID::slam,   1 }, "Slam",       false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ID::iron,   1 }, "Iron",       false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ID::compIn, 1 }, "Compressor", true));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ID::power,  1 }, "Power",      true));

    return layout;
}

bool MateoBusCompressorAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void MateoBusCompressorAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    preparedChannels = juce::jmax (1, juce::jmin (2, getTotalNumOutputChannels()));

    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        (size_t) preparedChannels, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    oversampling->initProcessing ((size_t) juce::jmax (1, samplesPerBlock));

    engine.prepare (sampleRate * 2.0, preparedChannels);
    analyzer.prepare (sampleRate);

    setLatencySamples (juce::roundToInt (oversampling->getLatencyInSamples()));
}

void MateoBusCompressorAudioProcessor::storeMax (std::atomic<float>& a, float v) noexcept
{
    float prev = a.load();
    while (v > prev && ! a.compare_exchange_weak (prev, v)) {}
}

void MateoBusCompressorAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, numSamples);

    const int nCh = juce::jmin (preparedChannels, buffer.getNumChannels());
    if (nCh <= 0 || numSamples == 0 || oversampling == nullptr)
        return;

    // ---- analiza AI + miernik wejścia -------------------------------------------
    const float* inL = buffer.getReadPointer (0);
    const float* inR = buffer.getReadPointer (nCh > 1 ? 1 : 0);
    analyzer.process (inL, inR, numSamples);

    storeMax (meterIn[0], buffer.getMagnitude (0, 0, numSamples));
    storeMax (meterIn[1], buffer.getMagnitude (nCh > 1 ? 1 : 0, 0, numSamples));

    // ---- parametry ------------------------------------------------------------------
    EngineParams p;
    p.blend01       = pBlend->load() * 0.01f;
    p.thresholdKnob = pThreshold->load();
    p.makeupDb      = pMakeup->load();
    p.ratioIdx      = juce::roundToInt (pRatio->load());
    p.attackIdx     = juce::roundToInt (pAttack->load());
    p.releaseIdx    = juce::roundToInt (pRelease->load());
    p.hpfIdx        = juce::roundToInt (pHpf->load());
    p.link          = pLink->load()   > 0.5f;
    p.slam          = pSlam->load()   > 0.5f;
    p.iron          = pIron->load()   > 0.5f;
    p.compIn        = pCompIn->load() > 0.5f;
    p.power         = pPower->load()  > 0.5f;

    // ---- przetwarzanie 2x oversampling ---------------------------------------------
    juce::dsp::AudioBlock<float> block (buffer);
    auto io = block.getSubsetChannelBlock (0, (size_t) nCh);

    auto up = oversampling->processSamplesUp (io);
    engine.process (up, p);
    oversampling->processSamplesDown (io);

    // ---- mierniki wyjścia --------------------------------------------------------------
    meterGR.store (engine.getLastGainReductionDb());
    storeMax (meterOut[0], buffer.getMagnitude (0, 0, numSamples));
    storeMax (meterOut[1], buffer.getMagnitude (nCh > 1 ? 1 : 0, 0, numSamples));
}

juce::AudioProcessorEditor* MateoBusCompressorAudioProcessor::createEditor()
{
    return new MateoBusCompressorAudioProcessorEditor (*this);
}

void MateoBusCompressorAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void MateoBusCompressorAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MateoBusCompressorAudioProcessor();
}
