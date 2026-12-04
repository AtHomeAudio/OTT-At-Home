#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace aha::ui
{

// The live palette. Themes overwrite these (see Theme.h); "pink", "cyan" and "yellow" are the
// theme's three accent colours, named after the default theme.
namespace col
{
    inline juce::Colour bg       { 0xff110e14 };
    inline juce::Colour panel    { 0xff1a161f };
    inline juce::Colour panelHi  { 0xff221d29 };
    inline juce::Colour edge     { 0xff2e2736 };
    inline juce::Colour grid     { 0xff2a2431 };
    inline juce::Colour text     { 0xffece4f2 };
    inline juce::Colour dim      { 0xff8b8096 };
    inline juce::Colour pink     { 0xffff4fa3 };
    inline juce::Colour cyan     { 0xff3fe0d0 };
    inline juce::Colour yellow   { 0xffffe14f };
    inline float bandSaturation = 1.0f;   // < 1 tones down the band / envelope colour coding
    inline float panelAlpha = 1.0f;       // < 1 lets the animated background show through
} // namespace col

inline juce::Colour bandColour (int i)
{
    static const juce::uint32 c[] = { 0xffff4fa3, 0xffff8a4f, 0xff5fe07a, 0xffffe14f, 0xff3fd8e0, 0xff4f8bff, 0xffb06bff, 0xffff5f7a };
    if (i % 8 == 0)
        return col::pink;
    return juce::Colour (c[i % 8]).withMultipliedSaturation (col::bandSaturation);
}

inline juce::Colour envColour (int i)
{
    static const juce::uint32 c[] = { 0xff3fd8c8, 0xff9b7bff, 0xff4fd88a, 0xffffa24f };
    return juce::Colour (c[i % 4]).withMultipliedSaturation (col::bandSaturation);
}

inline juce::Font uiFont (float h, bool bold = false)
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}

//==============================================================================
class AhaLnF : public juce::LookAndFeel_V4
{
public:
    AhaLnF() { refresh(); }

    // re-read the palette (call after a theme change)
    void refresh()
    {
        using namespace juce;
        setColour (ResizableWindow::backgroundColourId, col::bg);
        setColour (Label::textColourId, col::text);
        setColour (Slider::textBoxTextColourId, col::text);
        setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
        setColour (Slider::textBoxBackgroundColourId, col::bg.withAlpha (0.6f));
        setColour (Slider::textBoxHighlightColourId, col::pink.withAlpha (0.4f));
        setColour (Slider::rotarySliderFillColourId, col::pink);
        setColour (Slider::rotarySliderOutlineColourId, col::edge);
        setColour (Slider::trackColourId, col::pink);
        setColour (Slider::backgroundColourId, col::edge);
        setColour (Slider::thumbColourId, col::text);
        setColour (TextButton::buttonColourId, col::panelHi);
        setColour (TextButton::buttonOnColourId, col::pink);
        setColour (TextButton::textColourOffId, col::text.withAlpha (0.8f));
        setColour (TextButton::textColourOnId, Colours::white);
        setColour (ComboBox::backgroundColourId, col::panelHi);
        setColour (ComboBox::outlineColourId, col::edge);
        setColour (ComboBox::textColourId, col::text);
        setColour (ComboBox::arrowColourId, col::dim);
        setColour (PopupMenu::backgroundColourId, col::panel.interpolatedWith (col::text, 0.03f));
        setColour (PopupMenu::textColourId, col::text);
        setColour (PopupMenu::highlightedBackgroundColourId, col::pink.withAlpha (0.35f));
        setColour (PopupMenu::highlightedTextColourId, Colours::white);
        setColour (PopupMenu::headerTextColourId, col::pink);
        setColour (TextEditor::backgroundColourId, col::bg);
        setColour (TextEditor::textColourId, col::text);
        setColour (TextEditor::highlightColourId, col::pink.withAlpha (0.4f));
        setColour (TextEditor::outlineColourId, col::edge);
        setColour (TextEditor::focusedOutlineColourId, col::pink);
        setColour (CaretComponent::caretColourId, col::pink);
        setColour (AlertWindow::backgroundColourId, col::panel);
        setColour (AlertWindow::textColourId, col::text);
        setColour (ScrollBar::thumbColourId, col::edge);
        setColour (ToggleButton::textColourId, col::text);
        setColour (ToggleButton::tickColourId, col::pink);
        setColour (ToggleButton::tickDisabledColourId, col::dim);
        setColour (ColourSelector::backgroundColourId, Colours::transparentBlack);
        setColour (ColourSelector::labelTextColourId, col::text);
        setColour (TooltipWindow::backgroundColourId, col::panelHi);
        setColour (TooltipWindow::textColourId, col::text);
        setColour (TooltipWindow::outlineColourId, col::edge);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s) override
    {
        using namespace juce;
        auto r = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
        const float size = jmin (r.getWidth(), r.getHeight());
        r = r.withSizeKeepingCentre (size, size);
        const auto c = r.getCentre();
        const float rad = size * 0.5f;
        const float ang = start + pos * (end - start);
        const auto fill = s.findColour (Slider::rotarySliderFillColourId);
        const float thick = jmax (3.0f, size * 0.035f);   // big knobs get chunkier arcs

        Path track;
        track.addCentredArc (c.x, c.y, rad - thick * 0.7f, rad - thick * 0.7f, 0.0f, start, end, true);
        g.setColour (col::edge);
        g.strokePath (track, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));

