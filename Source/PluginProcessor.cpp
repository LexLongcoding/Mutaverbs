#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace mutaverbs;

MutaverbsProcessor::MutaverbsProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "MUTAVERBS", params::createLayout()),
      midiLearn (state, params::allIds(), juce::StringArray { params::morph })
{
    pMorph     = state.getRawParameterValue (params::morph);
    pMix       = state.getRawParameterValue (params::mix);
    pDecay     = state.getRawParameterValue (params::decay);
    pDamping   = state.getRawParameterValue (params::damping);
    pDiffusion = state.getRawParameterValue (params::diffusion);
    pShimmer   = state.getRawParameterValue (params::shimmer);
    pDrive     = state.getRawParameterValue (params::drive);
    pOutput    = state.getRawParameterValue (params::output);
    pFreeze    = state.getRawParameterValue (params::freeze);
    pVintage   = state.getRawParameterValue (params::vintage);
}

bool MutaverbsProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in  = layouts.getMainInputChannelSet();

    if (out != juce::AudioChannelSet::stereo())
        return false;

    return in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono();
}

void MutaverbsProcessor::prepareToPlay (double sampleRate, int)
{
    reverb.prepare (sampleRate);
}

void MutaverbsProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    // 1. MIDI learn / CC control (updates parameters before we read them)
    midiLearn.processMidi (midi);
    midi.clear();

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int n      = buffer.getNumSamples();

    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, n);

    if (numOut < 2)
        return;

    // mono in -> duplicate to both sides
    if (numIn == 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, n);

    // 2. gather controls
    MorphControls c;
    c.morph             = pMorph->load();
    c.mix               = pMix->load();
    c.reverb.decay      = pDecay->load();
    c.reverb.damping    = pDamping->load();
    c.reverb.diffusion  = pDiffusion->load();
    c.reverb.shimmer    = pShimmer->load();
    c.reverb.freeze     = pFreeze->load() > 0.5f;
    c.reverb.vintage    = pVintage->load() > 0.5f;
    c.driveDb           = pDrive->load();
    c.outputDb          = pOutput->load();

    // 3. process
    reverb.process (buffer.getWritePointer (0), buffer.getWritePointer (1), n, c);
    displayedMorph.store (reverb.currentMorph());
}

juce::AudioProcessorEditor* MutaverbsProcessor::createEditor()
{
    return new MutaverbsEditor (*this);
}

void MutaverbsProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto tree = state.copyState();
    auto existing = tree.getChildWithName ("MIDI_MAP");
    if (existing.isValid())
        tree.removeChild (existing, nullptr);
    tree.appendChild (midiLearn.toValueTree(), nullptr);

    if (auto xml = tree.createXml())
        copyXmlToBinary (*xml, destData);
}

void MutaverbsProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (! tree.hasType (state.state.getType()))
            return;

        midiLearn.fromValueTree (tree.getChildWithName ("MIDI_MAP"));
        state.replaceState (tree);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MutaverbsProcessor();
}
