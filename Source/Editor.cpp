#include "Editor.h"
using namespace juce;
static const Colour hot { 0xffff5a36 }, steel { 0xffd9dde6 }, violet { 0xff8f7dff };
Colour Editor::colour (int s) { static const Colour c[] { hot, steel, violet, Colour (0xff5ad1c8), Colour (0xffe7c65a) }; return c[s]; }


//============================================================================== look
Look::Look()
{
    setColour (PopupMenu::backgroundColourId, ui::raised); setColour (PopupMenu::textColourId, ui::ink);
    setColour (PopupMenu::highlightedBackgroundColourId, hot); setColour (PopupMenu::highlightedTextColourId, ui::back);
    setColour (ComboBox::textColourId, ui::ink); setColour (TextEditor::textColourId, ui::ink); setColour (TextEditor::highlightColourId, hot.withAlpha (.4f));
    setColour (CaretComponent::caretColourId, hot); setColour (ListBox::backgroundColourId, Colours::transparentBlack);
    setColour (TooltipWindow::backgroundColourId, ui::raised); setColour (TooltipWindow::textColourId, ui::ink); setColour (TooltipWindow::outlineColourId, ui::track);
    setDefaultSansSerifTypeface (Typeface::createSystemTypefaceFor (BinaryData::UiMedium_ttf, BinaryData::UiMedium_ttfSize));
}
void Look::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle, Slider& s)
{
    const float cy = y + h * .5f; const auto c = s.findColour (Slider::trackColourId); const bool mid = s.getMinimum() < 0;
    g.setColour (ui::track); g.fillRoundedRectangle ((float) x, cy - 2, (float) w, 4, 2);
    const float from = mid ? x + w * .5f : (float) x;
    g.setColour (c); g.fillRoundedRectangle (jmin (from, pos), cy - 2, std::abs (pos - from), 4, 2);
    g.setColour (ui::ink); const float r = s.isMouseOverOrDragging() ? 7.f : 6.f; g.fillEllipse (pos - r, cy - r, r * 2, r * 2);
}
void Look::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat(); const bool main = b.getProperties()["main"];
    Colour c = main ? hot : b.getToggleState() ? ui::ink : ui::raised;
    if (over) c = c.brighter (.12f); if (down) c = c.darker (.15f);
    g.setColour (b.isEnabled() ? c : ui::card); g.fillRoundedRectangle (r, 7);
}
void Look::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    const bool bright = b.getToggleState() || (bool) b.getProperties()["main"];
    g.setColour (! b.isEnabled() ? ui::dim.withAlpha (.5f) : bright ? ui::back : ui::ink); g.setFont (ui::font (b.getButtonText() == "+" ? 26.f : 14.f, bright));
    g.drawText (b.getButtonText(), b.getLocalBounds().reduced (6, 0), Justification::centred);
}
void Look::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& b)
{
    g.setColour (b.isMouseOver (true) ? ui::raised.brighter (.1f) : ui::raised); g.fillRoundedRectangle (0, 0, (float) w, (float) h, 7);
    Path p; const float x = w - 18.f, y = h * .5f - 2; p.startNewSubPath (x, y); p.lineTo (x + 4, y + 4); p.lineTo (x + 8, y);
    g.setColour (ui::dim); g.strokePath (p, PathStrokeType (1.6f));
}
void Look::positionComboBoxText (ComboBox& b, Label& l) { l.setBounds (4, 0, b.getWidth() - 22, b.getHeight()); l.setFont (ui::font (14)); }
void Look::fillTextEditorBackground (Graphics& g, int w, int h, TextEditor&) { g.setColour (ui::raised); g.fillRoundedRectangle (0, 0, (float) w, (float) h, 7); }
void Look::drawTextEditorOutline (Graphics& g, int w, int h, TextEditor& t) { if (t.hasKeyboardFocus (true)) { g.setColour (hot); g.drawRoundedRectangle (.5f, .5f, w - 1.f, h - 1.f, 7, 1); } }
void Look::drawScrollbar (Graphics& g, ScrollBar&, int x, int y, int w, int, bool, int s, int n, bool over, bool)
{ ignoreUnused (y); g.setColour (over ? ui::dim : ui::track); g.fillRoundedRectangle (x + w - 6.f, (float) s, 4, (float) n, 2); }

Icon::Icon (Kind k, const String& tip) : Button (tip), kind (k) { setTooltip (tip); setClickingTogglesState (k == lock); }
void Icon::paintButton (Graphics& g, bool over, bool)
{
    auto r = getLocalBounds().toFloat().withSizeKeepingCentre (16, 16); Colour c = over ? ui::ink : tint;
    if (kind == lock && getToggleState()) c = ui::warn;
    g.setColour (c);
    if (kind == dice)
    {
        g.drawRoundedRectangle (r.reduced (1.5f), 3, 1.4f);
        for (auto q : { Point<float> (.32f, .32f), Point<float> (.5f, .5f), Point<float> (.68f, .68f) }) g.fillEllipse (Rectangle<float> (2.6f, 2.6f).withCentre (r.getRelativePoint (q.x, q.y)));
    }
    else if (kind == cross) { Path p; p.startNewSubPath (r.getX() + 4, r.getY() + 4); p.lineTo (r.getRight() - 4, r.getBottom() - 4); p.startNewSubPath (r.getRight() - 4, r.getY() + 4); p.lineTo (r.getX() + 4, r.getBottom() - 4); g.strokePath (p, PathStrokeType (1.5f)); }
    else if (kind == undo)
    {
        Path p; p.startNewSubPath (r.getX() + 3, r.getY() + 5); p.lineTo (r.getX() + 9.5f, r.getY() + 5); p.cubicTo (r.getX() + 16, r.getY() + 5, r.getX() + 16, r.getY() + 13.5f, r.getX() + 9.5f, r.getY() + 13.5f); p.lineTo (r.getX() + 5, r.getY() + 13.5f); g.strokePath (p, PathStrokeType (1.5f));
        Path a; a.addTriangle (r.getX(), r.getY() + 5, r.getX() + 5.5f, r.getY() + 1.2f, r.getX() + 5.5f, r.getY() + 8.8f); g.fillPath (a);
    }
    else if (kind == reset)
    {
        Path p; p.addCentredArc (r.getCentreX(), r.getCentreY() + .5f, 5, 5, 0, -.9f, 4.1f, true); g.strokePath (p, PathStrokeType (1.5f));
        Path a; a.addTriangle (r.getX() + 1.2f, r.getY() + 1.5f, r.getX() + 1.6f, r.getY() + 8, r.getX() + 7.6f, r.getY() + 5.6f); g.fillPath (a);
    }
    else
    {
        g.fillRoundedRectangle (r.getX() + 3, r.getY() + 7, 10, 7, 1.5f);
        Path p; const float o = getToggleState() ? 0.f : 4.f; p.startNewSubPath (r.getX() + 5 + o, r.getY() + 7); p.lineTo (r.getX() + 5 + o, r.getY() + 5);
        p.addArc (r.getX() + 5 + o, r.getY() + 2, 6, 6, -MathConstants<float>::halfPi, MathConstants<float>::halfPi); if (! (o > 0)) p.lineTo (r.getX() + 11, r.getY() + 7);
        g.strokePath (p, PathStrokeType (1.5f));
    }
}

Row::Row (Processor& q, int i, Colour c) : p (q), param (i), link (q.params, paramInfo (i).id, slider)
{
    slider.setSliderStyle (Slider::LinearHorizontal); slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0); slider.setColour (Slider::trackColourId, c);
    slider.setDoubleClickReturnValue (true, paramInfo (i).def); slider.setWantsKeyboardFocus (false);
    auto changed = [this] { back.setVisible (std::abs (slider.getValue() - paramInfo (param).def) > .001); repaint(); };
    slider.onValueChange = changed; slider.onDragStart = [this] { p.remember (slotOfParam (param)); };
    addAndMakeVisible (slider);
    if (i != pOut && i != pMonoBelow) addAndMakeVisible (die);
    addChildComponent (back); back.onClick = [this] { p.remember (slotOfParam (param)); p.reset (param); };
    die.onClick = [this] { p.remember (slotOfParam (param)); Random r; p.randomise (param, r); };
    changed();
}
String Row::label() const
{
    switch (param) { case rStart: return "Starts"; case rFade: return "Fade in"; case rTone: return "Tone"; case rDuck: return "Duck"; case rRecover: return "Recover"; case rComp: case rLfo: return "Amount"; case rSpeed: return "Speed"; case pMonoBelow: return "Mono below"; case pGrit: return "Grit"; case pDrive: return "Drive"; case pOut: return "Output"; default: break; }
    static const char* n[] { "Level", "Tune", "Length" }; return n[param - levelParam (slotOfParam (param))];
}
String Row::number() const
{
    const double v = slider.getValue();
    if (param == rStart) return v < .01 ? String ("On kick") : String (v, std::abs (v - std::round (v)) < .01 ? 0 : 2) + "/16";
    if (param == pMonoBelow) return v < 20 ? String ("Off") : String (roundToInt (v)) + " Hz";
    return slider.getMinimum() < 0 ? (v > 0 ? "+" : "") + String (v, 1) : String (roundToInt (v));
}
void Row::resized() { die.setBounds (getWidth() - 20, 0, 20, 18); back.setBounds (roundToInt (ui::textWidth (ui::font (13), label())) + 4, 0, 20, 18); slider.setBounds (-4, 16, getWidth() + 8, getHeight() - 16); }
void Row::paint (Graphics& g)
{
    g.setFont (ui::font (13)); g.setColour (ui::dim); g.drawText (label(), 0, 0, 110, 18, Justification::centredLeft);
    g.setColour (ui::ink); g.drawText (number(), 0, 0, getWidth() - (die.isVisible() ? 24 : 0), 18, Justification::centredRight);
}

