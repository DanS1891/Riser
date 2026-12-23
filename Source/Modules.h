// The effects that go in the slots. Each takes up to three settings, 0 to 1, from its curves
#pragma once
#include "Dsp.h"
#include <memory>
#include <random>

namespace rr
{
using namespace vfx;
struct Ctx { float sr = 48000; double bpm = 150, ppq = 0; bool tail = false; };   // tail: Tension is back at zero and only the tails are left

struct Module
{
    virtual ~Module() = default;
    virtual void prepare (double sr) = 0;
    virtual void reset() = 0;
    // p: the three settings for this piece. ppq is where it starts
    virtual void process (float* L, float* R, int n, const float* p, const Ctx& c) = 0;
    virtual bool makesSound() const { return false; }   // the noise riser plays without any input, so it stays quiet in the tails
};

struct Kind { const char* name; const char* what; int count; const char* params[3]; float from[3], to[3]; };
// what each slot can be, and where its curves start and end when it is put in
inline const Kind kinds[] = {
    { "Empty",        "Nothing",                                   0, { "", "", "" },                      { 0, 0, 0 },      { 0, 0, 0 } },
    { "Low cut",      "Takes away the low end as it rises",        2, { "Cutoff", "Resonance", "" },       { 0, 0.1f, 0 },   { 0.75f, 0.45f, 0 } },
    { "High cut",     "Makes it darker",                           2, { "Cutoff", "Resonance", "" },       { 0, 0.1f, 0 },   { 0.6f, 0.3f, 0 } },
    { "Reverb",       "Space that grows",                          3, { "Size", "Mix", "Tone" },           { 0.4f, 0, 0.6f }, { 0.95f, 0.75f, 0.4f } },
    { "Delay",        "Echoes in time with the song",              3, { "Time", "Feedback", "Mix" },       { 0.6f, 0.2f, 0 }, { 0.3f, 0.75f, 0.6f } },
    { "Gate",         "Chops it in time",                          3, { "Rate", "Depth", "Hardness" },     { 0.25f, 0, 0.3f }, { 0.75f, 1, 0.8f } },
    { "Stutter",      "Repeats a slice, faster and faster",        2, { "Rate", "Mix", "" },               { 0, 0, 0 },      { 1, 0.8f, 0 } },
    { "Flanger",      "Sweeping jet sound",                        3, { "Speed", "Depth", "Mix" },         { 0.2f, 0.2f, 0 }, { 0.7f, 0.9f, 0.6f } },
    { "Noise riser",  "White noise that sweeps up",                3, { "Level", "Brightness", "Width" },  { 0, 0.1f, 0.5f }, { 0.7f, 1, 1 } },
    { "Pitch up",     "Shifts it up, up to an octave",             2, { "Semitones", "Mix", "" },          { 0, 0, 0 },      { 1, 0.6f, 0 } },
    { "Granular",     "Breaks it into tiny grains",                3, { "Grain size", "Spray", "Mix" },    { 0.6f, 0.1f, 0 }, { 0.2f, 0.8f, 0.7f } },
    { "Bitcrush",     "Digital grit",                              3, { "Bits", "Downsample", "Mix" },     { 0, 0, 0 },      { 0.7f, 0.6f, 0.8f } },
    { "Distortion",   "Drives it harder",                          3, { "Drive", "Tone", "Mix" },          { 0, 0.5f, 0 },   { 0.8f, 0.7f, 0.9f } },
    { "Width",        "Narrower or wider, and quieter",            2, { "Width", "Volume", "" },           { 0.5f, 1, 0 },   { 1, 0.8f, 0 } },
};
constexpr int kindCount = (int) (sizeof (kinds) / sizeof (kinds[0]));

namespace mods
{
inline float beatsOf (float v, std::initializer_list<float> steps) { const int i = std::clamp ((int) (v * (float) steps.size()), 0, (int) steps.size() - 1); return *(steps.begin() + i); }

struct Cut : Module
{
    bool high; Biquad f[2]; float last = -1, lastQ = -1, sr = 48000; explicit Cut (bool h) : high (h) {}
    void prepare (double r) override { sr = (float) r; reset(); }
    void reset() override { f[0].clear(); f[1].clear(); last = -1; }
    void process (float* L, float* R, int n, const float* p, const Ctx&) override
    {
        const float hz = high ? 20000 * std::pow (0.004f, p[0]) : 20 * std::pow (600.0f, p[0]), q = 0.7f + p[1] * p[1] * 9;
        if (std::abs (hz - last) > 0.1f || q != lastQ) { for (auto& x : f) x.set (high ? Biquad::low : Biquad::high, hz, q, sr); last = hz; lastQ = q; }
        if (! high && p[0] < 0.001f) return; if (high && p[0] < 0.001f) return;
        for (int i = 0; i < n; ++i) { L[i] = f[0].run (L[i]); R[i] = f[1].run (R[i]); }
    }
};

struct Verb : Module
{
    Reverb r; float sr = 48000;
    void prepare (double s) override { sr = (float) s; r.prepare (s); }
    void reset() override { r.clear(); }
    void process (float* L, float* R, int n, const float* p, const Ctx&) override
    {
        r.set (0.3f + p[0] * 0.7f, 0.8f + p[0] * p[0] * 5.2f, 0.8f - p[2] * 0.7f); const float wet = p[1], dry = 1 - p[1] * p[1] * 0.6f;
        for (int i = 0; i < n; ++i) { float a, b; r.run (L[i], R[i], a, b); L[i] = L[i] * dry + a * wet * 1.4f; R[i] = R[i] * dry + b * wet * 1.4f; }
    }
};

struct Delay : Module
{
    Echo e; float sr = 48000;
    void prepare (double s) override { sr = (float) s; e.prepare (s); }
    void reset() override { e.clear(); }
    void process (float* L, float* R, int n, const float* p, const Ctx& c) override
    {
        const float beats = beatsOf (1 - p[0], { 0.125f, 0.25f, 0.375f, 0.5f, 0.75f, 1.0f, 2.0f });
        e.set (beats * 60 / (float) c.bpm * sr, p[1] * 0.92f, 2500 + 6000 * (1 - p[1]));
        for (int i = 0; i < n; ++i) { float a, b; e.run (L[i], R[i], a, b); L[i] += a * p[2] * 1.2f; R[i] += b * p[2] * 1.2f; }
    }
};

struct Gate : Module
{
    float g = 1, sr = 48000;
    void prepare (double s) override { sr = (float) s; }
    void reset() override { g = 1; }
    void process (float* L, float* R, int n, const float* p, const Ctx& c) override
    {
        const float step = beatsOf (p[0], { 1.0f, 0.5f, 0.25f, 0.125f, 0.0625f }), open = 0.5f - p[2] * 0.3f, slide = 1 - std::exp (-1 / ((0.004f - p[2] * 0.0035f) * sr));
        for (int i = 0; i < n; ++i)
        {
            const double b = c.ppq + (double) i * c.bpm / 60 / sr; const float f = (float) std::fmod (b / step, 1.0);
            g += ((f < open ? 1.0f : 1 - p[1]) - g) * slide; L[i] *= g; R[i] *= g;
        }
    }
};

// keeps the last slice and plays it again, on the grid
struct Stutter : Module
{
    Line l, r; float sr = 48000; int cap = 0, len = 1, at = 0; double lastSlot = -1; bool live = true;
    void prepare (double s) override { sr = (float) s; l.size ((int) (sr * 2.2f)); r.size ((int) (sr * 2.2f)); reset(); }
    void reset() override { l.clear(); r.clear(); lastSlot = -1; at = 0; }
    void process (float* L, float* R, int n, const float* p, const Ctx& c) override
    {
        const float step = beatsOf (p[0], { 0.5f, 0.25f, 0.125f, 0.0625f, 0.03125f }); len = std::max (32, (int) (step * 60 / c.bpm * sr));
        for (int i = 0; i < n; ++i)
        {
            l.push (L[i]); r.push (R[i]);
            const double b = c.ppq + (double) i * c.bpm / 60 / sr, slot = std::floor (b / step);
            if (slot != lastSlot) { lastSlot = slot; at = 0; }
            // every other slice repeats the one before
            const bool rep = ((long long) slot & 1) == 1 && p[1] > 0.001f; const int back = len + at; ++at;
            const float e = std::min (1.0f, std::min ((float) at, (float) (len - at)) / 64.0f);
            if (rep && back < l.mask) { L[i] += (l.at (len) - L[i]) * p[1] * std::max (0.0f, e); R[i] += (r.at (len) - R[i]) * p[1] * std::max (0.0f, e); }
        }
    }
};

struct Flanger : Module
{
    Line l, r; float sr = 48000, ph = 0, fbL = 0, fbR = 0;
    void prepare (double s) override { sr = (float) s; l.size ((int) (sr * 0.03f)); r.size ((int) (sr * 0.03f)); reset(); }
    void reset() override { l.clear(); r.clear(); fbL = fbR = 0; }
    void process (float* L, float* R, int n, const float* p, const Ctx&) override
    {
        const float hz = 0.05f + p[0] * p[0] * 4, depth = sr * 0.0005f + p[1] * sr * 0.006f, fb = 0.3f + p[1] * 0.5f;
        for (int i = 0; i < n; ++i)
        {
            ph += hz / sr; ph -= std::floor (ph);
            const float a = sr * 0.0007f + depth * (0.5f + 0.5f * std::sin (2 * pi * ph)), b = sr * 0.0007f + depth * (0.5f + 0.5f * std::sin (2 * pi * ph + 1.6f));
            l.push (L[i] + fbL * fb); r.push (R[i] + fbR * fb); fbL = l.frac (a); fbR = r.frac (b);
            L[i] += fbL * p[2]; R[i] += fbR * p[2];
        }
    }
};

struct Noise : Module
{
    Biquad bl, br, hl, hr; std::minstd_rand rnd { 7 }; float sr = 48000, last = -1;
    bool makesSound() const override { return true; }
    void prepare (double s) override { sr = (float) s; reset(); }
    void reset() override { bl.clear(); br.clear(); hl.clear(); hr.clear(); last = -1; }
    void process (float* L, float* R, int n, const float* p, const Ctx& c) override
    {
        if (c.tail || p[0] < 0.001f) return; const float hz = 300 * std::pow (40.0f, p[1]);
        if (std::abs (hz - last) > 1) { bl.set (Biquad::band, hz, 1.2f, sr); br.set (Biquad::band, hz * 1.07f, 1.2f, sr); hl.set (Biquad::high, 150, 0.7f, sr); hr.set (Biquad::high, 150, 0.7f, sr); last = hz; }
        const float g = p[0] * p[0] * 0.5f;
        for (int i = 0; i < n; ++i)
        {
            const float a = (float) rnd() / (float) rnd.max() * 2 - 1, b = (float) rnd() / (float) rnd.max() * 2 - 1, m = (a + b) * 0.5f;
            const float x = m + (a - m) * p[2], y = m + (b - m) * p[2];
            L[i] += hl.run (bl.run (x)) * g * 3; R[i] += hr.run (br.run (y)) * g * 3;
        }
    }
};

struct Pitch : Module
{
    Shifter l, r;
    void prepare (double s) override { l.prepare (s); r.prepare (s); }
    void reset() override { l.clear(); r.clear(); }
    void process (float* L, float* R, int n, const float* p, const Ctx&) override
    {
        l.ratio = r.ratio = std::pow (2.0f, std::round (p[0] * 12) / 12); if (p[1] < 0.001f) { for (int i = 0; i < n; ++i) { l.run (L[i]); r.run (R[i]); } return; }
        for (int i = 0; i < n; ++i) { const float a = l.run (L[i]), b = r.run (R[i]); L[i] += (a - L[i]) * p[1]; R[i] += (b - R[i]) * p[1]; }
    }
};

// grains read from the last second, at random places
struct Grains : Module
{
    Line l, r; float sr = 48000; std::minstd_rand rnd { 3 };
    struct G { float pos = 0, step = 1; int left = 0, size = 1; } g[8]; int next = 0;
    void prepare (double s) override { sr = (float) s; l.size ((int) (sr * 1.2f)); r.size ((int) (sr * 1.2f)); reset(); }
    void reset() override { l.clear(); r.clear(); for (auto& x : g) x.left = 0; next = 0; }
    float rand1() { return (float) rnd() / (float) rnd.max(); }
    void process (float* L, float* R, int n, const float* p, const Ctx&) override
    {
        const int size = std::max (64, (int) (sr * (0.01f + p[0] * 0.19f))), gap = std::max (16, size / 4);
        for (int i = 0; i < n; ++i)
        {
            l.push (L[i]); r.push (R[i]);
            if (--next <= 0)
            {
                next = gap; for (auto& x : g) if (x.left <= 0) { x.size = size; x.left = size; x.pos = (float) size + rand1() * p[1] * sr * 0.9f; x.step = rand1() < p[1] * 0.4f ? (rand1() < 0.5f ? -1.0f : 1.0f) * 0.0f + 1 : 1; break; }
            }
            float a = 0, b = 0;
            for (auto& x : g) if (x.left > 0)
            {
                const float ph = 1 - (float) x.left / (float) x.size, w = std::sin (pi * ph);
                a += l.frac (std::min ((float) l.mask - 4, x.pos)) * w; b += r.frac (std::min ((float) r.mask - 4, x.pos)) * w; --x.left;
            }
            a *= 0.55f; b *= 0.55f; L[i] += (a - L[i]) * p[2]; R[i] += (b - R[i]) * p[2];
        }
    }
};

struct Crush : Module
{
    float hl = 0, hr = 0; int count = 0;
    void prepare (double) override {}
    void reset() override { hl = hr = 0; count = 0; }
    void process (float* L, float* R, int n, const float* p, const Ctx&) override
    {
        if (p[2] < 0.001f) return; const float levels = std::pow (2.0f, 16 - p[0] * 13); const int hold = 1 + (int) (p[1] * p[1] * 40);
        for (int i = 0; i < n; ++i)
        {
            if (++count >= hold) { count = 0; hl = std::round (L[i] * levels) / levels; hr = std::round (R[i] * levels) / levels; }
            L[i] += (hl - L[i]) * p[2]; R[i] += (hr - R[i]) * p[2];
        }
    }
};

struct Drive : Module
{
    Biquad tl, tr; float last = -1, sr = 48000;
    void prepare (double s) override { sr = (float) s; reset(); }
    void reset() override { tl.clear(); tr.clear(); last = -1; }
    void process (float* L, float* R, int n, const float* p, const Ctx&) override
    {
        if (p[2] < 0.001f) return; const float hz = 1500 * std::pow (10.0f, p[1]); if (std::abs (hz - last) > 1) { tl.set (Biquad::low, hz, 0.7f, sr); tr.set (Biquad::low, hz, 0.7f, sr); last = hz; }
        const float d = 1 + p[0] * p[0] * 40, comp = 1 / std::tanh (d * 0.5f) * 0.5f;
        for (int i = 0; i < n; ++i) { const float a = tl.run (std::tanh (L[i] * d) * comp), b = tr.run (std::tanh (R[i] * d) * comp); L[i] += (a - L[i]) * p[2]; R[i] += (b - R[i]) * p[2]; }
    }
};

struct Width : Module
{
    void prepare (double) override {}
    void reset() override {}
    void process (float* L, float* R, int n, const float* p, const Ctx&) override
    {
        const float w = p[0] * 2, g = db (-30 * (1 - p[1]));
        for (int i = 0; i < n; ++i) { const float m = (L[i] + R[i]) * 0.5f, s = (L[i] - R[i]) * 0.5f * w; L[i] = (m + s) * g; R[i] = (m - s) * g; }
    }
};
}

inline std::unique_ptr<Module> makeModule (int kind)
{
    using namespace mods;
    switch (kind)
    {
        case 1: return std::make_unique<Cut> (false); case 2: return std::make_unique<Cut> (true); case 3: return std::make_unique<Verb>();
        case 4: return std::make_unique<Delay>(); case 5: return std::make_unique<Gate>(); case 6: return std::make_unique<Stutter>();
        case 7: return std::make_unique<Flanger>(); case 8: return std::make_unique<Noise>(); case 9: return std::make_unique<Pitch>();
        case 10: return std::make_unique<Grains>(); case 11: return std::make_unique<Crush>(); case 12: return std::make_unique<Drive>();
        case 13: return std::make_unique<Width>(); default: return {};
    }
}
}
