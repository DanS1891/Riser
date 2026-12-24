# Patch notes

Newest first. Times are UK time.

## Mac build script update (24 December 2026, 13:14)

- `build-on-my-mac.sh` now also builds Lead Maker (from the LeadGen repo). Run it with `bash -s lead` for Lead Maker only.

## v0.2.0 (24 December 2026, 12:38)

**Presets**
- **Save preset**: saves the whole rack (effects, order, curves, FX Release, Closing and Variation) under a name you type. Kept in Documents/Riser Rack/Presets, so every project can use it.
- **Load preset**: the ready-made build-ups, then your own under My presets. Also loads a preset file from anywhere (`.riserrack`), and opens the presets folder.
- **Slot presets**, for each effect in the chain: 33 ready-made settings, at least two for every effect (for example Reverb: Big hall swell, Short room, Dark plate, Wash at the end). Save any slot as your own (`.riserslot`, in Documents/Riser Rack/Slot presets) and load it into any slot. Also in each slot's menu.
- From the Slot presets menu, Other effects puts a different effect in the slot with its settings ready.

**Shuffle order**
- Puts the effects in the chain in a random new order. The same effects stay in, empty slots stay at the bottom, and it always gives a different order.

**Undo**
- Takes back the last 40 rack changes: shuffles, presets, curve edits, moving, emptying or turning a slot off.

**Checks**
- All offline tests pass, plus new ones: saving and loading both kinds of preset, broken files refused, every slot preset plays cleanly, shuffle keeps the same effects, and undo goes back step by step.

## v0.1.1 (23 December 2026, 16:46)

**New look**
- Industrial design: worn concrete plate in a black frame with screws, black hardware panels and crimson highlights.
- A heavy black Tension knob with a red ring, and marks where Variation (60%) and Closing (85%) begin.
- Tall condensed lettering for the name, buttons, slots and labels.
- The Tension percentage now sits under the knob.

## v0.1.0 (23 December 2026, 16:14)

**First version**
- One Tension knob drives the whole build-up. Automate it in Ableton, or ride it live.
- Ten effect slots, in any order: Low cut, High cut, Reverb, Delay (in time), Gate, Stutter, Flanger, Noise riser, Pitch up, Granular, Bitcrush, Distortion and Width. Each slot can be turned on or off and moved up or down.
- Curves: every effect setting follows its own drawn curve as Tension rises. Up to 24 points, bendable lines and snap to grid.
- FX Release: Off cuts everything the moment Tension is back at zero. On brings your sound back while reverb and delay tails ring out.
- Effects Closing for the last 15%: Open End, Room Close (darker and further away) and Slowdown (like a record being stopped).
- FX Variation for the last 40%: Bit Fade, Narrow Drop, Wide Lift, Pan Drift and Pulse Gate.
- Build-ups to start from: Schranz tension, Classic riser, Atmospheric, Industrial, Rhythmic, Granular dissolve and an empty rack.
- Guide button with the steps.
- Mac (Apple Silicon and Intel, VST3 and Audio Unit) and Windows (VST3).
