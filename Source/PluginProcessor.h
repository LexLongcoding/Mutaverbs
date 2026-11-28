#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/MorphReverb.h"
#include "MidiLearn.h"
#include "Parameters.h"

class MutaverbsProcessor : public juce::AudioProcessor
{
public:
    MutaverbsProcessor();
    ~MutaverbsProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 20.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState state;
    mutaverbs::MidiLearn midiLearn;

    // Smoothed morph position actually being heard (for the UI).
    float getDisplayedMorph() const noexcept { return displayedMorph.load(); }

private:
    mutaverbs::MorphReverb reverb;

    std::atomic<float>* pMorph     = nullptr;
    std::atomic<float>* pMix       = nullptr;
    std::atomic<float>* pDecay     = nullptr;
    std::atomic<float>* pDamping   = nullptr;
    std::atomic<float>* pDiffusion = nullptr;
    std::atomic<float>* pShimmer   = nullptr;
    std::atomic<float>* pDrive     = nullptr;
    std::atomic<float>* pOutput    = nullptr;
    std::atomic<float>* pFreeze    = nullptr;
    std::atomic<float>* pVintage   = nullptr;

    std::atomic<float> displayedMorph { 1.0f / 3.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MutaverbsProcessor)
};
