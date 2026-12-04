#pragma once

#include "PluginProcessor.h"
#include "shared/TopBar.h"

// The three band meters (High on top). Each row shows the level going in (thin, dim) and coming
// out (band colour), with the two thresholds as draggable lines: pink = pushed DOWN above it,
// accent 2 = pulled UP below it.
class BandMeters : public juce::Component
{
public:
    explicit BandMeters (OttProcessor& p) : proc (p) {}

    void tick();
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

    juce::Rectangle<int> rowBounds (int row) const;   // row 0 = High

    static constexpr float minDb = -72.0f, maxDb = 0.0f;

private:
    juce::Rectangle<float> meterArea (int row) const;
    float dbToX (int row, float db) const;
    float xToDb (int row, float x) const;
    juce::RangedAudioParameter* hit (juce::Point<float> pos) const;

    OttProcessor& proc;
    float shownIn[ott::NumBands] { -120.0f, -120.0f, -120.0f }, shownOut[ott::NumBands] { -120.0f, -120.0f, -120.0f };
    juce::RangedAudioParameter* dragging = nullptr;
};

//==============================================================================
class OttEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit OttEditor (OttProcessor&);
    ~OttEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override {}
    void mouseDown (const juce::MouseEvent&) override { proc.undoManager.beginNewTransaction(); }   // one undo step per click
    void setScale (float s);
    void tickForTest() { top->refresh(); timerCallback(); }

    static constexpr int baseW = 900, baseH = 560;

private:
    void timerCallback() override;
    void layout();
    void applyColours();

    OttProcessor& proc;
    aha::ui::AhaLnF lnf;
    juce::Component content;
    std::unique_ptr<aha::ui::TopBar> top;

    aha::ui::Panel bandsPanel { "BANDS" }, ottPanel { "OTT" }, stackPanel { "STACK" }, bellsPanel { "BELLS & WHISTLES" };
    BandMeters meters;
    std::unique_ptr<aha::ui::Knob> bandGain[ott::NumBands];
    std::unique_ptr<aha::ui::ParamToggle> solo[ott::NumBands], bypass[ott::NumBands];
    std::unique_ptr<aha::ui::Knob> depth, time, inGain, outGain, upward, downward, xLo, xHi, ratioDn, ratioUp;
    std::unique_ptr<aha::ui::ChoiceButtons> stack;
    std::unique_ptr<aha::ui::ParamToggle> safety;
    juce::Label stackText;

    float scale = 1.0f;
    int lastStack = -1;
    double lastTick = 0.0, lookChangedAt = 0.0, safetyFlashUntil = 0.0;
    bool lookDirty = false;
    float level = 0.0f;
    juce::TooltipWindow tooltips { this, 700 };
};
