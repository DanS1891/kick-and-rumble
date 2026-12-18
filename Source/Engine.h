#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>

enum Slot { kickSlot, layerSlot, rumbleSlot, numSlots };

// One loaded sample. Never changed once made, so the audio thread can read it freely.
struct Sample : juce::ReferenceCountedObject
{
    using Ptr = juce::ReferenceCountedObjectPtr<Sample>;
    juce::AudioBuffer<float> audio;
    double rate = 44100;
    float noteHz = 0;              // 0 = no clear note
    juce::String name, path;
    juce::MemoryBlock fileBytes;   // kept so a Live set still opens if the file moves

    static Ptr load (const juce::File&);
    static Ptr load (const juce::MemoryBlock&, const juce::String& name, const juce::String& path);
    static Ptr rumbleFromKick (const Sample& kick, int seed);
    static float findNote (const juce::AudioBuffer<float>&, double rate);
};

struct Settings
{
    float level[numSlots] { .8f, .6f, .6f }, tune[numSlots] {}, length[numSlots] { 1, 1, .7f };
    float tone = .5f, duck = .8f, drive = .2f, grit = .35f, output = .8f;
    float start = 0;               // how long after the kick the rumble begins, in sixteenths
    float fadeIn = 0, recover = .5f, comp = 0, compSpeed = .5f, lfoDepth = 0;
    int lfoRate = 1, lfoShape = 0, lfoTarget = 0;
    int key = 0;                   // 0 = off, 1..12 = C..B
    bool rumbleEachBar = false, split = false, rumbleIsFromKick = true;
};

juce::String noteName (float hz);
float semitonesToKey (float hz, int key);

class Engine
{
public:
    void prepare (double sampleRate, int maxBlock);
    int latency() const { return (int) std::lround (over[0]->getLatencyInSamples()); }
    void reset();
    void start (const Sample::Ptr (&s)[numSlots], const Settings&, float velocity, double bpm, bool newBar);
    // adds sound: out = kick + layer (+ rumble unless split), rumbleOut = the rumble when split
    void render (juce::AudioBuffer<float>& kick, juce::AudioBuffer<float>& rumble, int start, int num, const Settings&);
    void finish (juce::AudioBuffer<float>& bus, int which, int num, const Settings&);   // drive
    bool active() const;
    void setBeat (double b) { beat = b; }     // keeps the LFO locked to the song
    static float lfo (int shape, double phase);   // 0..1
    static const double lfoBeats[6];

private:
    struct Voice
    {
        Sample::Ptr sample; double pos = 0, inc = 1; float vel = 1, fade = 1, fadeStep = 0; double age = 0; bool loop = false; float gate = 0;
    };
    Voice voices[numSlots][2];
    double sr = 44100, duckTime = .13, sinceKick = 10, beat = 0, tempo = 150;
    float lvl[numSlots] {}, duckNow = 1, compEnv = 0, lfoNow = 1, gritEnv[2][2] {}, gritHp[2][2] {}, gritLp[2][2] {}, gainNow[2] { 1, 1 };
    juce::dsp::StateVariableTPTFilter<float> tone, lowCut;
    std::unique_ptr<juce::dsp::Oversampling<float>> over[2];
};
