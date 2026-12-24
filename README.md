# Riser Rack

One-knob build-ups with a modular effects rack. A VST3 and Audio Unit effect for Ableton Live, made for schranz and hard techno transitions.

![The window](docs/preview.png)

- **One Tension knob** drives up to ten effects at once.
- **Draw a curve** for every effect setting, so you decide exactly how each one moves.
- **FX Release**: cut clean on the drop, or let the tails ring out.
- **Effects Closing** (last 15%) and **FX Variation** (last 40%) add a finish without using a slot.
- **Save and load presets** of the whole rack, and **Slot presets** for each effect in the chain.
- **Shuffle order** tries the effects in a random order, and **Undo** takes it back.

## Download

Get the zip for your computer from [Releases](../../releases). The README inside has the install steps. Patch notes are in [CHANGELOG.md](CHANGELOG.md).

## Build it on your Mac

If the Mac download isn't there yet, your own Mac can build it, free. Open Terminal, paste this and press Enter:

```
curl -fsSL https://raw.githubusercontent.com/DanS1891/Riser/main/build-on-my-mac.sh | bash
```

It builds Riser Rack, Vocal FX and Chord Maker and puts them in your plugin folders. The first time it asks to install Apple's free developer tools: press Install, wait, then run it again. To build just one, add its name: `| bash -s riser` (or `vocal`, `chords`).

## Build it yourself

`cmake -S . -B build && cmake --build build` downloads [JUCE](https://juce.com) and builds the plugin. Add `-DRR_TESTS=ON` and build `RRTest` for the offline tests.

Made with JUCE. The Geist and Oswald fonts are under the SIL Open Font Licence (`Fonts/OFL.txt`, `Fonts/Oswald-OFL.txt`).
