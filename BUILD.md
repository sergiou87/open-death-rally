# Building Open Death Rally

## Requirements

- CMake 3.16 or later
- A C11 compiler (Clang, GCC, or MSVC)
- **SDL2**
- **SDL2_mixer**
- Original Death Rally v1.1 data files (`MENU.BPA`, `ENGINE.BPA`, `MUSICS.BPA`,
  `IBFILES.BPA`, `TR0.BPA`–`TR9.BPA`, etc.)

## macOS

Install dependencies with Homebrew:

```sh
brew install cmake sdl2 sdl2_mixer
```

Configure and build:

```sh
cmake -B build
cmake --build build -j
```

Run the game pointing to your Death Rally data directory:

```sh
./build/open-death-rally --data /path/to/death-rally-data
```

## Command-line options

- `--data <path>`, `-d <path>`, `--data=<path>`: Directory containing the
  original Death Rally data files (defaults to the current working directory).
- `--help`, `-h`: Print usage information.

## Architecture notes

All platform-specific subsystems are isolated under `src/platform/` so future
ports (Windows, Linux, Nintendo Switch, PS Vita, etc.) only need standard SDL2
and SDL2_mixer toolchains:

| File | Purpose |
| --- | --- |
| `src/platform/compat.h` | Portable C11 compatibility macros and DOS/Watcom shim definitions. |
| `src/platform/platform_sdl.c` | SDL2 lifecycle, event loop, and VGA/gameport I/O shims. |
| `src/platform/video_sdl.c` | 8-bit paletted 320×200 (VGA) and 640×480 (SVGA) framebuffer + DAC palette rendering. |
| `src/platform/audio_sdl.c` | SDL2_mixer audio output driven by the original 16-bit stereo software mixer and S3M/XM players. |
| `src/platform/input_sdl.c` | SDL2 keyboard scancode translation and game controller / joystick support. |
| `src/platform/timer_sdl.c` | High-resolution tick timer, BIOS tick emulation, and timer callback dispatch. |
| `src/platform/fs.c` | Case-insensitive data-directory path resolution (`--data`) and BPA archive I/O. |
| `src/platform/memory.c` | Portable heap and driver pool allocators. |
| `src/platform/net_stub.c` | Multiplayer / IPX / serial stubs. |