//============================================================================== slots
SlotCard::SlotCard (Editor& e, int s) : ed (e), slot (s),
    die (Icon::dice, "Random sample from your folders"), lock (Icon::lock, "Lock: Randomise all leaves this alone"), cross (Icon::cross, "Remove the sample. Press again on an empty extra layer to remove the layer"),
    back (Icon::reset, "Reset this slot. The sample stays"), undo (Icon::undo, "Undo the last change to this slot only")
{
    for (auto* i : { &die, &lock, &cross, &back, &undo }) addAndMakeVisible (i);
    for (int i = 0; i < 3; ++i) addAndMakeVisible (rows.add (new Row (e.p, levelParam (s) + i, Editor::colour (s))));
    die.onClick = [this] { ed.choose (slot); ed.randomSample (slot, true); };
    lock.onClick = [this] { ed.locked[slot] = lock.getToggleState(); };
    cross.onClick = [this] { ed.p.remember (slot); ed.p.clearSlot (slot); };
    undo.onClick = [this] { ed.choose (slot); ed.p.undoSlot (slot); };
    back.onClick = [this] { ed.p.remember (slot); for (int i = 0; i < numParams; ++i) if (slotOfParam (i) == slot) ed.p.reset (i); for (int i = cLfoRate; i <= cLfoTarget; ++i) if (slot == rumbleSlot) ed.p.setChoice (i, choiceDefault (i)); ed.p.setChoice (cMono + slot, choiceDefault (cMono + slot)); };
}
void SlotCard::resized()
{
    const int w = getWidth(); cross.setBounds (w - 32, 9, 24, 24); lock.setBounds (w - 56, 9, 24, 24);
    waveBox = { 12, 38, w - 24, 76 }; die.setBounds (w - 34, 136, 24, 22); undo.setBounds (w - 58, 136, 24, 22); back.setBounds (w - 82, 136, 24, 22);
    int y = 162; for (auto* r : rows) { r->setBounds (12, y, w - 24, 34); y += 35; }
    refresh();
}
void SlotCard::refresh()
{
    wave.clear(); auto s = ed.p.sample (slot); cross.setVisible (s != nullptr || ed.p.missing (slot).isNotEmpty() || slot >= layer2Slot);
    undo.setEnabled (ed.p.canUndo (slot)); undo.setAlpha (undo.isEnabled() ? 1.f : .35f);
    if (s != nullptr && waveBox.getWidth() > 0)
    {
        const int w = waveBox.getWidth(), from = s->loopy ? 0 : s->lead, n = jmin (s->audio.getNumSamples() - from, (int) (s->rate * 16)); std::vector<std::pair<float, float>> m;
        for (int x = 0; x < w; ++x) { const int a = (int) ((int64) x * n / w), b = jmax (a + 1, (int) ((int64) (x + 1) * n / w)); auto r = s->audio.findMinMax (0, from + a, jmin (b, n) - a); m.push_back ({ r.getStart(), r.getEnd() }); }
        const float cy = (float) waveBox.getCentreY(), k = waveBox.getHeight() * .46f;
        wave.startNewSubPath ((float) waveBox.getX(), cy);
        for (int x = 0; x < w; ++x) wave.lineTo ((float) waveBox.getX() + x, cy - m[(size_t) x].second * k - .5f);
        for (int x = w; --x >= 0;) wave.lineTo ((float) waveBox.getX() + x, cy - m[(size_t) x].first * k + .5f);
        wave.closeSubPath();
    }
    repaint();
}
void SlotCard::paint (Graphics& g)
{
    const auto c = Editor::colour (slot); auto b = getLocalBounds().toFloat(); const bool sel = ed.chosen == slot;
    g.setColour (ui::card); g.fillRoundedRectangle (b, 10);
    if (sel || dragOver) { g.setColour (dragOver ? c : c.withAlpha (.6f)); g.drawRoundedRectangle (b.reduced (.75f), 10, dragOver ? 2.f : 1.4f); }
    g.setColour (c); g.fillEllipse (12, 17, 9, 9); g.setColour (ui::ink); g.setFont (ui::font (16, true)); g.drawText (slotNames[slot], 28, 9, getWidth() - 86, 24, Justification::centredLeft);
    g.setColour (ui::back); g.fillRoundedRectangle (waveBox.toFloat(), 6);
    auto s = ed.p.sample (slot); const auto gone = ed.p.missing (slot); const auto set = ed.p.settings(); g.setFont (ui::font (13));
    if (s != nullptr)
    {
        g.setColour (c.withAlpha (.9f)); g.fillPath (wave); g.setColour (ui::ink.withAlpha (.85f)); g.drawText (s->name, 12, 117, getWidth() - 24, 18, Justification::centredLeft);
        String note ("No clear note"); if (s->noteHz > 0) { note = "Note " + noteName (s->noteHz); if (set.key > 0 && ! isLayer (slot)) { const auto to = noteName (440 * std::pow (2.f, (set.key - 10) / 12.f)); if ("Note " + to != note) note << " > " << to; } }
        g.setColour (s->noteHz > 0 ? c : ui::dim); g.drawText (note, 12, 138, getWidth() - 96, 18, Justification::centredLeft);
        if (set.loops (slot)) { g.setColour (c); g.fillRoundedRectangle (waveBox.getRight() - 42.f, waveBox.getY() + 5.f, 37, 17, 4); g.setColour (ui::back); g.setFont (ui::font (12, true)); g.drawText ("Loop", waveBox.getRight() - 42, waveBox.getY() + 5, 37, 17, Justification::centred); }
    }
    else
    {
        g.setColour (gone.isNotEmpty() ? ui::warn : ui::dim);
        g.drawFittedText (gone.isNotEmpty() ? "Can't find " + File::createFileWithoutCheckingPath (gone).getFileName() : slot == rumbleSlot ? "Drop a rumble here,\nor load a kick first" : slot == kickSlot ? "Drop a kick here" : "Drop a click, clap,\ntop or loop here", waveBox.reduced (4), Justification::centred, 3);
    }
}
void SlotCard::mouseDown (const MouseEvent& e)
{
    ed.choose (slot); auto s = ed.p.sample (slot); if (s == nullptr || s->path.isEmpty()) return;
    if (e.mods.isPopupMenu())
    {
        PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); m.addItem (1, "Never pick this sample again");
        m.showMenuAsync (PopupMenu::Options(), [this, path = s->path, safe = Component::SafePointer<SlotCard> (this)] (int r) { if (safe != nullptr && r == 1) { ed.library->ban (path); ed.randomSample (slot, true); } });
    }
    else if (waveBox.contains (e.getPosition())) ed.p.preview (File::createFileWithoutCheckingPath (s->path));
}

