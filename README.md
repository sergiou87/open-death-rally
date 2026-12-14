# Open Death Rally

A portable C11 / SDL2 / SDL2_mixer port of **Death Rally by Remedy Entertainment**
(DOS Full Version 1.1, 1996), derived from
[sergiou87/drally-decomp](https://github.com/sergiou87/drally-decomp).

The original DOS Watcom/PMODE/W build system and x86 hardware drivers have been
replaced with CMake and a cross-platform layer (`src/platform/`) built on SDL2
and SDL2_mixer — bringing the full game to modern desktops and handhelds along
with **local split-screen multiplayer** and **TCP/IP online & LAN multiplayer**.

<p align="center">
  <img src="docs/screenshots/single-player.png" alt="Open Death Rally — Single-Player Race" width="640">
</p>

## Supported Platforms

| Platform | Architectures / Format |
| --- | --- |
| **macOS** | Apple Silicon (`arm64`, `.app` bundle) |
| **Linux** | `x64`, `arm64` (auto-fullscreen on Steam Deck & handheld PCs) |
| **Windows** | `x64`, `arm64` (auto-fullscreen on handheld PCs) |
| **Nintendo Switch** | `.nro` |
| **PlayStation Vita** | `.vpk` |
| **PlayStation Portable** | `EBOOT.PBP` |

## Split-Screen Multiplayer

Play with **2 to 4 players locally** on a single screen — a brand-new mode built
specifically for Open Death Rally:

| 2-Player Split-Screen | 4-Player Split-Screen |
| :---: | :---: |
| ![2-Player Split-Screen](docs/screenshots/split-screen-2p.png) | ![4-Player Split-Screen](docs/screenshots/split-screen-4p.png) |

- **Flexible inputs & bots**: Mix keyboard, up to 4 SDL gamepads, and optional
  AI bots (Easy, Medium, or Hard) to fill any of the 4 grid slots.
- **Tailored layouts**:
  - **2 Players**: Side-by-side viewports with dedicated top HUD bars and a
    shared bottom standings strip.
  - **3–4 Players**: 2×2 quad-screen layout with compact corner HUDs.
- **Complete match flow**: Turn-based shop and upgrades between races, saved
  per-player profiles (`localp.cfg`), individual post-race statistics for each
  human player, and graceful mid-race controller disconnect handling.
- **Spatial audio & effects**: Per-player engine and turbo sound effects panned
  left/right to match each player's viewport, plus independent per-viewport
  mushroom warp effects.

## Online & LAN Multiplayer (TCP/IP)

The original DOS IPX, serial, and modem networking has been replaced with native
**TCP/IP multiplayer** for 2 to 4 players:

- **Host Game**: Starts a reliable TCP host on port `21300` (configurable),
  broadcasts LAN discovery beacons, and attempts automatic **UPnP** port
  forwarding for Internet hosting.
- **Join LAN Game**: Automatically discovers hosted games on the local network.
- **Join Internet Game**: Connect directly to any host by IP address or hostname
  (`host` or `host:port`).

## Running

You need the original **Death Rally v1.1** data files (`MENU.BPA`, `ENGINE.BPA`,
`MUSICS.BPA`, `IBFILES.BPA`, `TR0.BPA`–`TR9.BPA`, etc.). Original game assets
are not included in this repository.

No original CD-ROM is required, and file lookups inside the data directory are
case-insensitive.

- **First launch**: Open the app directly to use the built-in data folder setup
  screen (supports folder selection and drag-and-drop), or
- **Command line**: Pass the path to your game data directory via `--data` (or `-d`):

```sh
# Linux / Windows
./open-death-rally --data /path/to/death-rally-data

# macOS (.app bundle)
"./Open Death Rally.app/Contents/MacOS/Open Death Rally" --data /path/to/death-rally-data
```

## Building

Install CMake (3.16+), a C11 compiler, **SDL2**, and **SDL2_mixer** (on macOS
with Homebrew: `brew install cmake sdl2 sdl2_mixer`). Then run:

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

See [BUILD.md](BUILD.md) for detailed platform build instructions (macOS, Linux,
Windows, Nintendo Switch, PS Vita, and PSP).

## Project Structure

- [CMakeLists.txt](CMakeLists.txt): cross-platform CMake build configuration.
- [src/](src/): portable C11 game logic, split-screen mode, software mixer,
  S3M/XM music players, and initialized game data.
- [src/platform/](src/platform/): SDL2 video (VGA 320×200, SVGA 640×480, and
  640×400 split-screen paletted rendering), SDL2_mixer audio output, SDL2
  keyboard/gamepad input, high-resolution timer, case-insensitive data-directory
  filesystem, TCP/IP + UPnP networking, and interactive data setup.

## Credits and rights

Death Rally was created by Remedy Entertainment and published by Apogee Software
/ 3D Realms. This is an unofficial port, not a claim of authorship of the
original game or an endorsement by its creators. Original game content retains
its respective rights.
