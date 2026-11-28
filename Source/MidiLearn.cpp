#include "MidiLearn.h"

namespace mutaverbs
{

MidiLearn::MidiLearn (juce::AudioProcessorValueTreeState& state,
                      const juce::StringArray& parameterIds,
                      const juce::StringArray& wrappingParameterIds)
    : ids (parameterIds)
{
    numParams = juce::jmin (ids.size(), maxParams);

    for (int i = 0; i < maxParams; ++i)
        slots[(size_t) i].store (-1);

    for (int i = 0; i < numParams; ++i)
    {
        params[(size_t) i] = state.getParameter (ids[i]);
        jassert (params[(size_t) i] != nullptr);
        wraps[(size_t) i] = wrappingParameterIds.contains (ids[i]);
    }
}

MidiLearn::Mapping MidiLearn::unpack (int v) noexcept
{
    Mapping m;
    if (v < 0)
        return m;
    m.mapped  = true;
    m.channel = (v >> 16) & 0xff;
    m.cc      = (v >> 8) & 0xff;
    m.mode    = (Mode) (v & 0xff);
    return m;
}

//==============================================================================
void MidiLearn::processMidi (const juce::MidiBuffer& midi)
{
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (! msg.isController())
            continue;

        const int ch  = msg.getChannel();
        const int cc  = msg.getControllerNumber();
        const int val = msg.getControllerValue();
        lastActivity.store ((ch << 8) | cc);

        // Learning: bind this CC to the armed parameter.
        const int armed = learning.load();
        if (armed >= 0 && armed < numParams)
        {
            // a CC drives only one parameter: unbind it elsewhere
            for (int i = 0; i < numParams; ++i)
            {
                const auto m = unpack (slots[(size_t) i].load());
                if (m.mapped && m.channel == ch && m.cc == cc)
                    slots[(size_t) i].store (-1);
            }

            const auto previous = unpack (slots[(size_t) armed].load());
            // endless-encoder knobs default to relative mode is NOT assumed:
            // most controllers send absolute values, so keep the previous mode or absolute.
            const Mode mode = previous.mapped ? previous.mode : Mode::Absolute;
            slots[(size_t) armed].store (pack (ch, cc, mode));
            learning.store (-1);
            changeCount.fetch_add (1);
            continue;  // don't jump the parameter on the learning message itself
        }

        for (int i = 0; i < numParams; ++i)
        {
            const auto m = unpack (slots[(size_t) i].load());
            if (m.mapped && m.channel == ch && m.cc == cc)
                applyCC (i, m.mode, val);
        }
    }
}

void MidiLearn::applyCC (int i, Mode mode, int value)
{
    auto* p = params[(size_t) i];
    if (p == nullptr)
        return;

    const bool isBool = dynamic_cast<juce::AudioParameterBool*> (p) != nullptr;
    float newValue = p->getValue();

    if (mode == Mode::Absolute)
    {
        newValue = isBool ? (value >= 64 ? 1.0f : 0.0f)
                          : (float) value / 127.0f;
        // For a wrapping knob, CC 127 should land on the same engine as CC 0
        // would after a full turn; mapping 0..127 -> 0..1 already does that.
    }
    else
    {
        int delta = 0;
        if (mode == Mode::RelativeOffset64)
            delta = value - 64;
        else
            delta = value < 64 ? value : value - 128;

        if (delta == 0)
            return;

        if (isBool)
        {
            newValue = delta > 0 ? 1.0f : 0.0f;
        }
        else
        {
            const float step = (float) delta / 200.0f;  // 200 ticks per full range
            newValue += step;
            if (wraps[(size_t) i])
                newValue -= std::floor (newValue);
            else
                newValue = juce::jlimit (0.0f, 1.0f, newValue);
        }
    }

    if (std::abs (newValue - p->getValue()) > 1.0e-6f)
        p->setValueNotifyingHost (newValue);
}

//==============================================================================
void MidiLearn::startLearning (int paramIndex)
{
    if (paramIndex >= 0 && paramIndex < numParams)
    {
        learning.store (paramIndex);
        changeCount.fetch_add (1);
    }
}

void MidiLearn::cancelLearning()
{
    learning.store (-1);
    changeCount.fetch_add (1);
}

MidiLearn::Mapping MidiLearn::getMapping (int paramIndex) const
{
    if (paramIndex < 0 || paramIndex >= numParams)
        return {};
    return unpack (slots[(size_t) paramIndex].load());
}

void MidiLearn::clearMapping (int paramIndex)
{
    if (paramIndex >= 0 && paramIndex < numParams)
    {
        slots[(size_t) paramIndex].store (-1);
        changeCount.fetch_add (1);
    }
}

void MidiLearn::clearAll()
{
    for (int i = 0; i < numParams; ++i)
        slots[(size_t) i].store (-1);
    learning.store (-1);
    changeCount.fetch_add (1);
}

void MidiLearn::setMode (int paramIndex, Mode mode)
{
    if (paramIndex < 0 || paramIndex >= numParams)
        return;
    auto m = getMapping (paramIndex);
    if (! m.mapped)
        return;
    slots[(size_t) paramIndex].store (pack (m.channel, m.cc, mode));
    changeCount.fetch_add (1);
}

juce::String MidiLearn::getParamName (int paramIndex) const
{
    if (paramIndex >= 0 && paramIndex < numParams && params[(size_t) paramIndex] != nullptr)
        return params[(size_t) paramIndex]->getName (32);
    return {};
}

//==============================================================================
juce::ValueTree MidiLearn::toValueTree() const
{
    juce::ValueTree tree ("MIDI_MAP");
    for (int i = 0; i < numParams; ++i)
    {
        const auto m = getMapping (i);
        if (! m.mapped)
            continue;
        juce::ValueTree e ("MAP");
        e.setProperty ("param", ids[i], nullptr);
        e.setProperty ("channel", m.channel, nullptr);
        e.setProperty ("cc", m.cc, nullptr);
        e.setProperty ("mode", (int) m.mode, nullptr);
        tree.appendChild (e, nullptr);
    }
    return tree;
}

void MidiLearn::fromValueTree (const juce::ValueTree& tree)
{
    if (! tree.hasType ("MIDI_MAP"))
        return;

    for (int i = 0; i < numParams; ++i)
        slots[(size_t) i].store (-1);

    for (const auto& e : tree)
    {
        const int index = ids.indexOf (e.getProperty ("param").toString());
        if (index < 0 || index >= numParams)
            continue;
        const int ch   = juce::jlimit (1, 16, (int) e.getProperty ("channel", 1));
        const int cc   = juce::jlimit (0, 127, (int) e.getProperty ("cc", 0));
        const int mode = juce::jlimit (0, 2, (int) e.getProperty ("mode", 0));
        slots[(size_t) index].store (pack (ch, cc, (Mode) mode));
    }
    changeCount.fetch_add (1);
}

} // namespace mutaverbs
