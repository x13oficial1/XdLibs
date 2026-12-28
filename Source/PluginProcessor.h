#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Parameters.h"

class XdlibsProcessor : public juce::AudioProcessor
{
public:
    XdlibsProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }
    const juce::String getName() const override { return "XDLIBS"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void loadPreset (int index);
    void randomize();
    void undo() { step (undoStack, redoStack); }
    void redo() { step (redoStack, undoStack); }

    juce::AudioProcessorValueTreeState apvts;

private:
    float value (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void set (const char* id, float v);
    void step (std::vector<juce::ValueTree>& from, std::vector<juce::ValueTree>& to);
    void remember();
    void shiftPitch (juce::AudioBuffer<float>&, int length);

    std::vector<juce::ValueTree> undoStack, redoStack;
    juce::dsp::NoiseGate<float> gate;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Phaser<float> phaser;
    juce::dsp::Reverb reverb;
    juce::dsp::DelayLine<float> delay, shifter;
    juce::SmoothedValue<float> mix, gain, bypass, delayTime;
    juce::AudioBuffer<float> wet;
    double rate = 44100.0;
    float phase = 0.0f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (XdlibsProcessor)
};
