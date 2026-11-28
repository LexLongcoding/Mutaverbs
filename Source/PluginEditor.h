#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "MoonLookAndFeel.h"

namespace mutaverbs::ui
{

// Implemented by the editor: lets every control open the MIDI menu / arm learn.
struct LearnHost
{
    virtual ~LearnHost() = default;
    virtual bool learnModeActive() const = 0;
    virtual void armLearn (int paramIndex) = 0;
    virtual void showMidiMenu (int paramIndex, juce::Component& target) = 0;
    virtual MidiLearn& getMidiLearn() = 0;
    virtual float getPulse() const = 0;  // 0..1, for learn glow
};

// Shared mouse handling: right-click = MIDI menu, click in learn mode = arm.
// Returns true if the event was consumed.
inline bool handleLearnMouseDown (LearnHost& host, int index, juce::Component& c, const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        host.showMidiMenu (index, c);
        return true;
    }
    if (host.learnModeActive())
    {
        host.armLearn (index);
        return true;
    }
    return false;
}

void paintLearnHalo (juce::Graphics& g, LearnHost& host, int index, juce::Rectangle<float> area, bool round);

//==============================================================================
class LearnableSlider : public juce::Slider
{
public:
    LearnableSlider (LearnHost& h, int idx) : host (h), index (idx) {}

    void mouseDown (const juce::MouseEvent& e) override
    {
        swallowing = handleLearnMouseDown (host, index, *this, e);
        if (! swallowing) Slider::mouseDown (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (! swallowing) Slider::mouseDrag (e); }
    void mouseUp   (const juce::MouseEvent& e) override { if (! swallowing) Slider::mouseUp (e); swallowing = false; }
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (! host.learnModeActive()) Slider::mouseDoubleClick (e); }

private:
    LearnHost& host;
    int index;
    bool swallowing = false;
};

class KnobUnit : public juce::Component
{
public:
    KnobUnit (LearnHost& host, juce::AudioProcessorValueTreeState& state,
              const juce::String& paramId, const juce::String& label);

    void resized() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;

    int getIndex() const noexcept { return index; }

private:
    LearnHost& host;
    int index;
    juce::String name;
    LearnableSlider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

//==============================================================================
class LearnableToggle : public juce::ToggleButton
{
public:
    LearnableToggle (LearnHost& h, int idx, const juce::String& buttonText)
        : juce::ToggleButton (buttonText), host (h), index (idx) {}

    void mouseDown (const juce::MouseEvent& e) override
    {
        swallowing = handleLearnMouseDown (host, index, *this, e);
        if (! swallowing) ToggleButton::mouseDown (e);
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (! swallowing) ToggleButton::mouseUp (e);
        swallowing = false;
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (! swallowing) ToggleButton::mouseDrag (e); }
    void paintOverChildren (juce::Graphics& g) override;

    int getIndex() const noexcept { return index; }

private:
    LearnHost& host;
    int index;
    bool swallowing = false;
};

//==============================================================================
// Endless morph encoder: Beads / Clouds / Elements each own a third of the circle.
class MorphKnob : public juce::Component
{
public:
    MorphKnob (LearnHost& host, juce::AudioProcessorValueTreeState& state);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    int getIndex() const noexcept { return index; }
    static juce::String describe (float morph);

private:
    void nudge (float delta, bool asGesture);
    juce::Rectangle<float> dialArea() const;

    LearnHost& host;
    int index;
    float value = 1.0f / 3.0f;
    juce::ParameterAttachment attachment;
    bool swallowing = false, dragging = false;
    juce::Point<float> lastDrag;
};

} // namespace mutaverbs::ui

//==============================================================================
class MutaverbsEditor : public juce::AudioProcessorEditor,
                        public mutaverbs::ui::LearnHost,
                        private juce::Timer
{
public:
    explicit MutaverbsEditor (MutaverbsProcessor&);
    ~MutaverbsEditor() override;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    // LearnHost
    bool learnModeActive() const override { return learnButton.getToggleState(); }
    void armLearn (int paramIndex) override;
    void showMidiMenu (int paramIndex, juce::Component& target) override;
    mutaverbs::MidiLearn& getMidiLearn() override { return processor.midiLearn; }
    float getPulse() const override { return pulse; }

private:
    void timerCallback() override;
    void renderBackground();
    juce::String statusText() const;

    MutaverbsProcessor& processor;
    mutaverbs::ui::MoonLookAndFeel lnf;

    mutaverbs::ui::MorphKnob morph;
    mutaverbs::ui::KnobUnit decay, damping, diffusion, shimmer, drive, mix, output;
    mutaverbs::ui::LearnableToggle freeze, vintage;
    juce::ToggleButton learnButton { "MIDI Learn" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freezeAttach, vintageAttach;

    juce::Image background;
    juce::Rectangle<int> morphPanel, knobPanel, statusArea;
    float pulse = 0.0f;
    uint32_t lastChangeCount = 0;
    int lastLearning = -2;
    juce::String lastStatus;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MutaverbsEditor)
};
