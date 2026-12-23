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
}
