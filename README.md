# Open Death Rally

A portable C11 / SDL2 / SDL2_mixer port of **Death Rally by Remedy Entertainment**
(DOS Full Version 1.1, 1996), derived from
[sergiou87/drally-decomp](https://github.com/sergiou87/drally-decomp).

The original DOS Watcom/PMODE/W build system and x86 hardware drivers have been
replaced with CMake and a platform abstraction layer (`src/platform/`) built on
SDL2 and SDL2_mixer. It currently builds and runs natively on macOS and is
structured to keep future ports (Windows, Linux, Nintendo Switch, PS Vita, etc.)
straightforward.

## Building

Install CMake (3.16+), a C11 compiler, **SDL2**, and **SDL2_mixer** (on macOS
with Homebrew: `brew install cmake sdl2 sdl2_mixer`). Then run:

```sh
cmake -B build
cmake --build build -j
```

See [BUILD.md](BUILD.md) for detailed setup and platform notes.

## Running

You need the original Death Rally v1.1 data files (`MENU.BPA`, `ENGINE.BPA`,
`MUSICS.BPA`, `IBFILES.BPA`, `TR0.BPA`–`TR9.BPA`, etc.). Original game assets
are not included in this repository.

Pass the path to your game data directory via `--data` (or `-d`):

```sh
./build/open-death-rally --data /path/to/death-rally-data
```

No original CD-ROM is required; file lookups inside the data directory are
case-insensitive.

## What is included

- [CMakeLists.txt](CMakeLists.txt): portable CMake build configuration using
  SDL2 and SDL2_mixer.
- [src/](src/): portable C11 game logic, software mixer, S3M/XM music players,
  and initialized game data.
- [src/platform/](src/platform/): SDL2 video (VGA 320×200 & SVGA 640×480
  8-bit paletted rendering), SDL2_mixer audio output, SDL2 keyboard/gamepad
  input, high-resolution timer, case-insensitive data-directory filesystem,
  memory allocator, and network stubs.

## Credits and rights

Death Rally was created by Remedy Entertainment and published by Apogee Software
/ 3D Realms. This is an unofficial port, not a claim of authorship of the
original game or an endorsement by its creators. Original game content retains
its respective rights.
