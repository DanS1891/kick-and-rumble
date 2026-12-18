#include "Engine.h"
using namespace juce;

static const char* names[] { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
static float midiOf (float hz) { return 69.f + 12.f * std::log2 (hz / 440.f); }

String noteName (float hz)
{
    if (hz <= 0) return {};
    return names[((int) std::lround (midiOf (hz)) % 12 + 12) % 12];
}
float semitonesToKey (float hz, int key)
{
    if (hz <= 0 || key <= 0) return 0;
    float d = std::fmod ((float) (key - 1) - midiOf (hz), 12.f);
    if (d > 6) d -= 12; if (d <= -6) d += 12;
    return d;
}

//==============================================================================
static Sample::Ptr decode (std::unique_ptr<AudioFormatReader> r)
{
    if (r == nullptr || r->lengthInSamples < 16 || r->sampleRate < 1000) return {};
    Sample::Ptr s = new Sample();
    auto n = (int) jmin (r->lengthInSamples, (int64) (r->sampleRate * 30));
    s->audio.setSize (jlimit (1, 2, (int) r->numChannels), n);
    if (! r->read (&s->audio, 0, n, 0, true, true)) return {};
    s->rate = r->sampleRate;
    auto& a = s->audio;
    // trim silence at the front so every kick lands on the beat
    float peak = a.getMagnitude (0, n);
    if (! std::isfinite (peak) || peak < 1e-4f) return {};
    int first = 0;
    while (first < n - 16 && a.getMagnitude (first, 1) < peak * .003f) ++first;
    first = jmax (0, first - 8);
    if (first > 0)
    {
        AudioBuffer<float> b (a.getNumChannels(), n - first);
        for (int c = 0; c < a.getNumChannels(); ++c) b.copyFrom (c, 0, a, c, first, n - first);
        a = std::move (b);
    }
    a.applyGain (.9f / peak);
    s->noteHz = Sample::findNote (a, s->rate);
    return s;
}
static AudioFormatManager& formats()
{
    static AudioFormatManager m;
    static const bool once = (m.registerBasicFormats(), true); ignoreUnused (once);
    return m;
}
Sample::Ptr Sample::load (const MemoryBlock& bytes, const String& name, const String& path)
{
    auto s = decode (std::unique_ptr<AudioFormatReader> (formats().createReaderFor (std::make_unique<MemoryInputStream> (bytes, false))));
    if (s != nullptr) { s->name = name; s->path = path; s->fileBytes = bytes; }
    return s;
}
Sample::Ptr Sample::load (const File& f)
{
    if (! f.existsAsFile()) return {};
    if (f.getSize() <= 4 * 1024 * 1024)
    {
        MemoryBlock b;
        if (f.loadFileAsData (b))
            if (auto s = load (b, f.getFileNameWithoutExtension(), f.getFullPathName())) return s;
    }
    auto s = decode (std::unique_ptr<AudioFormatReader> (formats().createReaderFor (f)));
    if (s != nullptr) { s->name = f.getFileNameWithoutExtension(); s->path = f.getFullPathName(); }
    return s;
}

// The note a kick settles on: skip the click and the pitch drop, then measure the tail.
float Sample::findNote (const AudioBuffer<float>& a, double rate)
{
    const int step = jmax (1, (int) (rate / 4000)); const double r = rate / step;
    const int n = jmin (a.getNumSamples() / step, (int) (r * 1.2));
    if (n < (int) (r * .06)) return 0;
    std::vector<float> x ((size_t) n);
    const float k = (float) (1 - std::exp (-MathConstants<double>::twoPi * 220 / rate));
    float y1 = 0, y2 = 0, y3 = 0, peak = 0;
    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < step; ++j)
        {
            float v = 0; for (int c = 0; c < a.getNumChannels(); ++c) v += a.getSample (c, i * step + j);
            y1 += k * (v - y1); y2 += k * (y1 - y2); y3 += k * (y2 - y3);
        }
        x[(size_t) i] = y3; peak = jmax (peak, std::abs (y3));
    }
    int last = n - 1; while (last > 0 && std::abs (x[(size_t) last]) < peak * .06f) --last;
    const int minLag = (int) (r / 160), maxLag = (int) (r / 30);
    const int from = jlimit (0, jmax (0, last - (int) (r * .05)), jmin ((int) (r * .16), last * 11 / 20));
    const int win = jmin (last - from - maxLag, (int) (r * .25));
    if (win < maxLag) return 0;
    std::vector<float> c ((size_t) maxLag + 2, 0.f); float best = 0;
    for (int lag = minLag - 1; lag <= maxLag + 1 && from + win + lag < n; ++lag)
    {
        double ab = 0, aa = 1e-12, bb = 1e-12;
        for (int i = from; i < from + win; ++i) { double p = x[(size_t) i], q = x[(size_t) (i + lag)]; ab += p * q; aa += p * p; bb += q * q; }
        c[(size_t) lag] = (float) (ab / std::sqrt (aa * bb)); 
    }
    for (int l = minLag; l <= maxLag; ++l) if (c[(size_t) l] > c[(size_t) l - 1] && c[(size_t) l] >= c[(size_t) l + 1]) best = jmax (best, c[(size_t) l]);
    if (best < .75f) return 0;
    for (int l = minLag; l <= maxLag; ++l)
        if (c[(size_t) l] > c[(size_t) l - 1] && c[(size_t) l] >= c[(size_t) l + 1] && c[(size_t) l] > best * .93f)
        {
            float p = c[(size_t) l - 1], q = c[(size_t) l], s = c[(size_t) l + 1], d = p - 2 * q + s;
            return (float) (r / (l + (std::abs (d) > 1e-9f ? .5f * (p - s) / d : 0.f)));
        }
    return 0;
}

