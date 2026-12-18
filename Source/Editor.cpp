#include "Editor.h"
using namespace juce;
static const Colour hot { 0xffff5a36 }, steel { 0xffd9dde6 }, violet { 0xff8f7dff };
Colour Editor::colour (int s) { return s == kickSlot ? hot : s == layerSlot ? steel : violet; }
static const char* slotNames[] { "Kick", "Layer", "Rumble" };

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
    g.setColour (! b.isEnabled() ? ui::dim.withAlpha (.5f) : bright ? ui::back : ui::ink); g.setFont (ui::font (14, bright));
    g.drawText (b.getButtonText(), b.getLocalBounds().reduced (6, 0), Justification::centred);
}
void Look::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& b)
{
    g.setColour (b.isMouseOver (true) ? ui::raised.brighter (.1f) : ui::raised); g.fillRoundedRectangle (0, 0, (float) w, (float) h, 7);
    Path p; const float x = w - 18.f, y = h * .5f - 2; p.startNewSubPath (x, y); p.lineTo (x + 4, y + 4); p.lineTo (x + 8, y);
    g.setColour (ui::dim); g.strokePath (p, PathStrokeType (1.6f));
}
void Look::positionComboBoxText (ComboBox& b, Label& l) { l.setBounds (6, 0, b.getWidth() - 26, b.getHeight()); l.setFont (ui::font (14)); }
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
    else
    {
        g.fillRoundedRectangle (r.getX() + 3, r.getY() + 7, 10, 7, 1.5f);
        Path p; const float o = getToggleState() ? 0.f : 4.f; p.startNewSubPath (r.getX() + 5 + o, r.getY() + 7); p.lineTo (r.getX() + 5 + o, r.getY() + 5);
        p.addArc (r.getX() + 5 + o, r.getY() + 2, 6, 6, -MathConstants<float>::halfPi, MathConstants<float>::halfPi); if (! (o > 0)) p.lineTo (r.getX() + 11, r.getY() + 7);
        g.strokePath (p, PathStrokeType (1.5f));
    }
}

Row::Row (Processor& q, int i, Colour c) : p (q), param (i), link (q.params, paramInfo[i].id, slider)
{
    slider.setSliderStyle (Slider::LinearHorizontal); slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0); slider.setColour (Slider::trackColourId, c);
    slider.setDoubleClickReturnValue (true, paramInfo[i].def); slider.onValueChange = [this] { repaint(); };
    addAndMakeVisible (slider);
    if (i != pOut) addAndMakeVisible (die);
    die.onClick = [this] { p.remember(); Random r; p.randomise (param, r); };
}
void Row::resized() { die.setBounds (getWidth() - 20, 0, 20, 18); slider.setBounds (-4, 17, getWidth() + 8, getHeight() - 17); }
void Row::paint (Graphics& g)
{
    String n = paramInfo[param].name; for (auto* s : { "Kick ", "Layer ", "Rumble " }) if (n.startsWith (s)) n = n.substring ((int) std::strlen (s));
    g.setFont (ui::font (13)); g.setColour (ui::dim); g.drawText (n.substring (0, 1).toUpperCase() + n.substring (1), 0, 0, 100, 18, Justification::centredLeft);
    const bool t = slider.getMinimum() < 0; const double v = slider.getValue();
    g.setColour (ui::ink); g.drawText (t ? (v > 0 ? "+" : "") + String (v, 1) : String (roundToInt (v)), 0, 0, getWidth() - (die.isVisible() ? 24 : 0), 18, Justification::centredRight);
}

