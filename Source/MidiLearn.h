#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

namespace mutaverbs
{

// Lock-free MIDI CC learn / mapping for a fixed set of parameters.
//
// - The audio thread calls processMidi() with each incoming MidiBuffer.
// - The UI calls startLearning(), clearMapping(), setMode() etc.
// - Each parameter can have one CC (channel-specific) bound to it; a CC is only
//   ever bound to one parameter at a time.
// - Modes: Absolute (0-127), or Relative for endless encoders
//   (offset-64 "binary offset", or two's complement).
class MidiLearn
{
public:
    enum class Mode : int { Absolute = 0, RelativeOffset64 = 1, RelativeTwosComplement = 2 };

    struct Mapping
    {
        bool mapped  = false;
        int  channel = 1;    // 1..16
        int  cc      = 0;    // 0..127
        Mode mode    = Mode::Absolute;
    };

    static constexpr int maxParams = 16;

    MidiLearn (juce::AudioProcessorValueTreeState& state,
               const juce::StringArray& parameterIds,
               const juce::StringArray& wrappingParameterIds);

    // ---- audio thread -------------------------------------------------------
    void processMidi (const juce::MidiBuffer& midi);

    // ---- message thread -----------------------------------------------------
    void startLearning (int paramIndex);
    void cancelLearning();
    int  getLearningParam() const noexcept { return learning.load(); }

    Mapping getMapping (int paramIndex) const;
    void clearMapping (int paramIndex);
    void clearAll();
    void setMode (int paramIndex, Mode mode);

    int  getNumParams() const noexcept { return numParams; }
    int  indexOf (const juce::String& paramId) const { return ids.indexOf (paramId); }
    juce::String getParamName (int paramIndex) const;

    // Incremented whenever a mapping changes (UI polls this).
    uint32_t getChangeCount() const noexcept { return changeCount.load(); }

    // Last CC seen (for the UI's activity readout): packed (ch<<8)|cc, or -1.
    int getLastActivity() const noexcept { return lastActivity.load(); }

    juce::ValueTree toValueTree() const;
    void fromValueTree (const juce::ValueTree&);

private:
    static int  pack (int channel, int cc, Mode mode) noexcept { return (channel << 16) | (cc << 8) | (int) mode; }
    static Mapping unpack (int v) noexcept;

    void applyCC (int paramIndex, Mode mode, int value);

    juce::StringArray ids;
    int numParams = 0;
    std::array<juce::RangedAudioParameter*, maxParams> params {};
    std::array<bool, maxParams> wraps {};
    std::array<std::atomic<int>, maxParams> slots;   // -1 = unmapped
    std::atomic<int> learning { -1 };
    std::atomic<uint32_t> changeCount { 0 };
    std::atomic<int> lastActivity { -1 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidiLearn)
};

} // namespace mutaverbs
