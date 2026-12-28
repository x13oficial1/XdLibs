#pragma once
#include "PluginProcessor.h"

class XdlibsEditor : public juce::AudioProcessorEditor
{
public:
    explicit XdlibsEditor (XdlibsProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::Slider output;
    juce::AudioProcessorValueTreeState::SliderAttachment outputAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (XdlibsEditor)
};
