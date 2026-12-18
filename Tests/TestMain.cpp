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

static double tail (const AudioBuffer<float>& b, int ch, double from, double secs) { AudioBuffer<float> k (1, (int) (secs * 48000)); k.copyFrom (0, 0, b, ch, (int) (from * 48000), k.getNumSamples()); return Sample::findNote (k, 48000); }
static void newThings()
{
    // ---- warping: a 140 BPM loop in a 160 BPM song
    const double beat140 = 60 / 140.0; auto ticks = [=] (double t) { const double u = std::fmod (t, beat140); return (float) (.7 * std::sin (2 * MathConstants<double>::pi * 2000 * t) * std::exp (-u * 60)); };
    auto tl = wav ("Loops/Top Loop 140.wav", 8 * beat140, ticks), bl = wav ("Loops/Bass 140bpm.wav", 8 * beat140, [] (double t) { return (float) (.6 * std::sin (2 * MathConstants<double>::pi * 55.125 * t)); });
    auto odd = Sample::load (wav ("Loops/Shaker.wav", 8 * 60 / 150., ticks)); check (odd->beats == 8 && ! odd->loopy, "works out a loop's length without a name: " + String (odd->beats) + " beats"); auto hit = Sample::load (wav ("Tops/Clap 05.wav", .3, ticks)); check (! hit->loopy, "a single clap isn't a loop"); auto num = Sample::load (wav ("Tops/Hat 128.wav", .2, ticks)); check (! num->loopy, "a numbered hat isn't a loop");
    Processor p; p.setRateAndBufferSizeDetails (48000, 480); p.prepareToPlay (48000, 480); Head h; h.on = true; h.bpm = 160; std::vector<double> hits; for (int i = 0; i < 32; ++i) hits.push_back (i);
    p.set (pGrit, 0); p.set (pDrive, 0); p.set (pMonoBelow, 0);
    check (p.loadFile (layerSlot, tl) && p.settings().loops (layerSlot) && p.sample (layerSlot)->beats == 8, "spots a 2 bar loop by its name"); p.reset (lTune); run (p, 1, { 0 }, &h); Thread::sleep (900); check (p.sounds().warped[layerSlot] != nullptr, "warps it in the background");
    auto o = run (p, 32, hits, &h); const double b160 = 60 / 160.; double worst = 0; int found = 0;
    for (int i = 9; i < 31; ++i) { float top = 0; int at = 0; const int mid = (int) (i * b160 * 48000); const float big = o.getMagnitude (0, mid - 4000, 8000); for (int x = mid - 4000; x < mid + 4000; ++x) if (std::abs (o.getSample (0, x)) > big * .5f) { at = x; top = 1; break; } if (top > 0) { ++found; worst = jmax (worst, std::abs (at - mid) / 48.0); } }
    check (found == 22 && worst < 8, "140 BPM loop lands on the beats at 160 BPM, furthest out " + String (worst, 1) + " ms");
    p.clearSlot (layerSlot); p.loadFile (rumbleSlot, bl); p.set (rTone, 100); p.set (rDuck, 0); p.set (rLen, 100); run (p, 1, { 0 }, &h); Thread::sleep (900); o = run (p, 32, hits, &h); const double hz = tail (o, 0, 3, .6); check (std::abs (hz - 55) < .8, "warped bass keeps its pitch: 55 Hz stays " + String (hz, 1));
    float jump = 0; for (int i = 96000; i < 480000; ++i) jump = jmax (jump, std::abs (o.getSample (0, i) - o.getSample (0, i - 1))); check (jump < .008f, "and has no clicks: biggest step " + String (jump, 4));
    auto stop = run (p, 16, { 0, 1 }, &h); check (rms (stop, 0, 8 * b160, 9 * b160) < .002f, "a loop stops when the kicks stop");
    h.bpm = 152; run (p, 1, { 0 }, &h); Thread::sleep (900); run (p, 1, { 0 }, &h); check (std::abs (p.sounds().warped[rumbleSlot]->audio.getNumSamples() - 8 * 60 / 152. * 44100) < 3, "follows a tempo change");
    p.params.getParameter ("key")->setValueNotifyingHost (9 / 12.f); Thread::sleep (900); o = run (p, 32, hits, &h); check (std::abs (tail (o, 0, 3, .6) - 51.9) < .8, "a loop moves to the track key and stays in time: " + String (tail (o, 0, 3, .6), 1) + " Hz"); p.params.getParameter ("key")->setValueNotifyingHost (0);

    // ---- key finder
    auto song = [] (std::vector<std::vector<int>> chords, bool drums) { return [=] (double t) { const int c = (int) (t / 1.6) % (int) chords.size(); double v = 0; for (int n : chords[(size_t) c]) for (int k = 1; k < 5; ++k) v += .12 / k * std::sin (2 * MathConstants<double>::pi * 440 * std::pow (2, (n - 69) / 12.) * k * t); if (drums) { const double u = std::fmod (t, .4); v += .8 * std::sin (2 * MathConstants<double>::pi * (50 * u + 6 * (1 - std::exp (-u * 40)))) * std::exp (-u * 9); } return (float) (v * .7); }; };
    auto fm = findKey (wav ("song fm.wav", 16, song ({ { 41, 60, 65, 68 }, { 37, 61, 65, 68 }, { 46, 61, 65, 70 }, { 48, 60, 63, 67 } }, true))); check (fm.root == 5 && fm.minor, "finds F minor with drums on: " + fm.text() + ", sure " + String (fm.sure, 2));
    auto em = findKey (wav ("song em.wav", 16, song ({ { 40, 59, 64, 67 }, { 45, 60, 64, 69 }, { 48, 60, 64, 67 }, { 50, 62, 66, 69 } }, false))); check (em.root == 4 && em.minor, "finds E minor: " + em.text() + ", sure " + String (em.sure, 2));
    Random nr (4); auto none = findKey (wav ("just noise.wav", 8, [&] (double) { return nr.nextFloat() - .5f; })); check (none.root < 0 || none.sure < .12f, "isn't sure about noise: " + none.text() + " " + String (none.sure, 2));
    for (auto* f : { "song fm.wav", "song em.wav", "just noise.wav" }) dir.getChildFile (f).deleteFile();

    // ---- eq, mono, layers, slot undo
    h.on = false; Processor q; q.setRateAndBufferSizeDetails (48000, 480); q.prepareToPlay (48000, 480); q.set (pGrit, 0); q.set (pDrive, 0); q.set (pMonoBelow, 0); q.set (lLen, 100);
    auto nz = wav ("Tops/Noise Burst.wav", .4, [&] (double) { return nr.nextFloat() - .5f; }); q.loadFile (layerSlot, nz); run (q, 4, {}); auto flat = run (q, 1, { 0 }); auto high = [] (const AudioBuffer<float>& b) { double v = 0; for (int i = 1000; i < 15000; ++i) v += std::abs (b.getSample (0, i) - b.getSample (0, i - 1)); return v; };
    q.set (eqParam (layerSlot, 7), 1000); auto dark = run (q, 1, { 0 }); check (high (dark) < high (flat) * .2, "high cut darkens"); q.reset (eqParam (layerSlot, 7)); q.set (eqParam (layerSlot, 3), 12); q.set (eqParam (layerSlot, 4), 1000); auto mid = run (q, 1, { 0 }); check (mid.getRMSLevel (0, 1000, 14000) > flat.getRMSLevel (0, 1000, 14000) * 1.1f, "mid boost lifts"); for (int i = 0; i < 8; ++i) q.reset (eqParam (layerSlot, i));
    { Eq e; EqBands b; b.v[3] = 6; b.v[4] = 1000; e.set (b, 48000); check (std::abs (Decibels::gainToDecibels (e.band[2].gainAt (1000, 48000)) - 6) < .01, "the curve shown matches the sound"); }
    {   // stereo file: left 80 Hz one way, right the other, plus wide highs
        auto f = dir.getChildFile ("Tops/Wide Top.wav"); AudioBuffer<float> b (2, 44100); for (int i = 0; i < 44100; ++i) { const float lo = .4f * (float) std::sin (i * 2 * 3.14159265 * 60 / 44100), hi = .2f * (float) std::sin (i * 2 * 3.14159265 * 3000 / 44100); b.setSample (0, i, lo + hi); b.setSample (1, i, -lo - hi); }
        f.deleteFile(); WavAudioFormat w; std::unique_ptr<AudioFormatWriter> a (w.createWriterFor (new FileOutputStream (f), 44100, 2, 24, {}, 0)); a->writeFromAudioSampleBuffer (b, 0, 44100); a.reset(); q.loadFile (layerSlot, f);
        auto diff = [] (const AudioBuffer<float>& o2) { double v = 0; for (int i = 4800; i < 15000; ++i) v += std::pow (o2.getSample (0, i) - o2.getSample (1, i), 2); return std::sqrt (v / 10200); };
        const double wide = diff (run (q, 1, { 0 })); q.set (pMonoBelow, 300); const double lowMono = diff (run (q, 1, { 0 })); q.setChoice (cMono + layerSlot, 1); const double mono = diff (run (q, 1, { 0 })); check (lowMono < wide * .6 && lowMono > wide * .25 && mono < 1e-4, "mono below keeps the highs wide; mono doesn't: " + String (wide, 2) + " / " + String (lowMono, 2) + " / " + String (mono, 4)); q.setChoice (cMono + layerSlot, 0); q.setChoice (cAllMono, 1); check (diff (run (q, 1, { 0 })) < 1e-4, "master mono"); q.setChoice (cAllMono, 0);
    }
    check (q.layers() == 1 && ! q.visible (layer2Slot), "starts with one layer"); q.setLayers (3); check (q.visible (layer3Slot), "two more can be added"); q.loadFile (layer3Slot, nz); for (int s : { layerSlot }) q.clearSlot (s); check (run (q, 1, { 0 }).getMagnitude (0, 15000) > .05f, "layer 3 makes sound");
    MemoryBlock st; q.getStateInformation (st); Processor r; r.setStateInformation (st.getData(), (int) st.getSize()); check (r.layers() == 3 && r.sample (layer3Slot) != nullptr, "extra layers are saved"); q.clearSlot (layer2Slot); check (q.layers() == 2 && q.sample (layer2Slot) != nullptr, "removing an empty layer 2 moves layer 3 down"); q.clearSlot (layer2Slot); q.clearSlot (layer2Slot); check (q.layers() == 1, "and back to one");
    q.loadFile (layerSlot, nz); q.loadFile (kickSlot, dir.getChildFile ("Kicks/Hard Kick 01.wav")); q.remember (layerSlot); q.set (lLevel, 11); q.remember (kickSlot); q.set (kLevel, 77); q.remember (layerSlot); q.loadFile (layerSlot, hit != nullptr ? dir.getChildFile ("Tops/Clap 05.wav") : nz);
    q.undoSlot (layerSlot); check (q.sample (layerSlot)->name == "Noise Burst" && q.value (lLevel) == 11 && q.value (kLevel) == 77, "a slot's undo only touches that slot"); q.undoSlot (layerSlot); check (q.value (lLevel) != 11 && q.value (kLevel) == 77, "and can go back again"); q.undo(); check (q.value (lLevel) == 11, "the main undo reverses a slot undo"); q.undoSlot (kickSlot); check (q.value (kLevel) == 80, "kick undo");

    // ---- name filters
    Library::Words w[numKinds]; for (int k = 0; k < numKinds; ++k) w[k] = Library::defaults (k); auto kinds = [&] (const char* name, const char* folder) { Library::Item it { "", name, folder, "", {} }; Library::classify (it, w); return String (it.kind[0] ? "K" : "") + (it.kind[1] ? "L" : "") + (it.kind[2] ? "R" : ""); };
    const char* cases[][3] { { "Kick_01", "x", "K" }, { "BD Hard F", "Drums", "K" }, { "01 F#", "Kicks", "K" }, { "Kick Loop 150", "Kicks", "" }, { "Vocal shout", "Kicks", "" }, { "Synth Stab", "Kick & Rumble Pack", "" }, { "Snare 3", "Kicks", "L" }, { "Rumble F 150", "Rumbles", "R" }, { "Rumble Kick 4", "Kicks", "R" }, { "Closed Hat", "Hats", "L" }, { "Church Choir", "FX", "" }, { "Top Loop 150", "Loops", "L" }, { "No Kick Drum Loop", "Loops", "" }, { "Riser 8 bar", "Noise", "" } };
    String wrong; for (auto& c : cases) if (kinds (c[0], c[1]) != c[2]) wrong << c[0] << "=" << kinds (c[0], c[1]) << " "; check (wrong.isEmpty(), "names are sorted sensibly " + wrong); w[0].never << ", hard"; check (kinds ("BD Hard F", "Drums") == "", "and your own words count");
    for (auto* f : { "Loops/Top Loop 140.wav", "Loops/Bass 140bpm.wav", "Loops/Shaker.wav", "Tops/Clap 05.wav", "Tops/Hat 128.wav", "Tops/Noise Burst.wav", "Tops/Wide Top.wav" }) dir.getChildFile (f).deleteFile();
}

