#pragma once

#include <juce_dsp/juce_dsp.h>
#include "Common/Settings.h"

namespace mateo
{
    // Prosty biquad (RBJ), bez alokacji - bezpieczny w wątku audio
    struct Biquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;

        inline float process (float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }

        void reset() noexcept { z1 = z2 = 0.0f; }

        void setHighPass  (double fs, double f, double q);
        void setPeak      (double fs, double f, double q, double gainDb);
        void setHighShelf (double fs, double f, double q, double gainDb);

    private:
        void setNormalised (double nb0, double nb1, double nb2, double na0, double na1, double na2);
    };

    struct EngineParams
    {
        float thresholdKnob = 0.0f;   // -15 .. +15
        float makeupDb      = 0.0f;   // 0 .. 20
        float blend01       = 1.0f;   // 0 .. 1
        int   ratioIdx      = 2;
        int   attackIdx     = 8;
        int   releaseIdx    = kReleaseAutoIndex;
        int   hpfIdx        = 0;
        bool  link          = true;
        bool  slam          = false;
        bool  iron          = false;
        bool  compIn        = true;
        bool  power         = true;
    };

    // Silnik kompresora typu "quad VCA bus comp".
    // Pracuje w domenie nadpróbkowanej (2x) - patrz PluginProcessor.
    class BusCompEngine
    {
    public:
        void prepare (double sampleRate, int numChannels);
        void reset();
        void process (juce::dsp::AudioBlock<float>& block, const EngineParams& p) noexcept;

        float getLastGainReductionDb() const noexcept { return lastBlockGR; }

        // charakterystyka statyczna (dB redukcji) - używana też w testach
        static float staticGainReduction (float levelDb, float thresholdDb, float ratio) noexcept;

        static constexpr float kKneeDb        = 4.0f;
        static constexpr float kSlamDrive     = 2.0f;      // +6 dB w VCA
        static constexpr float kSlamSat       = 1.25f;
        static constexpr float kSlamOutTrimDb = -4.5f;
        static constexpr float kIronDrive     = 1.4f;
        static constexpr float kIronEven      = 0.03f;

    private:
        float ironProcess (int ch, float x) noexcept;
        void  updateHpf (int idx);

        double fs = 88200.0;
        int    channels = 2;

        juce::SmoothedValue<float> thrS, mkS, blendS, compInS, slamS, ironS, powerS;

        float env[2]     { 0.0f, 0.0f };
        float envFast[2] { 0.0f, 0.0f };
        float envSlow[2] { 0.0f, 0.0f };

        int    currentHpf = -1;
        Biquad scHpf[2];

        float  ironLp[2] { 0.0f, 0.0f };
        float  ironLpCoef = 0.01f;
        Biquad ironDc[2], ironBump[2], ironShelf[2];

        float lastBlockGR = 0.0f;
    };
}
