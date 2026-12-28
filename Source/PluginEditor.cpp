#include "PluginEditor.h"

XdlibsEditor::XdlibsEditor (XdlibsProcessor& p) : AudioProcessorEditor (&p), processor (p)
{
    for (const auto& d : params::defs)
    {
        auto* s = knobs.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow));
        s->setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffb026ff));
        s->setColour (juce::Slider::thumbColourId, juce::Colour (0xffff2bd6));
        addAndMakeVisible (s);
        attachments.add (new juce::AudioProcessorValueTreeState::SliderAttachment (p.apvts, d.id, *s));
        auto* l = labels.add (new juce::Label ({}, d.name));
        l->setJustificationType (juce::Justification::centred);
        addAndMakeVisible (l);
    }

    const char* names[] = { "Lock Pitch", "Lock Dist", "Lock Filter", "Lock Mod", "Lock Delay", "Lock Reverb" };
    for (int i = 0; i < 6; ++i)
    {
        auto* b = locks.add (new juce::ToggleButton (names[i]));
        const juce::Identifier key ("lock" + juce::String (i));
        b->setToggleState (p.apvts.state.getProperty (key, false), juce::dontSendNotification);
        b->onClick = [this, b, key] { processor.apvts.state.setProperty (key, b->getToggleState(), nullptr); };
        addAndMakeVisible (b);
    }

    for (int i = 0; i < (int) std::size (params::presets); ++i)
        presets.addItem (params::presets[i].name, i + 1);
    presets.setTextWhenNothingSelected ("Presets");
    presets.onChange = [this] { processor.loadPreset (presets.getSelectedId() - 1); };
    random.onClick = [this] { processor.randomize(); };
    undo.onClick = [this] { processor.undo(); };
    redo.onClick = [this] { processor.redo(); };
    random.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff7a12b8));
    for (auto* c : std::initializer_list<juce::Component*> { &presets, &random, &undo, &redo })
        addAndMakeVisible (c);
    setSize (900, 600);
}

void XdlibsEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0b0812));
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (juce::FontOptions (34.0f, juce::Font::bold)));
    g.drawText ("XDLIBS", 20, 10, 200, 40, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xffff2bd6));
    g.setFont (juce::Font (juce::FontOptions (14.0f)));
    g.drawText ("NEXT GENERATION VOCAL FX - PROD. BY X13", 20, 50, 400, 20, juce::Justification::centredLeft);
}

void XdlibsEditor::resized()
{
    presets.setBounds (440, 20, 220, 30);
    undo.setBounds (680, 20, 90, 30);
    redo.setBounds (780, 20, 90, 30);
    random.setBounds (440, 60, 430, 36);
    for (int i = 0; i < knobs.size(); ++i)
    {
        const int x = 20 + (i % 7) * 124, y = 110 + (i / 7) * 145;
        labels[i]->setBounds (x, y, 110, 20);
        knobs[i]->setBounds (x, y + 20, 110, 110);
    }
    for (int i = 0; i < locks.size(); ++i)
        locks[i]->setBounds (20 + i * 145, 560, 135, 28);
}
