// Standalone DSP test for Mutaverbs (no JUCE needed).
//   g++ -O2 -std=c++17 -I../Source tests/dsp_test.cpp -o dsp_test && ./dsp_test
#include "dsp/MorphReverb.h"
#include <cstdio>
#include <vector>
#include <string>

using namespace mutaverbs;

static bool finiteAll (const std::vector<float>& v)
{
    for (float x : v) if (! std::isfinite (x)) return false;
    return true;
}

// Energy-decay RT60 estimate (-5 .. -35 dB, extrapolated) from a wet IR.
static float rt60 (const std::vector<float>& l, const std::vector<float>& r, float fs)
{
    const size_t n = l.size();
    std::vector<double> e (n + 1, 0.0);
    for (size_t i = n; i-- > 0;) e[i] = e[i + 1] + (double) l[i] * l[i] + (double) r[i] * r[i];
    const double e0 = e[0];
    if (e0 <= 0) return 0;
    int i5 = -1, i35 = -1;
    for (size_t i = 0; i < n; ++i)
    {
        const double db = 10.0 * std::log10 (e[i] / e0 + 1e-30);
        if (i5 < 0 && db <= -5)   i5 = (int) i;
        if (i35 < 0 && db <= -35) { i35 = (int) i; break; }
    }
    if (i5 < 0 || i35 < 0) return -1;
    return (float) (i35 - i5) / fs * 2.0f;
}

static void renderIR (MorphControls c, float fs, float seconds,
                      std::vector<float>& L, std::vector<float>& R)
{
    MorphReverb mr;
    mr.prepare (fs);
    const int n = (int) (fs * seconds);
    L.assign ((size_t) n, 0.0f);
    R.assign ((size_t) n, 0.0f);
    L[0] = R[0] = 0.5f;
    c.mix = 1.0f; // wet only
    for (int i = 0; i < n; i += 256)
        mr.process (&L[(size_t) i], &R[(size_t) i], std::min (256, n - i), c);
}

int main()
{
    int failures = 0;
    const char* names[3] = { "Beads", "Clouds", "Elements" };
    const float morphs[3] = { 0.0f, 1.0f / 3.0f, 2.0f / 3.0f };

    std::FILE* csv = std::fopen ("ir.csv", "w");

    for (float fs : { 44100.0f, 48000.0f, 96000.0f })
    {
        for (int e = 0; e < 3; ++e)
        {
            for (float decay : { 0.0f, 0.5f, 1.0f })
            {
                MorphControls c;
                c.morph = morphs[e];
                c.reverb.decay = decay;
                std::vector<float> L, R;
                renderIR (c, fs, 12.0f, L, R);
                const bool ok = finiteAll (L) && finiteAll (R);
                float peak = 0; for (size_t i = 0; i < L.size(); ++i) peak = std::max (peak, std::max (std::fabs (L[i]), std::fabs (R[i])));
                std::printf ("%-8s fs=%6.0f decay=%.1f  RT60=%6.2fs  peak=%.3f %s\n",
                             names[e], fs, decay, rt60 (L, R, fs), peak, ok ? "" : "NaN!");
                if (! ok) ++failures;

                if (fs == 48000.0f && decay == 0.5f && csv)
                {
                    std::fprintf (csv, "%s", names[e]);
                    for (size_t i = 0; i < (size_t) (fs * 4); i += 48) std::fprintf (csv, ",%g", L[i]);
                    std::fprintf (csv, "\n");
                }
            }
        }
    }
    if (csv) std::fclose (csv);

    // Sample-rate invariance: RT60 at 44.1k vs 96k should be close.
    {
        MorphControls c; c.morph = 1.0f / 3.0f;
        std::vector<float> L1, R1, L2, R2;
        renderIR (c, 44100, 10, L1, R1);
        renderIR (c, 96000, 10, L2, R2);
        float a = rt60 (L1, R1, 44100), b = rt60 (L2, R2, 96000);
        std::printf ("SR invariance (Clouds): %.2fs @44.1k vs %.2fs @96k\n", a, b);
        if (std::fabs (a - b) > 0.25f * a) ++failures;
    }

    // Freeze + max shimmer + float storage, long run with noise: must stay bounded.
    for (bool vintage : { true, false })
    {
        MorphReverb mr; mr.prepare (48000);
        MorphControls c; c.mix = 1.0f; c.reverb.shimmer = 1.0f; c.reverb.diffusion = 1.0f;
        c.reverb.vintage = vintage; c.driveDb = 18.0f;
        std::vector<float> L (480), R (480);
        uint32_t seed = 1; float peak = 0; bool ok = true;
        for (int blk = 0; blk < 6000; ++blk) // 60 s
        {
            c.reverb.freeze = blk > 300;
            c.morph = std::fmod (blk * 0.0013f, 1.0f); // keep spinning
            for (int i = 0; i < 480; ++i)
            {
                seed = seed * 1664525u + 1013904223u;
                float x = blk <= 300 ? ((seed >> 9) * (1.0f / 8388608.0f) - 1.0f) : 0.0f;
                L[i] = R[i] = x;
            }
            mr.process (L.data(), R.data(), 480, c);
            for (int i = 0; i < 480; ++i)
            {
                if (! std::isfinite (L[i]) || ! std::isfinite (R[i])) ok = false;
                peak = std::max (peak, std::fabs (L[i]));
            }
        }
        std::printf ("Freeze 60s vintage=%d: peak=%.3f %s\n", vintage, peak, ok && peak < 20 ? "OK" : "FAIL");
        if (! ok || peak >= 20) ++failures;
    }

    // Morph wrap: weights at 0 and 1 identical, and power ~constant.
    {
        float w0[3], w1[3];
        MorphReverb::weightsFor (0.0f, w0);
        MorphReverb::weightsFor (0.99999f, w1);
        std::printf ("Wrap weights: [%.3f %.3f %.3f] vs [%.3f %.3f %.3f]\n", w0[0], w0[1], w0[2], w1[0], w1[1], w1[2]);
        for (float m = 0; m < 1; m += 0.01f)
        {
            float w[3]; MorphReverb::weightsFor (m, w);
            float p = w[0] * w[0] + w[1] * w[1] + w[2] * w[2];
            if (std::fabs (p - 1) > 1e-3f) { ++failures; std::printf ("power error at %f\n", m); }
        }
    }

    std::printf (failures ? "\nFAILURES: %d\n" : "\nALL TESTS PASSED\n", failures);
    return failures ? 1 : 0;
}
