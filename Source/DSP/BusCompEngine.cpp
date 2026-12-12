#include "BusCompEngine.h"

namespace mateo
{
    //==============================================================================
    void Biquad::setNormalised (double nb0, double nb1, double nb2, double na0, double na1, double na2)
    {
        b0 = (float) (nb0 / na0);
        b1 = (float) (nb1 / na0);
        b2 = (float) (nb2 / na0);
        a1 = (float) (na1 / na0);
        a2 = (float) (na2 / na0);
    }

    void Biquad::setHighPass (double fs, double f, double q)
    {
        const double w0 = juce::MathConstants<double>::twoPi * f / fs;
        const double cw = std::cos (w0), alpha = std::sin (w0) / (2.0 * q);
        setNormalised ((1.0 + cw) * 0.5, -(1.0 + cw), (1.0 + cw) * 0.5,
                       1.0 + alpha, -2.0 * cw, 1.0 - alpha);
    }

    void Biquad::setPeak (double fs, double f, double q, double gainDb)
    {
        const double A  = std::pow (10.0, gainDb / 40.0);
        const double w0 = juce::MathConstants<double>::twoPi * f / fs;
        const double cw = std::cos (w0), alpha = std::sin (w0) / (2.0 * q);
        setNormalised (1.0 + alpha * A, -2.0 * cw, 1.0 - alpha * A,
                       1.0 + alpha / A, -2.0 * cw, 1.0 - alpha / A);
    }

    void Biquad::setHighShelf (double fs, double f, double q, double gainDb)
    {
        const double A  = std::pow (10.0, gainDb / 40.0);
        const double w0 = juce::MathConstants<double>::twoPi * f / fs;
        const double cw = std::cos (w0), alpha = std::sin (w0) / (2.0 * q);
        const double sa = 2.0 * std::sqrt (A) * alpha;
        setNormalised (A * ((A + 1.0) + (A - 1.0) * cw + sa),
                       -2.0 * A * ((A - 1.0) + (A + 1.0) * cw),
                       A * ((A + 1.0) + (A - 1.0) * cw - sa),
                       (A + 1.0) - (A - 1.0) * cw + sa,
                       2.0 * ((A - 1.0) - (A + 1.0) * cw),
                       (A + 1.0) - (A - 1.0) * cw - sa);
    }