//============================================================================== eq
EqGraph::EqGraph (Editor& e) : ed (e) { setTooltip ("Drag the dots. Left and right dots cut the lows and highs. Double click a dot to put it back"); }
static const int dotHz[5] { 0, 2, 4, 6, 7 }, dotDb[5] { -1, 1, 3, 5, -1 };
static const char* const dotNames[5] { "Low cut", "Low", "Mid", "High", "High cut" };
float EqGraph::xOf (double hz) const { return (float) (std::log (hz / 20) / std::log (1000.0) * getWidth()); }
float EqGraph::yOf (double db) const { return (float) (getHeight() * (.5 - db / 36)); }
Point<float> EqGraph::dot (int b) const
{
    auto v = [&] (int i) { return ed.p.value (eqParam (ed.chosen, i)); };
    return { jlimit (9.f, getWidth() - 9.f, xOf (v (dotHz[b]))), dotDb[b] < 0 ? yOf (0) : yOf (v (dotDb[b])) };
}
int EqGraph::nearest (Point<float> m) const { int best = -1; float d = 26; for (int i = 0; i < 5; ++i) if (const float q = dot (i).getDistanceFrom (m); q < d) { d = q; best = i; } return best; }
void EqGraph::mouseMove (const MouseEvent& e) { const int h = nearest (e.position); if (h != hover) { hover = h; repaint(); } }
void EqGraph::mouseDown (const MouseEvent& e) { held = hover = nearest (e.position); if (held >= 0 && e.getNumberOfClicks() == 1) ed.p.remember (ed.chosen); }
void EqGraph::mouseDrag (const MouseEvent& e)
{
    if (held < 0 || e.getDistanceFromDragStart() < 2) return;
    ed.p.set (eqParam (ed.chosen, dotHz[held]), (float) (20 * std::pow (1000.0, jlimit (0.0, 1.0, (double) e.position.x / getWidth()))));
    if (dotDb[held] >= 0) ed.p.set (eqParam (ed.chosen, dotDb[held]), jlimit (-15.f, 15.f, (.5f - e.position.y / getHeight()) * 36));
    repaint();
}
void EqGraph::mouseDoubleClick (const MouseEvent& e) { const int b = nearest (e.position); if (b < 0) return; ed.p.reset (eqParam (ed.chosen, dotHz[b])); if (dotDb[b] >= 0) ed.p.reset (eqParam (ed.chosen, dotDb[b])); repaint(); }
void EqGraph::paint (Graphics& g)
{
    const auto c = Editor::colour (ed.chosen); g.setColour (ui::back); g.fillRoundedRectangle (getLocalBounds().toFloat(), 6);
    g.setFont (ui::font (11));
    for (int hz : { 50, 100, 200, 500, 1000, 2000, 5000, 10000 }) { const float x = xOf (hz); g.setColour (ui::line); g.drawVerticalLine ((int) x, 0, (float) getHeight()); g.setColour (ui::dim.withAlpha (.7f)); g.drawText (hz < 1000 ? String (hz) : String (hz / 1000) + "k", (int) x + 3, getHeight() - 15, 30, 13, Justification::centredLeft); }
    g.setColour (ui::line); for (int db : { -12, 0, 12 }) g.drawHorizontalLine ((int) yOf (db), 0, (float) getWidth());
    Eq e; e.set (ed.p.settings().eq[ed.chosen], 48000); Path q; const float mid = yOf (0);
    for (int x = 0; x <= getWidth(); x += 2) { const double hz = 20 * std::pow (1000.0, (double) x / getWidth()); double m = 1; for (int b = 0; b < 5; ++b) if (e.on[b]) m *= e.band[b].gainAt (hz, 48000); const float y = jlimit (-4.f, getHeight() + 4.f, yOf (Decibels::gainToDecibels (m, -80.0))); if (x == 0) q.startNewSubPath (0, y); else q.lineTo ((float) x, y); }
    Path fill (q); fill.lineTo ((float) getWidth(), mid); fill.lineTo (0, mid); fill.closeSubPath(); g.setColour (c.withAlpha (.16f)); g.fillPath (fill); g.setColour (c); g.strokePath (q, PathStrokeType (2));
    for (int b = 0; b < 5; ++b) { const auto d = dot (b); const float r = b == hover ? 7.f : 5.5f; g.setColour (e.on[b] ? c : ui::card); g.fillEllipse (d.x - r, d.y - r, r * 2, r * 2); g.setColour (e.on[b] ? ui::ink : ui::dim); g.drawEllipse (d.x - r, d.y - r, r * 2, r * 2, 1.4f); }
    if (hover >= 0) { const float hz = ed.p.value (eqParam (ed.chosen, dotHz[hover])); String t (dotNames[hover]); t << "  " << (hz < 1000 ? String (roundToInt (hz)) + " Hz" : String (hz / 1000, 1) + " kHz"); if (dotDb[hover] >= 0) { const float v = ed.p.value (eqParam (ed.chosen, dotDb[hover])); t << "  " << (v > 0 ? "+" : "") << String (v, 1) << " dB"; } g.setColour (ui::ink); g.setFont (ui::font (13)); g.drawText (t, 10, 5, getWidth() - 20, 18, Justification::topRight); }
}

Detail::Detail (Editor& e) : ed (e), eq (e), die (Icon::dice, "A gentle random EQ"), back (Icon::reset, "Make the EQ flat")
{
    for (auto* c : std::initializer_list<Component*> { &eq, &die, &back, &oneShot, &loop, &mono, &make, &beats }) { addAndMakeVisible (c); c->setWantsKeyboardFocus (false); }
    back.onClick = [this] { ed.p.remember (ed.chosen); for (int i = 0; i < 8; ++i) ed.p.reset (eqParam (ed.chosen, i)); }; die.onClick = [this] { ed.p.remember (ed.chosen); ed.randomEq (ed.chosen); };
    oneShot.setTooltip ("Plays from the start on every kick"); loop.setTooltip ("Plays round and round, warped to Ableton's tempo and locked to the bar"); mono.setTooltip ("Puts this slot in the middle");
    oneShot.onClick = [this] { ed.p.remember (ed.chosen); ed.p.setChoice (loopChoice (ed.chosen), 0); }; loop.onClick = [this] { ed.p.remember (ed.chosen); ed.p.setChoice (loopChoice (ed.chosen), 1); };
    mono.onClick = [this] { ed.p.remember (ed.chosen); const int c = cMono + ed.chosen; ed.p.setChoice (c, ! ed.p.choiceValue (c)); };
    make.setTooltip ("Builds a dark techno rumble out of your kick. Press again for a different one"); make.onClick = [this] { ed.p.remember (rumbleSlot); ed.p.makeRumble (ed.p.rumbleFromKick()); };
    beats.addItemList ({ "Length: auto", "1 beat", "2 beats", "1 bar", "2 bars", "4 bars", "8 bars" }, 1); beats.setTooltip ("How long the loop is. Change this if it plays at half or double speed"); beats.onChange = [this] { ed.p.setChoice (beatsChoice (ed.chosen), beats.getSelectedId() - 1); };
}
void Detail::resized()
{
    auto r = getLocalBounds().reduced (14, 10); auto right = r.removeFromRight (300); r.removeFromRight (18); auto head = r.removeFromTop (22); back.setBounds (head.removeFromRight (24)); die.setBounds (head.removeFromRight (24)); r.removeFromTop (4); eq.setBounds (r);
    right.removeFromTop (26); auto a = right.removeFromTop (30); oneShot.setBounds (a.removeFromLeft (90)); a.removeFromLeft (6); loop.setBounds (a.removeFromLeft (64)); a.removeFromLeft (6); beats.setBounds (a);
    right.removeFromTop (8); a = right.removeFromTop (30); mono.setBounds (a.removeFromLeft (90)); a.removeFromLeft (6); make.setBounds (a);
}
void Detail::refresh()
{
    const int s = ed.chosen; const bool can = s != kickSlot && ! (s == rumbleSlot && ed.p.rumbleFromKick()), on = ed.p.settings().loops (s);
    for (auto* c : std::initializer_list<Component*> { &oneShot, &loop }) c->setVisible (can);
    beats.setVisible (can && on); if (can) beats.setSelectedId (ed.p.choiceValue (beatsChoice (s)) + 1, dontSendNotification);
    oneShot.setToggleState (! on, dontSendNotification); loop.setToggleState (on, dontSendNotification); mono.setToggleState (ed.p.choiceValue (cMono + s) > 0, dontSendNotification);
    make.setVisible (s == rumbleSlot); make.setButtonText (ed.p.rumbleFromKick() && ed.p.sample (s) != nullptr ? "Make a new one from the kick" : "Make from the kick"); repaint();
}
void Detail::paint (Graphics& g)
{
    g.setColour (ui::card); g.fillRoundedRectangle (getLocalBounds().toFloat(), 10); g.setColour (Editor::colour (ed.chosen)); g.setFont (ui::font (15, true)); g.drawText (String (slotNames[ed.chosen]) + " EQ", 14, 10, 160, 22, Justification::centredLeft);
    const int x = getWidth() - 314; g.setColour (ui::ink); g.drawText (String (slotNames[ed.chosen]) + " options", x, 10, 200, 22, Justification::centredLeft);
    String t; auto s = ed.p.sample (ed.chosen); const auto set = ed.p.settings();
    if (ed.chosen == kickSlot) t = "The kick always plays once per note.";
    else if (ed.chosen == rumbleSlot && set.rumbleIsFromKick) t = s != nullptr ? "Made from your kick." : "Load a kick and a rumble is made from it.";
    else if (s != nullptr && set.loops (ed.chosen)) { const int b = set.beats[ed.chosen] > 0 ? set.beats[ed.chosen] : s->beats; const double was = s->bpmAt (b); t = String (b) + (b == 1 ? " beat" : " beats") + " at " + String (was, std::abs (was - std::round (was)) < .06 ? 0 : 1) + " BPM, warped to " + String (roundToInt (ed.p.bpm.load())) + "."; }
    else t = "Plays once on every kick.";
    g.setColour (ui::dim); g.setFont (ui::font (13)); g.drawText (t, x, 112, 300, 18, Justification::centredLeft);
}

