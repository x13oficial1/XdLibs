#include "PluginEditor.h"

XdlibsEditor::XdlibsEditor (XdlibsProcessor& p)
    : AudioProcessorEditor (&p), outputAttachment (p.apvts, "output", output)
{
    output.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    output.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
    output.setTextValueSuffix (" dB");
    output.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffb026ff));
    addAndMakeVisible (output);
    setResizable (true, true);
    setResizeLimits (450, 300, 1500, 1000);
    setSize (750, 500);
}

void XdlibsEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0b0812));
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (juce::FontOptions (48.0f, juce::Font::bold)));
    g.drawText ("XDLIBS", 0, 30, getWidth(), 56, juce::Justification::centred);
    g.setColour (juce::Colour (0xffff2bd6));
    g.setFont (juce::Font (juce::FontOptions (16.0f)));
    g.drawText ("NEXT GENERATION VOCAL FX  -  PROD. BY X13", 0, 90, getWidth(), 24,
                juce::Justification::centred);
}

void XdlibsEditor::resized()
{
    output.setBounds (getLocalBounds().withSizeKeepingCentre (140, 160).translated (0, 50));
}
