#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

namespace
{
    const char* bandSuffix[] = { "_l", "_m", "_h" };
    const char* bandName[] = { "Low", "Mid", "High" };

    String dbText (float v) { return (v > 0.05f ? "+" : "") + String (v, 1) + " dB"; }
    String hzText (float v) { return v >= 1000.0f ? String (v / 1000.0f, 2) + " kHz" : String (roundToInt (v)) + " Hz"; }
    String pctText (float v) { return String (roundToInt (v)) + "%"; }
}

AudioProcessorValueTreeState::ParameterLayout OttProcessor::createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;
    using F = AudioParameterFloat;
    using A = AudioParameterFloatAttributes;
    const ott::Settings defaults;

    auto pct = [] (float v, int) { return pctText (v); };
    auto db = [] (float v, int) { return dbText (v); };

    layout.add (std::make_unique<F> (ParameterID { "depth", 1 }, "Depth", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, A().withStringFromValueFunction (pct)));
    layout.add (std::make_unique<F> (ParameterID { "time", 1 }, "Time", NormalisableRange<float> (0.0f, 400.0f, 0.1f, 0.5f), 100.0f, A().withStringFromValueFunction (pct)));
    layout.add (std::make_unique<F> (ParameterID { "in_gain", 1 }, "In Gain", NormalisableRange<float> (-24.0f, 24.0f, 0.01f), 0.0f, A().withStringFromValueFunction (db)));
    layout.add (std::make_unique<F> (ParameterID { "out_gain", 1 }, "Out Gain", NormalisableRange<float> (-24.0f, 24.0f, 0.01f), 0.0f, A().withStringFromValueFunction (db)));
    layout.add (std::make_unique<F> (ParameterID { "upward", 1 }, "Upward", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, A().withStringFromValueFunction (pct)));
    layout.add (std::make_unique<F> (ParameterID { "downward", 1 }, "Downward", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, A().withStringFromValueFunction (pct)));

    for (int b = 0; b < ott::NumBands; ++b)
    {
        const String sfx (bandSuffix[b]), nm (bandName[b]);
        layout.add (std::make_unique<F> (ParameterID { "gain" + sfx, 1 }, nm + " Gain", NormalisableRange<float> (-24.0f, 24.0f, 0.01f), 0.0f, A().withStringFromValueFunction (db)));
        layout.add (std::make_unique<F> (ParameterID { "thr_dn" + sfx, 1 }, nm + " Down Threshold", NormalisableRange<float> (-60.0f, 0.0f, 0.1f), defaults.thrDown[b], A().withStringFromValueFunction (db)));
        layout.add (std::make_unique<F> (ParameterID { "thr_up" + sfx, 1 }, nm + " Up Threshold", NormalisableRange<float> (-80.0f, 0.0f, 0.1f), defaults.thrUp[b], A().withStringFromValueFunction (db)));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { "solo" + sfx, 1 }, nm + " Solo", false));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { "byp" + sfx, 1 }, nm + " Bypass", false));
    }

    layout.add (std::make_unique<F> (ParameterID { "xover_lo", 1 }, "Low Crossover", NormalisableRange<float> (40.0f, 600.0f, 0.1f, 0.5f), defaults.xLow, A().withStringFromValueFunction ([] (float v, int) { return hzText (v); })));
    layout.add (std::make_unique<F> (ParameterID { "xover_hi", 1 }, "High Crossover", NormalisableRange<float> (800.0f, 12000.0f, 1.0f, 0.5f), defaults.xHigh, A().withStringFromValueFunction ([] (float v, int) { return hzText (v); })));
    layout.add (std::make_unique<F> (ParameterID { "ratio_dn", 1 }, "Down Ratio", NormalisableRange<float> (1.0f, 100.0f, 0.01f, 0.4f), defaults.ratioDown,
                                     A().withStringFromValueFunction ([] (float v, int) { return String (v, v < 10.0f ? 2 : 1) + ":1"; })));
    layout.add (std::make_unique<F> (ParameterID { "ratio_up", 1 }, "Up Ratio", NormalisableRange<float> (1.0f, 20.0f, 0.01f, 0.5f), defaults.ratioUp,
                                     A().withStringFromValueFunction ([] (float v, int) { return "1:" + String (v, 2); })));

    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "stack", 1 }, "Stack", 1, maxStack, 1));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "safety", 1 }, "Safety", true));
    return layout;
}

