#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

enum P { kLevel, kTune, kLen, lLevel, lTune, lLen, rLevel, rTune, rLen, rTone, rDuck, pGrit, pDrive, pOut,
         rStart, rFade, rRecover, rComp, rSpeed, rLfo, l2Level, l2Tune, l2Len, l3Level, l3Tune, l3Len, pMonoBelow, pEq, numParams = pEq + 8 * numSlots };
enum C { cRumbleLoop, cLfoRate, cLfoShape, cLfoTarget, cLoop1, cLoop2, cLoop3, cBeats1, cBeats2, cBeats3, cBeatsR, cMono /* one per slot */, cAllMono = cMono + numSlots, numChoices };

struct ParamInfo { juce::String id, name; float def, lo, hi; };   // lo..hi = what the dice may pick
const ParamInfo& paramInfo (int);
juce::String choiceId (int);
int levelParam (int slot);                       // tune and length follow it
inline int eqParam (int slot, int i) { return pEq + slot * 8 + i; }
int slotOfParam (int), slotOfChoice (int);       // -1 = belongs to the whole thing
int loopChoice (int slot), beatsChoice (int slot), choiceDefault (int);
extern const char* const slotNames[numSlots];

struct Hit { double beat; float vel; };
extern const char* const patternNames[4];
const std::vector<Hit>& pattern (int);

class Processor : public juce::AudioProcessor, public juce::ChangeBroadcaster, private juce::Thread
{
public:
    Processor();
    ~Processor() override;
    const juce::String getName() const override { return "Kick and Rumble"; }
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2; }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // message thread
    bool loadFile (int slot, const juce::File&);
    void clearSlot (int slot);
    void makeRumble (bool newOne);
    Sample::Ptr sample (int slot) const;             // what the slot plays
    Engine::Sounds sounds() const;
    juce::String missing (int slot) const;           // a file that couldn't be found again
    bool rumbleFromKick() const { return fromKick; }
    int layers() const { return shown; }             // 1 to 3
    void setLayers (int n) { shown = juce::jlimit (1, 3, n); sendChangeMessage(); }
    bool visible (int slot) const { return slot < layer2Slot || slot - layer2Slot + 2 <= shown; }
    Settings settings() const;
    float value (int p) const { return raw[p]->load(); }
    void set (int p, float v);
    void reset (int p) { set (p, paramInfo (p).def); }
    void setChoice (int c, int index);
    int choiceValue (int c) const { return (int) choices[c]->load(); }
    void preview (const juce::File&);
    void randomise (int p, juce::Random&);

    // undo: everything, or one slot on its own
    void remember (int slot = -1);
    void forget (int slot = -1);                      // nothing changed after all
    bool canUndo (int slot = -1) const { return ! (slot < 0 ? history : slotHistory[slot]).empty(); }
    void undo();
    void undoSlot (int slot);

    juce::AudioProcessorValueTreeState params;
    std::atomic<bool> audition { false }, hostPlaying { false };
    std::atomic<float> bpm { 150.f }, peak { 0 }, kickAge { 99 }, compIn { 0 };
    std::atomic<int> hits { 0 }, patternIndex { 1 };

private:
    struct Snapshot { Sample::Ptr s[numSlots]; float v[numParams]; int c[numChoices]; bool fromKick; int seed, shown; };
    void put (int slot, Sample::Ptr);
    void publish();
    void collect();
    void run() override;                              // warps loops to the tempo in the background
    Snapshot snapshot() const;
    bool differs (const Snapshot&, int slot) const;
    juce::CriticalSection lock;                       // the message-side copies
    Sample::Ptr slots[numSlots], warped[numSlots], warpedFrom[numSlots];
    juce::String lost[numSlots];
    std::vector<Snapshot> history, slotHistory[numSlots];
    juce::ReferenceCountedArray<Sample> pool;         // so the audio thread never frees memory
    std::atomic<bool> fromKick { true }; std::atomic<int> shown { 1 };
    int seed = 1;
    juce::SpinLock swap;
    Engine::Sounds incoming; Sample::Ptr incomingPreview; bool changed = false, previewChanged = false;
    // audio thread
    Engine::Sounds playing; Sample::Ptr previewSample; double previewPos = 0;
    Engine engine;
    juce::AudioBuffer<float> kickBus, rumbleBus;
    double sr = 44100, auditionBeat = 0; bool wasRolling = false;
    std::atomic<float>* raw[numParams] {}; std::atomic<float>*key = nullptr, *split = nullptr, *choices[numChoices] {};
};