//============================================================================== slots
SlotCard::SlotCard (Editor& e, int s) : ed (e), slot (s),
    die (Icon::dice, String ("Random ") + String (slotNames[s]).toLowerCase() + " from your folders"), lock (Icon::lock, "Lock: Randomise all leaves this alone"), cross (Icon::cross, "Remove this sample")
{
    for (auto* i : { &die, &lock, &cross }) addAndMakeVisible (i);
    for (int i = 0; i < 3; ++i) rows.add (new Row (e.p, s * 3 + i, Editor::colour (s)));
    if (s == rumbleSlot) { rows.add (new Row (e.p, rTone, Editor::colour (s))); rows.add (new Row (e.p, rDuck, Editor::colour (s))); }
    for (auto* r : rows) addAndMakeVisible (r);
    die.onClick = [this] { ed.choose (slot); ed.randomSample (slot, true); };
    lock.onClick = [this] { ed.locked[slot] = lock.getToggleState(); };
    cross.onClick = [this] { ed.p.remember(); ed.p.clearSlot (slot); };
    if (s == rumbleSlot)
    {
        addAndMakeVisible (make); make.setTooltip ("Builds a dark techno rumble out of your kick. Press again for a different one");
        make.onClick = [this] { ed.p.remember(); ed.p.makeRumble (ed.p.rumbleFromKick()); };
        restart.addItemList ({ "Each kick", "Each bar" }, 1); restart.setTooltip ("When the rumble restarts. Pick Each bar for rumble loops"); addAndMakeVisible (restart);
        link = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (ed.p.params, "eachBar", restart);
    }
    refresh();
}
void SlotCard::resized()
{
    cross.setBounds (getWidth() - 34, 10, 24, 24); lock.setBounds (getWidth() - 58, 10, 24, 24); die.setBounds (getWidth() - 82, 10, 24, 24);
    waveBox = { 14, 42, getWidth() - 28, slot == rumbleSlot ? 64 : 140 };
    int y = waveBox.getBottom() + 28; if (slot == rumbleSlot) { const int w = (getWidth() - 36) / 2; make.setBounds (14, 132, w, 28); restart.setBounds (22 + w, 132, w, 28); y = 168; }
    const int h = slot == rumbleSlot ? 37 : 46;
    for (auto* r : rows) { r->setBounds (14, y, getWidth() - 28, jmin (h, 40)); y += h; }
    refresh();
}
void SlotCard::refresh()
{
    wave.clear(); auto s = ed.p.sample (slot); cross.setVisible (s != nullptr || ed.p.missing (slot).isNotEmpty());
    if (slot == rumbleSlot) { make.setButtonText (ed.p.rumbleFromKick() && s != nullptr ? "New one" : "From kick"); restart.setEnabled (! ed.p.rumbleFromKick()); restart.setAlpha (ed.p.rumbleFromKick() ? .4f : 1.f); }
    if (s != nullptr && waveBox.getWidth() > 0)
    {
        const int w = waveBox.getWidth(), n = jmin (s->audio.getNumSamples(), (int) (s->rate * 4)); std::vector<std::pair<float, float>> m;
        for (int x = 0; x < w; ++x) { const int a = (int) ((int64) x * n / w), b = jmax (a + 1, (int) ((int64) (x + 1) * n / w)); auto r = s->audio.findMinMax (0, a, jmin (b, n) - a); m.push_back ({ r.getStart(), r.getEnd() }); }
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
    if (sel || dragOver) { g.setColour (dragOver ? c : c.withAlpha (.55f)); g.drawRoundedRectangle (b.reduced (.75f), 10, dragOver ? 2.f : 1.2f); }
    g.setColour (c); g.fillEllipse (14, 18, 9, 9); g.setColour (ui::ink); g.setFont (ui::font (17, true)); g.drawText (slotNames[slot], 30, 10, 100, 24, Justification::centredLeft);
    g.setColour (ui::back); g.fillRoundedRectangle (waveBox.toFloat(), 6);
    auto s = ed.p.sample (slot); const auto gone = ed.p.missing (slot); auto line = waveBox.withY (waveBox.getBottom() + 2).withHeight (20);
    g.setFont (ui::font (13));
    if (s != nullptr)
    {
        g.setColour (c.withAlpha (.9f)); g.fillPath (wave);
        String note; if (s->noteHz > 0) { note = noteName (s->noteHz); const int k = ed.p.settings().key; if (k > 0 && slot != layerSlot) { const auto to = noteName (440 * std::pow (2.f, (k - 10) / 12.f)); if (to != note) note << " > " << to; } }
        g.setColour (c); g.drawText (slot == layerSlot ? "" : note, line, Justification::centredRight);
        g.setColour (ui::dim); g.drawText (s->name, line.withTrimmedRight (54), Justification::centredLeft);
    }
    else
    {
        g.setColour (gone.isNotEmpty() ? ui::warn : ui::dim);
        g.drawFittedText (gone.isNotEmpty() ? "Can't find " + File::createFileWithoutCheckingPath (gone).getFileName() : slot == rumbleSlot ? "Drop a rumble here,\nor load a kick first" : slot == kickSlot ? "Drop a kick here" : "Drop a click, clap or\ndistorted top here", waveBox, Justification::centred, 2);
    }
}
void SlotCard::mouseDown (const MouseEvent& e)
{
    ed.choose (slot);
    if (waveBox.contains (e.getPosition())) if (auto s = ed.p.sample (slot)) if (s->path.isNotEmpty()) ed.p.preview (File::createFileWithoutCheckingPath (s->path));
}

//============================================================================== one beat
void Beat::update()
{
    const double r = 22050; const auto s0 = p.settings(); auto s = s0; s.split = true; const double bpm = jlimit (60.f, 250.f, p.bpm.load());
    Engine e; e.prepare (r, 512); Sample::Ptr smp[numSlots]; for (int i = 0; i < numSlots; ++i) smp[i] = p.sample (i);
    const int beat = (int) (r * 60 / bpm); AudioBuffer<float> k (2, beat), m (2, beat);
    for (int b = 0; b < 3; ++b)
    {
        k.clear(); m.clear(); e.start (smp, s, 1, bpm, b == 0);
        for (int i = 0; i < beat; i += 512) e.render (k, m, i, jmin (512, beat - i), s);
    }
    const int n = 400; kick.assign (n, 0); rum.assign (n, 0);
    for (int i = 0; i < n; ++i) { const int a = i * beat / n, c = jmax (1, (i + 1) * beat / n - a); kick[(size_t) i] = jmin (1.f, k.getMagnitude (a, c)); rum[(size_t) i] = jmin (1.f, m.getMagnitude (a, c)); }
    repaint();
}
void Beat::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat(); g.setColour (ui::card); g.fillRoundedRectangle (b, 10); auto r = b.reduced (14, 10);
    if (p.sample (kickSlot) == nullptr) { g.setColour (ui::dim); g.setFont (ui::font (15)); g.drawText ("Drop a kick in to see how it sits with the rumble", b, Justification::centred); return; }
    for (int w = 0; w < 2; ++w)
    {
        auto& d = w ? kick : rum; if (d.empty()) continue; Path q; const float cy = r.getCentreY(), k = r.getHeight() * .5f; const int n = (int) d.size();
        q.startNewSubPath (r.getX(), cy); for (int i = 0; i < n; ++i) q.lineTo (r.getX() + i * r.getWidth() / (n - 1), cy - d[(size_t) i] * k - .5f);
        for (int i = n; --i >= 0;) q.lineTo (r.getX() + i * r.getWidth() / (n - 1), cy + d[(size_t) i] * k + .5f);
        q.closeSubPath(); g.setColour ((w ? hot : violet).withAlpha (w ? .78f + .22f * flash : .85f)); g.fillPath (q);
    }
    g.setFont (ui::font (12)); g.setColour (ui::dim); g.drawText ("One beat at " + String (roundToInt (p.bpm.load())) + " BPM", r, Justification::topRight);
}