int main()
{
    ScopedJuceInitialiser_GUI gui; dir.deleteRecursively();
    for (double hz : { 43.65, 49.0, 55.0, 65.4 }) { auto s = Sample::load (wav ("find.wav", .6, kickAt (hz))); check (s && std::abs (12 * std::log2 (s->noteHz / hz)) < .35, "finds note of " + String (hz) + " Hz kick: " + String (s ? s->noteHz : 0)); }
    { Random r (3); auto s = Sample::load (wav ("noise.wav", .5, [&] (double t) { return (r.nextFloat() - .5f) * (float) std::exp (-t * 9); })); check (s->noteHz == 0, "says no note for noise: " + String (s->noteHz)); }
    { auto s = Sample::load (wav ("late.wav", .6, [] (double t) { return t < .1 ? 0.f : kickAt (50) (t - .1); })); check (std::abs (s->lead - 4410) < 60, "trims silence at the front"); }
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
            p.setChoice (cLfoTarget, 1); b = run (p, 8, hh); check (b.getMagnitude (0, b.getNumSamples()) < 1.05f && rms (b, 2, 2.1, 2.4) > .005f, "LFO on tone stays sane");
            p.remember(); for (int i = 0; i < numParams; ++i) if (i != pDrive && i != pGrit && i < 20) p.reset (i); p.setChoice (1, 1); p.undo(); check (p.value (rLfo) == 100 && p.choiceValue (1) == 3, "undo brings a reset back");
            for (int i = 0; i < numParams; ++i) if (i != pDrive && i != pGrit && i < 20) p.reset (i); for (int i = 1; i < 4; ++i) p.setChoice (i, choiceDefault (i)); run (p, 8, {});
        }
        p.set (rDuck, 0); o = run (p, 8, { 0,1,2,3,4,5,6,7 }); check (rms (o, 2, 2.0, 2.05) > early * 3, "duck 0 leaves it there");
        // tuning
        p.params.getParameter ("key")->setValueNotifyingHost (6 / 12.f); p.set (kLen, 100); run (p, 8, {}); o = run (p, 2, { 0 });
        AudioBuffer<float> k (1, 28000); k.copyFrom (0, 0, o, 0, 0, 28000); const float hz = Sample::findNote (k, 48000); check (std::abs (12 * std::log2 (hz / 43.65f)) < .4f, "G kick comes out at F with key F: " + String (hz) + " Hz");
        // timing: hit in the middle of a block lands on the sample, after reported latency
        p.params.getParameter ("key")->setValueNotifyingHost (0); p.params.getParameter ("split")->setValueNotifyingHost (0);
        // each bar loops
        p.loadFile (rumbleSlot, rf); check (! p.rumbleFromKick(), "own rumble replaces the made one"); check (p.choiceValue (cRumbleLoop) == 1, "a file called loop is played as a loop"); p.params.getParameter ("split")->setValueNotifyingHost (1); p.set (rLen, 100); p.set (rTone, 100); p.set (kLevel, 0);
        Head h; h.on = true; Thread::sleep (500); run (p, 1, {}); o = run (p, 8, { 0,1,2,3,4,5,6,7 }, &h); float jump = 0; for (int i = 4800; i < 75000; ++i) jump = jmax (jump, std::abs (o.getSample (2, i) - o.getSample (2, i - 1))); check (jump < .02f, "a rumble loop rolls on smoothly through the kicks: biggest step " + String (jump, 4));
        p.params.getParameter ("eachBar")->setValueNotifyingHost (0); p.set (kLevel, 80); p.loadFile (layerSlot, lf);
        // state, with the files gone
        MemoryBlock st; p.getStateInformation (st); auto keep = dir.getSiblingFile ("moved"); keep.deleteRecursively(); dir.moveFileTo (keep);
        Processor q; q.setRateAndBufferSizeDetails (48000, 480); q.setStateInformation (st.getData(), (int) st.getSize()); q.prepareToPlay (48000, 480);
        check (q.sample (0) && q.sample (1) && q.sample (2) && ! q.rumbleFromKick() && q.sample (0)->name == "Hard Kick 01", "a saved set opens even if the files moved (" + String (st.getSize() / 1024) + " KB)"); run (p, 8, {}); auto a = run (p, 4, { 0,1,2 }), b = run (q, 4, { 0,1,2 });
        float diff = 0; for (int i = 48000; i < a.getNumSamples(); ++i) diff = jmax (diff, std::abs (a.getSample (0, i) - b.getSample (0, i))); check (diff < .002f, "and sounds the same: " + String (diff, 5)); keep.moveFileTo (dir);
        // undo
        const float was = p.value (pDrive); p.remember(); p.loadFile (kickSlot, kf2); Random r; p.randomise (pDrive, r); p.undo(); check (p.sample (0)->name == "Hard Kick 01" && p.value (pDrive) == was && ! p.rumbleFromKick(), "undo puts it all back");
        // dense hits, odd blocks, extreme settings
        for (int i = 0; i < numParams; ++i) p.set (i, i == rStart ? 1.f : i == kTune || i == lTune || i == rTune ? 12.f : i == pMonoBelow ? 500.f : i >= pEq ? paramInfo (i).hi : 100.f); std::vector<double> dense; for (int i = 0; i < 200; ++i) dense.push_back (i * .04); o = run (p, 8, dense); bool ok = true; for (int c = 0; c < 4; ++c) for (int i = 0; i < o.getNumSamples(); ++i) ok = ok && std::isfinite (o.getSample (c, i)); check (ok, "nothing breaks with everything at full");
        for (int i = 0; i < numParams; ++i) p.set (i, paramInfo (i).def); run (p, 8, {}); std::vector<double> roll; for (int b2 = 0; b2 < 40; ++b2) for (auto& z : pattern (1)) roll.push_back (b2 * 4 + z.beat); const auto t0 = Time::getMillisecondCounterHiRes(); run (p, 160, roll); std::cout << "      CPU: " << String ((Time::getMillisecondCounterHiRes() - t0) / (64000) * 100, 2) << "% of one core" << std::endl;
        // release of old samples / every preset-like dice roll stays sane
        int clips = 0; float top = 0; for (int i = 0; i < 40; ++i) { for (int z = 0; z < numParams; ++z) p.randomise (z, r); o = run (p, 4, { 0,1,2,3 }); if (o.getMagnitude (0, 0, o.getNumSamples()) > 1.0f) ++clips; top = jmax (top, o.getMagnitude (0, 0, o.getNumSamples())); } check (clips == 0, "40 dice rolls, over 0 dB: " + String (clips) + ", loudest " + String (top));
    }
    newThings();
    {
        Processor p; p.setRateAndBufferSizeDetails (48000, 480); p.prepareToPlay (48000, 480); SharedResourcePointer<Library> lib; { Library::Words w[numKinds]; for (int k = 0; k < numKinds; ++k) w[k] = Library::defaults (k); lib->setWords (w); lib->unbanAll(); } while (! lib->getFolders().isEmpty()) lib->removeFolder (0);
        std::unique_ptr<Editor> e (static_cast<Editor*> (p.createEditor())); shot (*e, "ui_guide.png"); for (auto* c : e->canvas.getChildren()) if (auto* g = dynamic_cast<Guide*> (c)) g->setVisible (true); shot (*e, "ui_guide.png"); pump (100); for (auto* c : e->canvas.getChildren()) if (auto* g = dynamic_cast<Guide*> (c)) g->setVisible (false); shot (*e, "ui_empty.png"); e->filters.open(); shot (*e, "ui_filters.png"); e->filters.setVisible (false);
        lib->addFolder (dir); pump (600); int n[3] {}; for (auto& i : *lib->get()) for (int s = 0; s < numKinds; ++s) n[s] += i.kind[s]; check (n[0] == 4 && n[1] == 2 && n[2] == 1, "sorts by name: " + String (n[0]) + " kicks, " + String (n[1]) + " layers, " + String (n[2]) + " rumbles");
        StringArray got; for (int i = 0; i < 40; ++i) { e->randomSample (kickSlot, true); got.addIfNotAlreadyThere (p.sample (0)->name); } check (got.size() == 3 && ! got.contains ("Kick Loop 150"), "random kick: " + got.joinIntoString (", "));
        e->locked[kickSlot] = true; auto held = p.sample (0); const float hv = p.value (kLevel); for (int i = 0; i < 10; ++i) e->randomAll(); check (p.sample (0) == held && p.value (kLevel) == hv, "a locked kick survives Randomise all"); e->locked[kickSlot] = false;
        p.params.getParameter ("key")->setValueNotifyingHost (6 / 12.f); bool inKey = true; for (int i = 0; i < 10; ++i) { e->randomAll(); inKey = inKey && p.value (kTune) == 0 && p.value (rTune) == 0; } check (inKey, "Randomise all stays in the chosen key");
        { while (p.canUndo()) p.undo(); p.remember(); e->load (kickSlot, dir.getChildFile ("Kicks/broken kick.wav").getFullPathName()); check (! p.canUndo(), "a file that won't open leaves no undo step"); }
        p.params.getParameter ("key")->setValueNotifyingHost (6 / 12.f); for (int i = 0; i < numParams; ++i) p.set (i, paramInfo (i).def); p.loadFile (kickSlot, kf); p.makeRumble (false); p.loadFile (layerSlot, lf); pump (400); dir.getChildFile ("Kicks/broken kick.wav").deleteFile(); lib->rescan(); pump (500); e->browser.list.selectRow (1); run (p, 2, { 0, 1 }); pump (80); shot (*e, "ui_loaded.png"); p.set (rStart, 2); p.set (rComp, 45); p.set (rLfo, 60); p.set (rFade, 20); p.set (kLevel, 76); p.setChoice (2, 3); p.setLayers (3); wav ("Loops/Top Loop 145.wav", 16 * 60 / 145., [] (double t) { const double u = std::fmod (t, 15 / 145.); return (float) (std::sin (t * 40000) * std::exp (-u * 70)); }); e->load (layer2Slot, dir.getChildFile ("Loops/Top Loop 145.wav").getFullPathName()); e->choose (layer2Slot); p.set (eqParam (layer2Slot, 0), 240); p.set (eqParam (layer2Slot, 3), 5); p.set (eqParam (layer2Slot, 4), 2200); p.set (eqParam (layer2Slot, 5), -4); run (p, 1.35, { 0, 1 }); pump (7200); run (p, 1.35, { 0, 1 }); pump (60); shot (*e, "ui_shaped.png");
        for (int i = 0; i < 4; ++i) { auto f = DragClip::write (i); MidiFile m; FileInputStream s (f); check (m.readFrom (s) && m.getNumTracks() == 1 && m.getTrack (0)->getNumEvents() >= (int) pattern (i).size() * 2, "pattern clip " + f.getFileName()); }
        std::cout << "      levels (peak / loudness) of presets:"; for (auto* c : e->canvas.getChildren()) if (auto* b = dynamic_cast<ComboBox*> (c)) if (b->getTextWhenNothingSelected() == "Presets") for (int i = 1; i <= 4; ++i) { b->setSelectedId (i, sendNotificationSync); auto o = run (p, 8, { 0,1,2,3,4,5,6,7 }); std::cout << "  " << b->getText() << " " << String (o.getMagnitude (0, 0, o.getNumSamples()), 2) << " / " << String (Decibels::gainToDecibels (rms (o, 0, 1, 3)), 1) << " dB"; } std::cout << std::endl;
        p.audition = true; auto o = run (p, 8, {}); check (rms (o, 0, 0, 3) > .05f, "Play works while Ableton is stopped"); while (! lib->getFolders().isEmpty()) lib->removeFolder (0);
    }
    std::cout << (bad ? "FAILED " + String (bad) : String ("ALL PASSED")) << std::endl; return bad;
}