OttProcessor::OttProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, "OTT", createLayout())
{
    auto get = [this] (const String& id) { return apvts.getRawParameterValue (id); };
    for (int b = 0; b < ott::NumBands; ++b)
    {
        const String sfx (bandSuffix[b]);
        ptr.thrDn[b] = get ("thr_dn" + sfx);
        ptr.thrUp[b] = get ("thr_up" + sfx);
        ptr.gain[b] = get ("gain" + sfx);
        ptr.byp[b] = get ("byp" + sfx);
        ptr.solo[b] = get ("solo" + sfx);
    }
    ptr.ratioDn = get ("ratio_dn");
    ptr.ratioUp = get ("ratio_up");
    ptr.downward = get ("downward");
    ptr.upward = get ("upward");
    ptr.depth = get ("depth");
    ptr.time = get ("time");
    ptr.xLo = get ("xover_lo");
    ptr.xHi = get ("xover_hi");
    ptr.stack = get ("stack");
    ptr.safety = get ("safety");
    ptr.inGain = get ("in_gain");
    ptr.outGain = get ("out_gain");

    presets = std::make_unique<aha::PresetManager> (apvts, "OTT At Home", factoryPresets());
    undoManager.clearUndoHistory();
    for (int b = 0; b < ott::NumBands; ++b)
        bandIn[b] = bandOut[b] = -120.0f;
}

bool OttProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != AudioChannelSet::mono() && out != AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void OttProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    maxBlock = jmax (16, samplesPerBlock);
    const int channels = jmax (1, jmin (2, getTotalNumOutputChannels()));
    for (auto& s : stages)
        s.prepare (sampleRate, channels);
    activeStages = (int) param ("stack");

    smIn.reset (sampleRate, 0.03);
    smOut.reset (sampleRate, 0.03);
    smIn.setCurrentAndTargetValue (Decibels::decibelsToGain (param ("in_gain")));
    smOut.setCurrentAndTargetValue (Decibels::decibelsToGain (param ("out_gain")));
}

void OttProcessor::readSettings (ott::Settings& s) const
{
    for (int b = 0; b < ott::NumBands; ++b)
    {
        s.thrDown[b] = ptr.thrDn[b]->load();
        s.thrUp[b] = ptr.thrUp[b]->load();
        s.bandGainDb[b] = ptr.gain[b]->load();
        s.bypass[b] = ptr.byp[b]->load() > 0.5f;
        s.solo[b] = ptr.solo[b]->load() > 0.5f;
    }

    s.ratioDown = ptr.ratioDn->load();
    s.ratioUp = ptr.ratioUp->load();
    s.downward = ptr.downward->load() * 0.01f;
    s.upward = ptr.upward->load() * 0.01f;
    s.depth = ptr.depth->load() * 0.01f;
    s.timeScale = ptr.time->load() * 0.01f;
    s.xLow = ptr.xLo->load();
    s.xHigh = ptr.xHi->load();
}

void OttProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int nch = jmin (2, buffer.getNumChannels(), getTotalNumInputChannels());

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, n);
    if (n == 0 || nch == 0)
        return;

    ott::Settings s;
    readSettings (s);

    const int stack = jlimit (1, maxStack, (int) ptr.stack->load());
    for (int k = activeStages; k < stack; ++k)   // stages switched on start from silence
        stages[(size_t) k].reset();
    activeStages = stack;
    for (int k = 0; k < stack; ++k)
        stages[(size_t) k].setCrossovers (s.xLow, s.xHigh);

    smIn.setTargetValue (Decibels::decibelsToGain (ptr.inGain->load()));
    smOut.setTargetValue (Decibels::decibelsToGain (ptr.outGain->load()));
    const bool safety = ptr.safety->load() > 0.5f;

    float* io[2] = { buffer.getWritePointer (0), nch > 1 ? buffer.getWritePointer (1) : nullptr };
    float pin = 0.0f, pout = 0.0f;
    bool clipped = false;

    for (int i = 0; i < n; ++i)
    {
        const float g = smIn.getNextValue();
        for (int ch = 0; ch < nch; ++ch)
        {
            io[ch][i] *= g;
            pin = jmax (pin, std::abs (io[ch][i]));
        }
    }

    for (int pos = 0; pos < n; pos += maxBlock)
    {
        const int len = jmin (maxBlock, n - pos);
        float* chunk[2] = { io[0] + pos, nch > 1 ? io[1] + pos : nullptr };
        for (int k = 0; k < stack; ++k)
            stages[(size_t) k].process (chunk, nch, len, s);
    }

    for (int i = 0; i < n; ++i)
    {
        const float g = smOut.getNextValue();
        for (int ch = 0; ch < nch; ++ch)
        {
            float y = io[ch][i] * g;
            if (safety)
            {
                clipped = clipped || std::abs (y) > 0.773f;
                y = ott::safetyClip (y);
            }
            io[ch][i] = y;
            pout = jmax (pout, std::abs (y));
        }
    }

    // meters
    const auto& first = stages[0];
    const auto& last = stages[(size_t) stack - 1];
    bool anySolo = false;
    for (auto v : s.solo)
        anySolo = anySolo || v;

    for (int b = 0; b < ott::NumBands; ++b)
    {
        bandIn[b] = first.levelDb[b];
        bandGain[b] = first.gainDb[b];
        const float gl = s.bypass[b] ? 1.0f : Decibels::decibelsToGain (last.gainDb[b], -200.0f);
        const float w = (anySolo && ! s.solo[b]) ? 0.0f : 1.0f + s.depth * (gl - 1.0f);
        bandOut[b] = last.levelDb[b] + Decibels::gainToDecibels (std::abs (w), -200.0f);
    }

    inPeak.store (pin);
    outPeak.store (pout);
    if (clipped)
        safetyHit.store (true);
}

void OttProcessor::getStateInformation (MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
    {
        xml->setAttribute ("uiScale", uiScale);
        copyXmlToBinary (*xml, destData);
    }
}

void OttProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;

    uiScale = jlimit (0.5f, 2.0f, (float) xml->getDoubleAttribute ("uiScale", 1.0));
    xml->removeAttribute ("uiScale");
    apvts.replaceState (ValueTree::fromXml (*xml));
}

std::vector<aha::PresetManager::Factory> OttProcessor::factoryPresets()
{
    return {
        { "Init", {} },
        { "The Usual (30%)", { { "depth", 30.0f } } },
        { "Half", { { "depth", 50.0f } } },
        { "Upward Only", { { "downward", 0.0f }, { "depth", 60.0f } } },
        { "Downward Only", { { "upward", 0.0f }, { "depth", 70.0f } } },
        { "Fast & Crispy", { { "time", 25.0f }, { "gain_h", 3.0f }, { "depth", 45.0f } } },
        { "Slow Glue", { { "time", 250.0f }, { "depth", 40.0f } } },
        { "Keep The Low End", { { "byp_l", 1.0f }, { "depth", 60.0f } } },
        { "Air Lift", { { "gain_h", 6.0f }, { "gain_l", -3.0f }, { "depth", 45.0f } } },
        { "2 OTTs", { { "stack", 2.0f }, { "depth", 50.0f } } },
        { "5 OTTs", { { "stack", 5.0f }, { "depth", 40.0f } } },
        { "10 OTTs (why)", { { "stack", 10.0f } } },
    };
}

AudioProcessorEditor* OttProcessor::createEditor()
{
    return new OttEditor (*this);
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OttProcessor();
}
