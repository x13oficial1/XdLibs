#include "PluginProcessor.h"
#include "PluginEditor.h"

XdlibsProcessor::XdlibsProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "XDLIBS_STATE", params::createLayout()) {}

bool XdlibsProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == l.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void XdlibsProcessor::prepareToPlay (double sampleRate, int maxBlock)
{
    rate = sampleRate;
    juce::dsp::ProcessSpec spec { rate, (juce::uint32) maxBlock, (juce::uint32) getTotalNumOutputChannels() };
    gate.prepare (spec); gate.setRatio (10.0f);
    filter.prepare (spec); chorus.prepare (spec); phaser.prepare (spec); reverb.prepare (spec);
    delay.setMaximumDelayInSamples ((int) (rate * 1.1)); delay.prepare (spec);
    shifter.setMaximumDelayInSamples ((int) (rate * 0.1)); shifter.prepare (spec);
    wet.setSize ((int) spec.numChannels, maxBlock);
    for (auto* s : { &mix, &gain, &bypass }) s->reset (rate, 0.02);
    delayTime.reset (rate, 0.1);
    mix.setCurrentAndTargetValue (value ("mix") * 0.01f);
    gain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (value ("output")));
    bypass.setCurrentAndTargetValue (value ("bypass"));
    delayTime.setCurrentAndTargetValue (value ("delayTime") * 0.001f * (float) rate);
    phase = 0.0f;
}

// Pitch por dos lecturas cruzadas de una linea de retardo (ventana de 40 ms).
void XdlibsProcessor::shiftPitch (juce::AudioBuffer<float>& buffer, int length)
{
    const float semis = value ("pitch");
    const float window = (float) rate * 0.04f;
    const float ratio = std::pow (2.0f, semis / 12.0f);
    for (int i = 0; i < length; ++i)
    {
        phase += (1.0f - ratio) / window;
        phase -= std::floor (phase);
        const float other = std::fmod (phase + 0.5f, 1.0f);
        const float fade = std::pow (std::sin (juce::MathConstants<float>::pi * phase), 2.0f);
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            shifter.pushSample (ch, buffer.getSample (ch, i));
            const float a = shifter.popSample (ch, 1.0f + phase * window, false);
            const float b = shifter.popSample (ch, 1.0f + other * window, true);
            if (std::abs (semis) > 0.5f)
                buffer.setSample (ch, i, a * fade + b * (1.0f - fade));
        }
    }
}

