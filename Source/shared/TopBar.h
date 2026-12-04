#pragma once

#include "LookPanel.h"
#include "Presets.h"

namespace aha::ui
{

// The header every At Home Audio effect shares: logo + name, preset browser, undo / redo,
// LOOK (theme) and window size.
class TopBar : public juce::Component, private juce::Timer
{
public:
    std::function<void()> onLookChanged;            // theme edited in the LOOK panel (message thread)
    std::function<void (float)> onScale;            // new UI scale picked
    std::function<float()> getScale;
    std::function<void()> onTitleTripleClick;       // three quick clicks on the name

    TopBar (PresetManager& pm, juce::UndoManager& um, juce::String name, juce::String version)
        : presets (pm), undo (um), title (std::move (name)), versionLine (std::move (version))
    {
        for (auto* b : { &prevBtn, &nextBtn, &presetBtn, &saveBtn, &undoBtn, &redoBtn, &lookBtn, &sizeBtn })
            addAndMakeVisible (b);

        prevBtn.onClick = [this] { presets.step (-1); };
        nextBtn.onClick = [this] { presets.step (1); };
        presetBtn.onClick = [this] { showPresetMenu(); };
        saveBtn.onClick = [this] { savePreset(); };
        undoBtn.onClick = [this] { undo.undo(); };
        redoBtn.onClick = [this] { undo.redo(); };
        lookBtn.onClick = [this] { showLookPanel(); };
        sizeBtn.onClick = [this] { showSizeMenu(); };

        prevBtn.setTooltip ("Previous preset");
        nextBtn.setTooltip ("Next preset");
        saveBtn.setTooltip ("Save the current sound as a preset");
        lookBtn.setTooltip ("Theme and colours (shared by all At Home Audio plugins)");
        sizeBtn.setTooltip ("Window size");

        startTimerHz (10);
        timerCallback();
    }

    // Puts a component (e.g. a view switch) between the name and the preset browser.
    void addExtra (juce::Component& c, int width, int gapAfter = 12)
    {
        extras.push_back ({ &c, width, gapAfter });
        addAndMakeVisible (c);
        resized();
    }

    void paint (juce::Graphics& g) override
    {
        auto blade = sawBladePath (logoCentre, 15.0f, 20);
        blade.applyTransform (juce::AffineTransform::rotation (bladeAngle, logoCentre.x, logoCentre.y));
        g.setColour (col::pink);
        g.fillPath (blade);

        g.setFont (uiFont (26.0f, true));
        g.setColour (col::pink);
        g.drawText (title, titleArea.withWidth (titleWidth), juce::Justification::centredLeft, false);
        g.setFont (uiFont (14.0f, true));
        g.setColour (col::text);
        g.drawText ("at home", titleArea.withTrimmedLeft (titleWidth + 6).withTrimmedTop (9), juce::Justification::centredLeft, false);

        g.setColour (col::edge);
        g.fillRect (getLocalBounds().removeFromBottom (1));
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (12, 0);
        auto logo = r.removeFromLeft (34);
        logoCentre = logo.getCentre().toFloat();
        r.removeFromLeft (8);

        titleWidth = juce::GlyphArrangement::getStringWidthInt (uiFont (26.0f, true), title);
        titleArea = r.removeFromLeft (titleWidth + 62);
        r.removeFromLeft (8);

        auto row = r.withSizeKeepingCentre (r.getWidth(), 28);
        for (auto& e : extras)
        {
            e.comp->setBounds (row.removeFromLeft (e.width));
            row.removeFromLeft (e.gap);
        }

        sizeBtn.setBounds (row.removeFromRight (46)); row.removeFromRight (4);
        lookBtn.setBounds (row.removeFromRight (48)); row.removeFromRight (10);
        redoBtn.setBounds (row.removeFromRight (48)); row.removeFromRight (4);
        undoBtn.setBounds (row.removeFromRight (48)); row.removeFromRight (12);
        saveBtn.setBounds (row.removeFromRight (46)); row.removeFromRight (6);
        nextBtn.setBounds (row.removeFromRight (28)); row.removeFromRight (3);
        prevBtn.setBounds (row.removeFromLeft (28)); row.removeFromLeft (3);
        presetBtn.setBounds (row);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! titleArea.contains (e.getPosition()) && e.getPosition().getDistanceFrom (logoCentre.toInt()) > 18)
            return;

        const auto now = juce::Time::getMillisecondCounter();
        clicks = (now - lastClick < 450) ? clicks + 1 : 1;
        lastClick = now;
        bladeKick = 6.0f;

