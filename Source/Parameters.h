#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace params
{
enum Module { Pitch, Dist, Filter, Mod, Delay, Verb, Gate, Master };
struct Def { const char *id, *name; float lo, hi, def, rndLo, rndHi; Module module; };

// rndLo == rndHi: Randomize no toca ese control.
inline const Def defs[] = {
    { "pitch", "Pitch", -12, 12, 0, -12, 12, Pitch },
    { "drive", "Drive", 0, 100, 0, 0, 60, Dist },
    { "crush", "Crush", 0, 100, 0, 0, 45, Dist },
    { "cutoff", "Cutoff", 100, 20000, 20000, 2500, 20000, Filter },
    { "reso", "Reso", 0.5f, 8, 0.7f, 0.5f, 2, Filter },
    { "filterType", "LP BP HP", 0, 2, 0, 0, 0, Filter },
    { "chorus", "Chorus", 0, 100, 0, 0, 60, Mod },
    { "phaser", "Phaser", 0, 100, 0, 0, 50, Mod },
    { "delayMix", "Delay", 0, 100, 0, 0, 40, Delay },
    { "delayTime", "Time ms", 30, 1000, 300, 80, 500, Delay },
    { "delayFb", "Feedback", 0, 80, 30, 10, 55, Delay },
    { "revMix", "Reverb", 0, 100, 0, 0, 45, Verb },
    { "revSize", "Size", 0, 100, 50, 20, 85, Verb },
    { "gateThresh", "Gate dB", -80, 0, -80, 0, 0, Gate },
    { "gateAttack", "Attack", 0.1f, 50, 1, 0, 0, Gate },
    { "gateRelease", "Release", 10, 500, 100, 0, 0, Gate },
    { "mix", "Mix", 0, 100, 100, 0, 0, Master },
    { "output", "Output", -24, 12, 0, 0, 0, Master },
    { "bypass", "Bypass", 0, 1, 0, 0, 0, Master } };

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& d : defs)
    {
        const bool whole = juce::String (d.id) == "filterType" || juce::String (d.id) == "bypass"
                        || juce::String (d.id) == "pitch";
        juce::NormalisableRange<float> range (d.lo, d.hi, whole ? 1.0f : 0.01f);
        if (juce::String (d.id) == "cutoff") range.setSkewForCentre (2000.0f);
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { d.id, 1 }, d.name, range, d.def));
    }
    return layout;
}

struct Preset { const char* name; const char* values; };
inline const Preset presets[] = {
    { "Init", "" },
    { "Dark Trap Vox", "pitch=-2 drive=25 cutoff=4500 revMix=20 revSize=65" },
    { "Rage Adlibs", "pitch=12 drive=50 chorus=30 delayMix=20 delayTime=180" },
    { "Melodic Trap", "chorus=35 delayMix=25 delayTime=375 revMix=30" },
    { "Robot Trap", "crush=40 phaser=45 drive=20" },
    { "Dark Drill", "pitch=-5 drive=30 cutoff=3500 revMix=25" },
    { "Dembow Adlibs", "drive=20 delayMix=18 delayTime=240 revMix=12" },
    { "Pitch Dembow", "pitch=7 chorus=25 delayMix=15 delayTime=130" },
    { "Deep Reggaeton", "pitch=-12 cutoff=6000 revMix=22" },
    { "Airy Background", "filterType=2 cutoff=350 chorus=40 revMix=40 revSize=80" },
    { "Radio Voice", "filterType=1 cutoff=1800 reso=1.2 drive=40" },
    { "Alien Voice", "pitch=9 phaser=60 chorus=50 revMix=25" },
    { "Monster Voice", "pitch=-12 drive=45 cutoff=3000" } };
}