//============================================================================== rumble shaping
Shaper::Shaper (Editor& e) : ed (e)
{
    const char* t[] { "Rumble timing", "Sidechain", "Compressor", "LFO" }; const std::initializer_list<int> r[] { { rStart, rFade, rTone }, { rDuck, rRecover }, { rComp, rSpeed }, { rLfo } };
    const char* tips[] { "When the rumble begins after each kick, how softly, and how bright it is", "How far the rumble drops under the kick, and how long it takes to come back", "Evens the rumble out so it stays loud and solid between kicks", "Moves the rumble in time with the track" };
    for (int i = 0; i < 4; ++i)
    {
        auto& g = groups[i]; g.title = t[i]; for (int p : r[i]) { g.rows.add (new Row (e.p, p, violet)); g.rows.getLast()->slider.setTooltip (tips[i]); addAndMakeVisible (g.rows.getLast()); }
        g.back = std::make_unique<Icon> (Icon::reset, "Reset this section"); addAndMakeVisible (*g.back); g.back->onClick = [this, i] { ed.p.remember (rumbleSlot); resetGroup (i); };
    }
    for (int i = 0; i < 3; ++i)
    {
        pick[i].addItemList (ed.p.params.getParameter (choiceId (i + 1))->getAllValueStrings(), 1); addAndMakeVisible (pick[i]); pick[i].setWantsKeyboardFocus (false);
        links[i] = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (ed.p.params, choiceId (i + 1), pick[i]);
    }
    pick[0].setTooltip ("Speed. T is triplet"); pick[1].setTooltip ("Shape of the movement"); pick[2].setTooltip ("What the LFO moves");
}
void Shaper::resetGroup (int i) { for (auto* r : groups[i].rows) ed.p.reset (r->param); if (i == 3) for (int c = cLfoRate; c <= cLfoTarget; ++c) ed.p.setChoice (c, choiceDefault (c)); }
void Shaper::resized()
{
    const int w[] { 170, 246, 246, getWidth() - 698 }; int x = 0;
    for (int i = 0; i < 4; ++i)
    {
        auto& g = groups[i]; g.box = { x, 0, w[i], getHeight() }; x += w[i] + 12; auto r = g.box.reduced (12, 8); auto head = r.removeFromTop (22); g.back->setBounds (head.removeFromRight (22)); r.removeFromTop (3);
        if (i == 0) { for (auto* q : g.rows) { q->setBounds (r.removeFromTop (36)); r.removeFromTop (7); } continue; }
        auto low = r.removeFromBottom (36); r.removeFromBottom (6); g.graph = r;
        if (i == 3) { g.rows[0]->setBounds (low); auto c = g.graph.removeFromBottom (28); g.graph.removeFromBottom (6); pick[0].setBounds (c.removeFromLeft (60)); c.removeFromLeft (5); const int cw = (c.getWidth() - 5) / 2; pick[1].setBounds (c.removeFromLeft (cw)); c.removeFromLeft (5); pick[2].setBounds (c); }
        else { const int cw = (low.getWidth() - 16) / 2; g.rows[0]->setBounds (low.removeFromLeft (cw)); low.removeFromLeft (16); g.rows[1]->setBounds (low); }
    }
}
void Shaper::live()
{
    const float a = ed.p.kickAge, c = ed.p.compIn; const bool moved = (a < 1.1f || seenAge < 1.1f) && a != seenAge, pressed = std::abs (c - seenComp) > .002f;
    seenAge = a; seenComp = c; if (moved) { repaint (groups[1].graph); } if (pressed) repaint (groups[2].graph);
}
void Shaper::paint (Graphics& g)
{
    const auto s = ed.p.settings();
    for (auto& q : groups) if (g.getClipBounds().intersects (q.box)) { g.setColour (ui::card); g.fillRoundedRectangle (q.box.toFloat(), 10); g.setColour (ui::ink); g.setFont (ui::font (14, true)); g.drawText (q.title, q.box.reduced (12, 8).removeFromTop (22), Justification::centredLeft); if (! q.graph.isEmpty()) { g.setColour (ui::back); g.fillRoundedRectangle (q.graph.toFloat(), 6); } }
    g.setFont (ui::font (11));
    {   // sidechain: how loud the rumble is over one beat, with the kick behind it
        auto r = groups[1].graph.toFloat().reduced (2); Path k, d; const float T = s.duckTime(), st = s.start / 4, secs = 60 / jlimit (40.f, 300.f, ed.p.bpm.load()), fade = .002f * std::pow (200.f, s.fadeIn) / secs; const int n = (int) r.getWidth();
        auto gain = [&] (float b) { const float q = b / T, e = b < st ? 0.f : jmin (1.f, (b - st) / fade); return (q < 3 ? 1 - s.duck * std::exp (-q * q * q) : 1.f) * e; };
        auto y = [&] (float v) { return r.getBottom() - v * (r.getHeight() - 14); };
        k.startNewSubPath (r.getX(), r.getBottom()); d.startNewSubPath (r.getX(), y (gain (0)));
        for (int x = 0; x <= n; ++x) { const float b = (float) x / n; k.lineTo (r.getX() + x, y (.95f * std::exp (-b * 7))); d.lineTo (r.getX() + x, y (gain (b))); }
        k.lineTo (r.getRight(), r.getBottom()); k.closeSubPath(); g.setColour (hot.withAlpha (.28f)); g.fillPath (k);
        Path f (d); f.lineTo (r.getRight(), r.getBottom()); f.lineTo (r.getX(), r.getBottom()); f.closeSubPath(); g.setColour (violet.withAlpha (.22f)); g.fillPath (f); g.setColour (violet); g.strokePath (d, PathStrokeType (2));
        for (int i = 1; i < 4; ++i) { g.setColour (ui::line); g.drawVerticalLine ((int) (r.getX() + r.getWidth() * i / 4), r.getY(), r.getBottom()); }
        if (seenAge < 1) { const float x = r.getX() + seenAge * r.getWidth(), yy = y (gain (seenAge)); g.setColour (ui::ink); g.fillEllipse (x - 4, yy - 4, 8, 8); }
        g.setColour (ui::dim); g.drawText ("Kick", r.reduced (5, 1), Justification::topLeft); g.drawText ("Rumble level over one beat", r.reduced (5, 1), Justification::topRight);
    }
    {   // compressor: loudness in (across) against loudness out (up)
        auto all = groups[2].graph.toFloat().reduced (2); auto meter = all.removeFromRight (34); auto r = all; const float lo = -42, thr = s.compThreshold(), slope = s.compSlope(), mk = s.compMakeup();
        auto X = [&] (float db) { return jmap (jlimit (lo, 0.f, db), lo, 0.f, r.getX(), r.getRight()); }; auto Y = [&] (float db) { return jmap (jlimit (lo, 6.f, db), lo, 6.f, r.getBottom(), r.getY()); };
        auto out = [&] (float db) { const float v = Decibels::decibelsToGain (db); return Decibels::gainToDecibels (v * mk * (v > thr ? std::pow (v / thr, -slope) : 1.f), -90.f); };
        g.setColour (ui::track); g.drawLine (X (lo), Y (lo), X (0), Y (0), 1); Path c; for (int i = 0; i <= 84; ++i) { const float db = lo + i * .5f; if (i == 0) c.startNewSubPath (X (db), Y (out (db))); else c.lineTo (X (db), Y (out (db))); }
        Path f (c); f.lineTo (X (0), r.getBottom()); f.lineTo (X (lo), r.getBottom()); f.closeSubPath(); g.setColour (violet.withAlpha (s.comp > 0 ? .2f : .08f)); g.fillPath (f);
        if (s.comp > 0) { const float tx = X (Decibels::gainToDecibels (thr)), da[] { 3, 3 }; g.setColour (ui::dim); g.drawDashedLine ({ tx, r.getY(), tx, r.getBottom() }, da, 2); }
        g.setColour (s.comp > 0 ? violet : ui::dim); g.strokePath (c, PathStrokeType (2));
        const float in = Decibels::gainToDecibels (seenComp, -90.f); if (in > lo) { g.setColour (ui::ink); g.fillEllipse (X (in) - 4, Y (out (in)) - 4, 8, 8); }
        const float cut = s.comp > 0 && seenComp > thr ? slope * Decibels::gainToDecibels (seenComp / thr) : 0.f; auto bar = meter.withSizeKeepingCentre (8, meter.getHeight() - 26).translated (0, 4); g.setColour (ui::track); g.fillRoundedRectangle (bar, 3); g.setColour (hot); g.fillRoundedRectangle (bar.withHeight (bar.getHeight() * jlimit (0.f, 1.f, cut / 24)), 3);
        g.setColour (ui::dim); g.drawText (s.comp > 0 ? "Quiet to loud" : "Off", r.reduced (5, 1), Justification::topLeft); g.drawText ("Cut", meter.removeFromTop (14), Justification::centred);
    }
    {   // LFO: its shape over one beat
        auto r = groups[3].graph.toFloat().reduced (4, 6); Path q; const double cyc = Engine::lfoBeats[s.lfoRate]; const int n = (int) r.getWidth();
        for (int x = 0; x <= n; ++x) { const float v = 1 - s.lfoDepth * (1 - Engine::lfo (s.lfoShape, (double) x / n / cyc)), y = r.getBottom() - v * r.getHeight(); if (x == 0) q.startNewSubPath (r.getX(), y); else q.lineTo (r.getX() + x, y); }
        g.setColour (s.lfoDepth > 0 ? violet : ui::dim); g.strokePath (q, PathStrokeType (2));
    }
}

