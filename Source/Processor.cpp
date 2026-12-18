#include "Processor.h"
#include "Editor.h"
using namespace juce;

const char* const slotNames[numSlots] { "Kick", "Layer 1", "Rumble", "Layer 2", "Layer 3" };
static const char* const slotIds[numSlots] { "k", "l", "r", "l2", "l3" };

// Defaults and dice ranges are set for modern schranz: hard, tight kicks and a dark, heavily ducked rumble.
static std::vector<ParamInfo> makeInfo()
{
    std::vector<ParamInfo> v {
        { "kLevel", "Kick level", 80, 74, 88 },   { "kTune", "Kick tune", 0, -2, 2 },      { "kLen", "Kick length", 72, 50, 85 },
        { "lLevel", "Layer level", 55, 35, 72 },  { "lTune", "Layer tune", 0, -7, 7 },     { "lLen", "Layer length", 60, 15, 80 },
        { "rLevel", "Rumble level", 62, 50, 76 }, { "rTune", "Rumble tune", 0, 0, 0 },     { "rLen", "Rumble length", 75, 55, 100 },
        { "rTone", "Rumble tone", 28, 12, 48 },   { "rDuck", "Rumble duck", 90, 78, 100 },
        { "grit", "Grit", 35, 15, 80 }, { "drive", "Drive", 35, 20, 70 }, { "out", "Output", 80, 80, 80 },
        { "rStart", "Rumble start", 0, 0, 2 }, { "rFade", "Rumble fade in", 0, 0, 45 }, { "rRecover", "Rumble recover", 50, 30, 70 },
        { "rComp", "Rumble compressor", 0, 15, 65 }, { "rSpeed", "Rumble compressor speed", 50, 25, 80 }, { "rLfo", "Rumble LFO", 0, 20, 80 },
        { "l2Level", "Layer 2 level", 50, 30, 65 }, { "l2Tune", "Layer 2 tune", 0, -7, 7 }, { "l2Len", "Layer 2 length", 60, 15, 80 },
        { "l3Level", "Layer 3 level", 50, 30, 65 }, { "l3Tune", "Layer 3 tune", 0, -7, 7 }, { "l3Len", "Layer 3 length", 60, 15, 80 },
        { "monoBelow", "Mono below", 120, 80, 200 } };
    const char* e[8][2] { { "LowCut", "low cut" }, { "LowGain", "low" }, { "LowHz", "low Hz" }, { "MidGain", "mid" }, { "MidHz", "mid Hz" }, { "HighGain", "high" }, { "HighHz", "high Hz" }, { "HighCut", "high cut" } };
    const float def[8] { 20, 0, 100, 0, 800, 0, 6000, 20000 };
    // gentle enough that a random EQ is still usable. The low cut is left alone on kick and rumble
    const float range[3][8][2] { { { 20,20 }, { -1.5f,3 }, { 60,140 }, { -6,4 }, { 250,3000 }, { -3,5 }, { 3000,9000 }, { 9000,20000 } },
                                 { { 60,300 }, { -6,1 }, { 100,300 }, { -5,6 }, { 400,5000 }, { -4,5 }, { 3000,10000 }, { 8000,20000 } },
                                 { { 20,20 }, { -2,3 }, { 50,90 }, { -6,3 }, { 200,900 }, { -4,0 }, { 2000,5000 }, { 20000,20000 } } };
    for (int s = 0; s < numSlots; ++s) for (int i = 0; i < 8; ++i)
    { auto& r = range[s == kickSlot ? 0 : s == rumbleSlot ? 2 : 1][i]; v.push_back ({ String (slotIds[s]) + "Eq" + e[i][0], String (slotNames[s]) + " EQ " + e[i][1], def[i], r[0], r[1] }); }
    return v;
}
const ParamInfo& paramInfo (int i) { static const auto v = makeInfo(); return v[(size_t) i]; }
int levelParam (int s) { static const int l[] { kLevel, lLevel, rLevel, l2Level, l3Level }; return l[s]; }
int slotOfParam (int p)
{
    if (p >= pEq) return (p - pEq) / 8;
    if (p >= rStart && p <= rLfo) return rumbleSlot;
    if (p == rTone || p == rDuck) return rumbleSlot;
    for (int s = 0; s < numSlots; ++s) if (p >= levelParam (s) && p < levelParam (s) + 3) return s;
    return -1;
}
String choiceId (int c)
{
    static const char* ids[] { "eachBar", "lfoRate", "lfoShape", "lfoTarget", "lLoop", "l2Loop", "l3Loop", "lBeats", "l2Beats", "l3Beats", "rBeats" };
    return c < cMono ? String (ids[c]) : c < cAllMono ? String (slotIds[c - cMono]) + "Mono" : String ("allMono");
}
int loopChoice (int s) { return s == rumbleSlot ? cRumbleLoop : s == layerSlot ? cLoop1 : s == layer2Slot ? cLoop2 : s == layer3Slot ? cLoop3 : -1; }
int beatsChoice (int s) { return s == rumbleSlot ? cBeatsR : s == layerSlot ? cBeats1 : s == layer2Slot ? cBeats2 : s == layer3Slot ? cBeats3 : -1; }
int slotOfChoice (int c)
{
    if (c <= cLfoTarget) return rumbleSlot; if (c >= cMono) return c < cAllMono ? c - cMono : -1;
    for (int s = 0; s < numSlots; ++s) if (loopChoice (s) == c || beatsChoice (s) == c) return s;
    return -1;
}
int choiceDefault (int c) { return c == cLfoRate || c == cMono + rumbleSlot ? 1 : 0; }

