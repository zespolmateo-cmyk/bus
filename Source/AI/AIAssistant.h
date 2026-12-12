#pragma once

#include "AIAnalyzer.h"
#include "Common/Settings.h"

namespace mateo
{
    // Dobiera ustawienia kompresora na podstawie analizy sygnału i wybranego celu.
    class AIAssistant
    {
    public:
        enum Target { mixBus = 0, drumBus, leadVocal, backingVocals, vocalBus, bass, instruments, mastering, punch, slamCrush, numTargets };
        enum Intensity { light = 0, medium, heavy, numIntensities };

        static juce::StringArray targetNames();
        static juce::StringArray intensityNames();

        struct Suggestion
        {
            CompSettings settings;
            juce::String name;          // nazwa presetu AI
            juce::String explanation;   // opis po polsku
            float expectedGrDb = 0.0f;
        };

        static Suggestion suggest (const AnalysisResult& r, int target, int intensity);
    };
}
