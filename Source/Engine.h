// The rack: ten slots in order, the Tension knob, FX Release, Effects Closing and FX Variation
#pragma once
#include "Modules.h"
#include "Curve.h"
#include <juce_audio_basics/juce_audio_basics.h>

namespace rr
{
constexpr int slots = 10;
struct Rack                                  // plain data, so it can be copied to the audio thread
{
    int kind[slots] {}; bool on[slots] {}; Curve curve[slots][3]; Module* mod[slots] {};
};
inline const char* closings[] = { "Open End", "Room Close", "Slowdown" };
inline const char* variations[] = { "Off", "Bit Fade", "Narrow Drop", "Wide Lift", "Pan Drift", "Pulse Gate" };

class Engine
{
public:
    void prepare (double rate, int block)
    {
        sr = (float) rate; wetL.assign ((size_t) block + 64, 0); wetR = wetL; room.prepare (rate); tapeL.size ((int) (sr * 6)); tapeR.size ((int) (sr * 6));
        for (auto* f : { &roomL, &roomR }) f->clear(); sizeHaas(); reset();
    }
    void reset() { room.clear(); tapeL.clear(); tapeR.clear(); speed = 1; behind = 0; mode = 0; fade = 0; quiet = 0; held = 0; bitL = bitR = 0; bitCount = 0; panPh = 0; haasL.clear(); haasR.clear(); }
    // copies the rack in, if the editor has a new one ready
    void take (const Rack& r) { rack = r; }
    const Rack& now() const { return rack; }
    int state() const { return mode; }             // 0 off, 1 building, 2 tails ringing out

