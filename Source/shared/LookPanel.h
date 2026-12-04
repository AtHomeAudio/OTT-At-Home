#pragma once

#include "Theme.h"

namespace aha::ui
{

// Pop-up editor for the theme. Changes are applied live through onChange; the editor saves them
// (shared by all At Home Audio plugins).
class LookPanel : public juce::Component, private juce::ChangeListener
{
public:
    std::function<void()> onChange;

    LookPanel()
    {
        auto& lk = look();

        title.setText ("LOOK", juce::dontSendNotification);
        title.setFont (uiFont (15.0f, true));
        title.setColour (juce::Label::textColourId, col::pink);
        addAndMakeVisible (title);

        for (auto& t : builtinThemes())
            themeBox.addItem (t.name, themeBox.getNumItems() + 1);
        themeBox.addItem ("Custom", themeBox.getNumItems() + 1);
        themeBox.setText (lk.theme.name, juce::dontSendNotification);
        themeBox.onChange = [this] { pickTheme (themeBox.getText()); };
        addAndMakeVisible (themeBox);

        for (int i = 0; i < Theme::numColours; ++i)
        {
            auto* b = swatches.add (new Swatch (i));
            b->onClick = [this, i] { selectSwatch (i); };
            addAndMakeVisible (b);
        }

        selector.addChangeListener (this);
        addAndMakeVisible (selector);

        sat.setSliderStyle (juce::Slider::LinearHorizontal);
        sat.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        sat.setRange (0.0, 1.0);
        sat.setValue (lk.theme.bandSaturation, juce::dontSendNotification);
        sat.onValueChange = [this] { look().theme.bandSaturation = (float) sat.getValue(); markCustom(); changed(); };
        addAndMakeVisible (sat);
        satLabel.setText ("BAND COLOURS", juce::dontSendNotification);
        satLabel.setFont (uiFont (10.0f, true));
        satLabel.setColour (juce::Label::textColourId, col::dim);
        addAndMakeVisible (satLabel);

        motion.setButtonText ("Animations (meters glow and wobble with the audio)");
        motion.setToggleState (lk.motion, juce::dontSendNotification);
        motion.onClick = [this] { look().motion = motion.getToggleState(); changed(); };
        addAndMakeVisible (motion);

        note.setText ("Shared by every At Home Audio plugin.", juce::dontSendNotification);
        note.setFont (uiFont (10.5f));
        note.setColour (juce::Label::textColourId, col::dim);
        addAndMakeVisible (note);

        selectSwatch (2);
        setSize (390, 430);
    }

    ~LookPanel() override { selector.removeChangeListener (this); }

    void paint (juce::Graphics& g) override { g.fillAll (col::panel); }

    void resized() override
    {
        auto r = getLocalBounds().reduced (12);
        auto top = r.removeFromTop (26);
        title.setBounds (top.removeFromLeft (70));
        themeBox.setBounds (top);

        r.removeFromTop (8);
        auto sw = r.removeFromTop (40);
        const int w = sw.getWidth() / Theme::numColours;
        for (auto* s : swatches)
            s->setBounds (sw.removeFromLeft (w).reduced (2, 0));

        r.removeFromTop (6);
        selector.setBounds (r.removeFromTop (190));
        r.removeFromTop (4);
        auto sr = r.removeFromTop (22);
        satLabel.setBounds (sr.removeFromLeft (100));
        sat.setBounds (sr);

        r.removeFromTop (8);
        motion.setBounds (r.removeFromTop (24));
        r.removeFromTop (4);
        note.setBounds (r.removeFromTop (18));
    }

private:
    struct Swatch : public juce::Button
    {
        explicit Swatch (int i) : juce::Button (Theme::colourName (i)), index (i) { setTooltip (Theme::colourName (i)); }

        void paintButton (juce::Graphics& g, bool over, bool) override
        {
            auto r = getLocalBounds().toFloat().reduced (1.0f);
            auto sw = r.removeFromTop (24.0f);
            g.setColour (look().theme.colour (index));
            g.fillRoundedRectangle (sw, 4.0f);
            g.setColour (getToggleState() ? col::text : (over ? col::dim : col::edge));
            g.drawRoundedRectangle (sw, 4.0f, getToggleState() ? 2.0f : 1.0f);
            g.setColour (col::dim);
            g.setFont (uiFont (8.5f, true));
            g.drawText (juce::String (Theme::colourName (index)).toUpperCase(), r, juce::Justification::centred);
        }

        int index;
    };

    void selectSwatch (int i)
    {
        selected = i;
        for (auto* s : swatches)
            s->setToggleState (s->index == i, juce::dontSendNotification);

        ignoreSelector = true;
        selector.setCurrentColour (look().theme.colour (i), juce::dontSendNotification);
        ignoreSelector = false;
        repaint();
    }

    void changeListenerCallback (juce::ChangeBroadcaster*) override
    {
        if (ignoreSelector)
            return;

        look().theme.colour (selected) = selector.getCurrentColour().withAlpha (1.0f);
        markCustom();
        for (auto* s : swatches)
            s->repaint();
        changed();
    }

    void pickTheme (const juce::String& name)
    {
        for (auto& t : builtinThemes())
            if (t.name == name)
            {
                look().theme = t;
                sat.setValue (t.bandSaturation, juce::dontSendNotification);
                selectSwatch (selected);
                changed();
                return;
            }

        markCustom();
        changed();
    }

    void markCustom()
    {
        look().theme.name = "Custom";
        themeBox.setText ("Custom", juce::dontSendNotification);
    }

    void changed()
    {
        if (onChange)
            onChange();
    }

    juce::Label title, satLabel, note;
    juce::ComboBox themeBox;
    juce::OwnedArray<Swatch> swatches;
    juce::ColourSelector selector { juce::ColourSelector::showColourAtTop | juce::ColourSelector::showSliders
                                    | juce::ColourSelector::showColourspace | juce::ColourSelector::editableColour };
    juce::Slider sat;
    juce::ToggleButton motion;
    int selected = 2;
    bool ignoreSelector = false;
};

} // namespace aha::ui