    //==============================================================================
    void BusCompEngine::prepare (double sampleRate, int numChannels)
    {
        fs = sampleRate;
        channels = juce::jlimit (1, 2, numChannels);

        thrS   .reset (fs, 0.05);
        mkS    .reset (fs, 0.05);
        blendS .reset (fs, 0.03);
        compInS.reset (fs, 0.015);
        slamS  .reset (fs, 0.015);
        ironS  .reset (fs, 0.015);
        powerS .reset (fs, 0.015);

        ironLpCoef = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * 150.0 / fs));

        for (int ch = 0; ch < 2; ++ch)
        {
            ironDc[ch]   .setHighPass  (fs, 10.0, 0.707);
            ironBump[ch] .setPeak      (fs, 50.0, 0.8, 0.7);
            ironShelf[ch].setHighShelf (fs, 15000.0, 0.707, -0.8);
        }

        currentHpf = -1;
        updateHpf (0);
        reset();
    }

    void BusCompEngine::reset()
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            env[ch] = envFast[ch] = envSlow[ch] = 0.0f;
            ironLp[ch] = 0.0f;
            scHpf[ch].reset();
            ironDc[ch].reset();
            ironBump[ch].reset();
            ironShelf[ch].reset();
        }
        lastBlockGR = 0.0f;
    }

    void BusCompEngine::updateHpf (int idx)
    {
        idx = juce::jlimit (0, kNumHpf - 1, idx);
        if (idx == currentHpf)
            return;

        currentHpf = idx;
        if (idx > 0)
            for (auto& f : scHpf)
                f.setHighPass (fs, kHpfHz[idx], 0.7071);
    }

    float BusCompEngine::staticGainReduction (float levelDb, float thresholdDb, float ratio) noexcept
    {
        const float slope = 1.0f - 1.0f / ratio;     // dodatnie
        const float over  = levelDb - thresholdDb;
        const float halfK = kKneeDb * 0.5f;

        if (over <= -halfK)  return 0.0f;
        if (over >=  halfK)  return slope * over;

        const float t = over + halfK;
        return slope * t * t / (2.0f * kKneeDb);
    }

    float BusCompEngine::ironProcess (int ch, float x) noexcept
    {
        // nasycenie rdzenia transformatora - mocniej działa na niskie częstotliwości
        ironLp[ch] += ironLpCoef * (x - ironLp[ch]);
        const float low    = ironLp[ch];
        const float satLow = std::tanh (low * kIronDrive) / kIronDrive;

        float y = x - low + satLow;
        y += kIronEven * y * y;              // delikatne parzyste harmoniczne
        y = ironDc[ch].process (y);
        y = ironBump[ch].process (y);        // lekki "dół" transformatora
        y = ironShelf[ch].process (y);       // łagodne zaokrąglenie góry
        return y;
    }

    //==============================================================================
    void BusCompEngine::process (juce::dsp::AudioBlock<float>& block, const EngineParams& p) noexcept
    {
        const int nCh = juce::jmin ((int) block.getNumChannels(), 2);
        const int nS  = (int) block.getNumSamples();
        if (nCh == 0 || nS == 0)
            return;

        thrS   .setTargetValue (p.thresholdKnob);
        mkS    .setTargetValue (p.makeupDb);
        blendS .setTargetValue (p.blend01);
        compInS.setTargetValue (p.compIn ? 1.0f : 0.0f);
        slamS  .setTargetValue (p.slam   ? 1.0f : 0.0f);
        ironS  .setTargetValue (p.iron   ? 1.0f : 0.0f);
        powerS .setTargetValue (p.power  ? 1.0f : 0.0f);

        updateHpf (p.hpfIdx);
        const bool useHpf = currentHpf > 0;

        const float ratio = kRatios[juce::jlimit (0, kNumRatios - 1, p.ratioIdx)];
        const float attS  = kAttackMs[juce::jlimit (0, kNumAttacks - 1, p.attackIdx)] * 0.001f;
        const bool  autoRelease = p.releaseIdx >= kReleaseAutoIndex;
        const float relS  = autoRelease ? 0.3f : kReleaseS[juce::jlimit (0, kNumReleases - 2, p.releaseIdx)];

        auto coef = [this] (float seconds) { return (float) std::exp (-1.0 / (seconds * fs)); };

        const float aAtt     = coef (attS);
        const float aRel     = coef (relS);
        const float aRelFast = coef (0.08f);                     // Auto: szybka część
        const float aAttSlow = coef (juce::jmax (0.25f, attS));  // Auto: wolna część
        const float aRelSlow = coef (1.2f);

        const bool linked = p.link || nCh == 1;
        const float slamOutTrim = juce::Decibels::decibelsToGain (kSlamOutTrimDb);

        float* data[2] = { block.getChannelPointer (0), block.getChannelPointer ((size_t) (nCh > 1 ? 1 : 0)) };

        float blockGR = 0.0f;

        for (int n = 0; n < nS; ++n)
        {
            const float thrDb = thrS.getNextValue() + kThresholdOffsetDb;
            const float mkDb  = mkS.getNextValue();
            const float bl    = blendS.getNextValue();
            const float ci    = compInS.getNextValue();
            const float sl    = slamS.getNextValue();
            const float ir    = ironS.getNextValue();
            const float pw    = powerS.getNextValue();

            const float drive = 1.0f + sl * (kSlamDrive - 1.0f);
            const float trim  = 1.0f + sl * (slamOutTrim - 1.0f);

            float x[2], xd[2], sc[2];
            for (int ch = 0; ch < nCh; ++ch)
            {
                x[ch]  = data[ch][n];
                xd[ch] = x[ch] * drive;
                sc[ch] = scHpf[ch].process (xd[ch]);   // filtr pracuje zawsze (brak kliknięć)
                if (! useHpf)
                    sc[ch] = xd[ch];
            }

            // ---- detektor (stereo link = wspólny detektor L/R) ----------------
            float grDb[2] = { 0.0f, 0.0f };
            const int numDetectors = linked ? 1 : nCh;

            for (int d = 0; d < numDetectors; ++d)
            {
                float level = linked ? std::abs (sc[0]) : std::abs (sc[d]);
                if (linked && nCh > 1)
                    level = juce::jmax (level, std::abs (sc[1]));

                const float levelDb = 20.0f * std::log10 (juce::jmax (level, 1.0e-6f));
                const float target  = staticGainReduction (levelDb, thrDb, ratio);

                float g;
                if (autoRelease)
                {
                    float& f = envFast[d];
                    float& s = envSlow[d];
                    f = target > f ? aAtt * f + (1.0f - aAtt) * target
                                   : aRelFast * f + (1.0f - aRelFast) * target;
                    s = target > s ? aAttSlow * s + (1.0f - aAttSlow) * target
                                   : aRelSlow * s + (1.0f - aRelSlow) * target;
                    g = juce::jmax (f, s);
                }
                else
                {
                    float& e = env[d];
                    e = target > e ? aAtt * e + (1.0f - aAtt) * target
                                   : aRel * e + (1.0f - aRel) * target;
                    g = e;
                }

                grDb[d] = g;
            }

            if (linked)
                grDb[1] = grDb[0];

            for (int ch = 0; ch < nCh; ++ch)
            {
                const float gr = grDb[ch] * ci;
                blockGR = juce::jmax (blockGR, gr);

                const float gainDb = -gr + mkDb * ci;   // przy COMPRESSOR OUT bez make-up
                float y = xd[ch] * std::exp (gainDb * 0.11512925f);   // 10^(dB/20)

                if (sl > 1.0e-4f)
                {
                    const float s = std::tanh (y * kSlamSat) / kSlamSat;
                    y += sl * (s - y);
                }
                y *= trim;

                // BLEND (równoległa kompresja)
                float out = x[ch] + bl * (y - x[ch]);

                // IRON - transformatory wyjściowe (za blendem, jak w sprzęcie)
                const float z = ironProcess (ch, out);
                out += ir * (z - out);

                // POWER - płynny bypass
                out = x[ch] + pw * (out - x[ch]);

                data[ch][n] = out;
            }
        }

        lastBlockGR = blockGR;
    }
}