//============================================================================== one beat
void Beat::update()
{
    const double r = 22050; auto s = p.settings(); s.split = true; const double bpm = jlimit (60.f, 250.f, p.bpm.load());
    Engine e; e.prepare (r, 512); const auto snd = p.sounds();
    const int beat = (int) (r * 60 / bpm); AudioBuffer<float> k (2, beat), m (2, beat);
    for (int b = 0; b < 3; ++b)
    {
        k.clear(); m.clear(); e.setBeat (b); e.start (snd, s, 1, bpm);
        for (int i = 0; i < beat; i += 512) e.render (k, m, i, jmin (512, beat - i), s);
    }
    const int n = 400; kick.assign (n, 0); rum.assign (n, 0);
    for (int i = 0; i < n; ++i) { const int a = i * beat / n, c = jmax (1, (i + 1) * beat / n - a); kick[(size_t) i] = jmin (1.f, k.getMagnitude (a, c)); rum[(size_t) i] = jmin (1.f, m.getMagnitude (a, c)); }
    repaint();
}
void Beat::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat(); g.setColour (ui::card); g.fillRoundedRectangle (b, 10); auto r = b.reduced (14, 10);
    if (p.sample (kickSlot) == nullptr && p.sample (rumbleSlot) == nullptr && p.sample (layerSlot) == nullptr) { g.setColour (ui::dim); g.setFont (ui::font (15)); g.drawText ("Drop a kick in to see how it sits with the rumble", b, Justification::centred); return; }
    for (int w = 0; w < 2; ++w)
    {
        auto& d = w ? kick : rum; if (d.empty()) continue; Path q; const float cy = r.getCentreY(), k = r.getHeight() * .5f; const int n = (int) d.size();
        q.startNewSubPath (r.getX(), cy); for (int i = 0; i < n; ++i) q.lineTo (r.getX() + i * r.getWidth() / (n - 1), cy - d[(size_t) i] * k - .5f);
        for (int i = n; --i >= 0;) q.lineTo (r.getX() + i * r.getWidth() / (n - 1), cy + d[(size_t) i] * k + .5f);
        q.closeSubPath(); g.setColour ((w ? hot : violet).withAlpha (w ? .78f + .22f * flash : .85f)); g.fillPath (q);
    }
    g.setFont (ui::font (12)); g.setColour (ui::dim); g.drawText ("Kick and layers, with the rumble behind. One beat at " + String (roundToInt (p.bpm.load())) + " BPM", r, Justification::topRight);
}

//============================================================================== browser
Browser::Browser (Editor& e) : ed (e)
{
    for (auto* c : std::initializer_list<Component*> { &folder, &manage, &only, &filters, &search, &list }) addAndMakeVisible (c);
    list.setRowHeight (28); list.getViewport()->setScrollBarThickness (10);
    search.setFont (ui::font (14)); search.setTextToShowWhenEmpty ("Search", ui::dim); search.setIndents (9, 7); search.onTextChange = [this] { filter(); };
    search.onEscapeKey = [this] { search.clear(); search.giveAwayKeyboardFocus(); }; search.onReturnKey = [this] { search.giveAwayKeyboardFocus(); };
    list.setWantsKeyboardFocus (false);
    folder.onClick = [this] { ed.chooseFolder(); };
    only.onClick = [this] { all = ! all; filter(); }; filters.setTooltip ("Choose which words make a sample a kick, a layer or a rumble"); filters.onClick = [this] { ed.filters.open(); };
    manage.onClick = [this]
    {
        PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); auto f = ed.library->getFolders(); m.addSectionHeader (f.isEmpty() ? "No folders added yet" : "Click a folder to remove it from the list");
        for (int i = 0; i < f.size(); ++i) m.addItem (i + 1, f[i]); m.addSeparator(); m.addItem (1000, "Look for new samples", ! f.isEmpty());
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (manage), [this, s = Component::SafePointer<Browser> (this)] (int r) { if (s == nullptr || r == 0) return; if (r == 1000) ed.library->rescan(); else ed.library->removeFolder (r - 1); });
    };
}
void Browser::resized()
{
    auto r = getLocalBounds().reduced (12); auto top = r.removeFromTop (30); manage.setBounds (top.removeFromRight (74)); top.removeFromRight (8); folder.setBounds (top);
    r.removeFromTop (8); search.setBounds (r.removeFromTop (30)); r.removeFromTop (8); auto mid = r.removeFromTop (28); filters.setBounds (mid.removeFromRight (74)); mid.removeFromRight (8); only.setBounds (mid); r.removeFromTop (8); list.setBounds (r);
}
void Browser::filter()
{
    items = ed.library->get(); shown.clear(); auto words = StringArray::fromTokens (search.getText().toLowerCase(), " ", "");
    for (int i = 0; i < (int) items->size(); ++i)
    {
        auto& it = (*items)[(size_t) i]; if (! all && ! it.kind[kindOf (ed.chosen)]) continue;
        bool ok = true; for (auto& w : words) ok = ok && it.search.contains (w); if (ok) shown.push_back (i);
    }
    static const char* k[] { "kicks", "layers", "rumbles" };
    only.setButtonText (all ? String ("Everything") : String ("Only ") + k[kindOf (ed.chosen)]); only.setTooltip (all ? "Click to show only samples that suit the chosen slot" : "Picked by name. Change the words with Filters. Click to show everything");
    list.updateContent(); list.deselectAllRows(); repaint();
}
void Browser::paint (Graphics& g)
{
    g.setColour (ui::card); g.fillRoundedRectangle (getLocalBounds().toFloat(), 10);
    if (shown.empty())
    {
        String t = ed.library->scanning() ? "Looking for samples..." : ed.library->getFolders().isEmpty() ? "Add your sample folder to browse it here and use the dice" : all || items == nullptr || items->empty() ? "Nothing found" : "Nothing here by that name. Change the words in Filters, or show everything";
        g.setColour (ui::dim); g.setFont (ui::font (14)); g.drawFittedText (t, list.getBounds().reduced (8).removeFromTop (110), Justification::centred, 4);
    }
}
void Browser::paintListBoxItem (int row, Graphics& g, int w, int h, bool sel)
{
    if (row >= (int) shown.size()) return; if (sel) { g.setColour (ui::raised); g.fillRoundedRectangle (0, 1, w - 12.f, h - 2.f, 6); }
    g.setColour (sel ? ui::ink : ui::ink.withAlpha (.8f)); g.setFont (ui::font (13)); g.drawText ((*items)[(size_t) shown[(size_t) row]].name, 8, 0, w - (sel ? 60 : 26), h, Justification::centredLeft);
    if (sel) { g.setColour (Editor::colour (ed.chosen)); g.setFont (ui::font (13, true)); g.drawText ("Use", w - 52, 0, 34, h, Justification::centredRight); }
}
void Browser::listBoxItemClicked (int row, const MouseEvent& e)
{
    if (row >= (int) shown.size()) return; const auto path = (*items)[(size_t) shown[(size_t) row]].path;
    if (e.mods.isPopupMenu())
    {
        PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); m.addItem (1, "Never pick this sample again"); m.addItem (2, "Find its key");
        m.showMenuAsync (PopupMenu::Options(), [this, path, safe = Component::SafePointer<Browser> (this)] (int r) { if (safe == nullptr) return; if (r == 1) ed.library->ban (path); if (r == 2) ed.analyse (File (path)); }); return;
    }
    if (e.x > list.getWidth() - 60 && list.getProperties()["last"] == var (path)) { ed.p.remember (ed.chosen); ed.load (ed.chosen, path); return; }
    list.getProperties().set ("last", path); ed.p.preview (File (path));
}
void Browser::listBoxItemDoubleClicked (int row, const MouseEvent&) { if (row < (int) shown.size()) { ed.p.remember (ed.chosen); ed.load (ed.chosen, (*items)[(size_t) shown[(size_t) row]].path); } }
String Browser::getTooltipForRow (int row) { return row < (int) shown.size() ? (*items)[(size_t) shown[(size_t) row]].path : String(); }