const char* const patternNames[4] { "Straight", "Rolling", "Triplet", "Broken" };
const std::vector<Hit>& pattern (int i)
{
    static const std::vector<Hit> p[4] {
        { {0,1},{1,1},{2,1},{3,1} },
        { {0,1},{.75,.55f},{1,1},{1.75,.55f},{2,1},{2.75,.55f},{3,1},{3.5,.65f},{3.75,.55f} },
        { {0,1},{2/3.,.55f},{1,1},{5/3.,.55f},{2,1},{8/3.,.55f},{3,1},{10/3.,.5f},{11/3.,.65f} },
        { {0,1},{.75,.8f},{1.5,.9f},{2,1},{2.75,.8f},{3.25,.6f},{3.5,.9f} } };
    return p[jlimit (0, 3, i)];
}

static bool isTune (int p) { return p == kTune || p == lTune || p == rTune || p == l2Tune || p == l3Tune; }
static NormalisableRange<float> hertz (float lo, float hi)
{
    return { lo, hi, [] (float a, float b, float x) { return a * std::pow (b / a, x); }, [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); }, [] (float a, float b, float v) { return jlimit (a, b, v); } };
}
static NormalisableRange<float> rangeOf (int p)
{
    if (isTune (p)) return { -12, 12, .1f };
    if (p == rStart) return { 0, 4, .05f };
    if (p == pMonoBelow) return { 0, 500, 1 };
    if (p >= pEq) switch ((p - pEq) % 8) { case 0: return hertz (20, 1000); case 2: return hertz (40, 400); case 4: return hertz (150, 8000); case 6: return hertz (2000, 14000); case 7: return hertz (500, 20000); default: return { -15, 15, .1f }; }
    return { 0, 100, 1 };
}

