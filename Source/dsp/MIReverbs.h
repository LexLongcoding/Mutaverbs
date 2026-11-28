// Mutaverbs - MIReverbs.h
//
// The three Mutable Instruments reverbs, ported from:
//   beads/dsp/fx/reverb.h     (Copyright 2014 Emilie Gillet, MIT)
//   clouds/dsp/fx/reverb.h    (Copyright 2014 Emilie Gillet, MIT)
//   elements/dsp/fx/reverb.h  (Copyright 2014 Emilie Gillet, MIT)
//
// All three are the Griesinger topology described in Dattorro's paper:
// 4 input allpass diffusers, then a figure-eight tank of 2 x (2 AP + 1 delay),
// with LFO smearing in the first diffuser and on the long tank delays.
// What differs between modules (and what this file preserves) is:
//   - delay line lengths and the native sample rate they were tuned for,
//   - LFO modulation depths and which tank delay is modulated,
//   - tank write gain / output gain staging,
//   - buffer storage format (Clouds stores its tank at 12 bits),
//   - the parameter ranges each module's firmware feeds into the reverb.
//
// Each engine here outputs the *wet* signal only; Mutaverbs does the dry/wet
// mix itself so the three engines can be crossfaded.

#pragma once

#include "FxCore.h"

namespace mutaverbs
{

// Normalised user controls, shared by all engines (0..1 unless noted).
struct ReverbControls
{
    float decay     = 0.5f;
    float damping   = 0.5f;
    float diffusion = 0.5f;  // 0.5 = the module's own value
    float shimmer   = 0.5f;  // 0.5 = the module's own LFO depth
    bool  freeze    = false;
    bool  vintage   = true;  // emulate the module's tank bit depth
};

class GriesingerReverb
{
public:
    struct Topology
    {
        const char* name;
        float nativeRate;
        int   lengths[10];       // ap1..ap4, dap1a, dap1b, del1, dap2a, dap2b, del2
        float ap1SmearAmp;       // c.Interpolate(ap1, 10, LFO_1, <amp>, 1)
        float del2Offset;        // left loop: c.Interpolate(del2, <off>, LFO_2, <amp>, krt)
        float del2Amp;
        bool  del1Modulated;     // right loop: Interpolate (Beads) or Read TAIL (Clouds/Elements)
        float del1Offset;
        float del1Amp;
        float tankWriteScale;    // c.Write(del1, <scale>)  -> 2.0 Clouds/Elements, 1.0 Beads
        Storage vintageStorage;

        // Firmware-derived parameter ranges
        float krtMin, krtMax;    // reverb_time range
        float lpBright, lpDark;  // lp coefficient at damping 0 / 1 (at native rate)
        float kapCentre;         // diffusion at the module's default
        bool  beadsGainStaging;  // Beads: input_gain = 0.2*(1-0.333*krt), out = 0.4/in
    };

    // ---- Topology tables (constants copied from the firmware sources) -------

    static const Topology& beads()
    {
        static const Topology t {
            "Beads", 48000.0f,
            { 150, 214, 319, 527, 2182, 2690, 4501, 2525, 2197, 6312 },
            80.0f,
            6261.0f, 50.0f,
            true, 4460.0f, 40.0f,
            1.0f,
            Storage::Bits16,
            0.35f, 0.98f,
            0.95f, 0.45f,
            0.625f,
            true
        };
        return t;
    }

    static const Topology& clouds()
    {
        static const Topology t {
            "Clouds", 32000.0f,
            { 113, 162, 241, 399, 1653, 2038, 3411, 1913, 1663, 4782 },
            60.0f,
            4680.0f, 100.0f,
            false, 0.0f, 0.0f,
            2.0f,
            Storage::Bits12,
            0.35f, 0.98f,
            0.97f, 0.60f,
            0.70f,
            false
        };
        return t;
    }

    static const Topology& elements()
    {
        static const Topology t {
            "Elements", 32000.0f,
            { 150, 214, 319, 527, 2182, 2690, 4501, 2525, 2197, 6312 },
            80.0f,
            6211.0f, 100.0f,
            false, 0.0f, 0.0f,
            2.0f,
            Storage::Bits16,
            0.35f, 0.95f,
            0.90f, 0.50f,
            0.625f,
            false
        };
        return t;
    }

    //==========================================================================
    explicit GriesingerReverb (const Topology& t) : topo (t) {}

    void prepare (double sampleRate)
    {
        hostRate = (float) sampleRate;
        ratio    = hostRate / topo.nativeRate;

        std::vector<int> lens;
        for (int l : topo.lengths)
            lens.push_back ((int) std::lround ((float) l * ratio));

        engine.allocate (lens, lines);

        engine.setLfoFrequency (FxEngine::LFO_1, 0.5f / hostRate);
        engine.setLfoFrequency (FxEngine::LFO_2, 0.3f / hostRate);

        reset();
    }

    void reset()
    {
        engine.clear();
        lp1 = lp2 = 0.0f;
        sendState = -1.0f;  // force snap on first block
    }

