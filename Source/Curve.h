// A drawn line: how one setting moves as Tension goes from 0 to 1. Fixed size, so the audio thread can copy it freely
#pragma once
#include <juce_core/juce_core.h>
#include <cmath>
#include <algorithm>
#include <array>

namespace rr
{
struct Curve
{
    static constexpr int most = 24;
    int n = 2; float x[most] { 0, 1 }, y[most] { 0, 1 }, bend[most] {};   // bend[i] shapes the line from point i to point i + 1

    static Curve line (float from, float to, float b = 0) { Curve c; c.y[0] = from; c.y[1] = to; c.bend[0] = b; return c; }
    static Curve of (std::initializer_list<std::array<float, 3>> pts)
    {
        Curve c; c.n = 0; for (auto& p : pts) if (c.n < most) { c.x[c.n] = p[0]; c.y[c.n] = p[1]; c.bend[c.n] = p[2]; ++c.n; }
        if (c.n < 2) c = line (0, 0); c.x[0] = 0; c.x[c.n - 1] = 1; return c;
    }
    static float shape (float f, float b) { return b >= 0 ? std::pow (f, 1 + b * 4) : 1 - std::pow (1 - f, 1 - b * 4); }
    float at (float t) const
    {
        t = std::clamp (t, 0.0f, 1.0f); int i = 0; while (i < n - 2 && t > x[i + 1]) ++i;
        const float w = x[i + 1] - x[i]; const float f = w > 1e-6f ? (t - x[i]) / w : 1;
        return y[i] + (y[i + 1] - y[i]) * shape (std::clamp (f, 0.0f, 1.0f), bend[i]);
    }
    int add (float px, float py)
    {
        if (n >= most) return -1; int i = 1; while (i < n && x[i] < px) ++i;
        for (int k = n; k > i; --k) { x[k] = x[k - 1]; y[k] = y[k - 1]; bend[k] = bend[k - 1]; }
        x[i] = px; y[i] = py; bend[i] = bend[i - 1]; ++n; return i;
    }
    void remove (int i)
    {
        if (i <= 0 || i >= n - 1) return;
        for (int k = i; k < n - 1; ++k) { x[k] = x[k + 1]; y[k] = y[k + 1]; bend[k] = bend[k + 1]; } --n;
    }
    void move (int i, float px, float py)
    {
        if (i < 0 || i >= n) return; y[i] = std::clamp (py, 0.0f, 1.0f);
        if (i > 0 && i < n - 1) x[i] = std::clamp (px, x[i - 1] + 0.002f, x[i + 1] - 0.002f);
    }
    juce::String text() const
    {
        juce::String s; for (int i = 0; i < n; ++i) s << juce::String (x[i], 4) << "," << juce::String (y[i], 4) << "," << juce::String (bend[i], 3) << (i < n - 1 ? ";" : ""); return s;
    }
    static bool read (const juce::String& s, Curve& c)
    {
        auto parts = juce::StringArray::fromTokens (s, ";", ""); if (parts.size() < 2 || parts.size() > most) return false;
        Curve o; o.n = 0; float last = -1;
        for (auto& p : parts)
        {
            auto v = juce::StringArray::fromTokens (p, ",", ""); if (v.size() != 3) return false;
            const float px = v[0].getFloatValue(), py = v[1].getFloatValue(), pb = v[2].getFloatValue();
            if (! (px >= last && px <= 1 && py >= 0 && py <= 1 && pb >= -1 && pb <= 1)) return false;
            o.x[o.n] = px; o.y[o.n] = py; o.bend[o.n] = pb; ++o.n; last = px;
        }
        o.x[0] = 0; o.x[o.n - 1] = 1; c = o; return true;
    }
};
}
