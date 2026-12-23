RISER RACK 0.1.1 (Mac, Apple Silicon and Intel)

INSTALL
In Finder, use Go > Go to Folder... and paste each path.
1. Close Ableton.
2. Copy "Riser Rack.vst3" into        ~/Library/Audio/Plug-Ins/VST3
   and "Riser Rack.component" into    ~/Library/Audio/Plug-Ins/Components
   If a folder isn't there, make it.
3. This plugin isn't registered with Apple, so macOS blocks it at first.
   If you trust it, open Terminal, paste this one line and press Enter:

   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Riser Rack.vst3" ~/Library/Audio/Plug-Ins/Components/"Riser Rack.component"

4. Open Ableton. In Settings > Plug-Ins turn on Use VST3 Plug-In System Folders (or Use Audio Units), then Rescan.
5. Drag Riser Rack onto the track you want to build.

This Mac version has not been tried in Ableton on a Mac yet.

USE
1. Drag Riser Rack onto the track you want to build: a synth, a group or the master.
2. Press Build-ups and pick one, for example Schranz tension.
3. Automate Tension: draw it rising over the bars before the drop, then straight back to 0 on the drop.
4. FX Release Off cuts everything on the drop. On lets the reverb and delay tails ring out.
5. Click a slot to change its effect. Draw its curves on the right: click to add a point, drag the line to bend it.

Made with JUCE. The Geist font is under the SIL Open Font Licence, included.
