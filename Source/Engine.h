#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>

// New layers come last so sets saved with older versions still open correctly
enum Slot { kickSlot, layerSlot, rumbleSlot, layer2Slot, layer3Slot, numSlots };
inline bool isLayer (int s) { return s == layerSlot || s >= layer2Slot; }

// One loaded sample. Never changed once made, so the audio thread can read it freely.
struct Sample : juce::ReferenceCountedObject
{
    using Ptr = juce::ReferenceCountedObjectPtr<Sample>;
    juce::AudioBuffer<float> audio;
    double rate = 44100;
    int lead = 0;                  // silence at the front, skipped when played as a one shot
    float noteHz = 0;              // 0 = no clear note
    int beats = 4;                 // length if it is a loop
    bool loopy = false;            // looks like a loop
    juce::String name, path;
    juce::MemoryBlock fileBytes;   // kept so a Live set still opens if the file moves

    double bpmAt (int b) const { return b * 60.0 * rate / juce::jmax (1, audio.getNumSamples()); }
    static Ptr load (const juce::File&);
    static Ptr load (const juce::MemoryBlock&, const juce::String& name, const juce::String& path);
    static Ptr rumbleFromKick (const Sample& kick, int seed);
    static Ptr stretch (const Sample&, int frames);      // same pitch, new length, still loops
    static float findNote (const juce::AudioBuffer<float>&, double rate, int lead = 0);
};

struct KeyGuess { int root = -1; bool minor = true; float sure = 0; juce::String text() const; };
KeyGuess findKey (const juce::File&);      // the key of a track or melody

struct EqBands { float v[8] { 20, 0, 100, 0, 800, 0, 6000, 20000 }; };     // low cut | low gain, Hz | mid | high | high cut
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; float z[2][2] {};
    float run (int c, float x) { const float y = b0 * x + z[c][0]; z[c][0] = b1 * x - a1 * y + z[c][1]; z[c][1] = b2 * x - a2 * y; return y; }
    void set (int type, double hz, double q, double db, double rate);      // 0 low cut, 1 low shelf, 2 bell, 3 high shelf, 4 high cut
    double gainAt (double hz, double rate) const;
};
struct Eq
{
    Biquad band[5]; bool on[5] {}; EqBands last; bool ready = false;
    void set (const EqBands&, double rate);
    bool any() const { return on[0] || on[1] || on[2] || on[3] || on[4]; }
    void clear() { for (auto& b : band) for (auto& z : b.z) z[0] = z[1] = 0; }
};

struct Settings
{
    float level[numSlots] {}, tune[numSlots] {}, length[numSlots] {};
    bool loop[numSlots] {}, mono[numSlots] {}; int beats[numSlots] {};     // beats 0 = work it out
    EqBands eq[numSlots];
    float tone = .5f, duck = .8f, drive = .2f, grit = .35f, output = .8f, monoBelow = 120;
    float start = 0;               // how long after the kick the rumble begins, in sixteenths
    float fadeIn = 0, recover = .5f, comp = 0, compSpeed = .5f, lfoDepth = 0;
    int lfoRate = 1, lfoShape = 0, lfoTarget = 0;
    int key = 0;                   // 0 = off, 1..12 = C..B
    bool split = false, rumbleIsFromKick = true, allMono = false;

    float duckTime() const { return .06f * std::pow (30.f, recover); }     // in beats
    float compThreshold() const { return juce::Decibels::decibelsToGain (-30 * comp); }
    float compSlope() const { return 1 - 1 / (1 + 5 * comp); }
    float compMakeup() const { return std::pow (1 / compThreshold(), compSlope() * .55f); }
    bool loops (int s) const { return loop[s] && s != kickSlot && ! (s == rumbleSlot && rumbleIsFromKick); }
};

juce::String noteName (float hz);
float semitonesToKey (float hz, int key);
float semitonesFor (int slot, const Sample& s, const Sample* kick, const Settings&);

class Engine
{
public:
    struct Sounds { Sample::Ptr s[numSlots], warped[numSlots]; };
    void prepare (double sampleRate, int maxBlock);
    int latency() const { return (int) std::lround (over[0]->getLatencyInSamples()); }
    void reset();
    void stopLoops();
    void start (const Sounds&, const Settings&, float velocity, double bpm);
    // adds sound: out = kick + layers (+ rumble unless split), rumbleOut = the rumble when split
    void render (juce::AudioBuffer<float>& kick, juce::AudioBuffer<float>& rumble, int start, int num, const Settings&);
    void finish (juce::AudioBuffer<float>& bus, int which, int num, const Settings&);   // grit, drive, mono, ceiling
    bool active() const;
    void setBeat (double b) { beat = b; }     // keeps loops and the LFO locked to the song
    double beatsSinceKick() const { return sinceKick * tempo / 60; }
    float compInput() const { return compEnv; }
    static float lfo (int shape, double phase);   // 0..1
    static const double lfoBeats[6];

private:
    struct Voice
    {
        Sample::Ptr sample, source; double pos = 0, inc = 1; float vel = 1, fade = 1, fadeStep = 0; double age = 0; bool loop = false; float gate = 0; int beats = 0;
    };
    Voice voices[numSlots][2];
    double sr = 44100, duckTime = .13, sinceKick = 10, beat = 0, tempo = 150;
    float lvl[numSlots] {}, duckNow = 1, compEnv = 0, lfoNow = 1, gritEnv[2][2] {}, gritHp[2][2] {}, gritLp[2][2] {}, gainNow[2] { 1, 1 };
    Eq eqs[numSlots]; Biquad side[2][2]; float sideHz = -1;
    juce::dsp::StateVariableTPTFilter<float> tone, lowCut;
    std::unique_ptr<juce::dsp::Oversampling<float>> over[2];
};