//============================================================================== pattern clip
File DragClip::write (int i)
{
    MidiFile f; f.setTicksPerQuarterNote (480); MidiMessageSequence s; auto& h = pattern (i);
    s.addEvent (MidiMessage::timeSignatureMetaEvent (4, 4), 0);
    for (size_t n = 0; n < h.size(); ++n)
    {
        const double end = jmin ((n + 1 < h.size() ? h[n + 1].beat : 4.0), h[n].beat + .25) * 480 - 2;
        s.addEvent (MidiMessage::noteOn (1, 36, (uint8) roundToInt (127 * (h[n].vel - .35f) / .65f)), std::round (h[n].beat * 480)); s.addEvent (MidiMessage::noteOff (1, 36), std::round (end));
    }
    s.addEvent (MidiMessage::endOfTrack(), 4 * 480); s.updateMatchedPairs(); f.addTrack (s);
    auto file = File::getSpecialLocation (File::tempDirectory).getChildFile (String ("Schranz kick ") + patternNames[i] + ".mid"); file.deleteFile();
    { FileOutputStream o (file); if (o.openedOk()) f.writeTo (o); } return file;
}
void DragClip::mouseDrag (const MouseEvent& e) { if (! busy && e.getDistanceFromDragStart() > 4) { busy = true; DragAndDropContainer::performExternalDragDropOfFiles ({ write (p.patternIndex).getFullPathName() }, false, this, [s = Component::SafePointer<DragClip> (this)] { if (s) s->busy = false; }); } }
void DragClip::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat(); g.setColour (isMouseOver() ? ui::raised.brighter (.1f) : ui::raised); g.fillRoundedRectangle (b, 7);
    auto r = b.reduced (10, 7); auto dots = r.removeFromRight (r.getWidth() - 88);
    g.setColour (ui::ink); g.setFont (ui::font (13)); g.drawText ("Drag to track", r, Justification::centredLeft);
    for (auto& h : pattern (p.patternIndex)) { g.setColour (hot.withAlpha (h.vel)); const float hh = dots.getHeight() * h.vel; g.fillRoundedRectangle (dots.getX() + (float) h.beat / 4 * dots.getWidth(), dots.getBottom() - hh, 5, hh, 1.5f); }
}

//============================================================================== guide
Guide::Guide() { addAndMakeVisible (ok); ok.getProperties().set ("main", true); ok.onClick = [this] { setVisible (false); };
    addAndMakeVisible (support); support.setWantsKeyboardFocus (false); support.onClick = [] { URL ("https://buymeacoffee.com/dan189").launchInDefaultBrowser(); }; }
void Guide::resized() { const int y = getHeight() / 2 + 172; ok.setBounds (getWidth() / 2 + 144, y, 120, 34); support.setBounds (getWidth() / 2 - 264, y, 220, 34); }
void Guide::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (.72f)); auto b = getLocalBounds().withSizeKeepingCentre (600, 460); g.setColour (ui::card); g.fillRoundedRectangle (b.toFloat(), 14);
    b.reduce (36, 28); g.setColour (ui::ink); g.setFont (ui::font (24, true)); g.drawText ("Five steps to a schranz low end", b.removeFromTop (34), Justification::centredLeft); b.removeFromTop (12);
    const char* t[5][2] { { "Add your sample folder", "Samples are sorted by name. If odd ones get in, change the words in Filters." },
        { "Load a kick", "Click to hear a sample, then press Use. You can also drop files straight onto a slot." },
        { "Set your track key", "Not sure? Press Find key and give it your melody. Kick and rumble tune to fit." },
        { "Press Play, then drag", "Pick a pattern and listen. Drag it onto your Ableton track when you like it." },
        { "Roll the dice", "Lock the parts you like, then Randomise all. Each slot has its own undo." } };
    for (int i = 0; i < 5; ++i)
    {
        auto r = b.removeFromTop (58); g.setColour (hot); g.setFont (ui::font (20, true)); g.drawText (String (i + 1), r.removeFromLeft (34), Justification::topLeft);
        g.setColour (ui::ink); g.setFont (ui::font (16, true)); g.drawText (t[i][0], r.removeFromTop (22), Justification::centredLeft); g.setColour (ui::dim); g.setFont (ui::font (14)); g.drawText (t[i][1], r.removeFromTop (20), Justification::centredLeft);
    }
}

//============================================================================== name filters
Filters::Filters (Library& l) : lib (l)
{
    for (auto& k : box) for (auto& b : k) { addAndMakeVisible (b); b.setMultiLine (true); b.setReturnKeyStartsNewLine (false); b.setFont (ui::font (14)); b.setIndents (9, 7); b.onEscapeKey = [this] { setVisible (false); }; }
    for (auto* c : { &ok, &cancel, &normal, &unban }) { addAndMakeVisible (c); c->setWantsKeyboardFocus (false); } ok.getProperties().set ("main", true);
    cancel.onClick = [this] { setVisible (false); }; unban.onClick = [this] { lib.unbanAll(); unban.setVisible (false); };
    normal.onClick = [this] { for (int k = 0; k < numKinds; ++k) { box[k][0].setText (Library::defaults (k).want); box[k][1].setText (Library::defaults (k).never); } };
    ok.onClick = [this] { Library::Words w[numKinds]; for (int k = 0; k < numKinds; ++k) w[k] = { box[k][0].getText(), box[k][1].getText() }; lib.setWords (w); setVisible (false); };
}
void Filters::open()
{
    for (int k = 0; k < numKinds; ++k) { box[k][0].setText (lib.get (k).want); box[k][1].setText (lib.get (k).never); }
    const int n = lib.bannedCount(); unban.setVisible (n > 0); unban.setButtonText ("Allow " + String (n) + " blocked again"); setVisible (true); toFront (false);
}
static Rectangle<int> filterPanel (const Component& c) { return c.getLocalBounds().withSizeKeepingCentre (820, 442); }
void Filters::resized()
{
    auto b = filterPanel (*this).reduced (32, 26); b.removeFromTop (94);
    for (auto& k : box) { auto r = b.removeFromTop (84); r.removeFromBottom (12); r.removeFromLeft (86); const int w = (r.getWidth() - 14) / 2; k[0].setBounds (r.removeFromLeft (w)); r.removeFromLeft (14); k[1].setBounds (r); }
    b.removeFromTop (10); auto f = b.removeFromTop (34); ok.setBounds (f.removeFromRight (110)); f.removeFromRight (8); cancel.setBounds (f.removeFromRight (90)); normal.setBounds (f.removeFromLeft (130)); f.removeFromLeft (8); unban.setBounds (f.removeFromLeft (190));
}
void Filters::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (.72f)); auto b = filterPanel (*this); g.setColour (ui::card); g.fillRoundedRectangle (b.toFloat(), 14); b.reduce (32, 26);
    g.setColour (ui::ink); g.setFont (ui::font (22, true)); g.drawText ("Name filters", b.removeFromTop (30), Justification::centredLeft);
    g.setColour (ui::dim); g.setFont (ui::font (14)); g.drawText ("The dice and the sample list use these words. Separate them with commas. Never wins if both match.", b.removeFromTop (24), Justification::centredLeft);
    g.setFont (ui::font (14, true)); g.setColour (ui::ink); g.drawText ("Names with any of these", box[0][0].getX(), box[0][0].getY() - 26, 300, 22, Justification::centredLeft); g.drawText ("Never these", box[0][1].getX(), box[0][1].getY() - 26, 300, 22, Justification::centredLeft);
    const char* t[] { "Kicks", "Layers", "Rumbles" }; const int s[] { kickSlot, layerSlot, rumbleSlot }; for (int k = 0; k < numKinds; ++k) { g.setColour (Editor::colour (s[k])); g.drawText (t[k], b.getX(), box[k][0].getY() + 4, 80, 22, Justification::centredLeft); }
}