        const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
        const float from = bipolar ? start + (float) ((0.0 - s.getMinimum()) / (s.getMaximum() - s.getMinimum())) * (end - start) : start;

        Path arc;
        arc.addCentredArc (c.x, c.y, rad - thick * 0.7f, rad - thick * 0.7f, 0.0f, jmin (from, ang), jmax (from, ang), true);
        g.setColour (fill);
        g.strokePath (arc, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));

        const auto body = r.reduced (thick + 3.0f);
        g.setColour (col::panelHi);
        g.fillEllipse (body);
        g.setColour (col::edge.brighter (0.2f));
        g.drawEllipse (body, 1.0f);

        const float br = body.getWidth() * 0.5f;
        const Point<float> tip (c.x + (br - 3.0f) * std::sin (ang), c.y - (br - 3.0f) * std::cos (ang));
        g.setColour (col::text);
        g.drawLine ({ c.getPointOnCircumference (br * 0.4f, ang), tip }, jmax (2.0f, size * 0.018f));
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                           juce::Slider::SliderStyle style, juce::Slider& s) override
    {
        using namespace juce;

        if (style != Slider::LinearHorizontal)
        {
            LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, 0, 0, style, s);
            return;
        }

        auto r = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
        auto track = r.withSizeKeepingCentre (r.getWidth(), 4.0f);
        g.setColour (col::edge);
        g.fillRoundedRectangle (track, 2.0f);

        const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
        const float zeroX = bipolar ? (float) x + (float) ((0.0 - s.getMinimum()) / (s.getMaximum() - s.getMinimum())) * (float) w : (float) x;
        g.setColour (s.findColour (Slider::trackColourId));
        g.fillRoundedRectangle (Rectangle<float>::leftTopRightBottom (jmin (zeroX, pos), track.getY(), jmax (zeroX, pos), track.getBottom()), 2.0f);
        g.setColour (col::text);
        g.fillEllipse (Rectangle<float> (9.0f, 9.0f).withCentre ({ pos, r.getCentreY() }));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        using namespace juce;
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const bool on = b.getToggleState();
        auto base = on ? b.findColour (TextButton::buttonOnColourId) : b.findColour (TextButton::buttonColourId);

        if (over) base = base.brighter (0.12f);
        if (down) base = base.darker (0.1f);

        g.setColour (on ? base.withAlpha (0.85f) : base);
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (on ? base.brighter (0.3f) : col::edge);
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
    }

    // text on a lit button picks dark or white depending on how bright the button colour is
    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        using namespace juce;
        const bool on = b.getToggleState();
        const auto base = on ? b.findColour (TextButton::buttonOnColourId) : b.findColour (TextButton::buttonColourId);
        auto tc = on ? (base.getPerceivedBrightness() > 0.6f ? col::bg : Colours::white) : col::text.withAlpha (0.8f);
        if (! b.isEnabled())
            tc = tc.withMultipliedAlpha (0.45f);

        g.setFont (getTextButtonFont (b, b.getHeight()));
        g.setColour (tc);
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4, 2), Justification::centred, 1, 0.7f);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return uiFont (juce::jmin (12.0f, (float) h * 0.55f), true); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return uiFont (12.0f); }
    juce::Font getPopupMenuFont() override { return uiFont (13.0f); }
    juce::Font getLabelFont (juce::Label& l) override { return l.getFont(); }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        using namespace juce;
        auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
        g.setColour (box.findColour (ComboBox::backgroundColourId));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (box.findColour (ComboBox::outlineColourId));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);

        Path arrow;
        const float ax = (float) w - 12.0f, ay = (float) h * 0.5f;
        arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
        g.setColour (col::dim);
        g.fillPath (arrow);
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (2, 1, box.getWidth() - 16, box.getHeight() - 2);
        label.setBorderSize (juce::BorderSize<int> (0, 3, 0, 0));
        label.setMinimumHorizontalScale (0.7f);
        label.setFont (getComboBoxFont (box));
    }

    juce::Label* createSliderTextBox (juce::Slider& s) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox (s);
        l->setFont (uiFont ((float) (double) s.getProperties().getWithDefault ("textSize", 11.0), s.getProperties().contains ("textSize")));
        l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
        l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        return l;
    }
};

