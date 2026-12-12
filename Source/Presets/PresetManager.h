#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Common/Settings.h"

namespace mateo
{
    struct FactoryPreset
    {
        juce::String name;
        juce::String category;
        CompSettings settings;
    };

    // Presety fabryczne + presety użytkownika (pliki .mbcpreset w Dokumentach)
    class PresetManager
    {
    public:
        explicit PresetManager (juce::AudioProcessorValueTreeState& state);

        int getNumFactory() const                      { return factory.size(); }
        const FactoryPreset& getFactory (int i) const  { return factory.getReference (i); }

        static juce::File getUserFolder();
        juce::Array<juce::File> getUserPresets() const;

        CompSettings capture() const;
        void apply (const CompSettings& s);

        void loadFactory (int index);
        bool loadUser (const juce::File& file);
        bool saveUser (const juce::File& file);

        juce::String getCurrentName() const;
        void setCurrentName (const juce::String& name);

        static constexpr const char* fileExtension = ".mbcpreset";

    private:
        void setParam (const char* id, float value);
        juce::AudioProcessorValueTreeState& apvts;
        juce::Array<FactoryPreset> factory;
    };
}