static AudioProcessorValueTreeState::ParameterLayout layout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    auto choice = [&] (const String& id, const String& name, const StringArray& o, int d) { l.add (std::make_unique<AudioParameterChoice> (ParameterID (id, 1), name, o, d)); };
    auto flag = [&] (const String& id, const String& name, bool d) { l.add (std::make_unique<AudioParameterBool> (ParameterID (id, 1), name, d)); };
    for (int i = 0; i < numParams; ++i) l.add (std::make_unique<AudioParameterFloat> (ParameterID (paramInfo (i).id, 1), paramInfo (i).name, rangeOf (i), paramInfo (i).def));
    choice ("key", "Track key", { "Off","C","C#","D","D#","E","F","F#","G","G#","A","A#","B" }, 0);
    flag ("eachBar", "Rumble plays as a loop", false);
    choice ("lfoRate", "Rumble LFO rate", { "1/4","1/8","1/8T","1/16","1/16T","1/32" }, 1);
    choice ("lfoShape", "Rumble LFO shape", { "Smooth","Rise","Fall","Chop" }, 0);
    choice ("lfoTarget", "Rumble LFO moves", { "Volume","Tone" }, 0);
    flag ("split", "Rumble on its own output", false);
    for (int s : { layerSlot, layer2Slot, layer3Slot }) flag (choiceId (loopChoice (s)), String (slotNames[s]) + " plays as a loop", false);
    for (int s : { layerSlot, layer2Slot, layer3Slot, rumbleSlot }) choice (choiceId (beatsChoice (s)), String (slotNames[s]) + " loop length", { "Auto","1 beat","2 beats","1 bar","2 bars","4 bars","8 bars" }, 0);
    for (int s = 0; s < numSlots; ++s) flag (choiceId (cMono + s), String (slotNames[s]) + " mono", s == rumbleSlot);
    flag ("allMono", "Everything mono", false);
    return l;
}

Processor::Processor()
    : AudioProcessor (BusesProperties().withOutput ("Main", AudioChannelSet::stereo(), true).withOutput ("Rumble", AudioChannelSet::stereo(), true)), Thread ("Loop warping"),
      params (*this, nullptr, "KickAndRumble", layout())
{
    for (int i = 0; i < numParams; ++i) raw[i] = params.getRawParameterValue (paramInfo (i).id);
    for (int i = 0; i < numChoices; ++i) choices[i] = params.getRawParameterValue (choiceId (i));
    key = params.getRawParameterValue ("key"); split = params.getRawParameterValue ("split");
    startThread();
}
Processor::~Processor() { stopThread (4000); engine.reset(); }

bool Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != AudioChannelSet::stereo()) return false;
    for (int i = 1; i < l.outputBuses.size(); ++i)
        if (! l.outputBuses[i].isDisabled() && l.outputBuses[i] != AudioChannelSet::stereo()) return false;
    return true;
}
Settings Processor::settings() const
{
    static const int lengths[] { 0, 1, 2, 4, 8, 16, 32 };
    Settings s;
    for (int i = 0; i < numSlots; ++i)
    {
        const int l = levelParam (i); s.level[i] = value (l) / 100; s.tune[i] = value (l + 1); s.length[i] = value (l + 2) / 100; s.mono[i] = choiceValue (cMono + i) > 0;
        if (loopChoice (i) >= 0) { s.loop[i] = choiceValue (loopChoice (i)) > 0; s.beats[i] = lengths[jlimit (0, 6, choiceValue (beatsChoice (i)))]; }
        for (int e = 0; e < 8; ++e) s.eq[i].v[e] = value (eqParam (i, e));
    }
    s.tone = value (rTone) / 100; s.duck = value (rDuck) / 100; s.drive = value (pDrive) / 100; s.grit = value (pGrit) / 100; s.output = value (pOut) / 100;
    s.start = value (rStart); s.fadeIn = value (rFade) / 100; s.recover = value (rRecover) / 100; s.comp = value (rComp) / 100; s.compSpeed = value (rSpeed) / 100; s.lfoDepth = value (rLfo) / 100;
    s.lfoRate = choiceValue (cLfoRate); s.lfoShape = choiceValue (cLfoShape); s.lfoTarget = choiceValue (cLfoTarget);
    s.monoBelow = value (pMonoBelow); s.allMono = choiceValue (cAllMono) > 0;
    s.key = (int) key->load(); s.split = split->load() > .5f; s.rumbleIsFromKick = fromKick;
    return s;
}
void Processor::prepareToPlay (double r, int block)
{
    sr = r; engine.prepare (r, block); kickBus.setSize (2, block); rumbleBus.setSize (2, block);
    setLatencySamples (engine.latency()); auditionBeat = 0; wasRolling = false;
}

