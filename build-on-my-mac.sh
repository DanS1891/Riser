#!/bin/bash
# Builds Dan's plugins on this Mac and puts them in the plugin folders. Free: it only uses Apple's own developer tools.
# Run it with:  curl -fsSL https://raw.githubusercontent.com/DanS1891/Riser/main/build-on-my-mac.sh | bash
# Or just some: ... | bash -s riser vocal chords lead
set -u
WHAT="${*:-riser vocal chords lead}"
HOME_DIR="$HOME/Library/Caches/Dan Shaw build"
LOG="$HOME/Desktop/plugin-build-log.txt"
VST="$HOME/Library/Audio/Plug-Ins/VST3"
AU="$HOME/Library/Audio/Plug-Ins/Components"
MAX="$HOME/Music/Ableton/User Library/Presets/MIDI Effects/Max MIDI Effect"
JUCE_TAG="${JUCE_TAG:-8.0.4}"
say() { printf '\n\033[1m%s\033[0m\n' "$1"; }
fail() { printf '\n\033[31m%s\033[0m\n' "$1"; echo "The details are in plugin-build-log.txt on your Desktop. Send that file to Claude."; exit 1; }
mkdir -p "$HOME_DIR" "$VST" "$AU"
: > "$LOG"

# 1. Apple's developer tools (free). The first time, a window asks to install them
# Use the Command Line Tools directly when they're there, so a half set-up Xcode can't get in the way
if [ -x /Library/Developer/CommandLineTools/usr/bin/clang ]; then
  export DEVELOPER_DIR=/Library/Developer/CommandLineTools
elif ! /usr/bin/xcrun --find clang >/dev/null 2>&1; then
  echo "Developer tools check: $(xcode-select -p 2>&1) / $(/usr/bin/xcrun --find clang 2>&1)" >>"$LOG"
  say "Apple's developer tools aren't installed yet."
  echo "A window will open. Press Install, wait for it to finish (about 15 minutes), then run this command again."
  xcode-select --install >/dev/null 2>&1
  exit 0
fi

# 2. CMake, which puts the build together. Kept in its own folder, nothing installed system-wide
CMAKE="$(command -v cmake || true)"
if [ -z "$CMAKE" ]; then
  CMAKE="$HOME_DIR/cmake/CMake.app/Contents/bin/cmake"
  if ! [ -x "$CMAKE" ]; then
    say "Getting CMake (once)..."
    curl -fL --progress-bar -o "$HOME_DIR/cmake.tar.gz" https://github.com/Kitware/CMake/releases/download/v3.31.6/cmake-3.31.6-macos-universal.tar.gz >>"$LOG" 2>&1 || fail "Couldn't download CMake. Check the internet connection."
    rm -rf "$HOME_DIR/cmake" && mkdir -p "$HOME_DIR/cmake" && tar -xzf "$HOME_DIR/cmake.tar.gz" -C "$HOME_DIR/cmake" --strip-components 1 || fail "Couldn't unpack CMake."
  fi
fi

# 3. JUCE, the plugin toolkit, shared by all of them
if ! [ -f "$HOME_DIR/juce-$JUCE_TAG/CMakeLists.txt" ]; then
  say "Getting JUCE (once, a few minutes)..."
  git clone --depth 1 --branch "$JUCE_TAG" https://github.com/juce-framework/JUCE.git "$HOME_DIR/juce-$JUCE_TAG" >>"$LOG" 2>&1 || fail "Couldn't download JUCE."
fi
CORES="$(sysctl -n hw.ncpu 2>/dev/null || echo 4)"

build() {   # repo, target, product name
  local repo="$1" target="$2" name="$3" src="$HOME_DIR/src/$1"
  say "Building $name..."
  if [ -d "$src/.git" ]; then git -C "$src" fetch -q --depth 1 origin main >>"$LOG" 2>&1 && git -C "$src" reset -q --hard origin/main >>"$LOG" 2>&1 || fail "Couldn't update $name."
  else mkdir -p "$HOME_DIR/src"; git clone -q --depth 1 "https://github.com/DanS1891/$repo.git" "$src" >>"$LOG" 2>&1 || fail "Couldn't download $name."; fi
  echo "== $name" >>"$LOG"
  "$CMAKE" -S "$src" -B "$src/build" -DCMAKE_BUILD_TYPE=Release -DJUCE_PATH="$HOME_DIR/juce-$JUCE_TAG" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 >>"$LOG" 2>&1 || fail "$name didn't set up."
  "$CMAKE" --build "$src/build" --target "${target}_VST3" "${target}_AU" --parallel "$CORES" >>"$LOG" 2>&1 || fail "$name didn't build."
  local art="$src/build/${target}_artefacts/Release"
  rm -rf "$VST/$name.vst3" "$AU/$name.component"
  ditto "$art/VST3/$name.vst3" "$VST/$name.vst3" && ditto "$art/AU/$name.component" "$AU/$name.component" || fail "Couldn't copy $name into the plugin folders."
  codesign --force --deep --sign - "$VST/$name.vst3" >>"$LOG" 2>&1; codesign --force --deep --sign - "$AU/$name.component" >>"$LOG" 2>&1
  echo "  $name is in your VST3 and Audio Unit folders."
}

for w in $WHAT; do
  case "$w" in
    riser) build Riser RiserRack "Riser Rack" ;;
    vocal) build vocalauto VocalFX "Vocal FX" ;;
    chords)
      build chord-maker ChordMaker "Chord Maker"
      mkdir -p "$MAX" && /usr/bin/python3 "$HOME_DIR/src/chord-maker/Device/build.py" "$MAX" >>"$LOG" 2>&1 && echo "  Chord Maker Big.amxd is in your Ableton User Library, under Max MIDI Effect." ;;
    lead) build LeadGen LeadMaker "Lead Maker" ;;
    *) echo "Unknown: $w (use riser, vocal, chords or lead)" ;;
  esac
done
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true
say "Done. Open Ableton, go to Settings > Plug-Ins, make sure VST3 is on and press Rescan."
echo "To update later, run the same command again."
