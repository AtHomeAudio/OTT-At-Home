#include "PluginEditor.h"

using namespace juce;
using namespace aha::ui;

namespace
{
    const char* suffix[] = { "_l", "_m", "_h" };
    const char* letter[] = { "L", "M", "H" };

    int bandForRow (int row) { return ott::NumBands - 1 - row; }   // High on top

    Colour bandCol (int band)
    {
        return band == ott::High ? col::cyan : band == ott::Mid ? col::pink : col::yellow;
    }

    String stackLine (int n)
    {
        static const char* lines[] = {
            "one OTT. a normal amount.",
            "two OTTs. sure.",
            "three. it's getting loud in here.",
            "four. the reverb tails have opinions now.",
            "five. the hiss is an instrument.",
            "six. everything is the same volume.",
            "seven. the noise floor is the ceiling.",
            "eight. you can hear your room.",
            "nine. please.",
            "ten. why.",
        };
        return lines[jlimit (1, 10, n) - 1];
    }
}

//==============================================================================
Rectangle<int> BandMeters::rowBounds (int row) const
{
    const int h = getHeight() / ott::NumBands;
    return { 0, row * h, getWidth(), h };
}

Rectangle<float> BandMeters::meterArea (int row) const
{
    return rowBounds (row).toFloat().reduced (4.0f, 8.0f).withTrimmedLeft (26.0f).withTrimmedBottom (row == ott::NumBands - 1 ? 12.0f : 0.0f);
}

float BandMeters::dbToX (int row, float db) const
{
    const auto m = meterArea (row);
    return m.getX() + (jlimit (minDb, maxDb, db) - minDb) / (maxDb - minDb) * m.getWidth();
}

float BandMeters::xToDb (int row, float x) const
{
    const auto m = meterArea (row);
    return minDb + (x - m.getX()) / m.getWidth() * (maxDb - minDb);
}

RangedAudioParameter* BandMeters::hit (Point<float> pos) const
{
    for (int row = 0; row < ott::NumBands; ++row)
    {
        if (! rowBounds (row).toFloat().contains (pos))
            continue;

        const int b = bandForRow (row);
        auto* dn = proc.apvts.getParameter (String ("thr_dn") + suffix[b]);
        auto* up = proc.apvts.getParameter (String ("thr_up") + suffix[b]);
        const float dDn = std::abs (pos.x - dbToX (row, dn->convertFrom0to1 (dn->getValue())));
        const float dUp = std::abs (pos.x - dbToX (row, up->convertFrom0to1 (up->getValue())));
        if (jmin (dDn, dUp) > 8.0f)
            return nullptr;
        return dDn <= dUp ? dn : up;
    }
    return nullptr;
}

void BandMeters::tick()
{
    for (int b = 0; b < ott::NumBands; ++b)
    {
        auto follow = [] (float& shown, float target)
        {
            target = jmax (-120.0f, target);
            shown += (target - shown) * (target > shown ? 0.6f : 0.25f);
        };
        follow (shownIn[b], proc.bandIn[b].load());
        follow (shownOut[b], proc.bandOut[b].load());
    }
    repaint();
}

