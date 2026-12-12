#include "AIAssistant.h"
#include "DSP/BusCompEngine.h"
#include <cmath>
#include <algorithm>

namespace mateo
{
    namespace
    {
        struct Profile
        {
            float gr[3];       // docelowa redukcja (dB) dla Light / Medium / Heavy
            int   ratio[3];    // indeks ratio
            int   attack;      // indeks attack
            int   release;     // indeks release (10 = Auto)
            float blend[3];    // %
            int   hpf;         // indeks filtra S-C
            bool  iron;
            bool  slam;
        };

        //                         GR (L/M/H)        ratio      att rel  blend (L/M/H)       hpf  iron   slam
        const Profile profiles[] = {
            /* Mix Bus        */ { { 1.5f, 3.0f, 5.0f }, { 1, 1, 2 }, 8, 10, { 100, 100, 100 }, 1, false, false },
            /* Drum Bus       */ { { 3.0f, 6.0f, 10.f }, { 2, 2, 5 }, 8,  3, { 100,  80,  55 }, 2, true,  false },
            /* Lead Vocal     */ { { 2.0f, 4.0f, 7.0f }, { 1, 2, 2 }, 6, 10, { 100, 100, 100 }, 3, false, false },
            /* Backing Vocals */ { { 3.0f, 5.0f, 8.0f }, { 2, 2, 3 }, 5, 10, { 100, 100, 100 }, 4, false, false },
            /* Vocal Bus      */ { { 1.5f, 3.0f, 5.0f }, { 1, 1, 2 }, 7, 10, { 100, 100, 100 }, 3, false, false },
            /* Bass           */ { { 2.0f, 4.0f, 7.0f }, { 2, 2, 3 }, 7,  5, { 100, 100, 100 }, 0, true,  false },
            /* Instruments    */ { { 1.5f, 3.0f, 5.0f }, { 1, 2, 2 }, 8, 10, { 100, 100, 100 }, 2, false, false },
            /* Mastering      */ { { 1.0f, 2.0f, 3.5f }, { 0, 1, 1 }, 9, 10, { 100, 100, 100 }, 1, false, false },
            /* Punch          */ { { 3.0f, 5.0f, 8.0f }, { 2, 2, 3 }, 9,  2, { 100, 100, 100 }, 2, true,  false },
            /* Slam / Crush   */ { { 6.0f, 10.f, 15.f }, { 5, 5, 5 }, 0,  2, {  70,  55,  45 }, 2, true,  true  },
        };

        juce::String num (float v, int decimals = 1)
        {
            return juce::String (v, decimals);
        }

        juce::String signedDb (float v)
        {
            return (v > 0.0f ? "+" : "") + juce::String (v, 1) + " dB";
        }

        struct SimStats { float grP90 = 0.0f; float inRmsDb = -100.0f; float outRmsDb = -100.0f; bool valid = false; };

        // Symulacja kompresora na nagranym fragmencie (ten sam silnik co w audio)
        SimStats simulate (const AnalysisResult& r, const CompSettings& s, float thresholdKnob, float makeupDb)
        {
            SimStats st;
            const size_t n = std::min (r.left.size(), r.right.size());
            const int chunk = std::max (32, (int) (r.sampleRate * 0.01));
            const size_t skip = (size_t) (0.3 * r.sampleRate);
            if (n < skip + (size_t) chunk * 20)
                return st;

            BusCompEngine eng;
            eng.prepare (r.sampleRate, 2);

            EngineParams p;
            p.thresholdKnob = thresholdKnob;
            p.makeupDb      = makeupDb;
            p.blend01       = s.blend * 0.01f;
            p.ratioIdx      = s.ratio;
            p.attackIdx     = s.attack;
            p.releaseIdx    = s.release;
            p.hpfIdx        = s.hpf;
            p.link          = s.link;
            p.slam          = s.slam;
            p.iron          = s.iron;
            p.compIn        = true;
            p.power         = true;

            std::vector<float> L ((size_t) chunk), R ((size_t) chunk), grs;
            grs.reserve (n / (size_t) chunk + 1);
            double inSq = 0.0, outSq = 0.0;

            for (size_t pos = 0; pos < n; pos += (size_t) chunk)
            {
                const int len = (int) std::min ((size_t) chunk, n - pos);
                std::copy (r.left.begin()  + (std::ptrdiff_t) pos, r.left.begin()  + (std::ptrdiff_t) (pos + (size_t) len), L.begin());
                std::copy (r.right.begin() + (std::ptrdiff_t) pos, r.right.begin() + (std::ptrdiff_t) (pos + (size_t) len), R.begin());

                const bool measure = pos >= skip;
                if (measure)
                    for (int i = 0; i < len; ++i)
                        inSq += (double) L[(size_t) i] * L[(size_t) i] + (double) R[(size_t) i] * R[(size_t) i];

                float* ptrs[2] = { L.data(), R.data() };
                juce::dsp::AudioBlock<float> block (ptrs, 2, (size_t) len);
                eng.process (block, p);

                if (measure)
                {
                    for (int i = 0; i < len; ++i)
                        outSq += (double) L[(size_t) i] * L[(size_t) i] + (double) R[(size_t) i] * R[(size_t) i];
                    grs.push_back (eng.getLastGainReductionDb());
                }
            }

            if (grs.empty())
                return st;

            std::sort (grs.begin(), grs.end());
            st.grP90    = grs[std::min (grs.size() - 1, (size_t) ((double) grs.size() * 0.9))];
            st.inRmsDb  = (float) (10.0 * std::log10 (std::max (inSq,  1.0e-12)));
            st.outRmsDb = (float) (10.0 * std::log10 (std::max (outSq, 1.0e-12)));
            st.valid = true;
            return st;
        }

