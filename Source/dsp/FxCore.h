// Mutaverbs - FxCore.h
//
// A runtime-sized re-implementation of the Mutable Instruments "FxEngine"
// (clouds/elements/beads dsp/fx/fx_engine.h, Copyright 2014 Emilie Gillet,
// MIT license - see THIRD_PARTY_NOTICES.md).
//
// The original engine is a compile-time template that lays out every delay
// line contiguously inside one circular buffer and runs at a fixed sample rate
// (32 kHz on Clouds/Elements). This version keeps the exact same memory layout
// and Context semantics (accumulator, previous_read, WriteAllPass, TAIL reads,
// LFO-modulated interpolated reads, 12/16-bit storage) but sizes everything at
// runtime so the delay lengths can be scaled to the host sample rate.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace mutaverbs
{

enum class Storage
{
    Float,   // clean 32-bit float storage
    Bits12,  // Clouds: FORMAT_12_BIT (int16, scale 4096, range +/-8)
    Bits16   // Elements / Beads: FORMAT_16_BIT (int16, scale 32768, range +/-1)
};

struct DelayLine
{
    int base   = 0;
    int length = 1;
};

// Unipolar (0..1) cosine LFO, matching stmlib::CosineOscillator's output range.
class CosineLfo
{
public:
    void setFrequency (float cyclesPerSample) noexcept
    {
        const double w = 2.0 * 3.14159265358979323846 * (double) cyclesPerSample;
        cosW = (float) std::cos (w);
        sinW = (float) std::sin (w);
    }

    void reset (float phase01 = 0.0f) noexcept
    {
        const double a = 2.0 * 3.14159265358979323846 * (double) phase01;
        re = (float) std::cos (a);
        im = (float) std::sin (a);
    }

    // Called once per block of `steps` samples (the original updates every 32).
    float next (int steps = 1) noexcept
    {
        for (int i = 0; i < steps; ++i)
        {
            const float nr = re * cosW - im * sinW;
            const float ni = re * sinW + im * cosW;
            re = nr;
            im = ni;
        }
        // keep the phasor on the unit circle
        const float mag = 1.5f - 0.5f * (re * re + im * im);
        re *= mag;
        im *= mag;
        return 0.5f + 0.5f * re;
    }

private:
    float re = 1.0f, im = 0.0f, cosW = 1.0f, sinW = 0.0f;
};

class FxEngine
{
public:
    enum { LFO_1 = 0, LFO_2 = 1 };

    // lengths: delay line lengths (in samples, already scaled).
    void allocate (const std::vector<int>& lengths, std::vector<DelayLine>& outLines)
    {
        outLines.clear();
        int base = 0;
        for (int len : lengths)
        {
            DelayLine d;
            d.base   = base;
            d.length = std::max (2, len);
            outLines.push_back (d);
            base += d.length + 1;  // FxEngine::Reserve leaves one spare sample per line
        }

        int size = 1;
        while (size < base + 4)
            size <<= 1;

        buffer.assign ((size_t) size, 0.0f);
        mask     = size - 1;
        writePtr = 0;
    }

    void clear() noexcept { std::fill (buffer.begin(), buffer.end(), 0.0f); }

    void setLfoFrequency (int index, float cyclesPerSample) noexcept
    {
        lfo[index].setFrequency (cyclesPerSample);
    }

    void setStorage (Storage s) noexcept { storage = s; }

    //==========================================================================
    // The per-sample "Context" from the original engine, folded into the class.
    void start() noexcept
    {
        --writePtr;
        if (writePtr < 0)
            writePtr += mask + 1;

        accumulator  = 0.0f;
        previousRead = 0.0f;

        if ((writePtr & 31) == 0)
        {
            lfoValue[0] = lfo[0].next (32);
            lfoValue[1] = lfo[1].next (32);
        }
    }

    inline void load (float v) noexcept { accumulator = v; }
    inline void read (float v, float scale) noexcept { accumulator += v * scale; }
    inline void read (float v) noexcept { accumulator += v; }

    inline void write (float& v) noexcept { v = accumulator; }
    inline void write (float& v, float scale) noexcept
    {
        v = accumulator;
        accumulator *= scale;
    }

    inline void write (const DelayLine& d, int offset, float scale) noexcept
    {
        buffer[(size_t) ((writePtr + d.base + offset) & mask)] = compress (accumulator);
        accumulator *= scale;
    }

    inline void write (const DelayLine& d, float scale) noexcept { write (d, 0, scale); }

    inline void writeAllPass (const DelayLine& d, float scale) noexcept
    {
        write (d, 0, scale);
        accumulator += previousRead;
    }

    // c.Read(d TAIL, scale)
    inline void readTail (const DelayLine& d, float scale) noexcept
    {
        const float r = buffer[(size_t) ((writePtr + d.base + d.length - 1) & mask)];
        previousRead = r;
        accumulator += r * scale;
    }

    inline void lp (float& state, float coefficient) noexcept
    {
        state += coefficient * (accumulator - state);
        accumulator = state;
    }

    inline void hp (float& state, float coefficient) noexcept
    {
        state += coefficient * (accumulator - state);
        accumulator -= state;
    }

    // c.Interpolate(d, offset, lfo, amplitude, scale)
    inline void interpolate (const DelayLine& d, float offset, int lfoIndex,
                             float amplitude, float scale) noexcept
    {
        offset += amplitude * lfoValue[lfoIndex];
        const int   integral   = (int) offset;
        const float fractional = offset - (float) integral;
        const float a = buffer[(size_t) ((writePtr + d.base + integral) & mask)];
        const float b = buffer[(size_t) ((writePtr + d.base + integral + 1) & mask)];
        const float x = a + (b - a) * fractional;
        previousRead = x;
        accumulator += x * scale;
    }

private:
    inline float compress (float x) const noexcept
    {
        switch (storage)
        {
            case Storage::Bits12:
            {
                int32_t v = (int32_t) (x * 4096.0f);
                v = std::clamp (v, (int32_t) -32768, (int32_t) 32767);
                return (float) v * (1.0f / 4096.0f);
            }
            case Storage::Bits16:
            {
                int32_t v = (int32_t) (x * 32768.0f);
                v = std::clamp (v, (int32_t) -32768, (int32_t) 32767);
                return (float) v * (1.0f / 32768.0f);
            }
            case Storage::Float:
            default:
                // gentle safety rail so a frozen float tank can never run away
                return std::clamp (x, -8.0f, 8.0f);
        }
    }

    std::vector<float> buffer;
    int   mask     = 0;
    int   writePtr = 0;
    float accumulator  = 0.0f;
    float previousRead = 0.0f;
    float lfoValue[2]  { 0.0f, 0.0f };
    CosineLfo lfo[2];
    Storage storage = Storage::Float;
};

} // namespace mutaverbs