    void process (float* L, float* R, int n, float tension, bool release, int closing, int variation, double bpm, double ppq)
    {
        if ((int) wetL.size() < n) return;
        Ctx c; c.sr = sr; c.bpm = std::max (20.0, bpm);
        for (int at = 0; at < n; at += 32)
        {
            const int m = std::min (32, n - at); float* l = L + at; float* r = R + at; c.ppq = ppq + (double) at * c.bpm / 60 / sr;
            const float t = std::clamp (tension, 0.0f, 1.0f); const bool up = t > 0.0005f;
            if (up && mode != 1) { if (mode == 0) resetModules(); mode = 1; fade = 0; }
            bool out = false;
            if (! up && mode == 1) { if (release) { mode = 2; quiet = 0; } else { out = true; cutNow = true; } fade = 0; }
            if (up) held = t;
            float* wl = wetL.data(); float* wr = wetR.data();
            if (mode == 1 || out)
            {
                const float tt = out ? held : t;
                std::copy (l, l + m, wl); std::copy (r, r + m, wr); c.tail = false; chain (wl, wr, m, tt, c);
                variationOn (wl, wr, m, tt, variation, c); closingOn (wl, wr, m, tt, closing, c);
                for (int i = 0; i < m; ++i) { const float g = out ? 1 - (float) (i + 1) / (float) m : std::min (1.0f, (float) (fade + i) / 96.0f); l[i] += (wl[i] - l[i]) * g; r[i] += (wr[i] - r[i]) * g; }
                fade += m; if (out) mode = 0;
            }
            else if (mode == 2)
            {
                // the dry sound comes back, and the effects keep ringing on silence
                std::fill (wl, wl + m, 0.0f); std::fill (wr, wr + m, 0.0f); c.tail = true; chain (wl, wr, m, held, c);
                float e = 0; for (int i = 0; i < m; ++i) { l[i] += wl[i]; r[i] += wr[i]; e = std::max (e, std::abs (wl[i]) + std::abs (wr[i])); }
                quiet = e < 1e-4f ? quiet + m : 0; if (quiet > (int) (sr * 0.5f)) { mode = 0; resetModules(); }
            }
            else if (cutNow) { cutNow = false; resetModules(); reset(); }
        }
    }
    float sr = 48000;
private:
    void resetModules() { for (int i = 0; i < slots; ++i) if (rack.mod[i]) rack.mod[i]->reset(); }
    void chain (float* l, float* r, int m, float t, const Ctx& c)
    {
        for (int i = 0; i < slots; ++i)
        {
            Module* md = rack.mod[i]; if (! md || ! rack.on[i] || rack.kind[i] <= 0) continue;
            float p[3]; for (int k = 0; k < 3; ++k) p[k] = rack.curve[i][k].at (t);
            md->process (l, r, m, p, c);
        }
        for (int i = 0; i < m; ++i) { if (! std::isfinite (l[i])) l[i] = 0; if (! std::isfinite (r[i])) r[i] = 0; l[i] = std::clamp (l[i], -4.0f, 4.0f); r[i] = std::clamp (r[i], -4.0f, 4.0f); }
    }
    // the last 40%: one more change, without using a slot
    void variationOn (float* l, float* r, int m, float t, int v, const Ctx& c)
    {
        const float a = std::clamp ((t - 0.6f) / 0.4f, 0.0f, 1.0f); if (v <= 0 || a <= 0) return;
        if (v == 1)                                    // Bit Fade
        {
            const float levels = std::pow (2.0f, 16 - a * 13); const int hold = 1 + (int) (a * a * 24);
            for (int i = 0; i < m; ++i) { if (++bitCount >= hold) { bitCount = 0; bitL = std::round (l[i] * levels) / levels; bitR = std::round (r[i] * levels) / levels; } l[i] = bitL; r[i] = bitR; }
        }
        if (v == 2 || v == 3)                          // Narrow Drop, Wide Lift
        {
            const float w = v == 2 ? 1 - a : 1 + a * 1.3f;
            for (int i = 0; i < m; ++i)
            {
                float s = (l[i] - r[i]) * 0.5f * w; const float mid = (l[i] + r[i]) * 0.5f;
                if (v == 3) { haasR.push (mid); s += (mid - haasR.frac (a * sr * 0.012f)) * a * 0.35f; }
                l[i] = mid + s; r[i] = mid - s;
            }
        }
        if (v == 4)                                    // Pan Drift: back and forth every bar
            for (int i = 0; i < m; ++i)
            {
                const double b = c.ppq + (double) i * c.bpm / 60 / sr; const float pan = std::sin ((float) (b / 4) * 2 * pi) * a;
                l[i] *= std::sqrt (0.5f * (1 - pan)) * 1.4142f; r[i] *= std::sqrt (0.5f * (1 + pan)) * 1.4142f;
            }
        if (v == 5)                                    // Pulse Gate on sixteenths
            for (int i = 0; i < m; ++i)
            {
                const double b = c.ppq + (double) i * c.bpm / 60 / sr; const float f = (float) std::fmod (b * 4, 1.0);
                const float g = 1 - a * std::clamp ((f - 0.45f) / 0.08f, 0.0f, 1.0f); pulse += (g - pulse) * 0.08f; l[i] *= pulse; r[i] *= pulse;
            }
    }
    // the last 15%: how the build ends
    void closingOn (float* l, float* r, int m, float t, int mode1, const Ctx&)
    {
        const float a = std::clamp ((t - 0.85f) / 0.15f, 0.0f, 1.0f);
        if (mode1 == 1 && a > 0)                       // Room Close: darker, further away
        {
            const float hz = 18000 * std::pow (0.035f, a); roomL.set (Biquad::low, hz, 0.8f, sr); roomR.set (Biquad::low, hz, 0.8f, sr); room.set (0.8f, 3.5f, 0.7f);
            for (int i = 0; i < m; ++i) { float x, y; room.run (l[i], r[i], x, y); l[i] = roomL.run (l[i]) * (1 - a * 0.3f) + x * a * 0.6f; r[i] = roomR.run (r[i]) * (1 - a * 0.3f) + y * a * 0.6f; }
        }
        if (mode1 == 2 && (a > 0 || behind > 0.5f || jump > 0))      // Slowdown: like a record being stopped
        {
            const float target = 1 - 0.95f * std::pow (a, 1.3f);
            for (int i = 0; i < m; ++i)
            {
                tapeL.push (l[i]); tapeR.push (r[i]);
                if (a <= 0)                            // back below 85%: jump back to now, with a short crossfade
                {
                    if (behind > 0.5f) { jumpL = tapeL.frac (behind); jumpR = tapeR.frac (behind); jump = 256; behind = 0; } speed = 1;
                    if (jump > 0) { const float f = (float) jump / 256; l[i] = l[i] * (1 - f) + jumpL * f; r[i] = r[i] * (1 - f) + jumpR * f; --jump; }
                    continue;
                }
                speed += (target - speed) * 0.002f; behind = std::clamp (behind + 1 - speed, 0.0f, (float) tapeL.mask - 8);
                if (behind > 0.5f) { l[i] = tapeL.frac (behind); r[i] = tapeR.frac (behind); }
            }
        }
    }
    Rack rack; std::vector<float> wetL, wetR; Reverb room; Biquad roomL, roomR; Line tapeL, tapeR, haasL, haasR;
    float speed = 1, behind = 0, jumpL = 0, jumpR = 0, held = 0, bitL = 0, bitR = 0, panPh = 0, pulse = 1; int mode = 0, jump = 0, fade = 0, quiet = 0, bitCount = 0; bool cutNow = false;
public:
    void sizeHaas() { haasL.size ((int) (sr * 0.02f)); haasR.size ((int) (sr * 0.02f)); }
};
}
