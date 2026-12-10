# foo_nowbar for macOS

Native macOS (15+) port of the Now Bar control panel for foobar2000 v2 for Mac.

## Build

Requirements: Xcode command line tools, CMake >= 3.20, 7-Zip (`brew install cmake sevenzip`).

```sh
./scripts/build_macos.sh
# -> build-mac/foo_nowbar.component  (ad-hoc signed)
```

The script downloads the foobar2000 SDK (`SDK_VERSION`, default `2026-10-01`), builds the SDK
static libraries with `xcodebuild`, then builds the component with CMake. Use `SDK_ROOT=` to
point at an SDK you already extracted, `ARCH=` to override the architecture.

Install by double-clicking the `.component` / using foobar2000's *Preferences > Components*.
Add the panel from the layout editor: **Now Bar Control Panel**. Settings live in
*Preferences > Display > Now Bar*.

## Architecture

| File | Role |
|------|------|
| `core/playback_state.*` | Shared with Windows, unchanged (platform-neutral) |
| `mac/nowbar_settings.*` | `cfg_var`-backed settings; same getter names as Windows `preferences.h` |
| `mac/nowbar_model.*` | SDK-facing logic: state, title formats, artwork, mood/rating/shuffle/repeat/volume actions (ported from `control_panel_core.cpp`) |
| `mac/nowbar_view.mm` | AppKit drawing + input, preferences page, `ui_element_mac` registration |
| `mac/component_mac.cpp` | Component version, init/quit |

`pch.h`, `preferences.h` and `artwork_bridge.h` gained `#ifdef _WIN32` guards; their Windows
content is untouched.

## Feature status vs. Windows

Ported: artwork (embedded + foobar2000 stub image), 3 title-formatted lines, play/pause,
previous/next, stop, stop-after-current, shuffle, repeat, seekbar with times, volume
(slider, mute, scroll wheel), heart (mood tag), rating stars (via Playback Statistics),
infinite playback, preview mode, skip low-rated tracks, light/dark mode.

Not ported: Columns UI (does not exist on macOS), the Win32 preferences dialog (replaced by a
smaller native page), custom/"super" buttons, waveform/spectrum seekbar, artwork-colour
backgrounds, foo_artwork online artwork bridge, translations, per-element font/colour settings.