void BandMeters::paint (Graphics& g)
{
    bool anySolo = false;
    for (int b = 0; b < ott::NumBands; ++b)
        anySolo = anySolo || proc.param (String ("solo") + suffix[b]) > 0.5f;

    for (int row = 0; row < ott::NumBands; ++row)
    {
        const int b = bandForRow (row);
        const auto m = meterArea (row);
        const auto bc = bandCol (b);
        const float thrDn = proc.param (String ("thr_dn") + suffix[b]);
        const float thrUp = proc.param (String ("thr_up") + suffix[b]);
        const bool bypassed = proc.param (String ("byp") + suffix[b]) > 0.5f;
        const bool muted = anySolo && proc.param (String ("solo") + suffix[b]) < 0.5f;

        g.setColour (col::bg.withAlpha (0.75f));
        g.fillRoundedRectangle (m.expanded (3.0f), 5.0f);

        // zones: pulled up (left of the UP line), pushed down (right of the DOWN line)
        g.setColour (col::cyan.withAlpha (0.07f));
        g.fillRect (m.withRight (dbToX (row, thrUp)));
        g.setColour (col::pink.withAlpha (0.08f));
        g.fillRect (m.withLeft (dbToX (row, thrDn)));

        g.setColour (col::grid);
        for (float db = -60.0f; db < 0.0f; db += 12.0f)
            g.drawVerticalLine (roundToInt (dbToX (row, db)), m.getY(), m.getBottom());

        // in (thin) and out (thick) bars
        const float inW = dbToX (row, shownIn[b]) - m.getX();
        const float outW = dbToX (row, shownOut[b]) - m.getX();
        auto inBar = m.withHeight (m.getHeight() * 0.22f).translated (0.0f, m.getHeight() * 0.12f).withWidth (jmax (0.0f, inW));
        auto outBar = m.withTrimmedTop (m.getHeight() * 0.44f).withTrimmedBottom (m.getHeight() * 0.12f).withWidth (jmax (0.0f, outW));
        g.setColour (col::dim.withAlpha (0.6f));
        g.fillRoundedRectangle (inBar, 2.0f);
        g.setColour (muted ? col::dim.withAlpha (0.3f) : bc.withAlpha (look().motion ? 0.9f : 0.75f));
        g.fillRoundedRectangle (outBar, 2.0f);
        if (look().motion && ! muted && outW > 2.0f)
        {
            g.setColour (bc.withAlpha (0.18f));
            g.fillRoundedRectangle (outBar.expanded (0.0f, 3.0f), 4.0f);
        }

        // thresholds
        auto line = [&] (float db, Colour c, bool handleTop)
        {
            const float x = dbToX (row, db);
            g.setColour (c);
            g.fillRect (x - 1.0f, m.getY() - 2.0f, 2.0f, m.getHeight() + 4.0f);
            Path tri;
            const float y = handleTop ? m.getY() - 2.0f : m.getBottom() + 2.0f;
            const float d = handleTop ? 6.0f : -6.0f;
            tri.addTriangle (x - 5.0f, y, x + 5.0f, y, x, y + d);
            g.fillPath (tri);
        };
        line (thrUp, col::cyan, false);
        line (thrDn, col::pink, true);

        // band letter and gain readout
        auto lr = rowBounds (row).toFloat().withWidth (26.0f).withTrimmedBottom (row == ott::NumBands - 1 ? 12.0f : 0.0f);
        g.setColour (bc);
        g.setFont (uiFont (17.0f, true));
        g.drawText (letter[b], lr, Justification::centred);

        g.setFont (uiFont (10.5f, true));
        g.setColour (col::text.withAlpha (0.85f));
        String state = muted ? "MUTED (solo)" : bypassed ? "BYPASSED" : String (proc.bandGain[b].load(), 1) + " dB";
        if (! muted && ! bypassed && proc.bandGain[b].load() > 0.05f)
            state = "+" + state;
        g.drawText (state, m.reduced (6.0f, 0.0f), Justification::topRight);
    }

    // dB scale under the last row
    const auto last = meterArea (ott::NumBands - 1);
    g.setFont (uiFont (9.0f));
    g.setColour (col::dim);
    for (float db = -72.0f; db <= 0.0f; db += 12.0f)
    {
        const float x = dbToX (ott::NumBands - 1, db);
        g.drawText (String ((int) db), Rectangle<float> (40.0f, 12.0f).withCentre ({ x, last.getBottom() + 10.0f }), Justification::centred);
    }
}

void BandMeters::mouseMove (const MouseEvent& e)
{
    setMouseCursor (hit (e.position) != nullptr ? MouseCursor::LeftRightResizeCursor : MouseCursor::NormalCursor);
}

