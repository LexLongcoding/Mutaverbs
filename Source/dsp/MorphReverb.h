// Mutaverbs - MorphReverb.h
//
// Runs the Beads, Clouds and Elements reverbs side by side and blends their
// wet outputs with a circular "morph" control:
//
//   morph 0.000  -> Beads
//   morph 0.333  -> Clouds
//   morph 0.667  -> Elements
//   morph 1.000  -> Beads again (the control wraps like an endless encoder)
//
// Between two engines an equal-power crossfade is used. All three tanks run
// continuously so tails carry over seamlessly while you morph.

#pragma once

#include "MIReverbs.h"

namespace mutaverbs
{

struct MorphControls
{
    ReverbControls reverb;
    float morph     = 0.0f;  // 0..1, circular
    float mix       = 0.35f; // 0..1
    float driveDb   = 0.0f;
    float outputDb  = 0.0f;
};

class MorphReverb
{
public:
    static constexpr int numEngines = 3;
    static constexpr int subBlock   = 32;

    MorphReverb()
        : engines { GriesingerReverb (GriesingerReverb::beads()),
                    GriesingerReverb (GriesingerReverb::clouds()),
                    GriesingerReverb (GriesingerReverb::elements()) }
    {}

    void prepare (double sampleRate)
    {
        fs = (float) sampleRate;
        for (auto& e : engines)
            e.prepare (sampleRate);
        snap = true;
    }

    void reset()
    {
        for (auto& e : engines)
            e.reset();
        snap = true;
    }

    // Equal-power weights for a circular morph position.
    static void weightsFor (float morph, float w[numEngines]) noexcept
    {
        morph -= std::floor (morph);
        const float pos  = morph * (float) numEngines;
        int   a          = (int) pos;
        const float frac = pos - (float) a;
        a %= numEngines;
        const int b = (a + 1) % numEngines;

        for (int i = 0; i < numEngines; ++i)
            w[i] = 0.0f;

        constexpr float halfPi = 1.57079632679f;
        w[a] += std::cos (frac * halfPi);
        w[b] += std::sin (frac * halfPi);
    }

    void process (float* left, float* right, int numSamples, const MorphControls& target) noexcept
    {
        if (snap)
        {
            morphState = wrap01 (target.morph);
            mixState   = target.mix;
            driveState = dbToGain (target.driveDb);
            outState   = dbToGain (target.outputDb);
            weightsFor (morphState, weights);
            snap = false;
        }

        for (auto& e : engines)
            e.setControls (target.reverb);

        int done = 0;
        while (done < numSamples)
        {
            const int n = std::min (subBlock, numSamples - done);

            // --- smooth controls at sub-block rate (wrap-aware for morph) ----
            const float k = 1.0f - std::exp (-(float) n / (0.03f * fs)); // ~30 ms
            float dm = wrap01 (target.morph) - morphState;
            if (dm > 0.5f)  dm -= 1.0f;
            if (dm < -0.5f) dm += 1.0f;
            morphState = wrap01 (morphState + dm * k);

            const float mixStart   = mixState,   mixEnd   = mixState   + (target.mix - mixState) * k;
            const float driveStart = driveState, driveEnd = driveState + (dbToGain (target.driveDb) - driveState) * k;
            const float outStart   = outState,   outEnd   = outState   + (dbToGain (target.outputDb) - outState) * k;

            float wStart[numEngines], wEnd[numEngines];
            for (int i = 0; i < numEngines; ++i) wStart[i] = weights[i];
            weightsFor (morphState, wEnd);

            const float inv = 1.0f / (float) n;

            for (int s = 0; s < n; ++s)
            {
                const float t = (float) (s + 1) * inv;
                const float mix   = mixStart   + (mixEnd   - mixStart)   * t;
                const float drive = driveStart + (driveEnd - driveStart) * t;
                const float outG  = outStart   + (outEnd   - outStart)   * t;

                float& l = left[done + s];
                float& r = right[done + s];

                // drive only feeds the reverb, with stmlib's SoftLimit
                const float send = softLimit ((l + r) * drive);

                float wl = 0.0f, wr = 0.0f;
                for (int i = 0; i < numEngines; ++i)
                {
                    float el, er;
                    engines[i].processSample (send, el, er);
                    const float w = wStart[i] + (wEnd[i] - wStart[i]) * t;
                    wl += el * w;
                    wr += er * w;
                }

                // Beads-style dry/wet law
                const float dryG = (1.0f - mix) * (1.0f + mix);
                const float wetG = mix * (2.0f - mix);

                l = (l * dryG + wl * wetG) * outG;
                r = (r * dryG + wr * wetG) * outG;
            }

            for (int i = 0; i < numEngines; ++i) weights[i] = wEnd[i];
            mixState = mixEnd; driveState = driveEnd; outState = outEnd;
            done += n;
        }
    }

    float currentMorph() const noexcept { return morphState; }

private:
    static float wrap01 (float x) noexcept { return x - std::floor (x); }
    static float dbToGain (float db) noexcept { return std::pow (10.0f, db * 0.05f); }

    // stmlib::SoftLimit
    static float softLimit (float x) noexcept
    {
        x = std::clamp (x, -3.0f, 3.0f);
        return x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
    }

    GriesingerReverb engines[numEngines];
    float weights[numEngines] { 1.0f, 0.0f, 0.0f };
    float fs = 48000.0f;
    float morphState = 0.0f, mixState = 0.35f, driveState = 1.0f, outState = 1.0f;
    bool  snap = true;
};

} // namespace mutaverbs
