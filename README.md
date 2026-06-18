# NavPlayer

Native Qt 6 / C++ desktop client for [Navidrome](https://www.navidrome.org/) and
any Subsonic-compatible server. Multi-server, themeable, four built-in audio
visualizers, a 10-band graphic EQ with a profile manager, smart LRU cache, and
both a system-tray icon and a togglable always-on-top mini-player.

> Status: v1 scaffold. The full architecture is in place; some convenience
> features (true OS-global hotkeys on Windows, parametric-EQ UI, advanced
> seeking) are explicitly deferred — see `Phase 2 ideas` below.

## Features

- 🎵 **Multi-server** — add several Navidrome / Subsonic servers and switch
  between them on the fly. Passwords go to the OS keystore (libsecret /
  DPAPI eventually; the v1 fallback is a per-machine XOR-obfuscated store —
  see `src/core/Secrets.cpp` for the swap-in path).
- 🔊 **Real EQ that shapes playback** — `QAudioDecoder` → custom DSP chain
  (10 cascaded peaking biquads, RBJ cookbook coefficients, smoothed gain
  changes) → `QAudioSink`. Replay-gain is honored.
- 💾 **EQ profile manager** — ten built-in presets (Flat, Bass Boost, Vocal,
  Rock, Jazz, Classical, Electronic, Hip-Hop, Acoustic, Treble Boost) plus
  user-saved profiles. Persisted in SQLite.
- 📊 **Visualizers** — Bars (FFT), Waveform, Radial, Shader (GLSL fragment
  shader reacting to bass/mid/treble + RMS). Pick from settings.
- 🎨 **Themes** — Modern, Dark, Retro, plus a custom theme edited as JSON.
  All UI binds to a single `Theme` singleton; switching is instant.
- 🪟 **Background mode** — system tray + frameless always-on-top mini-player
  (drag-to-move, controls, cover art). Closing the main window stays alive.
- 💽 **Smart LRU cache** — first-time stream caches to disk; subsequent plays
  are instant. Default cap 2 GB, configurable.
- 🐧 **Linux media-control integration** — MPRIS2 over D-Bus (KDE/GNOME
  media widgets, `playerctl`, BT-headset media keys).

## Build

### Prerequisites

- **Qt 6.7 or newer** with the `Core`, `Gui`, `Qml`, `Quick`, `QuickControls2`,
  `Network`, `Multimedia`, `Sql`, `Svg`, `Concurrent`, and (Linux) `DBus`
  modules. The Qt online installer is the easy way to get them.
- **CMake 3.24+**, **Ninja**, a C++20 compiler (MSVC ≥ 2022 on Windows; gcc
  ≥ 11 / clang ≥ 14 on Linux).
- **vcpkg** (manifest mode) for `kissfft`. Set `VCPKG_ROOT` to your vcpkg
  checkout.

### Linux

```bash
export VCPKG_ROOT=$HOME/dev/vcpkg
export CMAKE_PREFIX_PATH=$HOME/Qt/6.7.2/gcc_64/lib/cmake
cmake --preset default
cmake --build build
./build/navplayer
```

### Windows (MSVC + PowerShell, x64)

```powershell
$env:VCPKG_ROOT = "C:\dev\vcpkg"
$env:CMAKE_PREFIX_PATH = "C:\Qt\6.7.2\msvc2022_64\lib\cmake"
cmake --preset default
cmake --build build --config Release
.\build\navplayer.exe
```

### Smoke test before any UI

The fastest way to confirm the Subsonic client and your credentials work:

```bash
NAV_PASS='your-password' ./build/navplayer --ping https://music.example.com -u alice
# OK  server version=1.16.1
```

Exit code 0 = success, 2 = server replied with an error, 1 = transport failure.

## Verification checklist

End-to-end checks the project considers "done":

1. **Build** on both Windows MSVC and Linux gcc.
2. **Subsonic smoke test** (`--ping`) returns OK.
3. **Audio**: queue a known FLAC and a known MP3; both play; pause/resume work;
   switching tracks doesn't pop or click.
4. **EQ**: switch to "Bass Boost" → audibly louder lows. Save a custom profile,
   restart the app, profile reloads. On/off bypass is clean.
5. **Visualizers**: each of the four reacts to audio in real time; CPU stays
   under ~5 % on a modern machine.
6. **Themes**: cycle Modern → Dark → Retro → Custom; every screen restyles.
7. **Tray + mini-player**: close main window → app stays alive in tray; toggle
   mini-player → frameless overlay appears, controls work, drag-to-move works.
8. **Multi-server**: add two servers, switch — library updates, in-flight
   playback isn't interrupted.
9. **Cache**: play a track, kill network, replay — plays from cache. Fill
   cache past cap → oldest entries evicted.
10. **Linux MPRIS**: `playerctl play-pause` controls the app; cover/title
    appear in the GNOME/KDE media widget.

## Project layout

```
src/
├── core/         Settings, Db (SQLite), Secrets (keystore stub), HotkeyManager
├── subsonic/     SubsonicClient + ServerProfile + JSON models
├── library/      ServerManager + Library/Playlist/Search QAbstractListModels
├── audio/        AudioEngine, DecoderThread, DspChain, BiquadEq, ParametricEq,
│                 PcmTap, FftAnalyzer, EqProfileStore
├── cache/        ArtCache (QNetworkDiskCache), TrackCache (LRU)
├── playback/     PlayQueue, Mpris (Linux only)
├── App.{h,cpp}   top-level controller, tray, mini-window mgmt
└── main.cpp      single-instance lock, --ping CLI, GUI launch
qml/
├── Main.qml      MiniPlayer.qml
├── views/        Home, Albums(+Detail), Artists(+Detail), Playlists(+Detail),
│                 Search, Settings
├── components/   PlayerBar, NowPlayingBar, TrackList, AlbumGrid, Cover,
│                 EqPanel, EqProfileList, ServerSwitcher
├── visualizers/  VisualizerHost + Bars / Waveform / Radial / Shader
└── themes/       Theme.qml (singleton), Modern/Dark/Retro/CustomTheme.qml
resources/
└── shaders/      nebula.frag, plasma.frag (GLSL → .qsb at build time)
```

## Phase 2 ideas

- **Real OS-global hotkeys on Windows** — small `RegisterHotKey` shim.
- **Parametric EQ UI** — `BiquadEq` already supports it; add curve-handle drag.
- **Seek** — currently the slider shows position but `seek()` is a no-op
  because `QAudioDecoder` seek requires re-priming; pull a piece of cache or
  rewind via byte-offset on the decoder source device.
- **Drag-and-drop into the queue**.
- **Last.fm scrobbling**, lyrics, rich-presence.
- **Real keystore** — DPAPI on Windows, libsecret on Linux. The interface in
  `src/core/Secrets.h` is intentionally narrow so the swap-in is a single
  file.
- **Album/Artist/Playlist detail views** currently link from the main views;
  routing through a StackView with parameter passing is wired up but the
  navigation glue is minimal.
