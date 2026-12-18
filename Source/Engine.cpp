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
    s->lead = jmax (0, first - 8);
    a.applyGain (.9f / peak);
    s->noteHz = Sample::findNote (a, s->rate, s->lead);
    return s;
}
// Works out how many beats a loop holds, from a tempo in its name or else from its length
static void describe (Sample& s)
{
    const double secs = s.audio.getNumSamples() / s.rate; const auto low = s.name.toLowerCase();
    auto words = StringArray::fromTokens (low.replace ("bpm", " bpm "), " _-.()[]", ""); double named = 0;
    for (int i = 0; i < words.size(); ++i)
        if (words[i].containsOnly ("0123456789") && words[i].length() <= 3)
            if (const int v = words[i].getIntValue(); v >= 90 && v <= 200 && (named == 0 || words[i + 1] == "bpm")) named = v;
    if (named > 0)
    {
        const double b = secs * named / 60; s.beats = jmax (1, roundToInt (b));
        s.loopy = b > 1.9 && std::abs (b - s.beats) < .06 * jmax (1.0, b / 8);
        if (! s.loopy) named = 0;
    }
    if (named == 0) { s.beats = 1; while (s.beats < 128 && s.beats * 60.0 / secs < 100) s.beats *= 2; }
    if (low.contains ("loop") && secs > .7) s.loopy = true;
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
    if (s != nullptr) { s->name = name; s->path = path; s->fileBytes = bytes; describe (*s); }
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
    if (s != nullptr) { s->name = f.getFileNameWithoutExtension(); s->path = f.getFullPathName(); describe (*s); }
    return s;
}