//============================================================================== browser
Browser::Browser (Editor& e) : ed (e)
{
    for (auto* c : std::initializer_list<Component*> { &folder, &manage, &only, &search, &list }) addAndMakeVisible (c);
    list.setRowHeight (28); list.getViewport()->setScrollBarThickness (10);
    search.setFont (ui::font (14)); search.setTextToShowWhenEmpty ("Search", ui::dim); search.setIndents (9, 7); search.onTextChange = [this] { filter(); };
    search.onEscapeKey = [this] { search.clear(); search.giveAwayKeyboardFocus(); }; search.onReturnKey = [this] { search.giveAwayKeyboardFocus(); };
    list.setWantsKeyboardFocus (false);
    folder.onClick = [this] { ed.chooseFolder(); };
    only.onClick = [this] { all = ! all; filter(); };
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
    r.removeFromTop (8); search.setBounds (r.removeFromTop (30)); r.removeFromTop (8); only.setBounds (r.removeFromTop (28)); r.removeFromTop (8); list.setBounds (r);
}
void Browser::filter (bool)
{
    items = ed.library->get(); shown.clear(); auto words = StringArray::fromTokens (search.getText().toLowerCase(), " ", "");
    for (int i = 0; i < (int) items->size(); ++i)
    {
        auto& it = (*items)[(size_t) i]; if (! all && ! it.kind[ed.chosen]) continue;
        bool ok = true; for (auto& w : words) ok = ok && it.search.contains (w); if (ok) shown.push_back (i);
    }
    static const char* k[] { "kicks", "layers", "rumbles" };
    only.setButtonText (all ? String ("Showing everything") : String ("Showing ") + k[ed.chosen]); only.setTooltip (all ? "Click to show only samples that suit the chosen slot" : "Picked by file and folder names. Click to show everything");
    list.updateContent(); list.deselectAllRows(); repaint();
}
void Browser::paint (Graphics& g)
{
    g.setColour (ui::card); g.fillRoundedRectangle (getLocalBounds().toFloat(), 10);
    if (shown.empty())
    {
        String t = ed.library->scanning() ? "Looking for samples..." : ed.library->getFolders().isEmpty() ? "Add your sample folder to browse it here and use the dice" : all || items == nullptr || items->empty() ? "Nothing found" : "Nothing here by that name.\nClick the button above to show everything";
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
    if (e.x > list.getWidth() - 60 && list.getProperties()["last"] == var (path)) { ed.p.remember(); ed.load (ed.chosen, path); return; }
    list.getProperties().set ("last", path); ed.p.preview (File (path));
}
void Browser::listBoxItemDoubleClicked (int row, const MouseEvent&) { if (row < (int) shown.size()) { ed.p.remember(); ed.load (ed.chosen, (*items)[(size_t) shown[(size_t) row]].path); } }
var Browser::getDragSourceDescription (const SparseSet<int>&) { return {}; }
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
    const char* t[5][2] { { "Add your sample folder", "Use Add folder on the left. The plugin sorts kicks, layers and rumbles by name." },
        { "Load a kick", "Click to hear a sample, then press Use. You can also drop files straight onto a slot." },
        { "Set your track key", "The kick and rumble are tuned to fit. The layer is left alone." },
        { "Press Play", "Pick a pattern and listen. Drag it onto your Ableton track when you like it." },
        { "Roll the dice", "Lock the parts you like, then Randomise all. Undo takes you back." } };
    for (int i = 0; i < 5; ++i)
    {
        auto r = b.removeFromTop (58); g.setColour (hot); g.setFont (ui::font (20, true)); g.drawText (String (i + 1), r.removeFromLeft (34), Justification::topLeft);
        g.setColour (ui::ink); g.setFont (ui::font (16, true)); g.drawText (t[i][0], r.removeFromTop (22), Justification::centredLeft); g.setColour (ui::dim); g.setFont (ui::font (14)); g.drawText (t[i][1], r.removeFromTop (20), Justification::centredLeft);
    }
}

