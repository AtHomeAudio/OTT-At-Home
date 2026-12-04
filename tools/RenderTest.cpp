// Offline test for OTT At Home: levels for every preset and stack size, depth-0 transparency,
// silence, solo, state / undo, and editor snapshots.
// Usage: OttTest <outputDir> [site]   (site = just the 2x website screenshots)
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <iostream>

using namespace juce;

static constexpr double sr = 48000.0;

static AudioBuffer<float> drumLoop()
{
    const int len = (int) (sr * 3.0);
    AudioBuffer<float> b (2, len);
    double kickPhase = 0.0, sawPhase = 0.0;
    Random rng (7);
    float verb = 0.0f;

    for (int i = 0; i < len; ++i)
    {
        const double t = (double) i / sr;
        const double tk = std::fmod (t, 0.5);
        kickPhase += (48.0 + 140.0 * std::exp (-tk * 28.0)) / sr;
        const float kick = (float) (std::sin (MathConstants<double>::twoPi * kickPhase) * std::exp (-tk * 7.0));
        sawPhase += 110.0 / sr;
        const float saw = (float) (2.0 * (sawPhase - std::floor (sawPhase)) - 1.0);
        const double th = std::fmod (t + 0.25, 0.5);
        const float hat = (float) ((rng.nextFloat() - 0.5f) * std::exp (-th * 60.0) * 0.4);
        verb = 0.9995f * verb + 0.0005f * (rng.nextFloat() - 0.5f);   // quiet noisy tail
        const float v = 0.4f * kick + 0.05f * saw + hat + verb;
        b.setSample (0, i, v);
        b.setSample (1, i, v * 0.95f);
    }
    return b;
}

static AudioBuffer<float> run (OttProcessor& p, const AudioBuffer<float>& in, int block = 256)
{
    p.prepareToPlay (sr, 256);
    AudioBuffer<float> out (in);
    MidiBuffer midi;
    for (int pos = 0; pos < in.getNumSamples(); pos += block)
    {
        const int n = jmin (block, in.getNumSamples() - pos);
        AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, pos, n);
        p.processBlock (view, midi);
    }
    return out;
}

static bool finite (const AudioBuffer<float>& b)
{
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (ch, i)))
                return false;
    return true;
}

static float rmsDb (const AudioBuffer<float>& b, int from = 0)
{
    return Decibels::gainToDecibels (b.getRMSLevel (0, from, b.getNumSamples() - from), -200.0f);
}

static void set (OttProcessor& p, const String& id, float v)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