// Classic techno rumble: the kick, distorted, through a long dark reverb, low end only, in mono.
Sample::Ptr Sample::rumbleFromKick (const Sample& kick, int seed)
{
    const double r = kick.rate;
    const int nk = jmin (kick.audio.getNumSamples(), (int) (r * .6)), ni = (int) (r * 1.8), n = nk + ni;
    int order = 1; while ((1 << order) < n) ++order;
    const int size = 1 << order;
    std::vector<float> a ((size_t) size * 2, 0.f), b ((size_t) size * 2, 0.f);
    for (int i = 0; i < nk; ++i)
    {
        float v = 0; for (int c = 0; c < kick.audio.getNumChannels(); ++c) v += kick.audio.getSample (c, i);
        a[(size_t) i] = std::tanh (3.f * v / (float) kick.audio.getNumChannels()) * jmin (1.f, (nk - i) / (float) (r * .05));
    }
    Random rnd (seed * 7919 + 17);
    for (int i = 0; i < ni; ++i)
    {
        float t = (float) (i / r);
        b[(size_t) i] = (rnd.nextFloat() * 2 - 1) * std::exp (-t * 4.2f) * jmin (1.f, t / .02f) * jmin (1.f, (ni - i) / (float) (r * .1));
    }
    dsp::FFT fft (order);
    fft.performRealOnlyForwardTransform (a.data()); fft.performRealOnlyForwardTransform (b.data());
    for (int i = 0; i < size; ++i)
    {
        std::complex<float> p (a[(size_t) i * 2], a[(size_t) i * 2 + 1]), q (b[(size_t) i * 2], b[(size_t) i * 2 + 1]); p *= q;
        a[(size_t) i * 2] = p.real(); a[(size_t) i * 2 + 1] = p.imag();
    }
    fft.performRealOnlyInverseTransform (a.data());
    Sample::Ptr s = new Sample(); s->audio.setSize (1, n); s->rate = r; s->name = "Made from your kick"; s->noteHz = kick.noteHz;
    auto* d = s->audio.getWritePointer (0); std::copy (a.begin(), a.begin() + n, d);
    IIRFilter f;
    auto run = [&] (IIRCoefficients c) { f.setCoefficients (c); f.reset(); f.processSamples (d, n); };
    run (IIRCoefficients::makeLowPass (r, 190)); run (IIRCoefficients::makeLowPass (r, 260)); run (IIRCoefficients::makeHighPass (r, 34));
    float pk = s->audio.getMagnitude (0, n); if (pk < 1e-9f) return {};
    for (int i = 0; i < n; ++i) d[i] = std::tanh (2.2f * d[i] / pk);
    s->audio.applyGain (.9f / s->audio.getMagnitude (0, n));
    return s;
}