    // Recomputes block-rate coefficients. Call every sub-block (e.g. 32 samples).
    void setControls (const ReverbControls& c)
    {
        engine.setStorage (c.vintage ? topo.vintageStorage : Storage::Float);

        // reverb time (per pass of the tank, so it is sample-rate independent)
        krt = topo.krtMin + (topo.krtMax - topo.krtMin) * c.decay;

        // damping: one-pole coefficient defined at the native rate -> convert
        float lpNative = topo.lpBright + (topo.lpDark - topo.lpBright) * c.damping;

        // diffusion: centred on the module's own setting, +/-0.15
        kap = std::clamp (topo.kapCentre + (c.diffusion - 0.5f) * 0.30f, 0.35f, 0.85f);

        // LFO depth multiplier: 0 .. 1 (module) .. 3
        const float s = c.shimmer;
        modDepth = s < 0.5f ? s * 2.0f : 1.0f + (s - 0.5f) * 4.0f;

        float send = 1.0f;

        if (c.freeze)
        {
            // Elements-style freeze: infinite time, no input, no damping.
            krt      = 1.0f;
            lpNative = 1.0f;
            send     = 0.0f;
        }

        lpCoef = 1.0f - std::pow (1.0f - std::clamp (lpNative, 0.0f, 1.0f),
                                  topo.nativeRate / hostRate);

        if (topo.beadsGainStaging)
        {
            const float krtForGain = std::min (krt, 0.98f);
            inputGain  = 0.2f * (1.0f - 0.333f * krtForGain);
            outputGain = 0.4f / inputGain;
        }
        else
        {
            inputGain  = 0.2f;   // set_input_gain(0.2f) in both firmwares
            outputGain = 1.0f;
        }

        targetSend = send * inputGain;
        if (sendState < 0.0f)
            sendState = targetSend;

        // Pre-compute scaled offsets, keeping every modulated read inside its line.
        const DelayLine& ap1 = lines[0];
        const DelayLine& del1 = lines[6];
        const DelayLine& del2 = lines[9];

        ap1Amp  = topo.ap1SmearAmp * ratio * modDepth;
        ap1Off  = std::min (10.0f * ratio, (float) ap1.length - 2.0f - ap1Amp);
        ap1Off  = std::max (ap1Off, 1.0f);
        ap1Amp  = std::min (ap1Amp, (float) ap1.length - 2.0f - ap1Off);
        ap1WriteOff = std::min ((int) std::lround (100.0f * ratio), ap1.length - 1);

        del2Amp = topo.del2Amp * ratio * modDepth;
        del2Off = std::min (topo.del2Offset * ratio, (float) del2.length - 2.0f - del2Amp);

        del1Amp = topo.del1Amp * ratio * modDepth;
        del1Off = std::min (topo.del1Offset * ratio, (float) del1.length - 2.0f - del1Amp);
    }

    // in: mono send (L+R, as on the modules).  out: wet L/R.
    inline void processSample (float in, float& wetL, float& wetR) noexcept
    {
        const DelayLine& ap1   = lines[0];
        const DelayLine& ap2   = lines[1];
        const DelayLine& ap3   = lines[2];
        const DelayLine& ap4   = lines[3];
        const DelayLine& dap1a = lines[4];
        const DelayLine& dap1b = lines[5];
        const DelayLine& del1  = lines[6];
        const DelayLine& dap2a = lines[7];
        const DelayLine& dap2b = lines[8];
        const DelayLine& del2  = lines[9];

        auto& c = engine;

        // smooth the send so freeze engages / releases without clicks
        sendState += 0.002f * (targetSend - sendState);

        float wet;
        float apout = 0.0f;

        c.start();

        // Smear AP1 inside the loop.
        c.interpolate (ap1, ap1Off, FxEngine::LFO_1, ap1Amp, 1.0f);
        c.write (ap1, ap1WriteOff, 0.0f);

        c.read (in, sendState);

        // Diffuse through 4 allpasses.
        c.readTail (ap1, kap);  c.writeAllPass (ap1, -kap);
        c.readTail (ap2, kap);  c.writeAllPass (ap2, -kap);
        c.readTail (ap3, kap);  c.writeAllPass (ap3, -kap);
        c.readTail (ap4, kap);  c.writeAllPass (ap4, -kap);
        c.write (apout);

        // Main reverb loop - left.
        c.load (apout);
        c.interpolate (del2, del2Off, FxEngine::LFO_2, del2Amp, krt);
        c.lp (lp1, lpCoef);
        c.readTail (dap1a, -kap);  c.writeAllPass (dap1a, kap);
        c.readTail (dap1b, kap);   c.writeAllPass (dap1b, -kap);
        c.write (del1, topo.tankWriteScale);
        c.write (wet, 0.0f);
        wetL = wet * outputGain;

        // Main reverb loop - right.
        c.load (apout);
        if (topo.del1Modulated)
            c.interpolate (del1, del1Off, FxEngine::LFO_1, del1Amp, krt);
        else
            c.readTail (del1, krt);
        c.lp (lp2, lpCoef);
        c.readTail (dap2a, kap);   c.writeAllPass (dap2a, -kap);
        c.readTail (dap2b, -kap);  c.writeAllPass (dap2b, kap);
        c.write (del2, topo.tankWriteScale);
        c.write (wet, 0.0f);
        wetR = wet * outputGain;
    }

    const Topology& topology() const noexcept { return topo; }

private:
    const Topology& topo;
    FxEngine engine;
    std::vector<DelayLine> lines;

    float hostRate = 48000.0f, ratio = 1.0f;
    float krt = 0.5f, kap = 0.625f, lpCoef = 0.7f, modDepth = 1.0f;
    float inputGain = 0.2f, outputGain = 1.0f;
    float targetSend = 0.2f, sendState = -1.0f;
    float lp1 = 0.0f, lp2 = 0.0f;

    float ap1Off = 10.0f, ap1Amp = 60.0f;
    int   ap1WriteOff = 100;
    float del1Off = 0.0f, del1Amp = 0.0f, del2Off = 0.0f, del2Amp = 0.0f;
};

} // namespace mutaverbs