//============================================================================== window
struct Preset { const char* name; float v[20]; int c[3]; };       // kick lvl,tune,len | layer | rumble | tone,duck | grit,drive,out | start,fade,recover | comp,speed | lfo ; rate,shape,target
static const Preset presetList[] {
    { "Rolling",         { 80,0,62, 55,0,50, 66,0,85, 28,92, 35,38,80, 0,0,50, 30,50, 0 }, { 1,0,0 } },
    { "Warehouse",       { 80,0,80, 45,0,60, 72,0,100, 20,82, 25,32,80, 1,25,60, 45,35, 0 }, { 1,0,0 } },
    { "Hard and broken", { 82,0,55, 66,0,40, 54,0,60, 38,95, 72,62,80, 1,0,35, 35,70, 55 }, { 3,3,0 } },
    { "Euphoric",        { 80,0,52, 50,0,35, 50,0,62, 18,100, 22,28,80, 2,15,50, 25,50, 0 }, { 1,0,0 } } };

Editor::Editor (Processor& q) : AudioProcessorEditor (q), p (q), browser (*this), detail (*this), shaper (*this), beat (q), clip (q), filters (*library), keyLink (q.params, "key", (key.addItemList ({ "Key off","C","C#","D","D#","E","F","F#","G","G#","A","A#","B" }, 1), key)), splitLink (q.params, "split", (split.setClickingTogglesState (true), split))
{
    setLookAndFeel (&look); addAndMakeVisible (canvas);
    for (int i = 0; i < numSlots; ++i) cards.add (new SlotCard (*this, i));
    for (int i : { pGrit, pDrive, pMonoBelow, pOut }) master.add (new Row (p, i, i >= pOut ? ui::dim : hot));
    for (auto* c : cards) canvas.addChildComponent (c); for (auto* r : master) canvas.addAndMakeVisible (r);
    for (auto* c : std::initializer_list<Component*> { &browser, &detail, &shaper, &beat, &clip, &play, &all, &undo, &help, &find, &add, &allMono, &key, &presets, &patterns, &split }) canvas.addAndMakeVisible (c);
    canvas.addChildComponent (guide); canvas.addChildComponent (filters);
    master[0]->slider.setTooltip ("Smashes the middle of the kick for that torn schranz edge"); master[1]->slider.setTooltip ("Distorts the whole low end together"); master[2]->slider.setTooltip ("Everything below this stays in the middle, so the low end is solid on a club system");
    all.getProperties().set ("main", true); all.setTooltip ("New samples and settings for everything that isn't locked"); all.onClick = [this] { randomAll(); };
    undo.setTooltip ("Undo the last change anywhere"); undo.onClick = [this] { p.undo(); }; help.onClick = [this] { guide.setVisible (true); guide.toFront (false); };
    play.setTooltip ("Plays the pattern on a loop while Ableton is stopped"); play.onClick = [this] { p.audition = ! p.audition; };
    key.setTooltip ("Tunes the kick and rumble to your track's key"); find.setTooltip ("Works out the key of a melody or a whole track"); find.onClick = [this] { keyMenu(); };
    add.setTooltip ("Add another layer (up to three)"); add.onClick = [this] { p.setLayers (p.layers() + 1); choose (p.layers() == 2 ? layer2Slot : layer3Slot); };
    allMono.setTooltip ("Puts everything in the middle"); allMono.onClick = [this] { p.remember(); p.setChoice (cAllMono, ! p.choiceValue (cAllMono)); };
    presets.setTextWhenNothingSelected ("Presets"); for (int i = 0; i < numElementsInArray (presetList); ++i) presets.addItem (presetList[i].name, i + 1);
    presets.onChange = [this] { const int i = presets.getSelectedId() - 1; if (i < 0) return; p.remember(); for (int n = 0; n < 20; ++n) if (n != pOut && n != kTune && n != lTune && n != rTune) p.set (n, presetList[i].v[n]); for (int n = 0; n < 3; ++n) p.setChoice (n + 1, presetList[i].c[n]); };
    for (int i = 0; i < 4; ++i) patterns.addItem (patternNames[i], i + 1); patterns.setSelectedId (p.patternIndex + 1, dontSendNotification); patterns.onChange = [this] { p.patternIndex = patterns.getSelectedId() - 1; clip.repaint(); };
    split.setTooltip ("Sends the rumble to its own channel in Ableton");
    for (auto* c : std::initializer_list<Component*> { &play, &all, &undo, &help, &find, &add, &allMono, &key, &presets, &patterns, &split, &browser.folder, &browser.manage, &browser.only, &browser.filters }) c->setWantsKeyboardFocus (false);
    p.addChangeListener (this); library->addChangeListener (this);
    auto& st = library->settings(); if (! st.getBoolValue ("guideSeen3")) { guide.setVisible (true); st.setValue ("guideSeen3", true); st.saveIfNeeded(); }
    setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) W / H); setResizeLimits (W * 3 / 5, H * 3 / 5, W * 2, H * 2);
    double scale = 1; if (auto* d = Desktop::getInstance().getDisplays().getPrimaryDisplay()) scale = jlimit (.6, 1.0, jmin (d->userArea.getHeight() * .86 / H, d->userArea.getWidth() * .9 / W));
    scale = jlimit (.6, 2.0, st.getDoubleValue ("scale", scale)); setSize (roundToInt (W * scale), roundToInt (H * scale)); sized = true;
    browser.filter(); undo.setEnabled (p.canUndo()); layoutCards(); startTimerHz (30);
}
Editor::~Editor() { stopTimer(); library->settings().setValue ("scale", getWidth() / (double) W); p.audition = false; p.removeChangeListener (this); library->removeChangeListener (this); setLookAndFeel (nullptr); }
void Editor::paint (Graphics& g) { g.fillAll (ui::back); }
void Editor::Canvas::paint (Graphics& g)
{
    g.fillAll (ui::back); g.setColour (ui::ink); g.setFont (ui::font (20, true)); g.drawText ("Kick and Rumble", 18, 12, 200, 34, Justification::centredLeft);
    if (e.message.isNotEmpty()) { g.setColour (ui::warn); g.setFont (ui::font (13)); g.drawText (e.message, 268, H - 22, W - 290, 18, Justification::centredLeft); }
    auto m = Rectangle<float> (W - 26, 768, 8, 44); g.setColour (ui::track); g.fillRoundedRectangle (m, 3);
    const float db = Decibels::gainToDecibels (e.level, -40.f), f = jlimit (0.f, 1.f, (db + 40) / 40); g.setColour (e.level > 1 ? ui::bad : e.level > .96f ? ui::warn : ui::good); g.fillRoundedRectangle (m.withTop (m.getBottom() - m.getHeight() * f), 3);
}
void Editor::resized()
{
    const float s = getWidth() / (float) W; canvas.setTransform (AffineTransform::scale (s)); canvas.setBounds (0, 0, W, H);
    int x = W - 18; auto right = [&] (Component& c, int w) { x -= w; c.setBounds (x, 13, w, 32); x -= 8; };
    right (help, 62); right (undo, 62); right (all, 128); x -= 10; right (presets, 140); x -= 10; right (find, 82); right (key, 88); x -= 10; right (patterns, 100); right (play, 70);
    browser.setBounds (18, 58, 236, H - 78); beat.setBounds (268, 58, W - 286, 92); detail.setBounds (268, 440, W - 286, 146); shaper.setBounds (268, 598, W - 286, 158);
    clip.setBounds (268, 772, 190, 36); for (int i = 0; i < 4; ++i) master[i]->setBounds (476 + i * 126, 770, 110, 38);
    allMono.setBounds (984, 773, 66, 32); split.setBounds (1058, 773, 100, 32); guide.setBounds (0, 0, W, H); filters.setBounds (0, 0, W, H); layoutCards(); beat.update();
}
void Editor::layoutCards()
{
    const int order[] { kickSlot, layerSlot, layer2Slot, layer3Slot, rumbleSlot }; const int n = 2 + p.layers(), plus = p.layers() < 3 ? 40 : 0, total = W - 286 - (plus ? plus + 12 : 0), cw = (total - 12 * (n - 1)) / n;
    if (! p.visible (chosen)) choose (layerSlot);
    int x = 268; for (int s : order) { cards[s]->setVisible (p.visible (s)); if (! p.visible (s)) continue; cards[s]->setBounds (x, 160, cw, 270); x += cw + 12; }
    add.setVisible (plus > 0); add.setBounds (W - 18 - plus, 160, plus, 270); detail.refresh();
}
void Editor::choose (int s) { if (chosen == s) return; chosen = s; browser.filter(); detail.refresh(); for (auto* c : cards) c->repaint(); }
bool Editor::load (int s, const String& path) { if (p.loadFile (s, File (path))) return true; p.forget (s); say ("Couldn't open " + File (path).getFileName() + ". It may be empty or not a sound file."); return false; }
void Editor::say (const String& t) { message = t; messageFor = 200; canvas.repaint (0, H - 26, W, 26); }
void Editor::randomSample (int s, bool keep)
{
    StringArray used; if (auto now = p.sample (s)) used.add (now->path); for (int i = 0; i < numSlots; ++i) if (i != s && isLayer (i)) if (auto o = p.sample (i)) used.add (o->path);
    for (int tries = 0; tries < 8; ++tries)
    {
        auto path = library->pick (s, rnd, used); if (path.isEmpty()) break;
        if (keep && tries == 0) p.remember (s);
        if (p.loadFile (s, File (path))) return;
        if (tries == 7 && keep) p.forget (s);
    }
    const auto what = isLayer (s) ? String ("layer") : String (slotNames[s]).toLowerCase();
    if (s == rumbleSlot) { if (keep) p.remember (s); p.makeRumble (p.rumbleFromKick()); if (keep) say (p.sample (kickSlot) != nullptr ? "No rumble samples found, so this one is made from your kick." : "Load a kick first, and a rumble can be made from it."); }
    else if (keep) say (library->getFolders().isEmpty() ? "Add your sample folder on the left first." : "No other " + what + " samples match your name filters.");
}
void Editor::randomEq (int s) { for (int i = 0; i < 8; ++i) p.randomise (eqParam (s, i), rnd); }
void Editor::randomAll()
{
    if (library->getFolders().isEmpty() && p.sample (kickSlot) == nullptr) { say ("Add your sample folder on the left first."); return; }
    p.remember();
    for (int s : { kickSlot, layerSlot, layer2Slot, layer3Slot, rumbleSlot })
    {
        if (locked[s] || ! p.visible (s)) continue;
        if (s == rumbleSlot && rnd.nextBool()) p.makeRumble (true); else if (! library->get()->empty() || s == rumbleSlot) randomSample (s, false);
        const int l = levelParam (s); p.randomise (l, rnd); if (! p.settings().loops (s)) p.randomise (l + 2, rnd);
        // a kick and rumble tuned to a key stay in key, and loops keep their own pitch
        if (s == rumbleSlot || p.settings().loops (s) || (s == kickSlot && p.settings().key > 0)) p.set (l + 1, 0); else p.randomise (l + 1, rnd);
        randomEq (s);
        if (s == rumbleSlot)
        {
            for (int i : { rTone, rDuck, rStart, rFade, rRecover, rComp, rSpeed }) p.randomise (i, rnd);
            if (rnd.nextInt (5) < 2) { p.randomise (rLfo, rnd); p.setChoice (cLfoRate, 1 + rnd.nextInt (4)); p.setChoice (cLfoShape, rnd.nextInt (4)); p.setChoice (cLfoTarget, rnd.nextInt (2)); } else p.set (rLfo, 0);
        }
    }
    p.randomise (pGrit, rnd); p.randomise (pDrive, rnd);
}
void Editor::chooseFolder()
{
    chooser = std::make_unique<FileChooser> ("Choose your sample folder", File::getSpecialLocation (File::userMusicDirectory));
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories, [s = Component::SafePointer<Editor> (this)] (const FileChooser& c) { if (s && c.getResult() != File()) s->library->addFolder (c.getResult()); });
}
void Editor::keyMenu()
{
    PopupMenu m; m.setLookAndFeel (&look); auto k = p.sample (kickSlot); const bool note = k != nullptr && k->noteHz > 0;
    m.addSectionHeader ("Find the key of your track"); m.addItem (1, "Choose a melody or a whole track..."); m.addItem (2, note ? "Use the kick's own note (" + noteName (k->noteHz) + ")" : String ("Use the kick's own note"), note); m.addSeparator(); m.addItem (3, "Tip: you can drop a file on the Find key button", false);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (find), [s = Component::SafePointer<Editor> (this), k] (int r)
    {
        if (s == nullptr) return;
        if (r == 2) for (int i = 1; i <= 12; ++i) if (std::abs (semitonesToKey (k->noteHz, i)) < .5f) { s->key.setSelectedId (i + 1, sendNotificationSync); s->say ("Track key set to " + noteName (k->noteHz) + "."); }
        if (r != 1) return;
        s->chooser = std::make_unique<FileChooser> ("Choose a melody or track", File::getSpecialLocation (File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        s->chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [s] (const FileChooser& c) { if (s && c.getResult().existsAsFile()) s->analyse (c.getResult()); });
    });
}
void Editor::analyse (const File& f)
{
    say ("Listening to " + f.getFileName() + "..."); find.setEnabled (false);
    Thread::launch ([s = Component::SafePointer<Editor> (this), f]
    {
        const auto k = findKey (f);
        MessageManager::callAsync ([s, f, k]
        {
            if (s == nullptr) return; s->find.setEnabled (true);
            if (k.root < 0 || k.sure < .04f) { s->say ("Couldn't hear a clear key in " + f.getFileName() + ". Try a melody or bass loop without drums."); return; }
            s->key.setSelectedId (k.root + 2, sendNotificationSync); s->say (f.getFileNameWithoutExtension() + (k.sure > .35f ? " is in " : " is probably in ") + k.text() + ". Track key set to " + noteName (440 * std::pow (2.f, (k.root - 9) / 12.f)) + ".");
        });
    });
}
int Editor::slotAt (int x, int y) const { auto q = canvas.getLocalPoint (this, Point<int> (x, y)); for (int i = 0; i < numSlots; ++i) if (cards[i]->isVisible() && cards[i]->getBounds().contains (q)) return i; return -1; }
bool Editor::isInterestedInFileDrag (const StringArray& f) { for (auto& s : f) if (Library::isAudio (s) || File (s).isDirectory()) return true; return false; }
void Editor::fileDragMove (const StringArray&, int x, int y) { const int s = slotAt (x, y); for (int i = 0; i < numSlots; ++i) if (cards[i]->dragOver != (s == i)) { cards[i]->dragOver = s == i; cards[i]->repaint(); } }
void Editor::fileDragExit (const StringArray&) { for (auto* c : cards) { c->dragOver = false; c->repaint(); } }
void Editor::filesDropped (const StringArray& f, int x, int y)
{
    fileDragExit (f); int s = slotAt (x, y); bool done = false;
    if (find.getBounds().expanded (4).contains (canvas.getLocalPoint (this, Point<int> (x, y)))) { for (auto& n : f) if (Library::isAudio (n)) { analyse (File (n)); return; } }
    for (auto& n : f)
    {
        File file (n); if (file.isDirectory()) { library->addFolder (file); say ("Added " + file.getFileName()); continue; }
        if (done || ! Library::isAudio (n)) continue;
        if (s < 0) s = chosen; choose (s); p.remember (s); load (s, n); done = true;
    }
}
void Editor::changeListenerCallback (ChangeBroadcaster* b)
{
    if (b == &p) { layoutCards(); for (auto* c : cards) c->refresh(); beat.update(); undo.setEnabled (p.canUndo()); }
    else browser.filter();
}
void Editor::timerCallback()
{
    std::vector<float> now { (float) p.settings().key, std::round (p.bpm), (float) p.settings().split };
    for (int i = 0; i < numParams; ++i) now.push_back (p.value (i)); for (int i = 0; i < numChoices; ++i) now.push_back ((float) p.choiceValue (i));
    if (now != seen)
    {
        seen = now; beat.update(); detail.refresh(); detail.eq.repaint(); shaper.repaint(); for (auto* c : cards) c->repaint(); allMono.setToggleState (p.choiceValue (cAllMono) > 0, dontSendNotification);
    }
    shaper.live();
    const int h = p.hits; if (h != lastHits) { lastHits = h; beat.flash = 1; beat.repaint(); } else if (beat.flash > 0) { beat.flash = jmax (0.f, beat.flash - .15f); beat.repaint(); }
    const float l = jmax (p.peak.exchange (0), level * .85f); if (std::abs (l - level) > .0005f) { level = l < .001f ? 0 : l; canvas.repaint (W - 30, 764, 18, 52); }
    const bool on = p.audition; if (play.getToggleState() != on) { play.setToggleState (on, dontSendNotification); play.setButtonText (on ? "Stop" : "Play"); }
    if (messageFor > 0 && --messageFor == 0) { message.clear(); canvas.repaint (0, H - 26, W, 26); }
}
