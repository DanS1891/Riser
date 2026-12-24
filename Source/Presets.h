// Build-ups to start from
#pragma once
#include "Engine.h"

namespace rr
{
struct SlotSet { int kind; std::array<Curve, 3> c; };
struct Preset { const char* name; const char* about; int closing, variation; bool release; std::vector<SlotSet> slots; };
inline Curve L (float a, float b, float bend = 0) { return Curve::line (a, b, bend); }
inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p {
        { "Schranz tension", "Low cut, drive and a gate that speeds up, then the room closes", 1, 5, false, {
            { 1, { L (0, 0.72f, 0.5f), L (0.1f, 0.5f), L (0, 0) } },
            { 12, { L (0.1f, 0.85f, 0.3f), L (0.6f, 0.75f), L (0.2f, 0.9f) } },
            { 5, { Curve::of ({ { 0, 0.25f, 0 }, { 0.5f, 0.45f, 0 }, { 0.8f, 0.7f, 0 }, { 1, 0.9f, 0 } }), L (0, 0.95f, 0.4f), L (0.5f, 0.9f) } },
            { 3, { L (0.5f, 0.95f), L (0, 0.6f, 0.6f), L (0.4f, 0.2f) } },
            { 8, { L (0, 0.55f, 0.8f), L (0.1f, 1), L (0.6f, 1) } } } },
        { "Classic riser", "Low cut, reverb, pitch up and white noise", 0, 3, true, {
            { 1, { L (0, 0.8f, 0.6f), L (0.1f, 0.4f), L (0, 0) } },
            { 3, { L (0.4f, 1), L (0, 0.8f, 0.3f), L (0.6f, 0.5f) } },
            { 9, { L (0, 1, 0.7f), L (0, 0.5f, 0.5f), L (0, 0) } },
            { 8, { L (0, 0.7f, 0.5f), L (0, 1), L (0.5f, 1) } } } },
        { "Atmospheric", "Soft reverb and delay that grow, a little darker", 1, 0, true, {
            { 2, { L (0, 0.35f), L (0.1f, 0.2f), L (0, 0) } },
            { 3, { L (0.5f, 0.95f), L (0, 0.85f, -0.3f), L (0.6f, 0.4f) } },
            { 4, { L (0.6f, 0.4f), L (0.3f, 0.7f), L (0, 0.55f, -0.2f) } },
            { 13, { L (0.5f, 0.85f), L (1, 1), L (0, 0) } } } },
        { "Industrial", "Bitcrush, distortion, gate and flanger, then it slows down", 2, 1, false, {
            { 11, { L (0, 0.75f, 0.4f), L (0, 0.55f, 0.5f), L (0, 0.85f) } },
            { 12, { L (0, 0.9f), L (0.4f, 0.8f), L (0, 0.9f) } },
            { 7, { L (0.1f, 0.7f), L (0.2f, 0.9f), L (0, 0.6f) } },
            { 5, { L (0.5f, 0.75f), L (0, 1), L (0.7f, 1) } },
            { 1, { L (0, 0.55f, 0.6f), L (0.2f, 0.4f), L (0, 0) } } } },
        { "Rhythmic", "Stutter and gate that tighten, with delay throws", 0, 4, true, {
            { 6, { L (0, 1), L (0, 0.85f, 0.3f), L (0, 0) } },
            { 5, { L (0.25f, 0.75f), L (0, 0.8f), L (0.6f, 0.9f) } },
            { 4, { L (0.6f, 0.3f), L (0.2f, 0.6f), L (0, 0.5f) } },
            { 1, { L (0, 0.6f, 0.5f), L (0.1f, 0.3f), L (0, 0) } } } },
        { "Granular dissolve", "Breaks into grains and floats away", 1, 2, true, {
            { 10, { L (0.6f, 0.15f), L (0.1f, 0.9f), L (0, 0.85f, 0.2f) } },
            { 3, { L (0.5f, 1), L (0, 0.7f), L (0.5f, 0.3f) } },
            { 9, { L (0, 0.58f), L (0, 0.4f, 0.6f), L (0, 0) } } } },
        { "Empty rack", "Nothing in it. Build your own", 0, 0, false, {} },
    };
    return p;
}