void Processor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals nd;
    const int total = buffer.getNumSamples();
    buffer.clear();
    if (total == 0) return;
    if (total > kickBus.getNumSamples()) return;      // never happens with a host that keeps its promise
    {
        const SpinLock::ScopedTryLockType l (swap);
        if (l.isLocked())
        {
            if (changed) { playing = incoming; changed = false; }
            if (previewChanged) { previewSample = incomingPreview; previewPos = 0; previewChanged = false; }
        }
    }
    auto s = settings();
    double tempo = 150, ppq = 0; bool rolling = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) tempo = *b;
            rolling = pos->getIsPlaying();
            ppq = pos->getPpqPosition().orFallback (0);
        }
    if (! (tempo > 20 && tempo < 999)) tempo = 150;
    bpm = (float) tempo; hostPlaying = rolling;

    const bool hasOut2 = getBusCount (false) > 1 && getBus (false, 1)->isEnabled();
    if (! hasOut2) s.split = false;
    kickBus.clear(); rumbleBus.clear();

    if (wasRolling && ! rolling) engine.stopLoops();
    wasRolling = rolling;
    auto hit = [&] (int, float vel)
    {
        engine.start (playing, s, vel, tempo); ++hits;
    };
    if (rolling) engine.setBeat (ppq); else if (! audition && ! engine.active()) engine.setBeat (0);
    if (! rolling && audition) engine.setBeat (auditionBeat);
    int done = 0;
    auto upTo = [&] (int at) { if (at > done) { engine.render (kickBus, rumbleBus, done, at - done, s); done = at; } };
    for (const auto m : midi)
    {
        auto msg = m.getMessage(); const int at = jlimit (0, total - 1, m.samplePosition);
        if (msg.isNoteOn()) { upTo (at); hit (at, .35f + .65f * msg.getFloatVelocity()); }
        else if (msg.isAllSoundOff()) { upTo (at); engine.reset(); }
    }
    if (audition && ! rolling)
    {
        const double len = total * tempo / 60 / sr, from = auditionBeat, to = from + len;
        for (int bar = (int) (from / 4), end = bar + 2; bar < end; ++bar)
            for (auto& h : pattern (patternIndex))
                if (const double b = h.beat + bar * 4; b >= from - 1e-9 && b < to - 1e-9)
                { const int at = jlimit (done, total - 1, (int) ((b - from) * 60 / tempo * sr)); upTo (at); hit (at, h.vel); }
        auditionBeat = std::fmod (to, 32.0);
    }
    else auditionBeat = 0;
    upTo (total);
    kickAge = (float) engine.beatsSinceKick(); compIn = engine.compInput();

    engine.finish (kickBus, 0, total, s);
    for (int c = 0; c < 2; ++c) buffer.copyFrom (c, 0, kickBus, c, 0, total);
    if (s.split)
    {
        engine.finish (rumbleBus, 1, total, s);
        auto out2 = getBusBuffer (buffer, false, 1);
        for (int c = 0; c < jmin (2, out2.getNumChannels()); ++c) out2.copyFrom (c, 0, rumbleBus, c, 0, total);
    }
    if (previewSample != nullptr)
    {
        auto& a = previewSample->audio; const double inc = previewSample->rate / sr; const int len = a.getNumSamples();
        for (int i = 0; i < total; ++i, previewPos += inc)
        {
            const int p = (int) previewPos; if (p + 1 >= len) { previewSample = nullptr; break; }
            const float f = (float) (previewPos - p);
            for (int c = 0; c < 2; ++c) { auto* d = a.getReadPointer (jmin (c, a.getNumChannels() - 1)); buffer.addSample (c, i, .7f * (d[p] + f * (d[p + 1] - d[p]))); }
        }
    }
    const float m = jmax (buffer.getMagnitude (0, 0, total), buffer.getMagnitude (1, 0, total));
    if (m > peak) peak = m;
}

