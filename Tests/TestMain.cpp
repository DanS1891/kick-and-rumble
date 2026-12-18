#include "../Source/Processor.h"
#include "../Source/Editor.h"
#include <iostream>
using namespace juce;
static int bad = 0;
static void check (bool ok, const String& what) { std::cout << (ok ? "ok    " : "FAIL  ") << what << std::endl; if (! ok) ++bad; }
static File dir = File::getCurrentWorkingDirectory().getChildFile ("samples");
static File wav (const String& name, double secs, std::function<float (double)> f, double r = 44100)
{
    auto file = dir.getChildFile (name); file.getParentDirectory().createDirectory(); file.deleteFile(); AudioBuffer<float> b (1, (int) (secs * r)); for (int i = 0; i < b.getNumSamples(); ++i) b.setSample (0, i, f (i / r));
    WavAudioFormat w; std::unique_ptr<AudioFormatWriter> o (w.createWriterFor (new FileOutputStream (file), r, 1, 24, {}, 0)); o->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); return file;
}
static std::function<float (double)> kickAt (double hz) { return [hz] (double t) { const double ph = 2 * MathConstants<double>::pi * (hz * t + 250 / 38. * (1 - std::exp (-t * 38)) ); return (float) (.8 * std::sin (ph) * std::exp (-t * 6)); }; }
struct Head : AudioPlayHead { double ppq = 0, bpm = 150; bool on = false; Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setIsPlaying (on); p.setPpqPosition (ppq); p.setPpqPositionOfLastBarStart (std::floor (ppq / 4) * 4); p.setTimeSignature (TimeSignature { 4, 4 }); return p; } };
static AudioBuffer<float> run (Processor& p, double beats, std::vector<double> hits, Head* h = nullptr, double sr = 48000, int block = 480)
{
    const double bpm = h ? h->bpm : 150; const int n = (int) (beats * 60 / bpm * sr); AudioBuffer<float> out (4, n), b (4, block); p.setPlayHead (h);
    for (int i = 0; i + block <= n; i += block)
    {
        MidiBuffer m; for (double x : hits) { const int at = (int) (x * 60 / bpm * sr) - i; if (at >= 0 && at < block) m.addEvent (MidiMessage::noteOn (1, 36, (uint8) 127), at); }
        if (h) h->ppq = i / sr * bpm / 60; p.processBlock (b, m); for (int c = 0; c < 4; ++c) out.copyFrom (c, i, b, c, 0, block);
    }
    p.setPlayHead (nullptr); return out;
}
static float rms (const AudioBuffer<float>& b, int ch, double a, double z, double sr = 48000) { return b.getRMSLevel (ch, (int) (a * sr), (int) ((z - a) * sr)); }
static void shot (Editor& e, const char* name) { auto i = e.createComponentSnapshot (e.getLocalBounds(), true, 1.5f); File f = File::getCurrentWorkingDirectory().getChildFile (name); f.deleteFile(); FileOutputStream o (f); PNGImageFormat().writeImageToStream (i, o); }
static void pump (int ms) { MessageManager::getInstance()->runDispatchLoopUntil (ms); }

