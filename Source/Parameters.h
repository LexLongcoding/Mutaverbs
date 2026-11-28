#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace mutaverbs::params
{
    // Order here = MIDI-learn slot order (also stored in the session state).
    inline constexpr const char* morph     = "morph";
    inline constexpr const char* mix       = "mix";
    inline constexpr const char* decay     = "decay";
    inline constexpr const char* damping   = "damping";
    inline constexpr const char* diffusion = "diffusion";
    inline constexpr const char* shimmer   = "shimmer";
    inline constexpr const char* drive     = "drive";
    inline constexpr const char* output    = "output";
    inline constexpr const char* freeze    = "freeze";
    inline constexpr const char* vintage   = "vintage";

    inline const juce::StringArray& allIds()
    {
        static const juce::StringArray ids { morph, mix, decay, damping, diffusion,
                                             shimmer, drive, output, freeze, vintage };
        return ids;
    }

    inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        using namespace juce;
        AudioProcessorValueTreeState::ParameterLayout layout;

        auto pct = AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return String (juce::roundToInt (v * 100.0f)) + "%"; });

        auto db = AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return (v > 0 ? "+" : "") + String (v, 1) + " dB"; });

        auto morphText = AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int)
            {
                static const char* names[] { "Beads", "Clouds", "Elements" };
                v -= std::floor (v);
                const float pos = v * 3.0f;
                const int a = (int) pos % 3, b = (a + 1) % 3;
                const float f = pos - std::floor (pos);
                if (f < 0.02f) return String (names[a]);
                if (f > 0.98f) return String (names[b]);
                return String (names[a]) + " " + String (roundToInt ((1.0f - f) * 100)) + " / "
                     + String (names[b]) + " " + String (roundToInt (f * 100));
            });

        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { morph, 1 }, "Morph",
                        NormalisableRange<float> (0.0f, 1.0f), 1.0f / 3.0f, morphText));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { mix, 1 }, "Mix",
                        NormalisableRange<float> (0.0f, 1.0f), 0.35f, pct));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { decay, 1 }, "Decay",
                        NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { damping, 1 }, "Damping",
                        NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { diffusion, 1 }, "Diffusion",
                        NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { shimmer, 1 }, "Shimmer",
                        NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { drive, 1 }, "Drive",
                        NormalisableRange<float> (-12.0f, 18.0f, 0.01f), 0.0f, db));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { output, 1 }, "Output",
                        NormalisableRange<float> (-24.0f, 12.0f, 0.01f), 0.0f, db));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { freeze, 1 }, "Freeze", false));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { vintage, 1 }, "Vintage", true));

        return layout;
    }
}
