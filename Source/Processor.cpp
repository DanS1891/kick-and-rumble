#include "Processor.h"
#include "Editor.h"
using namespace juce;

// Defaults and dice ranges are set for modern schranz: hard, tight kicks and a dark, heavily ducked rumble.
const ParamInfo paramInfo[numParams] {
    { "kLevel", "Kick level", 80, 74, 88 },   { "kTune", "Kick tune", 0, -2, 2 },      { "kLen", "Kick length", 72, 50, 85 },
    { "lLevel", "Layer level", 55, 35, 72 },  { "lTune", "Layer tune", 0, -7, 7 },     { "lLen", "Layer length", 60, 15, 80 },
    { "rLevel", "Rumble level", 62, 50, 76 }, { "rTune", "Rumble tune", 0, 0, 0 },     { "rLen", "Rumble length", 75, 55, 100 },
    { "rTone", "Rumble tone", 28, 12, 48 },   { "rDuck", "Rumble duck", 90, 78, 100 },
    { "grit", "Grit", 35, 15, 80 }, { "drive", "Drive", 35, 20, 70 }, { "out", "Output", 80, 80, 80 },
    { "rStart", "Rumble start", 0, 0, 2 }, { "rFade", "Rumble fade in", 0, 0, 45 }, { "rRecover", "Rumble recover", 50, 30, 70 },
    { "rComp", "Rumble compressor", 0, 15, 65 }, { "rSpeed", "Rumble compressor speed", 50, 25, 80 }, { "rLfo", "Rumble LFO", 0, 20, 80 } };
const char* const choiceIds[4] { "eachBar", "lfoRate", "lfoShape", "lfoTarget" };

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

static bool isTune (int p) { return p == kTune || p == lTune || p == rTune; }

static AudioProcessorValueTreeState::ParameterLayout layout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < numParams; ++i)
        l.add (std::make_unique<AudioParameterFloat> (ParameterID (paramInfo[i].id, 1), paramInfo[i].name,
               isTune (i) ? NormalisableRange<float> (-12, 12, .1f) : i == rStart ? NormalisableRange<float> (0, 4, .05f) : NormalisableRange<float> (0, 100, 1), paramInfo[i].def));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID ("key", 1), "Track key", StringArray { "Off","C","C#","D","D#","E","F","F#","G","G#","A","A#","B" }, 0));
    l.add (std::make_unique<AudioParameterBool> (ParameterID ("eachBar", 1), "Rumble restarts each bar", false));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID ("lfoRate", 1), "Rumble LFO rate", StringArray { "1/4","1/8","1/8T","1/16","1/16T","1/32" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID ("lfoShape", 1), "Rumble LFO shape", StringArray { "Smooth","Rise","Fall","Chop" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID ("lfoTarget", 1), "Rumble LFO moves", StringArray { "Volume","Tone" }, 0));
    l.add (std::make_unique<AudioParameterBool> (ParameterID ("split", 1), "Rumble on its own output", false));
    return l;
}