//==============================================================================
void Processor::collect() { for (int i = pool.size(); --i >= 0;) if (pool.getObjectPointerUnchecked (i)->getReferenceCount() == 1) pool.remove (i); }
void Processor::publish()
{
    for (int i = 0; i < numSlots; ++i)
    {
        if (warpedFrom[i] != slots[i]) { warped[i] = nullptr; warpedFrom[i] = slots[i]; }
        for (auto* s : { slots[i].get(), warped[i].get() }) if (s != nullptr) pool.addIfNotAlreadyThere (s);
    }
    { const SpinLock::ScopedLockType l (swap); for (int i = 0; i < numSlots; ++i) { incoming.s[i] = slots[i]; incoming.warped[i] = warped[i]; } changed = true; }
    collect(); notify();
    sendChangeMessage();
}
void Processor::run()
{
    float lastBpm = 0; int lastFrames[numSlots] {};
    while (! threadShouldExit())
    {
        wait (80);
        const float b = bpm; const bool steady = std::abs (b - lastBpm) < .01f; lastBpm = b; if (! steady) continue;
        const auto set = settings();
        for (int i = 1; i < numSlots && ! threadShouldExit(); ++i)
        {
            if (! set.loops (i)) continue;
            Sample::Ptr s, kick; int have; { const ScopedLock l (lock); s = slots[i]; kick = slots[kickSlot]; have = warped[i] != nullptr ? warped[i]->audio.getNumSamples() : 0; }
            if (s == nullptr) continue;
            const int beats = set.beats[i] > 0 ? set.beats[i] : s->beats, n = s->audio.getNumSamples();
            const int want = (int) std::lround (beats * 60.0 / b * s->rate * std::pow (2.0, semitonesFor (i, *s, kick.get(), set) / 12.0));
            const bool asIs = std::abs (want - n) < n * .0004;
            if ((asIs ? 0 : want) == have) continue;
            if (want != lastFrames[i]) { lastFrames[i] = want; continue; }      // wait for a moving slider to settle
            Sample::Ptr w = asIs || want > n * 6 || want < n / 6 ? nullptr : Sample::stretch (*s, want);
            if (w == nullptr && have == 0) continue;
            const ScopedLock l (lock); if (slots[i] != s) continue;
            warped[i] = w; warpedFrom[i] = s; publish();
        }
    }
}
Sample::Ptr Processor::sample (int s) const { const ScopedLock l (lock); return slots[s]; }
Engine::Sounds Processor::sounds() const { const ScopedLock l (lock); Engine::Sounds o; for (int i = 0; i < numSlots; ++i) { o.s[i] = slots[i]; o.warped[i] = warpedFrom[i] == slots[i] ? warped[i] : nullptr; } return o; }
String Processor::missing (int s) const { const ScopedLock l (lock); return lost[s]; }