// ready-made settings for one slot. kind, name, then its three curves
struct SlotPreset { int kind; const char* name; std::array<Curve, 3> c; };
inline Curve P (std::initializer_list<std::array<float, 3>> pts) { return Curve::of (pts); }
inline const std::vector<SlotPreset>& slotPresets()
{
    static const std::vector<SlotPreset> p {
        { 1, "Slow sweep", { L (0, 0.75f, 0.5f), L (0.1f, 0.4f), L (0, 0) } },
        { 1, "Late and sharp", { L (0, 0.85f, 0.85f), L (0.2f, 0.75f, 0.6f), L (0, 0) } },
        { 1, "Kick removal", { P ({ { 0, 0, 0 }, { 0.3f, 0.45f, -0.4f }, { 1, 0.55f, 0 } }), L (0.1f, 0.2f), L (0, 0) } },
        { 2, "Gentle darkening", { L (0, 0.35f), L (0.1f, 0.2f), L (0, 0) } },
        { 2, "Underwater", { L (0, 0.8f, -0.4f), L (0.2f, 0.6f), L (0, 0) } },
        { 2, "Resonant close", { L (0, 0.65f, 0.4f), L (0.2f, 0.85f), L (0, 0) } },
        { 3, "Big hall swell", { L (0.5f, 1), L (0, 0.8f, 0.3f), L (0.6f, 0.4f) } },
        { 3, "Short room", { L (0.2f, 0.35f), L (0, 0.5f), L (0.5f, 0.5f) } },
        { 3, "Dark plate", { L (0.5f, 0.8f), L (0, 0.6f, 0.4f), L (0.3f, 0.05f) } },
        { 3, "Wash at the end", { L (0.6f, 1), P ({ { 0, 0, 0 }, { 0.7f, 0.1f, 0 }, { 1, 0.95f, -0.3f } }), L (0.5f, 0.3f) } },
        { 4, "Quarter throws", { L (0.15f, 0.15f), L (0.2f, 0.65f), L (0, 0.55f) } },
        { 4, "Speeding echoes", { L (0.15f, 0.95f), L (0.3f, 0.8f), L (0, 0.6f, -0.2f) } },
        { 4, "Dub feedback", { L (0.3f, 0.3f), L (0.3f, 0.92f, 0.4f), L (0, 0.7f) } },
        { 5, "Sixteenths to 32nds", { P ({ { 0, 0.45f, 0 }, { 0.7f, 0.55f, 0 }, { 1, 0.75f, 0 } }), L (0, 1, 0.3f), L (0.6f, 0.9f) } },
        { 5, "Eighths, soft", { L (0.3f, 0.3f), L (0, 0.6f), L (0.1f, 0.2f) } },
        { 5, "Machine gun", { L (0.45f, 0.95f, 0.6f), L (0.2f, 1), L (0.8f, 1) } },
        { 6, "Classic roll", { L (0, 1), L (0, 0.85f, 0.3f), L (0, 0) } },
        { 6, "Last bar only", { L (0.6f, 1), P ({ { 0, 0, 0 }, { 0.75f, 0, 0 }, { 1, 0.9f, 0 } }), L (0, 0) } },
        { 7, "Jet sweep", { L (0.1f, 0.6f), L (0.3f, 0.9f), L (0, 0.6f) } },
        { 7, "Metallic", { L (0.6f, 0.9f), L (0.8f, 1), L (0.2f, 0.7f) } },
        { 8, "White noise up", { L (0, 0.7f, 0.5f), L (0.1f, 1), L (0.6f, 1) } },
        { 8, "Low rumble wind", { L (0, 0.45f, 0.3f), L (0, 0.35f), L (1, 1) } },
        { 8, "Noise at the end", { L (0, 0.8f, 0.9f), L (0.4f, 1), L (0.8f, 1) } },
        { 9, "Octave climb", { L (0, 1, 0.7f), L (0, 0.5f, 0.5f), L (0, 0) } },
        { 9, "Fifth up", { L (0.58f, 0.58f), L (0, 0.45f), L (0, 0) } },
        { 10, "Dissolve", { L (0.6f, 0.15f), L (0.1f, 0.9f), L (0, 0.85f, 0.2f) } },
        { 10, "Glitch cloud", { L (0.2f, 0.05f), L (0.5f, 1), L (0, 0.6f) } },
        { 11, "Slow decay", { L (0, 0.75f, 0.4f), L (0, 0.55f, 0.5f), L (0, 0.85f) } },
        { 11, "Lo-fi at the end", { L (0, 0.85f, 0.9f), L (0, 0.7f, 0.9f), L (0, 1, 0.6f) } },
        { 12, "Warm push", { L (0, 0.45f), L (0.4f, 0.4f), L (0, 0.6f) } },
        { 12, "Industrial grind", { L (0.1f, 0.95f), L (0.6f, 0.85f), L (0.2f, 1) } },
        { 13, "Widen up", { L (0.5f, 1), L (1, 1), L (0, 0) } },
        { 13, "Narrow and fade", { L (0.5f, 0), L (1, 0.6f), L (0, 0) } },
    };
    return p;
}
}