//==============================================================================
// Rotary knob with a name above and the value below, bound to one parameter.
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& name,
          juce::Colour colour = col::pink)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 14);
        slider.setColour (juce::Slider::rotarySliderFillColourId, colour);
        addAndMakeVisible (slider);

        label.setText (name.toUpperCase(), juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (uiFont (10.0f, true));
        label.setColour (juce::Label::textColourId, col::dim);
        label.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (label);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);

        if (auto* prm = state.getParameter (paramId))
            slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    }

    void setTooltip (const juce::String& t) { slider.setTooltip (t); }
    void setLabelText (const juce::String& n) { label.setText (n.toUpperCase(), juce::dontSendNotification); }
    void setLabelHeight (int h, float fontSize) { labelH = h; label.setFont (uiFont (fontSize, true)); resized(); }
    void setTextBoxHeight (int h) { textH = h; resized(); }
    void setValueFontSize (float size) { slider.getProperties().set ("textSize", size); slider.sendLookAndFeelChange(); }

    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (labelH));
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, getWidth(), textH);
        slider.setBounds (r);
    }

    juce::Slider slider;
    juce::Label label;

private:
    int labelH = 12, textH = 14;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// Horizontal slider with a name on the left, bound to one parameter.
class HSlider : public juce::Component
{
public:
    HSlider (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& name,
             juce::Colour colour = col::pink, int labelWidth = 60)
        : labelW (labelWidth)
    {
        slider.setSliderStyle (juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 62, 16);
        slider.setColour (juce::Slider::trackColourId, colour);
        addAndMakeVisible (slider);

        label.setText (name.toUpperCase(), juce::dontSendNotification);
        label.setFont (uiFont (10.0f, true));
        label.setColour (juce::Label::textColourId, col::dim);
        addAndMakeVisible (label);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);

        if (auto* prm = state.getParameter (paramId))
            slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    }

    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromLeft (labelW));
        slider.setBounds (r);
    }

    juce::Slider slider;
    juce::Label label;

private:
    int labelW;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

class ParamToggle : public juce::TextButton
{
public:
    ParamToggle (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& text,
                 juce::Colour onColour = col::pink)
        : juce::TextButton (text)
    {
        setClickingTogglesState (true);
        setColour (juce::TextButton::buttonOnColourId, onColour);
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, paramId, *this);
    }

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

class ParamCombo : public juce::ComboBox
{
public:
    ParamCombo (juce::AudioProcessorValueTreeState& state, const juce::String& paramId)
    {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (paramId)))
            addItemList (choice->choices, 1);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, paramId, *this);
    }

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

//==============================================================================
// A titled, rounded section background.
class Panel : public juce::Component
{
public:
    explicit Panel (juce::String t = {}, juce::Colour accent = col::pink) : title (std::move (t)), accentColour (accent)
    {
        setInterceptsMouseClicks (false, true);
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (2.0f);
        g.setColour (col::panel.withMultipliedAlpha (col::panelAlpha));
        g.fillRoundedRectangle (r, 7.0f);
        g.setColour (col::edge);
        g.drawRoundedRectangle (r, 7.0f, 1.0f);

        if (title.isNotEmpty())
        {
            g.setColour (accentColour);
            g.fillRoundedRectangle (r.getX() + 8.0f, r.getY() + 8.0f, 3.0f, 12.0f, 1.5f);
            g.setColour (col::text);
            g.setFont (uiFont (12.5f, true));
            g.drawText (title, (int) r.getX() + 16, (int) r.getY() + 5, 300, 18, juce::Justification::centredLeft);
        }
    }

    // area below the title row
    juce::Rectangle<int> content() const { return getLocalBounds().reduced (8).withTrimmedTop (title.isNotEmpty() ? 20 : 0); }

    juce::String title;
    juce::Colour accentColour;
};