// The note a kick settles on: skip the click and the pitch drop, then measure the tail.
float Sample::findNote (const AudioBuffer<float>& a, double rate, int lead)
{
    const int step = jmax (1, (int) (rate / 4000)); const double r = rate / step;
    const int n = jmin ((a.getNumSamples() - lead) / step, (int) (r * 1.2));
    if (n < (int) (r * .06)) return 0;
    std::vector<float> x ((size_t) n);
    const float k = (float) (1 - std::exp (-MathConstants<double>::twoPi * 220 / rate));
    float y1 = 0, y2 = 0, y3 = 0, peak = 0;
    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < step; ++j)
        {
            float v = 0; for (int c = 0; c < a.getNumChannels(); ++c) v += a.getSample (c, lead + i * step + j);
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
    const int nk = jmin (kick.audio.getNumSamples() - kick.lead, (int) (r * .6)), ni = (int) (r * 1.8), n = nk + ni;
    int order = 1; while ((1 << order) < n) ++order;
    const int size = 1 << order;
    std::vector<float> a ((size_t) size * 2, 0.f), b ((size_t) size * 2, 0.f);
    for (int i = 0; i < nk; ++i)
    {
        float v = 0; for (int c = 0; c < kick.audio.getNumChannels(); ++c) v += kick.audio.getSample (c, kick.lead + i);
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

// Warping: small overlapping slices are slid to where they line up best, so the length changes and the pitch doesn't.
Sample::Ptr Sample::stretch (const Sample& in, int frames)
{
    const int n = in.audio.getNumSamples(), ch = in.audio.getNumChannels(); if (n < 2000 || frames < 2000) return {};
    const int hop0 = (int) (in.rate * .032), count = jmax (1, (int) std::lround ((double) frames / hop0)), half = frames / count + 2, seek = (int) (in.rate * .014);
    std::vector<float> mid ((size_t) n); for (int i = 0; i < n; ++i) { float v = 0; for (int c = 0; c < ch; ++c) v += in.audio.getSample (c, i); mid[(size_t) i] = v; }
    auto wrap = [n] (int64 i) { i %= n; return (size_t) (i < 0 ? i + n : i); };
    Sample::Ptr s = new Sample(); s->audio.setSize (ch, frames); s->audio.clear(); std::vector<float> weight ((size_t) frames, 0.f);
    s->rate = in.rate; s->name = in.name; s->noteHz = in.noteHz; s->beats = in.beats; s->loopy = true;
    int64 prev = 0;
    for (int k = 0; k < count; ++k)
    {
        const int at = (int) ((int64) k * frames / count); int64 from = (int64) ((double) at * n / frames);
        if (k > 0)
        {
            const int64 want = prev + (at - (int) ((int64) (k - 1) * frames / count)); double best = -2; int64 pick = from;
            auto score = [&] (int64 p, int step) { double ab = 0, aa = 1e-9, bb = 1e-9; for (int i = 0; i < half; i += step) { const double x = mid[wrap (want + i)], y = mid[wrap (p + i)]; ab += x * y; aa += x * x; bb += y * y; } return ab / std::sqrt (aa * bb); };
            for (int d = -seek; d <= seek; d += 8) if (const double q = score (from + d, 8) - std::abs (d) * .08 / seek; q > best) { best = q; pick = from + d; }
            best = -2; const int64 near = pick; for (int d = -8; d <= 8; ++d) if (const double q = score (near + d, 3); q > best) { best = q; pick = near + d; }
            from = pick;
        }
        prev = from;
        for (int i = -half; i < half; ++i)
        {
            const float w = .5f + .5f * std::cos (MathConstants<float>::pi * i / half); const int o = ((at + i) % frames + frames) % frames; weight[(size_t) o] += w;
            for (int c = 0; c < ch; ++c) s->audio.addSample (c, o, w * in.audio.getSample (c, (int) wrap (from + i)));
        }
    }
    for (int c = 0; c < ch; ++c) for (int i = 0; i < frames; ++i) s->audio.setSample (c, i, s->audio.getSample (c, i) / jmax (.1f, weight[(size_t) i]));
    return s;
}

//============================================================================== key of a track
String KeyGuess::text() const
{
    if (root < 0) return {};
    static const int minorWheel[] { 5, 12, 7, 2, 9, 4, 11, 6, 1, 8, 3, 10 }, majorWheel[] { 8, 3, 10, 5, 12, 7, 2, 9, 4, 11, 6, 1 };
    return String (names[root]) + (minor ? " minor (" : " major (") + String (minor ? minorWheel[root] : majorWheel[root]) + (minor ? "A)" : "B)");
}
KeyGuess findKey (const File& f)
{
    KeyGuess out; std::unique_ptr<AudioFormatReader> r (formats().createReaderFor (f)); if (r == nullptr || r->lengthInSamples < r->sampleRate) return out;
    const int step = jmax (1, (int) (r->sampleRate / 11000)), order = 13, size = 1 << order; const double rate = r->sampleRate / step;
    const int64 take = jmin (r->lengthInSamples, (int64) (r->sampleRate * 120)), from = (r->lengthInSamples - take) / 2;
    dsp::FFT fft (order); dsp::WindowingFunction<float> win ((size_t) size, dsp::WindowingFunction<float>::hann);
    std::vector<float> x; x.reserve ((size_t) (take / step + 1)); AudioBuffer<float> b ((int) jmin (2u, r->numChannels), 65536); float lp = 0, lp2 = 0; int64 count = 0;
    const float k = (float) (1 - std::exp (-MathConstants<double>::twoPi * 2500 / r->sampleRate));
    for (int64 p = 0; p < take; p += 65536)
    {
        const int n = (int) jmin ((int64) 65536, take - p); if (! r->read (&b, 0, n, from + p, true, true)) break;
        for (int i = 0; i < n; ++i, ++count) { const float v = b.getSample (0, i) + b.getSample (b.getNumChannels() - 1, i); lp += k * (v - lp); lp2 += k * (lp - lp2); if (count % step == 0) x.push_back (lp2); }
    }
    double chroma[12] {}; std::vector<float> d ((size_t) size * 2);
    for (size_t p = 0; p + (size_t) size <= x.size() || p == 0; p += (size_t) size / 2)
    {
        std::fill (d.begin(), d.end(), 0.f); for (size_t i = 0; i < (size_t) size && p + i < x.size(); ++i) d[i] = x[p + i];
        win.multiplyWithWindowingTable (d.data(), (size_t) size); fft.performFrequencyOnlyForwardTransform (d.data());
        double frame[12] {}, sum = 1e-9;
        for (int i = 2; i < size / 2 - 1; ++i)
        {
            const double hz = i * rate / size; if (hz < 60 || hz > 2000) continue;
            if (d[(size_t) i] < d[(size_t) i - 1] || d[(size_t) i] < d[(size_t) i + 1]) continue;      // peaks only, so drums count for little
            const double l = d[(size_t) i - 1], m = d[(size_t) i], h = d[(size_t) i + 1], q = l - 2 * m + h, off = std::abs (q) > 1e-9 ? .5 * (l - h) / q : 0;
            const double note = 69 + 12 * std::log2 ((i + off) * rate / size / 440); const int pc = ((int) std::lround (note) % 12 + 12) % 12;
            const double v = std::sqrt (m) * (1 - 1.4 * std::abs (note - std::round (note))); frame[pc] += v; sum += v;
        }
        for (int i = 0; i < 12; ++i) chroma[i] += frame[i] / sum;
        if (p + (size_t) size > x.size()) break;
    }
    static const double maj[] { 6.35,2.23,3.48,2.33,4.38,4.09,2.52,5.19,2.39,3.66,2.29,2.88 }, mnr[] { 6.33,2.68,3.52,5.38,2.60,3.53,2.54,4.75,3.98,2.69,3.34,3.17 };
    double best = -2, second = -2;
    for (int t = 0; t < 24; ++t)
    {
        auto* pr = t < 12 ? mnr : maj; double ma = 0, mb = 0, ab = 0, aa = 1e-12, bb = 1e-12; for (int i = 0; i < 12; ++i) { ma += chroma[i] / 12; mb += pr[i] / 12; }
        for (int i = 0; i < 12; ++i) { const double u = chroma[(i + t) % 12] - ma, v = pr[i] - mb; ab += u * v; aa += u * u; bb += v * v; }
        const double c = ab / std::sqrt (aa * bb);
        if (c > best) { second = best; best = c; out.root = t % 12; out.minor = t < 12; } else if (c > second) second = c;
    }
    out.sure = (float) (best < .4 ? 0 : jlimit (0.0, 1.0, (best - second) * 8)); if (best < .25) out.root = -1;
    return out;
}

//============================================================================== eq
void Biquad::set (int type, double hz, double q, double db, double rate)
{
    const double w = MathConstants<double>::twoPi * jmin (hz, rate * .49) / rate, c = std::cos (w), al = std::sin (w) / (2 * q), A = std::pow (10, db / 40), r = 2 * std::sqrt (A) * al; double B0, B1, B2, A0, A1, A2;
    switch (type)
    {
        case 0:  B0 = (1 + c) / 2; B1 = -(1 + c); B2 = B0; A0 = 1 + al; A1 = -2 * c; A2 = 1 - al; break;
        case 4:  B0 = (1 - c) / 2; B1 = 1 - c; B2 = B0; A0 = 1 + al; A1 = -2 * c; A2 = 1 - al; break;
        case 1:  B0 = A * ((A + 1) - (A - 1) * c + r); B1 = 2 * A * ((A - 1) - (A + 1) * c); B2 = A * ((A + 1) - (A - 1) * c - r); A0 = (A + 1) + (A - 1) * c + r; A1 = -2 * ((A - 1) + (A + 1) * c); A2 = (A + 1) + (A - 1) * c - r; break;
        case 3:  B0 = A * ((A + 1) + (A - 1) * c + r); B1 = -2 * A * ((A - 1) + (A + 1) * c); B2 = A * ((A + 1) + (A - 1) * c - r); A0 = (A + 1) - (A - 1) * c + r; A1 = 2 * ((A - 1) - (A + 1) * c); A2 = (A + 1) - (A - 1) * c - r; break;
        default: B0 = 1 + al * A; B1 = -2 * c; B2 = 1 - al * A; A0 = 1 + al / A; A1 = -2 * c; A2 = 1 - al / A; break;
    }
    b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0); a1 = (float) (A1 / A0); a2 = (float) (A2 / A0);
}
double Biquad::gainAt (double hz, double rate) const
{
    const std::complex<double> z = std::polar (1.0, -MathConstants<double>::twoPi * hz / rate), z2 = z * z;
    return std::abs (((double) b0 + (double) b1 * z + (double) b2 * z2) / (1.0 + (double) a1 * z + (double) a2 * z2));
}
void Eq::set (const EqBands& e, double rate)
{
    if (ready && std::equal (e.v, e.v + 8, last.v)) return;
    ready = true; last = e; auto& v = e.v;
    on[0] = v[0] > 20.5f; on[1] = std::abs (v[1]) > .05f; on[2] = std::abs (v[3]) > .05f; on[3] = std::abs (v[5]) > .05f; on[4] = v[7] < 19900;
    band[0].set (0, v[0], .707, 0, rate); band[1].set (1, v[2], .707, v[1], rate); band[2].set (2, v[4], .9, v[3], rate); band[3].set (3, v[6], .707, v[5], rate); band[4].set (4, v[7], .707, 0, rate);
    for (int i = 0; i < 5; ++i) if (! on[i]) for (auto& z : band[i].z) z[0] = z[1] = 0;
}

float semitonesFor (int slot, const Sample& s, const Sample* kick, const Settings& p)
{
    float t = p.tune[slot];
    if (slot == kickSlot) t += semitonesToKey (s.noteHz, p.key);
    if (slot == rumbleSlot) t += p.rumbleIsFromKick && kick != nullptr ? semitonesToKey (kick->noteHz, p.key) + p.tune[kickSlot] : semitonesToKey (s.noteHz, p.key);
    return t;
}

//==============================================================================
void Engine::prepare (double rate, int block)
{
    sr = rate;
    dsp::ProcessSpec spec { rate, (uint32) jmax (1, block), 2 };
    tone.prepare (spec); tone.setType (dsp::StateVariableTPTFilterType::lowpass);
    lowCut.prepare (spec); lowCut.setType (dsp::StateVariableTPTFilterType::highpass); lowCut.setCutoffFrequency (28);
    for (auto& e : eqs) e.ready = false;
    sideHz = -1;
    for (auto& o : over)
    {
        o = std::make_unique<dsp::Oversampling<float>> (2, 1, dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
        o->initProcessing ((size_t) jmax (1, block));
    }
    reset();
}
void Engine::reset()
{
    for (auto& s : voices) for (auto& v : s) v = {};
    for (auto& e : eqs) e.clear();
    sinceKick = 10; duckNow = lfoNow = 1; compEnv = 0; tone.reset(); lowCut.reset();
    for (auto& o : over) if (o) o->reset();
}
void Engine::stopLoops() { for (auto& s : voices) for (auto& v : s) if (v.loop) v.fadeStep = (float) (-1 / (sr * .012)); }
bool Engine::active() const { for (auto& s : voices) for (auto& v : s) if (v.sample != nullptr) return true; return false; }

void Engine::start (const Sounds& in, const Settings& p, float vel, double bpm)
{
    sinceKick = 0; tempo = jlimit (40.0, 300.0, bpm); duckTime = p.duckTime() * 60.0 / tempo;
    for (int i = 0; i < numSlots; ++i)
    {
        auto& cur = voices[i][0]; const bool loop = p.loops (i) && in.s[i] != nullptr;
        const Sample::Ptr play = loop && in.warped[i] != nullptr ? in.warped[i] : in.s[i];
        const int beats = loop ? (p.beats[i] > 0 ? p.beats[i] : in.s[i]->beats) : 0;
        double where = 0;
        if (loop)
        {
            const double len = play->audio.getNumSamples(), phase = beat / beats; where = (phase - std::floor (phase)) * len;
            if (cur.loop && cur.sample == play && cur.beats == beats && cur.fadeStep >= 0)
            {
                double off = std::abs (cur.pos - where); off = jmin (off, len - off);
                cur.inc = len / (beats * 60 / tempo * sr);
                if (off < .004 * play->rate) { cur.age = 0; cur.vel = vel; continue; }     // still in time: let it roll
            }
        }
        voices[i][1] = cur; voices[i][1].fadeStep = (float) (-1.0 / (sr * (i == rumbleSlot || cur.loop ? .012 : .004)));
        cur = {};
        if (play == nullptr) continue;
        cur.sample = play; cur.vel = vel; cur.loop = loop; cur.beats = beats;
        if (loop) { cur.pos = where; cur.inc = play->audio.getNumSamples() / (beats * 60 / tempo * sr); if (where > 1) { cur.fade = 0; cur.fadeStep = (float) (1 / (sr * .003)); } }
        else { cur.pos = play->lead; cur.inc = play->rate / sr * std::pow (2.0, semitonesFor (i, *play, in.s[kickSlot].get(), p) / 12.0); }
    }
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

static inline float at (const float* d, int n, int i, bool loop)
{
    if (i < 0) return loop ? d[i + n] : 0; if (i >= n) return loop ? d[i % n] : 0.f; return d[i];
}
void Engine::render (AudioBuffer<float>& kick, AudioBuffer<float>& rumble, int start, int num, const Settings& p)
{
    const float k = (float) (1 - std::exp (-1.0 / (sr * .005))), kd = (float) (1 - std::exp (-1.0 / (sr * .0008)));
    float target[numSlots]; double hold[numSlots], fall[numSlots]; bool eqOn[numSlots];
    for (int i = 0; i < numSlots; ++i)
    {
        target[i] = p.level[i] * p.level[i] * 1.5625f;
        hold[i] = .02 * std::pow (60.0, p.length[i]); fall[i] = .015 + hold[i] * .3;
        if (p.length[i] > .995f) hold[i] = 1e9;
        eqs[i].set (p.eq[i], sr); eqOn[i] = eqs[i].any();
    }
    const double bar = 4.1 * 60 / tempo;      // a loop stops if no kick has come for a bar
    const float cut = 60.f * std::pow (150.f, p.tone);
    const bool sweep = p.lfoDepth > 0 && p.lfoTarget == 1, pump = p.lfoDepth > 0 && p.lfoTarget == 0, open = p.tone > .995f && ! sweep;
    if (! sweep) tone.setCutoffFrequency (jmin ((float) sr * .45f, cut));
    const double wait = p.start * 15 / tempo, attack = .002 * std::pow (200.0, p.fadeIn), cycle = lfoBeats[jlimit (0, 5, p.lfoRate)], step = tempo / 60 / sr;
    // compressor: 3 ms in, then lets go at the chosen speed
    const float thr = p.compThreshold(), slope = p.compSlope(), makeup = p.compMakeup();
    const float cUp = (float) (1 - std::exp (-1 / (sr * .003))), cDown = (float) (1 - std::exp (-1 / (sr * .4 * std::pow (.05, p.compSpeed))));
    auto& to = p.split ? rumble : kick;
    for (int n = start; n < start + num; ++n)
    {
        float out[2] {}, rum[2] {};
        for (int i = 0; i < numSlots; ++i)
        {
            lvl[i] += k * (target[i] - lvl[i]); float mix[2] {};
            for (auto& v : voices[i])
            {
                if (v.sample == nullptr) continue;
                double age = v.age;
                if (i == rumbleSlot)
                {
                    age -= wait;
                    v.gate += kd * ((age < 0 ? 0.f : v.loop && p.fadeIn <= 0 && wait <= 0 ? 1.f : (float) jmin (1.0, age / attack)) - v.gate);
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
                mix[0] += o[0]; mix[1] += o[1];
                v.pos += v.inc; v.age += 1 / sr; v.fade = jlimit (0.f, 1.f, v.fade + v.fadeStep);
                if (v.loop) { while (v.pos >= len) v.pos -= len; if (v.age > bar && v.fadeStep >= 0) v.fadeStep = (float) (-1 / (sr * .02)); if (v.fadeStep < 0 && v.fade <= 0) v.sample = nullptr; }
                else if (v.pos >= len || (v.fadeStep < 0 && v.fade <= 0) || age > hold[i] + fall[i] * 12) v.sample = nullptr;
            }
            if (p.mono[i]) mix[0] = mix[1] = .5f * (mix[0] + mix[1]);
            if (eqOn[i]) for (int b = 0; b < 5; ++b) if (eqs[i].on[b]) { mix[0] = eqs[i].band[b].run (0, mix[0]); mix[1] = eqs[i].band[b].run (1, mix[1]); }
            auto* dest = i == rumbleSlot ? rum : out; dest[0] += mix[0]; dest[1] += mix[1];
        }
        const double q = sinceKick / duckTime; sinceKick += 1 / sr;
        const float dt = q < 3 ? 1.f - p.duck * (float) std::exp (-q * q * q) : 1.f;
        duckNow += kd * (dt - duckNow);
        const float w = p.lfoDepth > 0 ? lfo (p.lfoShape, beat / cycle) : 1.f; beat += step;
        if (sweep && (n & 15) == 0) tone.setCutoffFrequency (jlimit (40.f, (float) sr * .45f, cut * std::pow (2.f, p.lfoDepth * (w * 2 - 1) * 2.5f)));
        lfoNow += kd * ((pump ? 1 - p.lfoDepth * (1 - w) : 1.f) - lfoNow);
        for (int c = 0; c < 2; ++c) { float t = tone.processSample (c, rum[c]); if (open) t = rum[c]; rum[c] = lowCut.processSample (c, t); }
        float g = duckNow * lfoNow;
        const float x = jmax (std::abs (rum[0]), std::abs (rum[1])); compEnv += (x > compEnv ? cUp : cDown) * (x - compEnv);
        if (p.comp > 0) g *= makeup * (compEnv > thr ? std::pow (compEnv / thr, -slope) : 1.f);
        for (int c = 0; c < 2; ++c) { kick.addSample (c, n, out[c]); to.addSample (c, n, rum[c] * g); }
    }
    tone.snapToZero(); lowCut.snapToZero();
    for (auto& e : eqs) for (auto& b : e.band) for (auto& z : b.z) for (auto& y : z) if (! (std::abs (y) > 1e-15f)) y = 0;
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
    // keep the bottom in the middle: only the stereo difference is filtered, so the rest is untouched
    if (p.allMono) for (int i = 0; i < num; ++i) { const float m = .5f * (bus.getSample (0, i) + bus.getSample (1, i)); bus.setSample (0, i, m); bus.setSample (1, i, m); }
    else if (p.monoBelow > 19)
    {
        if (sideHz != p.monoBelow) { sideHz = p.monoBelow; for (auto& w : side) for (auto& b : w) b.set (0, sideHz, .707, 0, sr); }
        auto *l = bus.getWritePointer (0), *r = bus.getWritePointer (1);
        for (int i = 0; i < num; ++i) { const float m = .5f * (l[i] + r[i]), d = side[which][1].run (0, side[which][0].run (0, .5f * (l[i] - r[i]))); l[i] = m + d; r[i] = m - d; }
    }
    // a soft ceiling, so wild settings get squashed rather than overloading the channel
    for (int c = 0; c < 2; ++c) { auto* d = bus.getWritePointer (c); for (int i = 0; i < num; ++i) if (const float x = std::abs (d[i]); x > .75f) d[i] = std::copysign (.75f + .2f * std::tanh ((x - .75f) / .2f), d[i]); }
    const float out = p.output * p.output * 1.5625f;
    for (int c = 0; c < 2; ++c) bus.applyGainRamp (c, 0, num, gainNow[which], out);
    gainNow[which] = out;
}