        if (clicks >= 3)
        {
            clicks = 0;
            if (onTitleTripleClick)
                onTitleTripleClick();
        }
    }

    // updates the preset name / undo buttons now instead of on the next timer tick (used by the test tool)
    void refresh() { timerCallback(); }

    // spins the logo a little; call from the editor's animation timer
    void animate (float dt, float level)
    {
        bladeAngle += dt * (0.3f + 5.0f * level + bladeKick);
        bladeKick *= std::exp (-dt * 3.0f);
        repaint (juce::Rectangle<int> (34, 34).withCentre (logoCentre.toInt()));
    }

private:
    void timerCallback() override
    {
        presetBtn.setButtonText (presets.currentName());
        undoBtn.setEnabled (undo.canUndo());
        redoBtn.setEnabled (undo.canRedo());
    }

    void showPresetMenu()
    {
        juce::PopupMenu m, user;
        const auto current = presets.currentName();
        m.addSectionHeader ("Factory");
        for (int i = 0; i < presets.numFactory(); ++i)
            m.addItem (1 + i, presets.factoryName (i), true, presets.factoryName (i) == current);

        const auto files = presets.userPresets();
        if (! files.isEmpty())
        {
            m.addSectionHeader ("Yours");
            for (int i = 0; i < files.size(); ++i)
                m.addItem (1000 + i, files[i].getFileNameWithoutExtension(), true, files[i].getFileNameWithoutExtension() == current);
        }

        m.addSeparator();
        m.addItem (900, "Save preset...");
        m.addItem (901, "Open presets folder");
        m.addSeparator();
        m.addItem (999, versionLine, false);

        juce::Component::SafePointer<TopBar> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetBtn), [safe, files] (int r)
        {
            if (safe == nullptr || r == 0)
                return;
            auto& pm = safe->presets;
            if (r >= 1000)
                pm.loadFile (files[r - 1000]);
            else if (r == 900)
                safe->savePreset();
            else if (r == 901)
            {
                pm.folder().createDirectory();
                pm.folder().startAsProcess();
            }
            else if (r >= 1 && r <= pm.numFactory())
                pm.loadFactory (r - 1);
        });
    }

    void savePreset()
    {
        presets.folder().createDirectory();
        auto start = presets.folder().getChildFile (juce::File::createLegalFileName (presets.currentName()) + PresetManager::extension);
        chooser = std::make_unique<juce::FileChooser> ("Save preset", start, juce::String ("*") + PresetManager::extension);

        juce::Component::SafePointer<TopBar> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [safe] (const juce::FileChooser& fc)
                              {
                                  const auto f = fc.getResult();
                                  if (safe != nullptr && f != juce::File())
                                      safe->presets.save (f.withFileExtension (PresetManager::extension));
                              });
    }

    void showLookPanel()
    {
        auto panel = std::make_unique<LookPanel>();
        juce::Component::SafePointer<TopBar> safe (this);
        panel->onChange = [safe]
        {
            if (safe != nullptr && safe->onLookChanged)
                safe->onLookChanged();
        };

        auto* top = getTopLevelComponent();
        juce::CallOutBox::launchAsynchronously (std::move (panel), top->getLocalArea (&lookBtn, lookBtn.getLocalBounds()), top);
    }

    void showSizeMenu()
    {
        const float now = getScale ? getScale() : 1.0f;
        juce::PopupMenu m;
        const float sizes[] = { 0.75f, 1.0f, 1.25f, 1.5f, 2.0f };
        for (int i = 0; i < 5; ++i)
            m.addItem (i + 1, juce::String (juce::roundToInt (sizes[i] * 100.0f)) + "%", true, std::abs (now - sizes[i]) < 0.01f);

        juce::Component::SafePointer<TopBar> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&sizeBtn), [safe, sizes] (int r)
        {
            if (safe != nullptr && r > 0 && safe->onScale)
                safe->onScale (sizes[r - 1]);
        });
    }

    PresetManager& presets;
    juce::UndoManager& undo;
    juce::String title, versionLine;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, presetBtn, saveBtn { "SAVE" }, undoBtn { "UNDO" }, redoBtn { "REDO" },
        lookBtn { "LOOK" }, sizeBtn { "SIZE" };
    struct Extra { juce::Component* comp; int width, gap; };
    std::vector<Extra> extras;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> titleArea;
    juce::Point<float> logoCentre;
    int titleWidth = 100, clicks = 0;
    juce::uint32 lastClick = 0;
    float bladeAngle = 0.0f, bladeKick = 0.0f;
};

} // namespace aha::ui