// Lay out components in a row with equal widths.
inline void layoutRow (juce::Rectangle<int> r, std::initializer_list<juce::Component*> comps, int gap = 4)
{
    const int n = (int) comps.size();
    if (n == 0) return;
    const int w = (r.getWidth() - gap * (n - 1)) / n;

    for (auto* c : comps)
    {
        if (c != nullptr)
            c->setBounds (r.removeFromLeft (w));
        r.removeFromLeft (gap);
    }
}

//==============================================================================
// A row / grid of radio buttons bound to a choice (or int) parameter. Button i sets the value
// minValue + i.
class ChoiceButtons : public juce::Component
{
public:
    std::function<void (int)> onChange;   // called with the selected index (message thread)

    ChoiceButtons (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, juce::StringArray labels = {},
                   int columns = 0, juce::Colour onColour = col::pink)
        : cols (columns)
    {
        auto* prm = state.getParameter (paramId);
        jassert (prm != nullptr);
        const auto range = prm->getNormalisableRange();
        minValue = (int) std::round (range.start);

        if (labels.isEmpty())
        {
            if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (prm))
                labels = c->choices;
            else
                for (int v = (int) range.start; v <= (int) range.end; ++v)
                    labels.add (juce::String (v));
        }

        for (int i = 0; i < labels.size(); ++i)
        {
            auto* b = buttons.add (new juce::TextButton (labels[i]));
            b->setClickingTogglesState (false);
            b->setColour (juce::TextButton::buttonOnColourId, onColour);
            b->onClick = [this, i] { if (attachment != nullptr) attachment->setValueAsCompleteGesture ((float) (minValue + i)); };
            addAndMakeVisible (b);
        }

        attachment = std::make_unique<juce::ParameterAttachment> (*prm, [this] (float v) { select ((int) std::round (v) - minValue); },
                                                                  state.undoManager);
        attachment->sendInitialUpdate();
    }

    int getSelected() const { return selected; }
    void setColumns (int c) { cols = c; resized(); }
    juce::TextButton* getButton (int i) { return buttons[i]; }
    int size() const { return buttons.size(); }

    void resized() override
    {
        const int n = buttons.size();
        if (n == 0)
            return;
        const int c = cols > 0 ? cols : n;
        const int rows = (n + c - 1) / c;
        const float w = (float) getWidth() / (float) c, h = (float) getHeight() / (float) rows;

        for (int i = 0; i < n; ++i)
        {
            const int cx = i % c, cy = i / c;
            buttons[i]->setBounds (juce::Rectangle<float> ((float) cx * w, (float) cy * h, w, h).reduced (gap * 0.5f).toNearestInt());
        }
    }

    float gap = 4.0f;

private:
    void select (int i)
    {
        selected = i;
        for (int k = 0; k < buttons.size(); ++k)
            buttons[k]->setToggleState (k == i, juce::dontSendNotification);
        if (onChange)
            onChange (i);
    }

    juce::OwnedArray<juce::TextButton> buttons;
    std::unique_ptr<juce::ParameterAttachment> attachment;
    int cols = 0, minValue = 0, selected = -1;
};

//==============================================================================
// Path of a circular saw blade (the At Home Audio logo): toothed rim, arbour hole, gullet slots.
inline juce::Path sawBladePath (juce::Point<float> c, float radius, int teeth = 24)
{
    juce::Path p;
    const float inner = radius * 0.86f;

    for (int i = 0; i < teeth; ++i)
    {
        const float a0 = juce::MathConstants<float>::twoPi * (float) i / (float) teeth;
        const float a1 = a0 + juce::MathConstants<float>::twoPi * 0.62f / (float) teeth;
        const float a2 = a0 + juce::MathConstants<float>::twoPi / (float) teeth;
        auto pt = [&] (float r, float a) { return c + juce::Point<float> (r * std::sin (a), -r * std::cos (a)); };

        if (i == 0) p.startNewSubPath (pt (inner, a0));
        else        p.lineTo (pt (inner, a0));
        p.lineTo (pt (radius, a1));
        p.lineTo (pt (inner, a2));
    }

    p.closeSubPath();
    p.addEllipse (juce::Rectangle<float> (radius * 0.36f, radius * 0.36f).withCentre (c));

    for (int i = 0; i < 4; ++i)
    {
        const float a = juce::MathConstants<float>::halfPi * (float) i + 0.4f;
        juce::Path slot;
        slot.addRoundedRectangle (-radius * 0.05f, -radius * 0.62f, radius * 0.1f, radius * 0.3f, radius * 0.05f);
        slot.applyTransform (juce::AffineTransform::rotation (a).translated (c));
        p.addPath (slot);
    }

    p.setUsingNonZeroWinding (false);
    return p;
}


} // namespace aha::ui