static void writeWav (const AudioBuffer<float>& b, const File& f)
{
    f.deleteFile();
    WavAudioFormat wav;
    std::unique_ptr<OutputStream> stream = f.createOutputStream();
    if (auto w = wav.createWriterFor (stream, AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (2).withBitsPerSample (24)))
        w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

static void report (const String& name, const AudioBuffer<float>& in, const AudioBuffer<float>& out)
{
    std::cout << name.paddedRight (' ', 22) << " peak " << String (out.getMagnitude (0, out.getNumSamples()), 3)
              << "  rms " << String (rmsDb (out), 1) << " dB (in " << String (rmsDb (in), 1) << ")"
              << (finite (out) ? "" : "  NON-FINITE!") << std::endl;
}

static void snapshot (Component& c, const File& f)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds());
    f.deleteFile();
    FileOutputStream fos (f);
    PNGImageFormat().writeImageToStream (img, fos);
    std::cout << "snapshot " << f.getFileName() << std::endl;
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const File outDir { String (argc > 1 ? argv[1] : "ott_test") };
    outDir.createDirectory();
    const auto in = drumLoop();
    writeWav (in, outDir.getChildFile ("input.wav"));

    // screenshots for the website, at 2x: OttTest <dir> site
    if (argc > 2 && String (argv[2]) == "site")
    {
        AudioBuffer<float> part (2, (int) (sr * 1.08));
        for (int ch = 0; ch < 2; ++ch)
            part.copyFrom (ch, 0, in, ch, 0, part.getNumSamples());

        struct Shot { const char* file; int preset; };
        for (auto s : { Shot { "site_one.png", 0 }, Shot { "site_ten.png", 11 } })
        {
            auto p = std::make_unique<OttProcessor>();
            p->presets->loadFactory (s.preset);
            p->uiScale = 2.0f;
            run (*p, part);
            std::unique_ptr<AudioProcessorEditor> ed (p->createEditorAndMakeActive());
            auto* e = dynamic_cast<OttEditor*> (ed.get());
            for (int i = 0; i < 15; ++i)
                e->tickForTest();
            snapshot (*e, outDir.getChildFile (s.file));
            p->editorBeingDeleted (ed.get());
        }
        return 0;
    }

    std::cout << "== factory presets ==" << std::endl;
    {
        auto p = std::make_unique<OttProcessor>();
        for (int i = 0; i < p->presets->numFactory(); ++i)
        {
            p->presets->loadFactory (i);
            auto out = run (*p, in);
            report (p->presets->factoryName (i), in, out);
            if (i == 0 || i == p->presets->numFactory() - 1)
                writeWav (out, outDir.getChildFile ("preset_" + String (i) + ".wav"));
        }
    }

    std::cout << "== stack 1..10, depth 100% (safety on) ==" << std::endl;
    for (int n = 1; n <= OttProcessor::maxStack; ++n)
    {
        auto p = std::make_unique<OttProcessor>();
        set (*p, "stack", (float) n);
        report ("stack " + String (n), in, run (*p, in));
    }
    {
        auto p = std::make_unique<OttProcessor>();
        set (*p, "stack", 10.0f);
        set (*p, "safety", 0.0f);
        report ("stack 10, no safety", in, run (*p, in));
    }

    // depth 0 has to be transparent in magnitude (LR crossovers + allpass sum flat)
    {
        auto p = std::make_unique<OttProcessor>();
        set (*p, "depth", 0.0f);
        const int len = 8192;
        AudioBuffer<float> imp (2, len);
        imp.clear();
        imp.setSample (0, 0, 1.0f);
        imp.setSample (1, 0, 1.0f);
        auto out = run (*p, imp);
        dsp::FFT fft (13);
        std::vector<float> data (2 * len, 0.0f);
        for (int i = 0; i < len; ++i)
            data[(size_t) i] = out.getSample (0, i);
        fft.performFrequencyOnlyForwardTransform (data.data());
        float lo = 100.0f, hi = -100.0f;
        for (int k = 2; k < len / 2 - 10; ++k)
        {
            const float db = Decibels::gainToDecibels (data[(size_t) k]);
            lo = jmin (lo, db);
            hi = jmax (hi, db);
        }
        std::cout << "depth 0 magnitude response: " << lo << " .. " << hi << " dB (want ~0)" << std::endl;
    }

    // silence stays silent (even with 10 stacks of upward compression)
    {
        auto p = std::make_unique<OttProcessor>();
        set (*p, "stack", 10.0f);
        AudioBuffer<float> zero (2, 48000);
        zero.clear();
        auto out = run (*p, zero);
        std::cout << "silence through 10 stacks: peak " << out.getMagnitude (0, out.getNumSamples()) << std::endl;
    }

    // solo the mid band: a 40 Hz sine should all but vanish, a 1 kHz one should pass
    {
        auto tone = [] (double f)
        {
            AudioBuffer<float> b (2, 48000);
            for (int i = 0; i < b.getNumSamples(); ++i)
                b.setSample (0, i, (float) (0.1 * std::sin (MathConstants<double>::twoPi * f * i / sr))), b.setSample (1, i, b.getSample (0, i));
            return b;
        };
        auto p = std::make_unique<OttProcessor>();
        set (*p, "solo_m", 1.0f);
        set (*p, "depth", 0.0f);
        const auto a = run (*p, tone (40.0)), b = run (*p, tone (1000.0));
        std::cout << "solo mid (depth 0): 40 Hz " << rmsDb (a, 24000) << " dB, 1 kHz " << rmsDb (b, 24000) << " dB (input -23 dB)" << std::endl;
    }

    // state + undo
    {
        auto a = std::make_unique<OttProcessor>();
        a->presets->loadFactory (9);
        set (*a, "thr_dn_m", -20.0f);
        set (*a, "gain_h", 4.5f);
        MemoryBlock mb;
        a->getStateInformation (mb);
        auto b = std::make_unique<OttProcessor>();
        b->setStateInformation (mb.getData(), (int) mb.getSize());
        int diffs = 0;
        for (auto* prm : a->getParameters())
            if (auto* r = dynamic_cast<RangedAudioParameter*> (prm))
                if (std::abs (r->getValue() - b->apvts.getParameter (r->getParameterID())->getValue()) > 1.0e-5f)
                    ++diffs;
        std::cout << "state roundtrip: param diffs " << diffs << ", name '" << b->presets->currentName() << "'" << std::endl;

        auto u = std::make_unique<OttProcessor>();
        u->presets->loadFactory (11);
        const float s1 = u->param ("stack");
        u->undoManager.undo();
        std::cout << "undo preset load: stack " << s1 << " -> " << u->param ("stack") << " (want 10 -> 1)" << std::endl;
    }

    // snapshots
    {
        auto p = std::make_unique<OttProcessor>();
        AudioBuffer<float> part (2, 24000 + 5000);
        for (int ch = 0; ch < 2; ++ch)
            part.copyFrom (ch, 0, in, ch, 0, part.getNumSamples());
        run (*p, part);
        std::unique_ptr<AudioProcessorEditor> ed (p->createEditorAndMakeActive());
        auto* e = dynamic_cast<OttEditor*> (ed.get());
        for (int i = 0; i < 12; ++i)
            e->tickForTest();
        snapshot (*e, outDir.getChildFile ("ui_default.png"));

        p->presets->loadFactory (11);
        set (*p, "solo_h", 1.0f);
        run (*p, part);
        for (int i = 0; i < 12; ++i)
            e->tickForTest();
        snapshot (*e, outDir.getChildFile ("ui_stack10.png"));
        p->editorBeingDeleted (ed.get());
        ed.reset();
    }
    return 0;
}