//============================================================================== window
struct Preset { const char* name; float v[numParams]; };       // kick lvl,tune,len | layer | rumble | tone,duck | grit,drive,out
static const Preset presetList[] {
    { "Rolling",         { 80,0,62, 55,0,50, 66,0,85, 28,92, 35,38,80 } },
    { "Warehouse",       { 80,0,80, 45,0,60, 72,0,100, 20,82, 25,32,80 } },
    { "Hard and broken", { 82,0,55, 66,0,40, 54,0,60, 38,95, 72,62,80 } },
    { "Euphoric",        { 80,0,52, 50,0,35, 50,0,62, 18,100, 22,28,80 } } };

Editor::Editor (Processor& q) : AudioProcessorEditor (q), p (q), browser (*this), beat (q), clip (q), keyLink (q.params, "key", (key.addItemList ({ "Key off","C","C#","D","D#","E","F","F#","G","G#","A","A#","B" }, 1), key)), splitLink (q.params, "split", split)
{
    setLookAndFeel (&look); addAndMakeVisible (canvas);
    for (int i = 0; i < numSlots; ++i) cards.add (new SlotCard (*this, i));
    for (int i : { pGrit, pDrive, pOut }) master.add (new Row (p, i, i == pOut ? ui::dim : hot));
    for (auto* c : cards) canvas.addAndMakeVisible (c); for (auto* r : master) canvas.addAndMakeVisible (r);
    for (auto* c : std::initializer_list<Component*> { &browser, &beat, &clip, &play, &all, &undo, &help, &key, &presets, &patterns, &split }) canvas.addAndMakeVisible (c);
    canvas.addChildComponent (guide);
    master[0]->setName ("grit"); master[0]->slider.setTooltip ("Smashes the middle of the kick for that torn schranz edge"); master[1]->slider.setTooltip ("Distorts the whole low end together");
    all.getProperties().set ("main", true); all.setTooltip ("New samples and settings for everything that isn't locked"); all.onClick = [this] { randomAll(); };
    undo.onClick = [this] { p.undo(); }; help.onClick = [this] { guide.setVisible (true); guide.toFront (false); };
    play.setTooltip ("Plays the pattern on a loop while Ableton is stopped"); play.onClick = [this] { p.audition = ! p.audition; };
    key.setTooltip ("Tunes the kick and rumble to your track's key");
    presets.setTextWhenNothingSelected ("Presets"); for (int i = 0; i < numElementsInArray (presetList); ++i) presets.addItem (presetList[i].name, i + 1);
    presets.onChange = [this] { const int i = presets.getSelectedId() - 1; if (i < 0) return; p.remember(); for (int n = 0; n < numParams; ++n) if (n != pOut && paramInfo[n].id[1] != 'T') p.set (n, presetList[i].v[n]); p.set (rTone, presetList[i].v[rTone]); };
    for (int i = 0; i < 4; ++i) patterns.addItem (patternNames[i], i + 1); patterns.setSelectedId (p.patternIndex + 1, dontSendNotification); patterns.onChange = [this] { p.patternIndex = patterns.getSelectedId() - 1; clip.repaint(); };
    split.setButtonText (""); split.setTooltip ("Sends the rumble to its own channel in Ableton");
    for (auto* c : std::initializer_list<Component*> { &play, &all, &undo, &help, &key, &presets, &patterns, &split, &browser.folder, &browser.manage, &browser.only }) c->setWantsKeyboardFocus (false);
    p.addChangeListener (this); library->addChangeListener (this);
    if (! library->guideSeen()) { guide.setVisible (true); library->setGuideSeen(); }
    setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) W / H); setResizeLimits (W * 3 / 4, H * 3 / 4, W * 2, H * 2); setSize (W, H);
    browser.filter(); undo.setEnabled (p.canUndo()); startTimerHz (30);
}
Editor::~Editor() { stopTimer(); p.audition = false; p.removeChangeListener (this); library->removeChangeListener (this); setLookAndFeel (nullptr); }
void Editor::paint (Graphics& g) { g.fillAll (ui::back); }
void Editor::Canvas::paint (Graphics& g)
{
    g.fillAll (ui::back); g.setColour (ui::ink); g.setFont (ui::font (20, true)); g.drawText ("Kick and Rumble", 18, 12, 200, 34, Justification::centredLeft);
    if (e.message.isNotEmpty()) { g.setColour (ui::warn); g.setFont (ui::font (13)); g.drawText (e.message, 268, 636, W - 290, 20, Justification::centredLeft); }
    g.setColour (ui::dim); g.setFont (ui::font (13)); g.drawFittedText ("Rumble on own\noutput", 866, 588, 100, 36, Justification::centredLeft, 2);
    auto m = Rectangle<float> (998, 584, 8, 46); g.setColour (ui::track); g.fillRoundedRectangle (m, 3);
    const float db = Decibels::gainToDecibels (e.level, -40.f), f = jlimit (0.f, 1.f, (db + 40) / 40); g.setColour (e.level > 1 ? ui::bad : e.level > .85f ? ui::warn : ui::good); g.fillRoundedRectangle (m.withTop (m.getBottom() - m.getHeight() * f), 3);
}
void Editor::resized()
{
    const float s = getWidth() / (float) W; canvas.setTransform (AffineTransform::scale (s)); canvas.setBounds (0, 0, W, H);
    int x = W - 18; auto right = [&] (Component& c, int w) { x -= w; c.setBounds (x, 13, w, 32); x -= 8; };
    right (help, 62); right (undo, 62); right (all, 128); x -= 8; right (presets, 130); right (key, 88); x -= 8; right (patterns, 100); right (play, 70);
    browser.setBounds (18, 58, 236, 582);
    beat.setBounds (268, 58, W - 286, 112); const int cw = (W - 286 - 24) / 3;
    for (int i = 0; i < numSlots; ++i) cards[i]->setBounds (268 + i * (cw + 12), 182, cw, 370);
    clip.setBounds (268, 590, 190, 36);
    for (int i = 0; i < 3; ++i) master[i]->setBounds (478 + i * 122, 588, 106, 40);
    split.setBounds (836, 592, 28, 28); guide.setBounds (0, 0, W, H); beat.update();
}
void Editor::choose (int s) { if (chosen == s) return; chosen = s; browser.filter(); for (auto* c : cards) c->repaint(); }
void Editor::load (int s, const String& path) { if (p.loadFile (s, File (path))) return; p.forget(); say ("Couldn't open " + File (path).getFileName() + ". It may be empty or not a sound file."); }
void Editor::say (const String& t) { message = t; messageFor = 150; canvas.repaint (0, 630, W, 30); }
void Editor::randomSample (int s, bool keep)
{
    auto now = p.sample (s);
    for (int tries = 0; tries < 8; ++tries)
    {
        auto path = library->pick (s, rnd, now != nullptr ? now->path : String());
        if (path.isEmpty()) break;
        auto test = File (path); if (! test.existsAsFile()) continue;
        if (keep && tries == 0) p.remember();
        if (p.loadFile (s, test)) return;
    }
    if (s == rumbleSlot) { if (keep) p.remember(); p.makeRumble (p.rumbleFromKick()); if (keep) say (p.sample (kickSlot) != nullptr ? "No rumble samples found, so this one is made from your kick." : "Load a kick first, and a rumble can be made from it."); }
    else if (keep) say (library->getFolders().isEmpty() ? "Add your sample folder on the left first." : String ("No ") + String (slotNames[s]).toLowerCase() + " samples found in your folders.");
}
void Editor::randomAll()
{
    p.remember();
    if (library->getFolders().isEmpty() && p.sample (kickSlot) == nullptr) { say ("Add your sample folder on the left first."); return; }
    for (int s = 0; s < numSlots; ++s)
    {
        if (locked[s]) continue;
        if (s == rumbleSlot && rnd.nextBool()) p.makeRumble (true); else if (! library->get()->empty() || s == rumbleSlot) randomSample (s, false);
        for (int i : { 0, 2 }) p.randomise (s * 3 + i, rnd);
        // a kick and rumble tuned to a key stay in key
        if (s == rumbleSlot || (s == kickSlot && p.settings().key > 0)) p.set (s * 3 + 1, 0); else p.randomise (s * 3 + 1, rnd);
        if (s == rumbleSlot) { p.randomise (rTone, rnd); p.randomise (rDuck, rnd); }
    }
    p.randomise (pGrit, rnd); p.randomise (pDrive, rnd);
}
void Editor::chooseFolder()
{
    chooser = std::make_unique<FileChooser> ("Choose your sample folder", File::getSpecialLocation (File::userMusicDirectory));
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories, [s = Component::SafePointer<Editor> (this)] (const FileChooser& c) { if (s && c.getResult() != File()) s->library->addFolder (c.getResult()); });
}
int Editor::slotAt (int x, int y) const { auto q = canvas.getLocalPoint (this, Point<int> (x, y)); for (int i = 0; i < numSlots; ++i) if (cards[i]->getBounds().contains (q)) return i; return -1; }
bool Editor::isInterestedInFileDrag (const StringArray& f) { for (auto& s : f) if (Library::isAudio (s) || File (s).isDirectory()) return true; return false; }
void Editor::fileDragMove (const StringArray&, int x, int y) { const int s = slotAt (x, y); for (int i = 0; i < numSlots; ++i) if (cards[i]->dragOver != (s == i)) { cards[i]->dragOver = s == i; cards[i]->repaint(); } }
void Editor::fileDragExit (const StringArray&) { for (auto* c : cards) { c->dragOver = false; c->repaint(); } }
void Editor::filesDropped (const StringArray& f, int x, int y)
{
    fileDragExit (f); int s = slotAt (x, y); bool done = false;
    for (auto& n : f)
    {
        File file (n); if (file.isDirectory()) { library->addFolder (file); say ("Added " + file.getFileName()); continue; }
        if (done || ! Library::isAudio (n)) continue;
        if (s < 0) s = chosen; choose (s); p.remember(); load (s, n); done = true;
    }
}
void Editor::changeListenerCallback (ChangeBroadcaster* b)
{
    if (b == &p) { for (auto* c : cards) c->refresh(); beat.update(); undo.setEnabled (p.canUndo()); }
    else browser.filter();
}
void Editor::timerCallback()
{
    auto s = p.settings(); std::vector<float> now { s.output, (float) s.key, (float) s.split, std::round (p.bpm) };
    for (int i = 0; i < numParams; ++i) now.push_back (p.value (i));
    if (now != seen) { const bool k = seen.size() > 1 && seen[1] != now[1]; seen = now; beat.update(); if (k) for (auto* c : cards) c->repaint(); }
    const int h = p.hits; if (h != lastHits) { lastHits = h; beat.flash = 1; beat.repaint(); } else if (beat.flash > 0) { beat.flash = jmax (0.f, beat.flash - .15f); beat.repaint(); }
    const float l = jmax (p.peak.exchange (0), level * .85f); if (std::abs (l - level) > .0005f) { level = l < .001f ? 0 : l; canvas.repaint (990, 576, 24, 60); }
    const bool on = p.audition; if (play.getToggleState() != on) { play.setToggleState (on, dontSendNotification); play.setButtonText (on ? "Stop" : "Play"); }
    if (messageFor > 0 && --messageFor == 0) { message.clear(); canvas.repaint (0, 630, W, 30); }
}