void Processor::put (int slot, Sample::Ptr s)
{
    slots[slot] = s; lost[slot].clear();
    if (slot == rumbleSlot) fromKick = false;
    if (fromKick) slots[rumbleSlot] = slots[kickSlot] != nullptr ? Sample::rumbleFromKick (*slots[kickSlot], seed) : nullptr;
}
bool Processor::loadFile (int slot, const File& f)
{
    auto s = Sample::load (f);
    if (s == nullptr) return false;
    {
        const ScopedLock l (lock); put (slot, s);
        if (slot >= layer2Slot) shown = jmax (shown.load(), slot - layer2Slot + 2);
    }
    if (loopChoice (slot) >= 0) { setChoice (loopChoice (slot), s->loopy); setChoice (beatsChoice (slot), 0); if (s->loopy) set (levelParam (slot) + 2, 100); }
    const ScopedLock l (lock); publish(); return true;
}
void Processor::clearSlot (int slot)
{
    const ScopedLock l (lock);
    if (slot >= layer2Slot && slots[slot] == nullptr && lost[slot].isEmpty())
    {
        if (slot == layer2Slot && shown == 3) { slots[layer2Slot] = slots[layer3Slot]; slots[layer3Slot] = nullptr; for (int i = 0; i < 3; ++i) set (l2Level + i, value (l3Level + i)); for (int i = 0; i < 8; ++i) set (eqParam (layer2Slot, i), value (eqParam (layer3Slot, i))); setChoice (cLoop2, choiceValue (cLoop3)); setChoice (cBeats2, choiceValue (cBeats3)); setChoice (cMono + layer2Slot, choiceValue (cMono + layer3Slot)); }
        shown = shown - 1;
    }
    else put (slot, nullptr);
    publish();
}
void Processor::makeRumble (bool newOne)
{
    const ScopedLock l (lock);
    if (newOne) ++seed;
    fromKick = true; lost[rumbleSlot].clear(); put (kickSlot, slots[kickSlot]); publish();
}
void Processor::preview (const File& f)
{
    auto s = Sample::load (f); if (s == nullptr) return;
    const ScopedLock l (lock); pool.add (s.get());
    { const SpinLock::ScopedLockType q (swap); incomingPreview = s; previewChanged = true; }
    collect();
}
void Processor::set (int p, float v)
{
    auto* a = params.getParameter (paramInfo (p).id);
    a->beginChangeGesture(); a->setValueNotifyingHost (a->convertTo0to1 (v)); a->endChangeGesture();
}
void Processor::setChoice (int c, int index)
{
    if (c < 0 || choiceValue (c) == index) return;
    auto* a = params.getParameter (choiceId (c)); a->beginChangeGesture(); a->setValueNotifyingHost (a->convertTo0to1 ((float) index)); a->endChangeGesture();
}
void Processor::randomise (int p, Random& r)
{
    auto& i = paramInfo (p); static const float steps[] { -5, 0, 7 };
    if (p == rStart) set (p, (float) r.nextInt (3));          // on the kick, or one or two sixteenths after it
    else if (p == rTune) set (p, steps[r.nextInt (3)]);
    else if (i.hi > i.lo) { const bool hz = p >= pEq && (p - pEq) % 8 % 2 == 0 || p >= pEq && (p - pEq) % 8 == 7; const float x = r.nextFloat(), v = hz ? i.lo * std::pow (i.hi / i.lo, x) : i.lo + x * (i.hi - i.lo); set (p, isTune (p) ? std::round (v) : v); }
}

//============================================================================== undo
Processor::Snapshot Processor::snapshot() const
{
    Snapshot h; for (int i = 0; i < numSlots; ++i) h.s[i] = slots[i];
    for (int i = 0; i < numParams; ++i) h.v[i] = value (i);
    for (int i = 0; i < numChoices; ++i) h.c[i] = choiceValue (i);
    h.fromKick = fromKick; h.seed = seed; h.shown = shown; return h;
}
bool Processor::differs (const Snapshot& h, int slot) const
{
    if (slot == rumbleSlot ? h.fromKick != fromKick || (fromKick ? h.seed != seed : h.s[slot] != slots[slot]) : h.s[slot] != slots[slot]) return true;
    for (int i = 0; i < numParams; ++i) if (slotOfParam (i) == slot && std::abs (h.v[i] - value (i)) > .001f) return true;
    for (int i = 0; i < numChoices; ++i) if (slotOfChoice (i) == slot && h.c[i] != choiceValue (i)) return true;
    return false;
}
void Processor::remember (int slot)
{
    const ScopedLock l (lock); const auto now = snapshot();
    auto push = [&] (std::vector<Snapshot>& h) { h.push_back (now); if (h.size() > 30) h.erase (h.begin()); };
    push (history); for (int i = 0; i < numSlots; ++i) if (slot < 0 || slot == i) push (slotHistory[i]);
    sendChangeMessage();
}
void Processor::forget (int slot)
{
    const ScopedLock l (lock); if (! history.empty()) history.pop_back();
    for (int i = 0; i < numSlots; ++i) if ((slot < 0 || slot == i) && ! slotHistory[i].empty()) slotHistory[i].pop_back();
    sendChangeMessage();
}
void Processor::undo()
{
    Snapshot h; { const ScopedLock l (lock); if (history.empty()) return; h = history.back(); history.pop_back();
        for (int i = 0; i < numSlots; ++i) { slots[i] = h.s[i]; if (h.s[i] != nullptr) lost[i].clear(); }
        fromKick = h.fromKick; seed = h.seed; shown = h.shown; }
    for (int i = 0; i < numParams; ++i) if (std::abs (value (i) - h.v[i]) > .001f) set (i, h.v[i]);
    for (int i = 0; i < numChoices; ++i) setChoice (i, h.c[i]);
    const ScopedLock l (lock); publish();
}
void Processor::undoSlot (int slot)
{
    Snapshot h;
    {
        const ScopedLock l (lock); auto& own = slotHistory[slot];
        while (! own.empty() && ! differs (own.back(), slot)) own.pop_back();
        if (own.empty()) { sendChangeMessage(); return; }
        h = own.back(); own.pop_back(); history.push_back (snapshot());           // the main Undo can bring this back
        if (slot == rumbleSlot) { if (h.fromKick) { fromKick = true; seed = h.seed; put (kickSlot, slots[kickSlot]); } else put (slot, h.s[slot]); }
        else if (h.s[slot] != slots[slot]) put (slot, h.s[slot]);
        if (slot >= layer2Slot && h.s[slot] != nullptr) shown = jmax (shown.load(), slot - layer2Slot + 2);
    }
    for (int i = 0; i < numParams; ++i) if (slotOfParam (i) == slot && std::abs (value (i) - h.v[i]) > .001f) set (i, h.v[i]);
    for (int i = 0; i < numChoices; ++i) if (slotOfChoice (i) == slot) setChoice (i, h.c[i]);
    const ScopedLock l (lock); publish();
}