//==============================================================================
void Engine::prepare (double rate, int block)
{
    sr = rate;
    dsp::ProcessSpec spec { rate, (uint32) jmax (1, block), 1 };
    tone.prepare (spec); tone.setType (dsp::StateVariableTPTFilterType::lowpass);
    lowCut.prepare (spec); lowCut.setType (dsp::StateVariableTPTFilterType::highpass); lowCut.setCutoffFrequency (28);
    for (auto& o : over)
    {
        o = std::make_unique<dsp::Oversampling<float>> (2, 1, dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
        o->initProcessing ((size_t) jmax (1, block));
    }
    reset();
}
void Engine::reset()
{
    for (auto& s : voices) for (auto& v : s) v.sample = nullptr;
    sinceKick = 10; duckNow = lfoNow = 1; compEnv = 0; tone.reset(); lowCut.reset();
    for (auto& o : over) if (o) o->reset();
}
bool Engine::active() const { for (auto& s : voices) for (auto& v : s) if (v.sample != nullptr) return true; return false; }

void Engine::start (const Sample::Ptr (&s)[numSlots], const Settings& p, float vel, double bpm, bool newBar)
{
    sinceKick = 0; tempo = jlimit (40.0, 300.0, bpm); duckTime = .06 * std::pow (30.0, p.recover) * 60.0 / tempo;
    for (int i = 0; i < numSlots; ++i)
    {
        auto& cur = voices[i][0];
        if (i == rumbleSlot && p.rumbleEachBar && ! p.rumbleIsFromKick && ! newBar && cur.sample != nullptr && cur.sample == s[i])
        { cur.age = 0; cur.vel = vel; continue; }      // a loop keeps rolling between kicks
        voices[i][1] = cur; voices[i][1].fadeStep = (float) (-1.0 / (sr * (i == rumbleSlot ? .012 : .004)));
        cur = {};
        if (s[i] == nullptr) continue;
        float semis = p.tune[i];
        if (i == kickSlot) semis += semitonesToKey (s[i]->noteHz, p.key);
        if (i == rumbleSlot)
            semis += p.rumbleIsFromKick && s[kickSlot] != nullptr ? semitonesToKey (s[kickSlot]->noteHz, p.key) + p.tune[kickSlot]
                                                                  : semitonesToKey (s[i]->noteHz, p.key);
        cur.sample = s[i]; cur.vel = vel; cur.inc = s[i]->rate / sr * std::pow (2.0, semis / 12.0);
        cur.loop = i == rumbleSlot && p.rumbleEachBar && ! p.rumbleIsFromKick;
    }
}

static inline float at (const float* d, int n, int i, bool loop)
{
    if (i < 0) return 0; if (i >= n) return loop ? d[i % n] : 0.f; return d[i];
}
const double Engine::lfoBeats[6] { 1, .5, 1 / 3., .25, 1 / 6., .125 };
float Engine::lfo (int shape, double phase)
{
    const float x = (float) (phase - std::floor (phase));
    switch (shape)
    {
        case 1:  return x;                       // rises through each cycle: pumps like a sidechain
        case 2:  return 1 - x;                   // falls
        case 3:  return x < .5f ? 1.f : 0.f;     // chops
        default: return .5f - .5f * std::cos (MathConstants<float>::twoPi * x);
    }
}

void Engine::render (AudioBuffer<float>& kick, AudioBuffer<float>& rumble, int start, int num, const Settings& p)
{
    const float k = (float) (1 - std::exp (-1.0 / (sr * .005))), kd = (float) (1 - std::exp (-1.0 / (sr * .0008)));
    float target[numSlots]; double hold[numSlots], fall[numSlots];
    for (int i = 0; i < numSlots; ++i)
    {
        target[i] = p.level[i] * p.level[i] * 1.5625f;
        hold[i] = .02 * std::pow (60.0, p.length[i]); fall[i] = .015 + hold[i] * .3;
        if (p.length[i] > .995f) hold[i] = 1e9;
    }
    const float cut = 60.f * std::pow (150.f, p.tone);
    const bool sweep = p.lfoDepth > 0 && p.lfoTarget == 1, pump = p.lfoDepth > 0 && p.lfoTarget == 0, open = p.tone > .995f && ! sweep;
    if (! sweep) tone.setCutoffFrequency (jmin ((float) sr * .45f, cut));
    const double wait = p.start * 15 / tempo, attack = .002 * std::pow (200.0, p.fadeIn), cycle = lfoBeats[jlimit (0, 5, p.lfoRate)], step = tempo / 60 / sr;
    // compressor: 3 ms in, then lets go at the chosen speed
    const float thr = Decibels::decibelsToGain (-30 * p.comp), slope = 1 - 1 / (1 + 5 * p.comp), makeup = std::pow (1 / thr, slope * .55f);
    const float cUp = (float) (1 - std::exp (-1 / (sr * .003))), cDown = (float) (1 - std::exp (-1 / (sr * .4 * std::pow (.05, p.compSpeed))));
    for (int n = start; n < start + num; ++n)
    {
        float L = 0, R = 0, rum = 0;
        for (int i = 0; i < numSlots; ++i)
        {
            lvl[i] += k * (target[i] - lvl[i]);
            for (auto& v : voices[i])
            {
                if (v.sample == nullptr) continue;
                double age = v.age;
                if (i == rumbleSlot)
                {
                    age -= wait;
                    v.gate += kd * ((age < 0 ? 0.f : (float) jmin (1.0, age / attack)) - v.gate);
                    if (age < 0 && ! v.loop) { v.age += 1 / sr; v.fade = jlimit (0.f, 1.f, v.fade + v.fadeStep); if (v.fadeStep < 0 && v.fade <= 0) v.sample = nullptr; continue; }
                }
                auto& a = v.sample->audio; const int len = a.getNumSamples();
                const int ip = (int) v.pos; const float f = (float) (v.pos - ip);
                float g = v.vel * v.fade * lvl[i] * (i == rumbleSlot ? v.gate : 1.f);
                if (age > hold[i]) g *= (float) std::exp (-(age - hold[i]) / fall[i]);
                float o[2] {};
                for (int c = 0; c < a.getNumChannels(); ++c)
                {
                    auto* d = a.getReadPointer (c);
                    float y0 = at (d, len, ip - 1, v.loop), y1 = at (d, len, ip, v.loop), y2 = at (d, len, ip + 1, v.loop), y3 = at (d, len, ip + 2, v.loop);
                    float c1 = .5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - .5f * y3, c3 = .5f * (y3 - y0) + 1.5f * (y1 - y2);
                    o[c] = (((c3 * f + c2) * f + c1) * f + y1) * g;
                }
                if (a.getNumChannels() == 1) o[1] = o[0];
                if (i == rumbleSlot) rum += .5f * (o[0] + o[1]); else { L += o[0]; R += o[1]; }
                v.pos += v.inc; v.age += 1 / sr; v.fade = jlimit (0.f, 1.f, v.fade + v.fadeStep);
                if (v.loop && v.pos >= len) v.pos -= len;
                if (v.pos >= len || (v.fadeStep < 0 && v.fade <= 0) || age > hold[i] + fall[i] * 12) v.sample = nullptr;
            }
        }
        const double q = sinceKick / duckTime; sinceKick += 1 / sr;
        const float dt = q < 3 ? 1.f - p.duck * (float) std::exp (-q * q * q) : 1.f;
        duckNow += kd * (dt - duckNow);
        const float w = p.lfoDepth > 0 ? lfo (p.lfoShape, beat / cycle) : 1.f; beat += step;
        if (sweep && (n & 15) == 0) tone.setCutoffFrequency (jlimit (40.f, (float) sr * .45f, cut * std::pow (2.f, p.lfoDepth * (w * 2 - 1) * 2.5f)));
        lfoNow += kd * ((pump ? 1 - p.lfoDepth * (1 - w) : 1.f) - lfoNow);
        float t = tone.processSample (0, rum); if (open) t = rum;
        rum = lowCut.processSample (0, t);
        if (p.comp > 0)
        {
            const float x = std::abs (rum); compEnv += (x > compEnv ? cUp : cDown) * (x - compEnv);
            rum *= makeup * (compEnv > thr ? std::pow (compEnv / thr, -slope) : 1.f);
        }
        rum *= duckNow * lfoNow;
        kick.addSample (0, n, L); kick.addSample (1, n, R);
        auto& to = p.split ? rumble : kick;
        to.addSample (0, n, rum); to.addSample (1, n, rum);
    }
    tone.snapToZero(); lowCut.snapToZero();
}
void Engine::finish (AudioBuffer<float>& bus, int which, int num, const Settings& p)
{
    dsp::AudioBlock<float> block (bus.getArrayOfWritePointers(), 2, (size_t) num);
    auto up = over[which]->processSamplesUp (block);
    const float g = 1 + 14 * p.drive * p.drive, wet = jmin (1.f, p.drive * 6), trim = std::pow (g, -.35f);
    auto co = [&] (double hz) { return (float) (1 - std::exp (-MathConstants<double>::twoPi * hz / (sr * 2))); };
    const float kHp = co (220), kLp = co (3800), kUp = co (900), kDown = co (9);
    for (size_t c = 0; c < 2; ++c)
    {
        auto* d = up.getChannelPointer (c);
        // Grit: the middle of the kick, smashed flat and laid back on top. It follows the kick's own shape, so the gaps stay clean.
        auto& env = gritEnv[which][c]; auto& hp = gritHp[which][c]; auto& lp = gritLp[which][c];
        if (p.grit > 0)
            for (size_t i = 0; i < up.getNumSamples(); ++i)
            {
                const float x = d[i]; hp += kHp * (x - hp); lp += kLp * ((x - hp) - lp);
                const float a = std::abs (x); env += (a > env ? kUp : kDown) * (a - env);
                d[i] = x + jlimit (-1.f, 1.f, lp * 30.f / (env + .02f) * env) * env * p.grit * p.grit * .9f;
            }
        if (wet > 0) for (size_t i = 0; i < up.getNumSamples(); ++i) d[i] += wet * (std::tanh (g * d[i]) * trim - d[i]);
        if (! (std::abs (env) > 1e-12f)) env = 0;
    }
    over[which]->processSamplesDown (block);
    // a soft ceiling, so wild settings get squashed rather than overloading the channel
    for (int c = 0; c < 2; ++c) { auto* d = bus.getWritePointer (c); for (int i = 0; i < num; ++i) if (const float x = std::abs (d[i]); x > .75f) d[i] = std::copysign (.75f + .2f * std::tanh ((x - .75f) / .2f), d[i]); }
    const float out = p.output * p.output * 1.5625f;
    for (int c = 0; c < 2; ++c) bus.applyGainRamp (c, 0, num, gainNow[which], out);
    gainNow[which] = out;
}
