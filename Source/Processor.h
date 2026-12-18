#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

struct ParamInfo { const char* id; const char* name; float def, lo, hi; };   // lo..hi = what the dice may pick
extern const char* const choiceIds[4];
constexpr int numParams = 20;
extern const ParamInfo paramInfo[numParams];
enum P { kLevel, kTune, kLen, lLevel, lTune, lLen, rLevel, rTune, rLen, rTone, rDuck, pGrit, pDrive, pOut, rStart, rFade, rRecover, rComp, rSpeed, rLfo };
struct Hit { double beat; float vel; };
extern const char* const patternNames[4];
const std::vector<Hit>& pattern (int);

class Processor : public juce::AudioProcessor, public juce::ChangeBroadcaster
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
    juce::String missing (int slot) const;           // a file that couldn't be found again
    bool rumbleFromKick() const { return fromKick; }
    Settings settings() const;
    float value (int p) const { return raw[p]->load(); }
    void set (int p, float v);
    void preview (const juce::File&);
    void randomise (int p, juce::Random&);
    void reset (int p) { set (p, paramInfo[p].def); }
    void setChoice (int c, int index); int choiceValue (int c) const { return (int) choices[c]->load(); }   // 0 each bar, 1 rate, 2 shape, 3 target
    void remember();                                  // for undo
    bool canUndo() const { return ! history.empty(); }
    void undo();
    void forget() { if (! history.empty()) history.pop_back(); sendChangeMessage(); }   // nothing changed after all

    juce::AudioProcessorValueTreeState params;
    std::atomic<bool> audition { false }, hostPlaying { false };
    std::atomic<float> bpm { 150.f }, peak { 0 };
    std::atomic<int> hits { 0 }, patternIndex { 1 };

private:
    struct Snapshot { Sample::Ptr s[numSlots]; float v[numParams]; bool fromKick; int seed; int c[4]; };
    void put (int slot, Sample::Ptr);
    void publish();
    void collect();
    Snapshot snapshot() const;
    juce::CriticalSection lock;                       // the message-side copies
    Sample::Ptr slots[numSlots];
    juce::String lost[numSlots];
    std::vector<Snapshot> history;
    juce::ReferenceCountedArray<Sample> pool;         // so the audio thread never frees memory
    std::atomic<bool> fromKick { true };
    int seed = 1;
    juce::SpinLock swap;
    Sample::Ptr incoming[numSlots], incomingPreview; bool changed = false, previewChanged = false;
    // audio thread
    Sample::Ptr playing[numSlots], previewSample; double previewPos = 0;
    Engine engine;
    juce::AudioBuffer<float> kickBus, rumbleBus;
    double sr = 44100, auditionBeat = 0, lastBar = -1e9;
    std::atomic<float>* raw[numParams] {}; std::atomic<float>*key = nullptr, *eachBar = nullptr, *split = nullptr, *choices[4] {};
};