void BandMeters::mouseDown (const MouseEvent& e)
{
    dragging = hit (e.position);
    if (dragging != nullptr)
        dragging->beginChangeGesture();
}

void BandMeters::mouseDrag (const MouseEvent& e)
{
    if (dragging == nullptr)
        return;
    for (int row = 0; row < ott::NumBands; ++row)
        if (rowBounds (row).contains (e.getMouseDownPosition()))
            dragging->setValueNotifyingHost (dragging->convertTo0to1 (xToDb (row, e.position.x)));
    repaint();
}

void BandMeters::mouseUp (const MouseEvent&)
{
    if (dragging != nullptr)
        dragging->endChangeGesture();
    dragging = nullptr;
}

void BandMeters::mouseDoubleClick (const MouseEvent& e)
{
    if (auto* p = hit (e.position))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getDefaultValue());
        p->endChangeGesture();
    }
}

//==============================================================================
OttEditor::OttEditor (OttProcessor& p)
    : AudioProcessorEditor (p), proc (p), meters (p)
{
    look().load();
    applyTheme (look().theme);
    lnf.refresh();
    setLookAndFeel (&lnf);

    top = std::make_unique<TopBar> (*proc.presets, proc.undoManager, "OTT", "OTT At Home v" JucePlugin_VersionString " - At Home Audio");
    top->onScale = [this] (float s) { setScale (s); };
    top->getScale = [this] { return scale; };
    top->onLookChanged = [this]
    {
        applyTheme (look().theme);
        lnf.refresh();
        applyColours();
        lookDirty = true;
        lookChangedAt = Time::getMillisecondCounterHiRes();
    };

    addAndMakeVisible (content);
    content.addAndMakeVisible (*top);
    content.addMouseListener (this, true);
    for (auto* pn : { &bandsPanel, &ottPanel, &stackPanel, &bellsPanel })
        content.addAndMakeVisible (pn);
    content.addAndMakeVisible (meters);

    auto& s = proc.apvts;
    for (int b = 0; b < ott::NumBands; ++b)
    {
        bandGain[b] = std::make_unique<Knob> (s, String ("gain") + suffix[b], String (letter[b]) + " gain", bandCol (b));
        solo[b] = std::make_unique<ParamToggle> (s, String ("solo") + suffix[b], "S", col::yellow);
        bypass[b] = std::make_unique<ParamToggle> (s, String ("byp") + suffix[b], "B", col::dim);
        solo[b]->setTooltip ("Solo this band");
        bypass[b]->setTooltip ("Bypass: this band goes through untouched");
        bandGain[b]->setTooltip ("Band output gain");
        for (auto* c : std::initializer_list<Component*> { bandGain[b].get(), solo[b].get(), bypass[b].get() })
            content.addAndMakeVisible (c);
    }

    depth = std::make_unique<Knob> (s, "depth", "Depth");
    depth->setLabelHeight (20, 14.0f);
    depth->setTextBoxHeight (20);
    depth->setValueFontSize (14.0f);
    time = std::make_unique<Knob> (s, "time", "Time");
    inGain = std::make_unique<Knob> (s, "in_gain", "In Gain", col::yellow);
    outGain = std::make_unique<Knob> (s, "out_gain", "Out Gain", col::yellow);
    upward = std::make_unique<Knob> (s, "upward", "Upward", col::cyan);
    downward = std::make_unique<Knob> (s, "downward", "Downward");
    xLo = std::make_unique<Knob> (s, "xover_lo", "Low / Mid", col::cyan);
    xHi = std::make_unique<Knob> (s, "xover_hi", "Mid / High", col::cyan);
    ratioDn = std::make_unique<Knob> (s, "ratio_dn", "Down Ratio");
    ratioUp = std::make_unique<Knob> (s, "ratio_up", "Up Ratio", col::cyan);

    depth->setTooltip ("How much OTT: blends the squashed bands with the untouched ones");
    time->setTooltip ("Scales the attack and release of every band (lower = faster, crunchier)");
    inGain->setTooltip ("Level going in (hits the thresholds harder)");
    outGain->setTooltip ("Level coming out");
    upward->setTooltip ("How much quiet stuff gets pulled UP");
    downward->setTooltip ("How much loud stuff gets pushed DOWN");
    xLo->setTooltip ("Crossover between the low and mid bands");
    xHi->setTooltip ("Crossover between the mid and high bands");
    ratioDn->setTooltip ("Downward ratio above the DOWN threshold");
    ratioUp->setTooltip ("Upward ratio below the UP threshold");

    stack = std::make_unique<ChoiceButtons> (s, "stack");
    for (int i = 0; i < stack->size(); ++i)
        stack->getButton (i)->setTooltip (String (i + 1) + (i == 0 ? " OTT" : " OTTs in a row"));
    safety = std::make_unique<ParamToggle> (s, "safety", "SAFETY", col::cyan);
    safety->setTooltip ("Soft ceiling just under 0 dBFS. Lights up when it's catching peaks. Leave it on with 10 OTTs.");

    stackText.setFont (uiFont (12.0f, true));
    stackText.setJustificationType (Justification::centredLeft);

    for (auto* c : std::initializer_list<Component*> { depth.get(), time.get(), inGain.get(), outGain.get(), upward.get(), downward.get(),
                                                      xLo.get(), xHi.get(), ratioDn.get(), ratioUp.get(), stack.get(), safety.get(), &stackText })
        content.addAndMakeVisible (c);

    applyColours();
    setScale (proc.uiScale);
    layout();
    startTimerHz (30);
}