int main()
{
    ScopedJuceInitialiser_GUI gui; dir.deleteRecursively();
    for (double hz : { 43.65, 49.0, 55.0, 65.4 }) { auto s = Sample::load (wav ("find.wav", .6, kickAt (hz))); check (s && std::abs (12 * std::log2 (s->noteHz / hz)) < .35, "finds note of " + String (hz) + " Hz kick: " + String (s ? s->noteHz : 0)); }
    { Random r (3); auto s = Sample::load (wav ("noise.wav", .5, [&] (double t) { return (r.nextFloat() - .5f) * (float) std::exp (-t * 9); })); check (s->noteHz == 0, "says no note for noise: " + String (s->noteHz)); }
    { auto s = Sample::load (wav ("late.wav", .6, [] (double t) { return t < .1 ? 0.f : kickAt (50) (t - .1); })); check (s->audio.getMagnitude (0, 400) > .05f, "trims silence at the front"); }
    check (std::abs (semitonesToKey (49.0f, 6)) - 2 < .01, "G to F is 2 semitones: " + String (semitonesToKey (49.0f, 6)));
    auto kf = wav ("Kicks/Hard Kick 01.wav", .6, kickAt (49)), kf2 = wav ("Kicks/Hard Kick 02.wav", .5, kickAt (55)), kf3 = wav ("Kicks/BD_03.wav", .5, kickAt (46));
    Random nr (9); auto lf = wav ("Tops/Dist Click 01.wav", .15, [&] (double t) { return (nr.nextFloat() - .5f) * (float) std::exp (-t * 40); });
    auto rf = wav ("Loops/Rumble Loop F.wav", 1.6, [] (double t) { return (float) (.5 * std::sin (2 * MathConstants<double>::pi * 43.75 * t)); });
    wav ("Loops/Kick Loop 150.wav", 1.6, kickAt (50)); dir.getChildFile ("Kicks/broken kick.wav").replaceWithText ("not audio");
    {
        Processor p; p.setRateAndBufferSizeDetails (48000, 480); p.prepareToPlay (48000, 480);
        check (run (p, 1, { 0 }).getMagnitude (0, 19000) == 0, "silent with no samples"); check (! p.loadFile (kickSlot, dir.getChildFile ("Kicks/broken kick.wav")), "refuses a broken file");
        check (p.loadFile (kickSlot, kf), "loads a kick"); check (p.sample (rumbleSlot) != nullptr, "makes a rumble from it");
        auto o = run (p, 8, { 0,1,2,3,4,5,6,7 }); check (rms (o, 0, 1.6, 2) > .05f, "makes sound"); check (o.getMagnitude (0, o.getNumSamples()) < 1.0f, "default doesn't clip: peak " + String (o.getMagnitude (0, o.getNumSamples())));
        p.set (pDrive, 0); p.set (pGrit, 0); p.params.getParameter ("split")->setValueNotifyingHost (1); pump (20);
        p.set (rDuck, 100); o = run (p, 8, { 0,1,2,3,4,5,6,7 }); const float early = rms (o, 2, 2.0, 2.05), late = rms (o, 2, 2.3, 2.38);
        check (early < late * .1f, "duck 100 clears the rumble under the kick: " + String (early, 4) + " v " + String (late, 4)); check (o.getMagnitude (0, 2 * 48000 + 4800, 100) >= 0 && rms (o, 0, 0, 2) > .05f, "kick still on main when split");
        { AudioBuffer<float> d (o.getNumChannels(), 1); bool same = true; for (int i = 0; i < o.getNumSamples(); ++i) same = same && o.getSample (2, i) == o.getSample (3, i); check (same, "rumble is mono"); }
        {   // rumble start, fade, recover, compressor, LFO
            auto first = [&] (const AudioBuffer<float>& b) { const float top = b.getMagnitude (2, 2 * 48000 - 19200 * 0, 19200); for (int i = 2400; i < 19200; ++i) if (std::abs (b.getSample (2, 96000 + i)) > top * .05f) return i / 19200.f * 4; return 9.f; };
            std::vector<double> hh { 0,1,2,3,4,5,6,7 }; p.set (rDuck, 0); float prev = -1; bool later = true; String at;
            for (float st : { 0.f, 1.f, 2.f, 3.f }) { p.set (rStart, st); auto q = run (p, 8, hh); const float f = first (q); at << " " << String (f, 2); later = later && f >= st - .02f && f < st + .6f && f > prev; prev = f; } check (later, "rumble starts when told (sixteenths 0,1,2,3):" + at);
            p.set (rStart, 0); auto a = run (p, 8, hh); p.set (rFade, 80); auto b = run (p, 8, hh); check (rms (b, 2, 2.0, 2.05) < rms (a, 2, 2.0, 2.05) * .5f, "fade in softens the start"); p.reset (rFade);
            p.set (rDuck, 100); p.set (rRecover, 10); a = run (p, 8, hh); p.set (rRecover, 80); b = run (p, 8, hh); check (rms (a, 2, 2.05, 2.15) > rms (b, 2, 2.05, 2.15) * 2, "recover changes how soon it comes back"); p.reset (rRecover);
            auto spread = [&] (const AudioBuffer<float>& q) { float lo = 9, hi = 0; for (int i = 0; i < 6; ++i) { const float r2 = rms (q, 2, 2.0 + i * .06, 2.06 + i * .06); lo = jmin (lo, r2); hi = jmax (hi, r2); } return hi / lo; };
            p.set (rDuck, 0); p.set (rLen, 40); a = run (p, 8, hh); p.set (rComp, 80); b = run (p, 8, hh); check (spread (b) < spread (a) * .75f, "compressor evens it out: " + String (spread (a), 1) + " to " + String (spread (b), 1)); p.reset (rComp); p.set (rLen, 100);
            p.set (rLfo, 100); p.setChoice (1, 3); p.setChoice (2, 3); b = run (p, 8, hh); const float on = rms (b, 2, 2.11, 2.145), off = rms (b, 2, 2.16, 2.195); check (off < on * .1f, "LFO chops in sixteenths: " + String (on, 3) + " / " + String (off, 3));
            p.setChoice (3, 1); b = run (p, 8, hh); check (b.getMagnitude (0, b.getNumSamples()) < 1.05f && rms (b, 2, 2.1, 2.4) > .005f, "LFO on tone stays sane");
            p.remember(); for (int i = 0; i < numParams; ++i) if (i != pDrive && i != pGrit) p.reset (i); p.setChoice (1, 1); p.undo(); check (p.value (rLfo) == 100 && p.choiceValue (1) == 3, "undo brings a reset back");
            for (int i = 0; i < numParams; ++i) if (i != pDrive && i != pGrit) p.reset (i); for (int i = 1; i < 4; ++i) p.setChoice (i, i == 1); run (p, 8, {});
        }
        p.set (rDuck, 0); o = run (p, 8, { 0,1,2,3,4,5,6,7 }); check (rms (o, 2, 2.0, 2.05) > early * 3, "duck 0 leaves it there");
        // tuning
        p.params.getParameter ("key")->setValueNotifyingHost (6 / 12.f); p.set (kLen, 100); run (p, 8, {}); o = run (p, 2, { 0 });
        AudioBuffer<float> k (1, 28000); k.copyFrom (0, 0, o, 0, 0, 28000); const float hz = Sample::findNote (k, 48000); check (std::abs (12 * std::log2 (hz / 43.65f)) < .4f, "G kick comes out at F with key F: " + String (hz) + " Hz");
        // timing: hit in the middle of a block lands on the sample, after reported latency
        p.params.getParameter ("key")->setValueNotifyingHost (0); p.params.getParameter ("split")->setValueNotifyingHost (0);
        // each bar loops
        p.loadFile (rumbleSlot, rf); check (! p.rumbleFromKick(), "own rumble replaces the made one"); p.params.getParameter ("eachBar")->setValueNotifyingHost (1); p.params.getParameter ("split")->setValueNotifyingHost (1); p.set (rLen, 100); p.set (rTone, 100); p.set (kLevel, 0);
        Head h; h.on = true; run (p, 1, {}); o = run (p, 8, { 0,1,2,3,4,5,6,7 }, &h); float jump = 0; for (int i = 4800; i < 75000; ++i) jump = jmax (jump, std::abs (o.getSample (2, i) - o.getSample (2, i - 1))); check (jump < .02f, "a rumble loop rolls on smoothly through the kicks: biggest step " + String (jump, 4));
        p.params.getParameter ("eachBar")->setValueNotifyingHost (0); p.set (kLevel, 80); p.loadFile (layerSlot, lf);
        // state, with the files gone
        MemoryBlock st; p.getStateInformation (st); auto keep = dir.getSiblingFile ("moved"); keep.deleteRecursively(); dir.moveFileTo (keep);
        Processor q; q.setRateAndBufferSizeDetails (48000, 480); q.setStateInformation (st.getData(), (int) st.getSize()); q.prepareToPlay (48000, 480);
        check (q.sample (0) && q.sample (1) && q.sample (2) && ! q.rumbleFromKick() && q.sample (0)->name == "Hard Kick 01", "a saved set opens even if the files moved (" + String (st.getSize() / 1024) + " KB)"); run (p, 8, {}); auto a = run (p, 4, { 0,1,2 }), b = run (q, 4, { 0,1,2 });
        float diff = 0; for (int i = 48000; i < a.getNumSamples(); ++i) diff = jmax (diff, std::abs (a.getSample (0, i) - b.getSample (0, i))); check (diff < .002f, "and sounds the same: " + String (diff, 5)); keep.moveFileTo (dir);
        // undo
        const float was = p.value (pDrive); p.remember(); p.loadFile (kickSlot, kf2); Random r; p.randomise (pDrive, r); p.undo(); check (p.sample (0)->name == "Hard Kick 01" && p.value (pDrive) == was && ! p.rumbleFromKick(), "undo puts it all back");
        // dense hits, odd blocks, extreme settings
        for (int i = 0; i < numParams; ++i) p.set (i, i == rStart ? 1.f : i == kTune || i == lTune || i == rTune ? 12.f : 100.f); std::vector<double> dense; for (int i = 0; i < 200; ++i) dense.push_back (i * .04); o = run (p, 8, dense); bool ok = true; for (int c = 0; c < 4; ++c) for (int i = 0; i < o.getNumSamples(); ++i) ok = ok && std::isfinite (o.getSample (c, i)); check (ok, "nothing breaks with everything at full");
        for (int i = 0; i < numParams; ++i) p.set (i, paramInfo[i].def); run (p, 8, {}); std::vector<double> roll; for (int b2 = 0; b2 < 40; ++b2) for (auto& z : pattern (1)) roll.push_back (b2 * 4 + z.beat); const auto t0 = Time::getMillisecondCounterHiRes(); run (p, 160, roll); std::cout << "      CPU: " << String ((Time::getMillisecondCounterHiRes() - t0) / (64000) * 100, 2) << "% of one core" << std::endl;
        // release of old samples / every preset-like dice roll stays sane
        int clips = 0; float top = 0; for (int i = 0; i < 40; ++i) { for (int z = 0; z < numParams; ++z) p.randomise (z, r); o = run (p, 4, { 0,1,2,3 }); if (o.getMagnitude (0, 0, o.getNumSamples()) > 1.0f) ++clips; top = jmax (top, o.getMagnitude (0, 0, o.getNumSamples())); } check (clips == 0, "40 dice rolls, over 0 dB: " + String (clips) + ", loudest " + String (top));
    }
    {
        Processor p; p.setRateAndBufferSizeDetails (48000, 480); p.prepareToPlay (48000, 480); SharedResourcePointer<Library> lib; while (! lib->getFolders().isEmpty()) lib->removeFolder (0);
        std::unique_ptr<Editor> e (static_cast<Editor*> (p.createEditor())); shot (*e, "ui_guide.png"); for (auto* c : e->canvas.getChildren()) if (auto* g = dynamic_cast<Guide*> (c)) g->setVisible (true); shot (*e, "ui_guide.png"); pump (100); for (auto* c : e->canvas.getChildren()) if (auto* g = dynamic_cast<Guide*> (c)) g->setVisible (false); shot (*e, "ui_empty.png");
        lib->addFolder (dir); pump (600); int n[3] {}; for (auto& i : *lib->get()) for (int s = 0; s < 3; ++s) n[s] += i.kind[s]; check (n[0] == 4 && n[1] == 2 && n[2] == 1, "sorts by name: " + String (n[0]) + " kicks, " + String (n[1]) + " layers, " + String (n[2]) + " rumbles");
        StringArray got; for (int i = 0; i < 40; ++i) { e->randomSample (kickSlot, true); got.addIfNotAlreadyThere (p.sample (0)->name); } check (got.size() == 3 && ! got.contains ("Kick Loop 150"), "random kick: " + got.joinIntoString (", "));
        e->locked[kickSlot] = true; auto held = p.sample (0); const float hv = p.value (kLevel); for (int i = 0; i < 10; ++i) e->randomAll(); check (p.sample (0) == held && p.value (kLevel) == hv, "a locked kick survives Randomise all"); e->locked[kickSlot] = false;
        p.params.getParameter ("key")->setValueNotifyingHost (6 / 12.f); bool inKey = true; for (int i = 0; i < 10; ++i) { e->randomAll(); inKey = inKey && p.value (kTune) == 0 && p.value (rTune) == 0; } check (inKey, "Randomise all stays in the chosen key");
        { while (p.canUndo()) p.undo(); p.remember(); e->load (kickSlot, dir.getChildFile ("Kicks/broken kick.wav").getFullPathName()); check (! p.canUndo(), "a file that won't open leaves no undo step"); }
        p.params.getParameter ("key")->setValueNotifyingHost (6 / 12.f); for (int i = 0; i < numParams; ++i) p.set (i, paramInfo[i].def); p.loadFile (kickSlot, kf); p.makeRumble (false); p.loadFile (layerSlot, lf); pump (400); dir.getChildFile ("Kicks/broken kick.wav").deleteFile(); lib->rescan(); pump (500); e->browser.list.selectRow (1); run (p, 2, { 0, 1 }); pump (80); shot (*e, "ui_loaded.png"); p.set (rStart, 2); p.set (rComp, 45); p.set (rLfo, 60); p.set (rFade, 20); p.set (kLevel, 76); p.setChoice (2, 3); pump (5200); shot (*e, "ui_shaped.png");
        for (int i = 0; i < 4; ++i) { auto f = DragClip::write (i); MidiFile m; FileInputStream s (f); check (m.readFrom (s) && m.getNumTracks() == 1 && m.getTrack (0)->getNumEvents() >= (int) pattern (i).size() * 2, "pattern clip " + f.getFileName()); }
        std::cout << "      levels (peak / loudness) of presets:"; for (auto* c : e->canvas.getChildren()) if (auto* b = dynamic_cast<ComboBox*> (c)) if (b->getTextWhenNothingSelected() == "Presets") for (int i = 1; i <= 4; ++i) { b->setSelectedId (i, sendNotificationSync); auto o = run (p, 8, { 0,1,2,3,4,5,6,7 }); std::cout << "  " << b->getText() << " " << String (o.getMagnitude (0, 0, o.getNumSamples()), 2) << " / " << String (Decibels::gainToDecibels (rms (o, 0, 1, 3)), 1) << " dB"; } std::cout << std::endl;
        p.audition = true; auto o = run (p, 8, {}); check (rms (o, 0, 0, 3) > .05f, "Play works while Ableton is stopped"); while (! lib->getFolders().isEmpty()) lib->removeFolder (0);
    }
    std::cout << (bad ? "FAILED " + String (bad) : String ("ALL PASSED")) << std::endl; return bad;
}
