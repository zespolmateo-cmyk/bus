#pragma once

#include <juce_core/juce_core.h>

// Wspólne stałe i struktury Mateo Bus Compressor

#define PL(text) juce::String::fromUTF8 (text)

namespace mateo
{
    // ---- wartości przełączanych pokręteł (jak w analogu) -----------------
    constexpr float kRatios[]   = { 1.5f, 2.0f, 4.0f, 6.0f, 8.0f, 10.0f };
    constexpr float kAttackMs[] = { 0.1f, 0.2f, 0.3f, 0.6f, 1.0f, 2.0f, 3.0f, 6.0f, 10.0f, 30.0f };
    constexpr float kReleaseS[] = { 0.03f, 0.05f, 0.1f, 0.2f, 0.3f, 0.4f, 0.6f, 0.9f, 1.2f, 1.5f };
    constexpr int   kReleaseAutoIndex = 10;
    constexpr float kHpfHz[]    = { 0.0f, 60.0f, 80.0f, 120.0f, 200.0f, 320.0f };

    constexpr int kNumRatios   = 6;
    constexpr int kNumAttacks  = 10;
    constexpr int kNumReleases = 11;
    constexpr int kNumHpf      = 6;

    // pozycja "0" na skali THRESHOLD odpowiada -14 dBFS w detektorze
    constexpr float kThresholdOffsetDb = -14.0f;

    inline juce::StringArray ratioNames()   { return { "1.5:1", "2:1", "4:1", "6:1", "8:1", "10:1" }; }
    inline juce::StringArray attackNames()  { return { "0.1 ms", "0.2 ms", "0.3 ms", "0.6 ms", "1 ms", "2 ms", "3 ms", "6 ms", "10 ms", "30 ms" }; }
    inline juce::StringArray releaseNames() { return { "0.03 s", "0.05 s", "0.1 s", "0.2 s", "0.3 s", "0.4 s", "0.6 s", "0.9 s", "1.2 s", "1.5 s", "Auto" }; }
    inline juce::StringArray hpfNames()     { return { "OFF", "60 Hz", "80 Hz", "120 Hz", "200 Hz", "320 Hz" }; }

    namespace ID
    {
        inline constexpr const char* blend     = "blend";
        inline constexpr const char* threshold = "threshold";
        inline constexpr const char* ratio     = "ratio";
        inline constexpr const char* attack    = "attack";
        inline constexpr const char* release   = "release";
        inline constexpr const char* makeup    = "makeup";
        inline constexpr const char* hpf       = "schpf";
        inline constexpr const char* link      = "link";
        inline constexpr const char* slam      = "slam";
        inline constexpr const char* iron      = "iron";
        inline constexpr const char* compIn    = "compin";
        inline constexpr const char* power     = "power";
    }

    // Komplet ustawień (preset). POWER nie należy do presetu.
    struct CompSettings
    {
        float blend     = 100.0f;   // %
        float threshold = 0.0f;     // -15 .. +15
        float makeup    = 0.0f;     // 0 .. +20 dB
        int   ratio     = 2;        // indeks kRatios
        int   attack    = 8;        // indeks kAttackMs
        int   release   = kReleaseAutoIndex;
        int   hpf       = 0;        // indeks kHpfHz
        bool  link      = true;
        bool  slam      = false;
        bool  iron      = false;
        bool  compIn    = true;

        static CompSettings make (float blend, float thr, float mk, int ratio, int att, int rel, int hpf,
                                  bool link = true, bool slam = false, bool iron = false)
        {
            CompSettings s;
            s.blend = blend; s.threshold = thr; s.makeup = mk;
            s.ratio = ratio; s.attack = att; s.release = rel; s.hpf = hpf;
            s.link = link; s.slam = slam; s.iron = iron; s.compIn = true;
            return s;
        }
    };
}