OttEditor::~OttEditor()
{
    stopTimer();
    content.removeMouseListener (this);
    if (lookDirty)
        look().save();
    setLookAndFeel (nullptr);
}

void OttEditor::paint (Graphics& g)
{
    g.fillAll (col::bg);
}

void OttEditor::setScale (float s)
{
    scale = jlimit (0.5f, 2.0f, s);
    proc.uiScale = scale;
    content.setBounds (0, 0, baseW, baseH);
    content.setTransform (AffineTransform::scale (scale));
    setSize (roundToInt ((float) baseW * scale), roundToInt ((float) baseH * scale));
}

void OttEditor::applyColours()
{
    for (int b = 0; b < ott::NumBands; ++b)
    {
        bandGain[b]->slider.setColour (Slider::rotarySliderFillColourId, bandCol (b));
        solo[b]->setColour (TextButton::buttonOnColourId, col::yellow);
        bypass[b]->setColour (TextButton::buttonOnColourId, col::dim);
    }
    for (auto* k : { depth.get(), time.get(), downward.get(), ratioDn.get() })
        k->slider.setColour (Slider::rotarySliderFillColourId, col::pink);
    for (auto* k : { upward.get(), xLo.get(), xHi.get(), ratioUp.get() })
        k->slider.setColour (Slider::rotarySliderFillColourId, col::cyan);
    for (auto* k : { inGain.get(), outGain.get() })
        k->slider.setColour (Slider::rotarySliderFillColourId, col::yellow);
    for (auto* k : { depth.get(), time.get(), inGain.get(), outGain.get(), upward.get(), downward.get(), xLo.get(), xHi.get(),
                     ratioDn.get(), ratioUp.get(), bandGain[0].get(), bandGain[1].get(), bandGain[2].get() })
        k->label.setColour (Label::textColourId, col::dim);
    for (int i = 0; i < stack->size(); ++i)
        stack->getButton (i)->setColour (TextButton::buttonOnColourId, col::pink);
    safety->setColour (TextButton::buttonOnColourId, col::cyan);
    stackText.setColour (Label::textColourId, col::text);
    lastStack = -1;
    sendLookAndFeelChange();
    repaint();
}