//==============================================================================
void Processor::getStateInformation (MemoryBlock& out)
{
    auto t = params.copyState();
    const ScopedLock l (lock);
    ValueTree all ("SAMPLES"); all.setProperty ("fromKick", (bool) fromKick, nullptr); all.setProperty ("seed", seed, nullptr); all.setProperty ("layers", shown.load(), nullptr);
    for (int i = 0; i < numSlots; ++i)
    {
        if (i == rumbleSlot && fromKick) continue;
        ValueTree s ("S"); s.setProperty ("slot", i, nullptr);
        if (slots[i] != nullptr)
        {
            s.setProperty ("name", slots[i]->name, nullptr); s.setProperty ("path", slots[i]->path, nullptr);
            if (slots[i]->fileBytes.getSize() > 0) s.setProperty ("data", slots[i]->fileBytes, nullptr);
        }
        else if (lost[i].isNotEmpty()) s.setProperty ("path", lost[i], nullptr);
        else continue;
        all.appendChild (s, nullptr);
    }
    t.removeChild (t.getChildWithName ("SAMPLES"), nullptr); t.appendChild (all, nullptr);
    MemoryOutputStream o (out, false); t.writeToStream (o);
}
void Processor::setStateInformation (const void* d, int n)
{
    auto t = ValueTree::readFromData (d, (size_t) n);
    if (! t.hasType ("KickAndRumble")) return;
    auto all = t.getChildWithName ("SAMPLES").createCopy(); t.removeChild (t.getChildWithName ("SAMPLES"), nullptr);
    params.replaceState (t);
    const ScopedLock l (lock);
    for (int i = 0; i < numSlots; ++i) { slots[i] = nullptr; lost[i].clear(); }
    for (auto s : all)
    {
        const int i = s["slot"]; if (i < 0 || i >= numSlots) continue;
        const String path = s["path"];
        if (auto* b = s["data"].getBinaryData()) slots[i] = Sample::load (*b, s["name"], path);
        if (slots[i] == nullptr && File::isAbsolutePath (path)) slots[i] = Sample::load (File (path));
        if (slots[i] == nullptr) lost[i] = path;
    }
    seed = all.getProperty ("seed", 1); shown = jlimit (1, 3, (int) all.getProperty ("layers", 1)); fromKick = (bool) all.getProperty ("fromKick", true);
    if (fromKick) put (kickSlot, slots[kickSlot] == nullptr ? nullptr : slots[kickSlot]);
    if (slots[kickSlot] == nullptr) for (auto s : all) if ((int) s["slot"] == kickSlot) lost[kickSlot] = s["path"].toString();
    publish();
}
AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
