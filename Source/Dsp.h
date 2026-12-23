// The building blocks of the sound: a reverb, an echo, an octave shifter, a backwards player and filters.
// Everything is set up in prepare() and nothing allocates while it plays.
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <vector>
#include <array>
#include <algorithm>

namespace vfx
{
constexpr float pi = 3.14159265358979f;

// One RBJ filter, enough for low cut, high cut and band pass
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    enum Kind { low, high, band };
    void set (Kind k, float hz, float q, float sr)
    {
        hz = std::clamp (hz, 10.0f, sr * 0.45f);
        const float w = 2 * pi * hz / sr, c = std::cos (w), a = std::sin (w) / (2 * q), n = 1 / (1 + a);
        if (k == low)  { b0 = (1 - c) / 2 * n; b1 = (1 - c) * n; b2 = b0; }
        if (k == high) { b0 = (1 + c) / 2 * n; b1 = -(1 + c) * n; b2 = b0; }
        if (k == band) { b0 = a * n; b1 = 0; b2 = -a * n; }
        a1 = -2 * c * n; a2 = (1 - a) * n;
    }
    float run (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void clear() { z1 = z2 = 0; }
};

// A smooth line of samples that can be read a fraction of a sample back
struct Line
{
    std::vector<float> d; int w = 0, mask = 0;
    void size (int n) { int p = 1; while (p < n + 4) p <<= 1; d.assign ((size_t) p, 0.0f); mask = p - 1; w = 0; }
    void push (float x) { d[(size_t) w] = x; w = (w + 1) & mask; }
    float at (int back) const { return d[(size_t) ((w - 1 - back) & mask)]; }
    float frac (float back) const { const int i = (int) back; const float f = back - (float) i; return at (i) + (at (i + 1) - at (i)) * f; }
    void clear() { std::fill (d.begin(), d.end(), 0.0f); }
};

// An 8 line feedback reverb. size stretches the room, decay is in seconds, damp darkens the tail.
// freeze holds whatever is in it for as long as you like
struct Reverb
{
    std::array<Line, 8> lines; std::array<float, 8> len {}, gain {}, lp {};
    std::array<Line, 4> diff; std::array<int, 4> dlen {};
    float sr = 48000, damp = 0.3f, size = 0.7f, decay = 2.5f; bool freeze = false; int maxLen = 1;
    static constexpr float inject[8] = { 0.5f, -0.45f, 0.4f, 0.55f, -0.5f, 0.45f, -0.4f, 0.5f };
    static constexpr float base[8] = { 1557, 1617, 1491, 1422, 1277, 1356, 1188, 1116 };

    void prepare (double rate)
    {
        sr = (float) rate; const float k = sr / 44100.0f;
        maxLen = (int) (2000 * k * 2.2f) + 8;
        for (auto& l : lines) l.size (maxLen);
        const int dl[4] = { 142, 107, 379, 277 };
        for (int i = 0; i < 4; ++i) { dlen[(size_t) i] = (int) (dl[i] * k); diff[(size_t) i].size (dlen[(size_t) i] + 2); }
        set (size, decay, damp); clear();
    }
    void set (float sz, float seconds, float dmp)
    {
        size = sz; decay = std::max (0.1f, seconds); damp = std::clamp (dmp, 0.0f, 0.95f);
        const float k = sr / 44100.0f * (0.35f + 1.8f * size);
        for (size_t i = 0; i < 8; ++i)
        {
            len[i] = std::min ((float) maxLen - 4, base[i] * k);
            gain[i] = std::pow (10.0f, -3.0f * len[i] / (decay * sr));
        }
    }
    void clear() { for (auto& l : lines) l.clear(); for (auto& l : diff) l.clear(); lp.fill (0); }
    // stereo in, wet stereo out
    void run (float inL, float inR, float& outL, float& outR)
    {
        float x = freeze ? 0.0f : (inL + inR) * 0.5f;
        for (size_t i = 0; i < 4; ++i)       // smears the start so it doesn't flutter
        {
            const float d = diff[i].at (dlen[i] - 1), y = -0.6f * x + d;
            diff[i].push (x + 0.6f * y); x = y;
        }
        std::array<float, 8> s;
        for (size_t i = 0; i < 8; ++i) s[i] = lines[i].frac (len[i] - 1);
        outL = (s[0] - s[2] + s[4] - s[6]) * 0.35f; outR = (s[1] - s[3] + s[5] - s[7]) * 0.35f;
        // mix every line into every other (a Hadamard matrix), which keeps the energy the same
        for (int h = 1; h < 8; h <<= 1)
            for (int i = 0; i < 8; i += h * 2)
                for (int j = i; j < i + h; ++j) { const float a = s[(size_t) j], b = s[(size_t) (j + h)]; s[(size_t) j] = a + b; s[(size_t) (j + h)] = a - b; }
        const float norm = 0.35355339f;
        for (size_t i = 0; i < 8; ++i)
        {
            float v = s[i] * norm;
            if (freeze) { lines[i].push (v); continue; }
            lp[i] += (v - lp[i]) * (1 - damp); v = lp[i] * gain[i];
            lines[i].push (v + x * inject[i]);
        }
    }
};

// Echoes that bounce left and right, darker each time
struct Echo
{
    Line l, r; Biquad lo, hi; float sr = 48000, time = 12000, feedback = 0.4f;
    void prepare (double rate) { sr = (float) rate; l.size ((int) (sr * 4)); r.size ((int) (sr * 4)); lo.set (Biquad::low, 3500, 0.7f, sr); hi.set (Biquad::high, 250, 0.7f, sr); }
    void set (float samples, float fb, float darkHz) { time = std::clamp (samples, 10.0f, (float) l.mask - 8); feedback = std::clamp (fb, 0.0f, 0.92f); lo.set (Biquad::low, darkHz, 0.7f, sr); }
    void clear() { l.clear(); r.clear(); lo.clear(); hi.clear(); }
    void run (float inL, float inR, float& oL, float& oR)
    {
        oL = l.frac (time); oR = r.frac (time);
        const float back = hi.run (lo.run (oR)) * feedback;
        l.push ((inL + inR) * 0.5f + back);
        r.push (oL * feedback);
    }
};

// Moves the pitch with two crossfaded read heads. 2 is an octave up
struct Shifter
{
    Line d; float ph = 0, win = 2400, ratio = 2;
    void prepare (double sr) { win = (float) sr * 0.05f; d.size ((int) win * 2 + 8); }
    void clear() { d.clear(); ph = 0; }
    float run (float x)
    {
        d.push (x); ph += (1 - ratio) / win; ph -= std::floor (ph);
        const float p2 = ph + 0.5f - std::floor (ph + 0.5f);
        const float a = std::sin (pi * ph), b = std::sin (pi * p2);
        return d.frac (ph * win) * a * a + d.frac (p2 * win) * b * b;
    }
};

// Plays the last moment backwards, in overlapping pieces
struct Backwards
{
    Line d; int grain = 12000, n = 0;
    void prepare (double sr) { d.size ((int) (sr * 2.2)); }
    void set (int samples) { grain = std::clamp (samples, 256, d.mask / 2 - 4); }
    void clear() { d.clear(); n = 0; }
    float run (float x)
    {
        d.push (x); n = (n + 1) % grain; float o = 0;
        for (int h = 0; h < 2; ++h)
        {
            const int p = (n + h * grain / 2) % grain; const float s = std::sin (pi * (float) p / (float) grain);
            o += d.at (2 * p) * s * s;
        }
        return o;
    }
};

inline float db (float d) { return std::pow (10.0f, d / 20.0f); }
}