void OttEditor::layout()
{
    content.setBounds (0, 0, baseW, baseH);
    auto r = Rectangle<int> (0, 0, baseW, baseH);
    top->setBounds (r.removeFromTop (56));
    auto body = r.reduced (12, 10);
    auto inside = [] (Panel& pn) { return pn.content().translated (pn.getX(), pn.getY()); };

    auto bottom = body.removeFromBottom (118);
    body.removeFromBottom (10);

    // bands + per-band controls
    bandsPanel.setBounds (body.removeFromLeft (560));
    body.removeFromLeft (10);
    auto bc = inside (bandsPanel);
    auto controls = bc.removeFromRight (128);
    bc.removeFromRight (6);
    meters.setBounds (bc);

    for (int row = 0; row < ott::NumBands; ++row)
    {
        const int b = bandForRow (row);
        auto rr = meters.rowBounds (row).translated (0, meters.getY()).withX (controls.getX()).withWidth (controls.getWidth());
        if (row == ott::NumBands - 1)
            rr = rr.withTrimmedBottom (12);
        auto buttons = rr.removeFromLeft (34).withSizeKeepingCentre (30, 54);
        solo[b]->setBounds (buttons.removeFromTop (26));
        buttons.removeFromTop (2);
        bypass[b]->setBounds (buttons);
        bandGain[b]->setBounds (rr.reduced (4, 4));
    }

    // main OTT knobs
    ottPanel.setBounds (body);
    auto oc = inside (ottPanel);
    auto row2 = oc.removeFromBottom (96);
    oc.removeFromBottom (10);
    depth->setBounds (oc.removeFromLeft (oc.getWidth() * 3 / 5).reduced (4, 0));
    time->setBounds (oc.withSizeKeepingCentre (oc.getWidth(), jmin (oc.getHeight(), 100)).reduced (4, 0));
    layoutRow (row2, { upward.get(), downward.get(), inGain.get(), outGain.get() }, 4);

    // stack
    bottom.removeFromLeft (0);
    stackPanel.setBounds (bottom.removeFromLeft (510));
    bottom.removeFromLeft (10);
    auto sc = inside (stackPanel);
    auto srow = sc.removeFromTop (36);
    safety->setBounds (srow.removeFromRight (80).withSizeKeepingCentre (80, 28));
    srow.removeFromRight (10);
    stack->setBounds (srow);
    sc.removeFromTop (6);
    stackText.setBounds (sc.removeFromTop (22));

    bellsPanel.setBounds (bottom);
    layoutRow (inside (bellsPanel), { xLo.get(), xHi.get(), ratioDn.get(), ratioUp.get() }, 4);
}

void OttEditor::timerCallback()
{
    const double now = Time::getMillisecondCounterHiRes();
    const float dt = lastTick > 0.0 ? (float) jlimit (0.001, 0.1, (now - lastTick) * 0.001) : 1.0f / 30.0f;
    lastTick = now;

    if (lookDirty && now - lookChangedAt > 400.0)
    {
        lookDirty = false;
        look().save();
    }

    const int n = (int) proc.param ("stack");
    if (n != lastStack)
    {
        lastStack = n;
        stackText.setText (stackLine (n), dontSendNotification);
        stackText.setColour (Label::textColourId, n >= 8 ? col::pink : col::text);
    }

    if (proc.safetyHit.exchange (false))
        safetyFlashUntil = now + 250.0;
    const bool flashing = now < safetyFlashUntil && proc.param ("safety") > 0.5f;
    safety->setColour (TextButton::buttonOnColourId, flashing ? col::pink : col::cyan);
    safety->setButtonText (flashing ? "CATCHING" : "SAFETY");

    level = jmax (jmin (1.0f, proc.outPeak.load()), level * 0.86f);
    top->animate (dt, look().motion ? level : 0.0f);
    meters.tick();
}