// Gate > Pitch > Drive/Crush > Filter > Chorus/Phaser > Delay > Reverb > Mix
void XdlibsProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (wet.getNumSamples() == 0) return;

    mix.setTargetValue (value ("mix") * 0.01f);
    gain.setTargetValue (juce::Decibels::decibelsToGain (value ("output")));
    bypass.setTargetValue (value ("bypass"));
    delayTime.setTargetValue (value ("delayTime") * 0.001f * (float) rate);
    gate.setThreshold (value ("gateThresh"));
    gate.setAttack (value ("gateAttack"));
    gate.setRelease (value ("gateRelease"));
    filter.setCutoffFrequency (juce::jmin (value ("cutoff"), (float) rate * 0.45f));
    filter.setResonance (value ("reso"));
    using Type = juce::dsp::StateVariableTPTFilterType;
    const int type = juce::roundToInt (value ("filterType"));
    filter.setType (type == 1 ? Type::bandpass : type == 2 ? Type::highpass : Type::lowpass);
    chorus.setRate (0.8f); chorus.setDepth (0.3f); chorus.setCentreDelay (8.0f);
    chorus.setMix (value ("chorus") * 0.005f);
    phaser.setRate (0.5f); phaser.setDepth (0.7f); phaser.setCentreFrequency (1000.0f);
    phaser.setMix (value ("phaser") * 0.005f);
    juce::Reverb::Parameters r;
    r.roomSize = value ("revSize") * 0.01f;
    r.wetLevel = value ("revMix") * 0.004f;
    r.dryLevel = 0.5f;
    reverb.setParameters (r);

    const float drive = value ("drive") * 0.01f, crush = value ("crush") * 0.01f;
    const float k = 1.0f + 9.0f * drive, levels = std::pow (2.0f, 16.0f - 12.0f * crush);
    const float send = value ("delayMix") * 0.01f, feedback = value ("delayFb") * 0.01f;
    const int channels = juce::jmin (buffer.getNumChannels(), wet.getNumChannels());

    for (int start = 0; start < buffer.getNumSamples(); start += wet.getNumSamples())
    {
        const int length = juce::jmin (wet.getNumSamples(), buffer.getNumSamples() - start);
        for (int ch = 0; ch < channels; ++ch) wet.copyFrom (ch, 0, buffer, ch, start, length);
        juce::dsp::AudioBlock<float> block = juce::dsp::AudioBlock<float> (wet).getSubBlock (0, (size_t) length);
        juce::dsp::ProcessContextReplacing<float> context (block);

        gate.process (context);
        shiftPitch (wet, length);
        for (int ch = 0; ch < channels; ++ch)
            for (int i = 0; i < length; ++i)
            {
                float x = wet.getSample (ch, i);
                x += drive * (std::tanh (k * x) / std::tanh (k) - x);
                if (crush > 0.0f) x = std::round (x * levels) / levels;
                wet.setSample (ch, i, x);
            }
        filter.process (context);
        chorus.process (context);
        phaser.process (context);
        for (int i = 0; i < length; ++i)
        {
            const float time = delayTime.getNextValue();
            for (int ch = 0; ch < channels; ++ch)
            {
                const float x = wet.getSample (ch, i);
                const float echo = delay.popSample (ch, time);
                delay.pushSample (ch, x + echo * feedback);
                wet.setSample (ch, i, x + echo * send);
            }
        }
        reverb.process (context);

        for (int i = 0; i < length; ++i)
        {
            const float m = mix.getNextValue(), g = gain.getNextValue(), b = bypass.getNextValue();
            for (int ch = 0; ch < channels; ++ch)
            {
                const float in = buffer.getSample (ch, start + i);
                const float out = juce::jlimit (-1.0f, 1.0f, (in + m * (wet.getSample (ch, i) - in)) * g);
                buffer.setSample (ch, start + i, out + b * (in - out));
            }
        }
    }
}

void XdlibsProcessor::set (const char* id, float v)
{
    auto* p = apvts.getParameter (id);
    p->setValueNotifyingHost (p->convertTo0to1 (v));
}

void XdlibsProcessor::remember()
{
    undoStack.push_back (apvts.copyState());
    if (undoStack.size() > 50) undoStack.erase (undoStack.begin());
    redoStack.clear();
}

void XdlibsProcessor::step (std::vector<juce::ValueTree>& from, std::vector<juce::ValueTree>& to)
{
    if (from.empty()) return;
    to.push_back (apvts.copyState());
    apvts.replaceState (from.back());
    from.pop_back();
}

void XdlibsProcessor::loadPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) std::size (params::presets))) return;
    remember();
    for (const auto& d : params::defs)
        if (d.module != params::Master && d.module != params::Gate) set (d.id, d.def);
    for (const auto& pair : juce::StringArray::fromTokens (params::presets[index].values, " ", ""))
        set (pair.upToFirstOccurrenceOf ("=", false, false).toRawUTF8(),
             pair.fromFirstOccurrenceOf ("=", false, false).getFloatValue());
}

void XdlibsProcessor::randomize()
{
    remember();
    juce::Random random;
    for (const auto& d : params::defs)
    {
        if (d.rndLo >= d.rndHi || (bool) apvts.state.getProperty ("lock" + juce::String ((int) d.module), false))
            continue;
        float v = d.rndLo + random.nextFloat() * (d.rndHi - d.rndLo);
        // La mitad de las veces un efecto queda apagado, para no amontonarlos.
        if (d.rndLo == 0.0f && random.nextBool()) v = 0.0f;
        if (juce::String (d.id) == "pitch")
        {
            const float musical[] = { -12, -5, 0, 0, 0, 7, 12 };
            v = musical[random.nextInt (7)];
        }
        set (d.id, v);
    }
}

juce::AudioProcessorEditor* XdlibsProcessor::createEditor() { return new XdlibsEditor (*this); }

void XdlibsProcessor::getStateInformation (juce::MemoryBlock& data)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, data);
}

void XdlibsProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new XdlibsProcessor(); }
