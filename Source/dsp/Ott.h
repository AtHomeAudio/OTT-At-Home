#pragma once

#include <juce_dsp/juce_dsp.h>

// One OTT: a 3-band (Linkwitz-Riley 24 dB/oct) compressor where every band is pushed down above
// one threshold and pulled up below another, then mixed with its (phase-matched) dry bands.
namespace ott
{

enum Band { Low, Mid, High, NumBands };

struct Settings
{
    float thrDown[NumBands] { -33.8f, -30.2f, -35.5f };   // dB, push down above this
    float thrUp[NumBands] { -40.8f, -41.8f, -40.8f };     // dB, pull up below this
    float ratioDown = 66.7f, ratioUp = 4.17f;
    float downward = 1.0f, upward = 1.0f;                 // 0..1 amounts
    float bandGainDb[NumBands] {};                        // user band gains
    bool bypass[NumBands] {};                             // band passes through untouched
    bool solo[NumBands] {};
    float depth = 1.0f;                                   // 0..1 wet
    float timeScale = 1.0f;                               // multiplies attack / release
    float xLow = 88.0f, xHigh = 2500.0f;                  // crossover frequencies
};

// built-in make-up per band (dB) and attack / release times (ms) at TIME 100%
constexpr float makeupDb[NumBands] { 10.3f, 5.7f, 10.3f };
constexpr float attackMs[NumBands] { 47.8f, 22.4f, 13.5f };
constexpr float releaseMs[NumBands] { 282.0f, 282.0f, 132.0f };
constexpr float maxUpwardDb = 36.0f;   // upward gain cap per stage (otherwise silence becomes a jet engine)

// Transients get through before the compressor reacts, with the make-up gain on top. One OTT
// doesn't care, but ten in a row would multiply that into infinity, so every stage has a soft
// ceiling at +6 dBFS.
constexpr float stageCeiling = 2.0f;

// soft clip that leaves everything below 80% of the ceiling alone
inline float softCeiling (float x, float c)
{
    const float t = 0.8f * c, a = std::abs (x);
    if (a <= t)
        return x;
    return std::copysign (t + (c - t) * std::tanh ((a - t) / (c - t)), x);
}

inline float gainComputer (float levelDb, int b, const Settings& s)
{
    float g = 0.0f;
    if (levelDb > s.thrDown[b])
        g += (s.thrDown[b] - levelDb) * (1.0f - 1.0f / s.ratioDown) * s.downward;
    if (levelDb < s.thrUp[b])
        g += juce::jmin ((s.thrUp[b] - levelDb) * (1.0f - 1.0f / s.ratioUp), maxUpwardDb) * s.upward;
    return g + makeupDb[b] + s.bandGainDb[b];
}

class Stage
{
public:
    void prepare (double sampleRate, int channels)
    {
        sr = sampleRate;
        juce::dsp::ProcessSpec spec { sampleRate, 512, (juce::uint32) channels };
        for (auto* f : { &split1, &split2, &allpass })
            f->prepare (spec);
        split1.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
        split2.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
        allpass.setType (juce::dsp::LinkwitzRileyFilterType::allpass);
        reset();
    }

    void reset()
    {
        for (auto* f : { &split1, &split2, &allpass })
            f->reset();
        for (int b = 0; b < NumBands; ++b)
        {
            env[b] = 0.0f;
            gain[b] = 1.0f;
            step[b] = 0.0f;
            levelDb[b] = -120.0f;
            gainDb[b] = 0.0f;
        }
        counter = 0;
    }

    void setCrossovers (float lo, float hi)
    {
        hi = juce::jlimit (lo * 1.5f, (float) sr * 0.45f, hi);
        if (lo != curLo) { split1.setCutoffFrequency (lo); curLo = lo; }
        if (hi != curHi) { split2.setCutoffFrequency (hi); allpass.setCutoffFrequency (hi); curHi = hi; }
    }

    // processes n samples in place (1 or 2 channels)
    void process (float* const* io, int nch, int n, const Settings& s)
    {
        float att[NumBands], rel[NumBands], weight[NumBands];
        bool anySolo = false;
        for (int b = 0; b < NumBands; ++b)
        {
            att[b] = coef (attackMs[b] * s.timeScale);
            rel[b] = coef (releaseMs[b] * s.timeScale);
            anySolo = anySolo || s.solo[b];
        }

        for (int i = 0; i < n; ++i)
        {
            float band[2][NumBands] {};

            for (int ch = 0; ch < nch; ++ch)
            {
                float low, rest, mid, high;
                split1.processSample (ch, io[ch][i], low, rest);
                split2.processSample (ch, rest, mid, high);
                band[ch][Low] = allpass.processSample (ch, low);   // keeps the low band in phase with mid + high
                band[ch][Mid] = mid;
                band[ch][High] = high;
            }

            if (counter == 0)
            {
                for (int b = 0; b < NumBands; ++b)
                {
                    levelDb[b] = 10.0f * std::log10 (env[b] + 1.0e-20f);
                    gainDb[b] = gainComputer (levelDb[b], b, s);
                    const float target = juce::Decibels::decibelsToGain (gainDb[b], -200.0f);
                    step[b] = (target - gain[b]) / (float) controlInterval;
                }
            }
            counter = (counter + 1) % controlInterval;

            for (int b = 0; b < NumBands; ++b)
            {
                float p = 0.0f;
                for (int ch = 0; ch < nch; ++ch)
                    p = juce::jmax (p, band[ch][b] * band[ch][b]);
                env[b] = p + (p > env[b] ? att[b] : rel[b]) * (env[b] - p);

                gain[b] += step[b];
                const float g = s.bypass[b] ? 1.0f : gain[b];
                weight[b] = (anySolo && ! s.solo[b]) ? 0.0f : 1.0f + s.depth * (g - 1.0f);
            }

            for (int ch = 0; ch < nch; ++ch)
                io[ch][i] = softCeiling (band[ch][Low] * weight[Low] + band[ch][Mid] * weight[Mid] + band[ch][High] * weight[High], stageCeiling);
        }
    }

    float levelDb[NumBands] {}, gainDb[NumBands] {};   // latest detector level and gain, for the meters

private:
    float coef (float ms) const { return std::exp (-1.0f / (juce::jmax (0.05f, ms) * 0.001f * (float) sr)); }

    static constexpr int controlInterval = 16;
    juce::dsp::LinkwitzRileyFilter<float> split1, split2, allpass;
    double sr = 44100.0;
    float curLo = -1.0f, curHi = -1.0f;
    float env[NumBands] {}, gain[NumBands] { 1.0f, 1.0f, 1.0f }, step[NumBands] {};
    int counter = 0;
};

// soft ceiling at about -0.3 dBFS (SAFETY)
inline float safetyClip (float x) { return softCeiling (x, 0.966f); }

} // namespace ott
