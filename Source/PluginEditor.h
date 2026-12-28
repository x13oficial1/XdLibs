#pragma once
#include "PluginProcessor.h"

class XdlibsEditor : public juce::AudioProcessorEditor
{
public:
    explicit XdlibsEditor (XdlibsProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    XdlibsProcessor& processor;
    juce::OwnedArray<juce::Slider> knobs;
    juce::OwnedArray<juce::Label> labels;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> attachments;
    juce::OwnedArray<juce::ToggleButton> locks;
    juce::ComboBox presets;
    juce::TextButton random { "RANDOMIZE FX" }, undo { "Undo" }, redo { "Redo" };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (XdlibsEditor)
};
