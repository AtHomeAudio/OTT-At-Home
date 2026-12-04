#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/Ott.h"
#include "shared/Presets.h"

// OTT At Home: IN GAIN -> 1..10 OTT stages in a row -> OUT GAIN -> SAFETY (soft ceiling).
class OttProcessor : public juce::AudioProcessor
{
public:
    OttProcessor();
    ~OttProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static std::vector<aha::PresetManager::Factory> factoryPresets();
    static constexpr int maxStack = 10;

    juce::UndoManager undoManager { 30000, 30 };
    juce::AudioProcessorValueTreeState apvts;
    std::unique_ptr<aha::PresetManager> presets;

    float param (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }

    // meters (dB): each band's level going into the first OTT, and coming out of the last one
    std::atomic<float> bandIn[ott::NumBands] {}, bandOut[ott::NumBands] {}, bandGain[ott::NumBands] {};
    std::atomic<float> inPeak { 0.0f }, outPeak { 0.0f };
    std::atomic<bool> safetyHit { false };

    float uiScale = 1.0f;

private:
    void readSettings (ott::Settings&) const;

    // raw parameter values, looked up once (no string lookups on the audio thread)
    struct Ptrs
    {
        std::atomic<float>* thrDn[ott::NumBands] {}, *thrUp[ott::NumBands] {}, *gain[ott::NumBands] {},
            *byp[ott::NumBands] {}, *solo[ott::NumBands] {};
        std::atomic<float>* ratioDn = nullptr, *ratioUp = nullptr, *downward = nullptr, *upward = nullptr, *depth = nullptr,
            *time = nullptr, *xLo = nullptr, *xHi = nullptr, *stack = nullptr, *safety = nullptr, *inGain = nullptr, *outGain = nullptr;
    } ptr;

    std::array<ott::Stage, maxStack> stages;
    int activeStages = 1;
    int maxBlock = 512;
    juce::SmoothedValue<float> smIn, smOut;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OttProcessor)
};
