#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace aha
{

// Factory presets (defined in code) plus user presets saved as XML files in
// Documents/At Home Audio/<product>/Presets. Loading a preset is one undo step.
class PresetManager
{
public:
    struct Factory
    {
        juce::String name;
        std::vector<std::pair<juce::String, float>> values;      // param id -> real (denormalised) value
        std::function<void (juce::ValueTree&)> extra = nullptr;  // edits non-parameter state (e.g. a drawn curve)
    };

    static constexpr const char* extension = ".athome";

    PresetManager (juce::AudioProcessorValueTreeState& s, juce::String productName, std::vector<Factory> factoryPresets)
        : apvts (s), product (std::move (productName)), factory (std::move (factoryPresets))
    {
        defaultState = apvts.copyState();   // call before any state is loaded: this is "every param at default"
        if (! apvts.state.hasProperty ("presetName") && ! factory.empty())
            apvts.state.setProperty ("presetName", factory.front().name, nullptr);
    }

    std::function<void()> onLoaded;   // after any preset load (message thread)

    juce::File folder() const
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
            .getChildFile ("At Home Audio").getChildFile (product).getChildFile ("Presets");
    }

    juce::Array<juce::File> userPresets() const
    {
        auto files = folder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + extension);
        std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
                   { return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) < 0; });
        return files;
    }

    int numFactory() const { return (int) factory.size(); }
    const juce::String& factoryName (int i) const { return factory[(size_t) i].name; }

    juce::String currentName() const { return apvts.state.getProperty ("presetName", "Init").toString(); }

    juce::ValueTree factoryState (int i) const
    {
        auto t = defaultState.createCopy();
        const auto& f = factory[(size_t) juce::jlimit (0, numFactory() - 1, i)];

        for (auto& [id, value] : f.values)
        {
            auto p = t.getChildWithProperty ("id", id);
            jassert (p.isValid());   // unknown parameter id in a factory preset
            p.setProperty ("value", value, nullptr);
        }

        if (f.extra)
            f.extra (t);

        t.setProperty ("presetName", f.name, nullptr);
        return t;
    }

    void loadFactory (int i) { apply (factoryState (i)); }

    bool loadFile (const juce::File& file)
    {
        auto xml = juce::XmlDocument::parse (file);
        if (xml == nullptr)
            return false;

        auto t = juce::ValueTree::fromXml (*xml);
        if (! t.hasType (apvts.state.getType()))
            return false;

        t.setProperty ("presetName", file.getFileNameWithoutExtension(), nullptr);
        apply (t);
        return true;
    }

    bool save (const juce::File& file)
    {
        auto t = apvts.copyState();
        t.setProperty ("presetName", file.getFileNameWithoutExtension(), nullptr);
        file.getParentDirectory().createDirectory();

        if (auto xml = t.createXml())
            if (xml->writeTo (file))
            {
                apvts.state.setProperty ("presetName", file.getFileNameWithoutExtension(), nullptr);
                return true;
            }
        return false;
    }

    // Applies a full state as one undo step. Missing parameters / children are filled from the defaults
    // (so presets from older versions still load cleanly).
    void apply (juce::ValueTree t)
    {
        for (const auto& child : defaultState)
        {
            const bool isParam = child.hasType ("PARAM");
            const auto existing = isParam ? t.getChildWithProperty ("id", child.getProperty ("id")) : t.getChildWithName (child.getType());
            if (! existing.isValid())
                t.appendChild (child.createCopy(), nullptr);
        }

        auto* um = apvts.undoManager;
        apvts.copyState();   // flush pending parameter changes so undo restores exactly what was there
        if (um != nullptr)
            um->beginNewTransaction ("Load preset");
        apvts.state.copyPropertiesAndChildrenFrom (t, um);
        if (um != nullptr)
            um->beginNewTransaction();

        if (onLoaded)
            onLoaded();
    }

    // Steps through factory presets then user presets, wrapping around.
    void step (int delta)
    {
        const auto users = userPresets();
        const int total = numFactory() + users.size();
        if (total == 0)
            return;

        const auto name = currentName();
        int index = -1;
        for (int i = 0; i < numFactory(); ++i)
            if (factoryName (i) == name)
                index = i;
        for (int i = 0; i < users.size(); ++i)
            if (users[i].getFileNameWithoutExtension() == name)
                index = numFactory() + i;

        index = index < 0 ? (delta > 0 ? 0 : total - 1) : (index + delta + total) % total;

        if (index < numFactory())
            loadFactory (index);
        else
            loadFile (users[index - numFactory()]);
    }

    const juce::ValueTree& getDefaultState() const { return defaultState; }

private:
    juce::AudioProcessorValueTreeState& apvts;
    juce::String product;
    std::vector<Factory> factory;
    juce::ValueTree defaultState;
};

} // namespace aha