Processor::Processor()
    : AudioProcessor (BusesProperties().withOutput ("Main", AudioChannelSet::stereo(), true).withOutput ("Rumble", AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "KickAndRumble", layout())
{
    for (int i = 0; i < numParams; ++i) raw[i] = params.getRawParameterValue (paramInfo[i].id);
    for (int i = 0; i < 4; ++i) choices[i] = params.getRawParameterValue (choiceIds[i]);
    key = params.getRawParameterValue ("key"); eachBar = params.getRawParameterValue ("eachBar"); split = params.getRawParameterValue ("split");
}
Processor::~Processor() { engine.reset(); }

bool Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != AudioChannelSet::stereo()) return false;
    for (int i = 1; i < l.outputBuses.size(); ++i)
        if (! l.outputBuses[i].isDisabled() && l.outputBuses[i] != AudioChannelSet::stereo()) return false;
    return true;
}
Settings Processor::settings() const
{
    Settings s;
    for (int i = 0; i < numSlots; ++i) { s.level[i] = value (i * 3) / 100; s.tune[i] = value (i * 3 + 1); s.length[i] = value (i * 3 + 2) / 100; }
    s.tone = value (rTone) / 100; s.duck = value (rDuck) / 100; s.drive = value (pDrive) / 100; s.grit = value (pGrit) / 100; s.output = value (pOut) / 100;
    s.start = value (rStart); s.fadeIn = value (rFade) / 100; s.recover = value (rRecover) / 100; s.comp = value (rComp) / 100; s.compSpeed = value (rSpeed) / 100; s.lfoDepth = value (rLfo) / 100;
    s.lfoRate = choiceValue (1); s.lfoShape = choiceValue (2); s.lfoTarget = choiceValue (3);
    s.key = (int) key->load(); s.rumbleEachBar = eachBar->load() > .5f; s.split = split->load() > .5f; s.rumbleIsFromKick = fromKick;
    return s;
}
void Processor::prepareToPlay (double r, int block)
{
    sr = r; engine.prepare (r, block); kickBus.setSize (2, block); rumbleBus.setSize (2, block);
    setLatencySamples (engine.latency()); auditionBeat = 0; lastBar = -1e9;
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
            if (changed) { for (int i = 0; i < numSlots; ++i) playing[i] = incoming[i]; changed = false; }
            if (previewChanged) { previewSample = incomingPreview; previewPos = 0; previewChanged = false; }
        }
    }
    auto s = settings();
    double tempo = 150, ppq = 0, barStart = 0, barLen = 4; bool rolling = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) tempo = *b;
            rolling = pos->getIsPlaying();
            ppq = pos->getPpqPosition().orFallback (0); barStart = pos->getPpqPositionOfLastBarStart().orFallback (0);
            if (auto ts = pos->getTimeSignature()) barLen = jmax (.25, ts->numerator * 4.0 / ts->denominator);
        }
    if (! (tempo > 20 && tempo < 999)) tempo = 150;
    bpm = (float) tempo; hostPlaying = rolling;

    const bool hasOut2 = getBusCount (false) > 1 && getBus (false, 1)->isEnabled();
    if (! hasOut2) s.split = false;
    kickBus.clear(); rumbleBus.clear();

    auto hit = [&] (int at, float vel)
    {
        double bar = -1e8;
        if (rolling) bar = barStart + std::floor ((ppq + at * tempo / 60 / sr - barStart) / barLen + 1e-4) * barLen;
        const bool newBar = ! rolling || std::abs (bar - lastBar) > .01; lastBar = bar;
        engine.start (playing, s, vel, tempo, newBar); ++hits;
    };
    if (rolling) engine.setBeat (ppq); else if (audition) engine.setBeat (auditionBeat);
    int done = 0;
    auto upTo = [&] (int at) { if (at > done) { if (engine.active()) engine.render (kickBus, rumbleBus, done, at - done, s); done = at; } };
    for (const auto m : midi)
    {
        auto msg = m.getMessage(); const int at = jlimit (0, total - 1, m.samplePosition);
        if (msg.isNoteOn()) { upTo (at); hit (at, .35f + .65f * msg.getFloatVelocity()); }
        else if (msg.isAllSoundOff()) { upTo (at); engine.reset(); }
    }
    if (audition && ! rolling)
    {
        const double len = total * tempo / 60 / sr, from = auditionBeat, to = from + len;
        for (int bar = 0; bar < 2; ++bar)
            for (auto& h : pattern (patternIndex))
                if (const double b = h.beat + bar * 4; b >= from - 1e-9 && b < to - 1e-9)
                { const int at = jlimit (done, total - 1, (int) ((b - from) * 60 / tempo * sr)); upTo (at); hit (at, h.vel); }
        auditionBeat = std::fmod (to, 4.0);
    }
    else auditionBeat = 0;
    upTo (total);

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
    for (auto& s : slots) if (s != nullptr) pool.addIfNotAlreadyThere (s.get());
    { const SpinLock::ScopedLockType l (swap); for (int i = 0; i < numSlots; ++i) incoming[i] = slots[i]; changed = true; }
    collect();
    sendChangeMessage();
}
Sample::Ptr Processor::sample (int s) const { const ScopedLock l (lock); return slots[s]; }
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
    const ScopedLock l (lock); put (slot, s); publish(); return true;
}
void Processor::clearSlot (int slot) { const ScopedLock l (lock); put (slot, nullptr); publish(); }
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
    auto* a = params.getParameter (paramInfo[p].id);
    a->beginChangeGesture(); a->setValueNotifyingHost (a->convertTo0to1 (v)); a->endChangeGesture();
}
void Processor::setChoice (int c, int index)
{
    auto* a = params.getParameter (choiceIds[c]); if (choiceValue (c) == index) return;
    a->beginChangeGesture(); a->setValueNotifyingHost (a->convertTo0to1 ((float) index)); a->endChangeGesture();
}
void Processor::randomise (int p, Random& r)
{
    auto& i = paramInfo[p]; static const float steps[] { -5, 0, 7 };
    if (p == rStart) set (p, (float) r.nextInt (3));          // on the kick, or one or two sixteenths after it
    else if (p == rTune) set (p, steps[r.nextInt (3)]);
    else if (i.hi > i.lo) { const float v = i.lo + r.nextFloat() * (i.hi - i.lo); set (p, isTune (p) ? std::round (v) : v); }
}

Processor::Snapshot Processor::snapshot() const
{
    Snapshot h; for (int i = 0; i < numSlots; ++i) h.s[i] = slots[i];
    for (int i = 0; i < numParams; ++i) h.v[i] = value (i);
    for (int i = 0; i < 4; ++i) h.c[i] = choiceValue (i);
    h.fromKick = fromKick; h.seed = seed; return h;
}
void Processor::remember()
{
    const ScopedLock l (lock); history.push_back (snapshot()); if (history.size() > 30) history.erase (history.begin());
    sendChangeMessage();
}
void Processor::undo()
{
    const ScopedLock l (lock); if (history.empty()) return;
    auto h = history.back(); history.pop_back();
    for (int i = 0; i < numSlots; ++i) { slots[i] = h.s[i]; if (h.s[i] != nullptr) lost[i].clear(); }
    fromKick = h.fromKick; seed = h.seed;
    for (int i = 0; i < numParams; ++i) if (std::abs (value (i) - h.v[i]) > .001f) set (i, h.v[i]);
    for (int i = 0; i < 4; ++i) setChoice (i, h.c[i]);
    publish();
}

//==============================================================================
void Processor::getStateInformation (MemoryBlock& out)
{
    auto t = params.copyState();
    const ScopedLock l (lock);
    ValueTree all ("SAMPLES"); all.setProperty ("fromKick", (bool) fromKick, nullptr); all.setProperty ("seed", seed, nullptr);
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
    seed = all.getProperty ("seed", 1); fromKick = (bool) all.getProperty ("fromKick", true);
    if (fromKick) put (kickSlot, slots[kickSlot] == nullptr ? nullptr : slots[kickSlot]);
    if (slots[kickSlot] == nullptr) for (auto s : all) if ((int) s["slot"] == kickSlot) lost[kickSlot] = s["path"].toString();
    publish();
}
AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