        bool isVocal (int t)
        {
            return t == AIAssistant::leadVocal || t == AIAssistant::backingVocals || t == AIAssistant::vocalBus;
        }
    }

    juce::StringArray AIAssistant::targetNames()
    {
        return { "Mix Bus", "Drum Bus", "Lead Vocal", "Backing Vocals", "Vocal Bus",
                 "Bass", "Guitars / Keys", "Mastering", "Punch", "Slam / Crush" };
    }

    juce::StringArray AIAssistant::intensityNames()
    {
        return { "Light", "Medium", "Heavy" };
    }

    AIAssistant::Suggestion AIAssistant::suggest (const AnalysisResult& r, int target, int intensity)
    {
        target    = juce::jlimit (0, (int) numTargets - 1, target);
        intensity = juce::jlimit (0, (int) numIntensities - 1, intensity);

        const Profile& pr = profiles[target];
        Suggestion out;
        CompSettings s;

        juce::StringArray why;

        // ---- ratio / blend / kolor ---------------------------------------------
        s.ratio  = pr.ratio[intensity];
        s.blend  = pr.blend[intensity];
        s.iron   = pr.iron;
        s.slam   = pr.slam;
        s.compIn = true;
        s.link   = true;

        // ---- attack zależny od transjentów -------------------------------------
        s.attack = pr.attack;
        const bool transientTarget = target == mixBus || target == drumBus || target == mastering
                                  || target == punch  || target == instruments;
        if (r.crestDb > 15.0f && transientTarget)
        {
            s.attack = juce::jmin (s.attack + 1, kNumAttacks - 1);
            why.add (PL ("dużo transjentów (crest ") + num (r.crestDb) + PL (" dB) → wolniejszy atak, żeby nie zabić uderzenia"));
        }
        else if (r.crestDb < 8.0f && isVocal (target))
        {
            s.attack = juce::jmax (s.attack - 1, 0);
            why.add (PL ("gęsty, wyrównany sygnał → szybszy atak"));
        }

        // ---- release zależny od tempa transjentów ------------------------------
        s.release = pr.release;
        if (s.release != kReleaseAutoIndex)
        {
            if      (r.onsetsPerSec > 5.0f) s.release = 2;   // 0.1 s
            else if (r.onsetsPerSec > 3.0f) s.release = 3;   // 0.2 s
            else if (r.onsetsPerSec > 1.5f) s.release = 4;   // 0.3 s
            else                            s.release = 6;   // 0.6 s
            why.add (PL ("tempo transjentów ") + num (r.onsetsPerSec) + PL ("/s → release ") + releaseNames()[s.release]);
        }
        else
        {
            why.add (PL ("release Auto - dopasuje się do materiału"));
        }

        // ---- filtr S-C zależny od ilości dołu ----------------------------------
        s.hpf = pr.hpf;
        if (target != bass)
        {
            if (r.lowRatio > 0.55f)
            {
                s.hpf = juce::jmax (s.hpf, isVocal (target) ? 4 : 3);
                why.add (PL ("bardzo dużo dołu (") + juce::String (juce::roundToInt (r.lowRatio * 100.0f)) + PL ("%) → S-C ") + hpfNames()[s.hpf] + PL (", bez pompowania od basu"));
            }
            else if (r.lowRatio > 0.40f)
            {
                s.hpf = juce::jmax (s.hpf, 2);
                why.add (PL ("sporo dołu → S-C ") + hpfNames()[s.hpf]);
            }
        }
        if (target == mastering)
            s.hpf = juce::jmin (s.hpf, 2);

        // ---- link ---------------------------------------------------------------
        if (target == backingVocals && r.stereoWidth > 0.30f)
        {
            s.link = false;
            why.add (PL ("szerokie stereo chórków → LINK OFF (każda strona osobno)"));
        }

        // ---- threshold: symulacja na nagranym fragmencie (bisekcja) ------------
        const float grTarget = pr.gr[intensity];
        bool tooQuiet = false, tooLoud = false, simulated = false;
        float achievedGr = 0.0f;

        auto grAt = [&] (float t) { return simulate (r, s, t, 0.0f); };
        const auto atMin = grAt (-15.0f);

        if (atMin.valid)
        {
            simulated = true;
            const auto atMax = grAt (15.0f);
            float lo = -15.0f, hi = 15.0f;

            if (atMin.grP90 < grTarget)       { s.threshold = -15.0f; tooQuiet = atMin.grP90 < grTarget * 0.6f; }
            else if (atMax.grP90 > grTarget)  { s.threshold =  15.0f; tooLoud = true; }
            else
            {
                for (int it = 0; it < 9; ++it)
                {
                    const float mid = 0.5f * (lo + hi);
                    if (grAt (mid).grP90 > grTarget) lo = mid; else hi = mid;
                }
                s.threshold = std::round ((lo + hi) * 0.5f * 2.0f) / 2.0f;
            }

            // make-up = wyrównanie głośności do oryginału
            const auto fin = grAt (s.threshold);
            achievedGr = fin.grP90;
            s.makeup = juce::jlimit (0.0f, 20.0f, std::round ((fin.inRmsDb - fin.outRmsDb) * 2.0f) / 2.0f);
        }
        else
        {
            // zapas: oszacowanie z poziomu sygnału
            const float ratio     = kRatios[s.ratio];
            const float attackLag = s.attack >= 8 ? 2.0f : (s.attack >= 6 ? 1.0f : 0.0f);
            const float detLevel  = r.loudRmsDb + 0.55f * r.crestDb - attackLag;
            float knob = detLevel - grTarget / (1.0f - 1.0f / ratio) - kThresholdOffsetDb;
            if (knob < -15.0f) { knob = -15.0f; tooQuiet = true; }
            if (knob >  15.0f) { knob =  15.0f; tooLoud  = true; }
            s.threshold = std::round (knob * 2.0f) / 2.0f;
            s.makeup = juce::jlimit (0.0f, 20.0f, std::round (grTarget * 0.5f * (s.blend / 100.0f) * 2.0f) / 2.0f);
            achievedGr = grTarget;
        }

        if (simulated)
            why.add (PL ("threshold dobrany symulacją na nagranym fragmencie (") + num (achievedGr) + PL (" dB redukcji), make-up wyrównuje głośność do oryginału"));

        // ---- opis ------------------------------------------------------------------
        const auto tName = targetNames()[target];
        const auto iName = intensityNames()[intensity];

        juce::String text;
        text << PL ("Analiza ") << num (r.seconds, 1) << PL (" s:  RMS ") << num (r.loudRmsDb) << PL (" dBFS,  szczyt ")
             << num (r.peakDb) << PL (" dBFS,  crest ") << num (r.crestDb) << PL (" dB,  dół ")
             << juce::String (juce::roundToInt (r.lowRatio * 100.0f)) << PL ("%,  transjenty ") << num (r.onsetsPerSec) << "/s\n";
        text << PL ("Cel: ") << tName << " / " << iName << PL ("  →  ok. ") << num (grTarget, 1) << PL (" dB redukcji na głośnych fragmentach\n");
        text << PL ("Ustawienia: Ratio ") << ratioNames()[s.ratio] << ",  Attack " << attackNames()[s.attack]
             << ",  Release " << releaseNames()[s.release] << ",  Threshold " << (s.threshold > 0 ? "+" : "") << num (s.threshold)
             << ",  Make-up " << signedDb (s.makeup) << ",  S-C " << hpfNames()[s.hpf]
             << ",  Blend " << juce::String (juce::roundToInt (s.blend)) << "%"
             << (s.iron ? ",  IRON" : "") << (s.slam ? ",  SLAM" : "") << (s.link ? "" : ",  LINK OFF") << "\n";

        for (auto& w : why)
            text << PL ("• ") << w << "\n";

        if (tooQuiet)
            text << PL ("UWAGA: sygnał jest cichy - threshold na minimum. Podnieś poziom przed kompresorem.\n");
        if (tooLoud)
            text << PL ("UWAGA: sygnał jest bardzo głośny - threshold na maksimum. Ścisz go przed kompresorem.\n");
        if (r.loudRmsDb < -40.0f)
            text << PL ("UWAGA: bardzo mało sygnału w analizie - wynik może być niedokładny.\n");

        text << PL ("Dopracuj THRESHOLD na ucho, patrząc na miernik GR.");

        out.settings     = s;
        out.name         = PL ("AI · ") + tName + PL (" · ") + iName;
        out.explanation  = text;
        out.expectedGrDb = grTarget;
        return out;
    }
}
