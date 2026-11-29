# Assembly Porting Audit

This document is an exhaustive inventory of all x86 assembly code in `open-death-rally` (reconstructed from DOS Death Rally v1.1) and classifies every routine by whether it **needs to be ported to C** or **will not be ported** when targeting modern platforms via SDL.

## Architectural Summary

- **Standalone assembly (`.s`):** 38 files, **125** exported functions total (90 individual function units and 11 multi-function/module units in `scripts/build.json`).
  - **Port to C:** **14** functions (decompression, 3D/2D triangle rasterization, software PCM audio mixer & sample conversion, cleanup callback registry).
  - **Do not port:** **111** functions (DOS/DPMI/LDT/PIC/IRQ plumbing, PIT timers, keyboard/joystick hardware, VGA/SVGA/VESA I/O, ISA DMA, Sound Blaster, Gravis Ultrasound, OPL/PC speaker DACs, real-mode UART IRQ, and unused/DOS-only helpers).
- **Inline assembly (`#pragma aux` with instructions in `.c`/`.h`):** **60** definitions across 19 files.
  - **Port to C:** **44** definitions (fixed-point & tracker math, bit rotation, wall-mask collision, software framebuffer blitters/sprites/HUD/transitions, software mixer position).
  - **Do not port:** **16** definitions (VESA/VGA mode switches, SVGA bank switching, hblank/vblank polling, Sound Blaster probing, DPMI IPX real-mode calls, `cli`/`sti`).
- **Compiler-hint pragmas (not real assembly):** ~389 empty-body `#pragma aux ... = "" ...` register-allocation hints and calling-convention annotations exist in `.c`/`.h` files solely to reproduce Watcom C 10.6 byte-matching codegen. These are stripped when compiling with modern C compilers (GCC/Clang/MSVC).

### Important Note on Audio & OPL (No Nuked OPL3 Needed)

Death Rally does **not** use OPL FM synthesis for music. All music tracks are sample-based Scream Tracker 3 (`.S3M`) and FastTracker 2 (`.XM`) modules played by `src/s3mplay.c` and `src/xmplay.c`, and all sound effects are PCM samples. On DOS, the game's ESP sound engine mixed them either in software (`src/softmix.s`) or via Gravis Ultrasound hardware voices (`src/gussvc.s`).

The OPL routines in `src/oplport.s` and `src/pcspkr.s` (`opl_irq_entry_`) only existed as a low-end DOS fallback that abused the AdLib OPL2 chip as a crude 6-bit PCM DAC by writing mixed PCM samples directly to port `0x389` from a timer IRQ. For an SDL port, SDL Audio plays the PCM output of the ported C software mixer directly — **neither OPL hardware emulation nor Nuked OPL3 is required**.

---

## Part 1: Assembly Functions That NEED to Be Ported to C

### 1.1 Standalone Assembly (`.s`) — 14 Functions

#### Asset Decompression (`src/bpk.s`) — 2 functions

| Symbol | Source | Purpose |
| --- | --- | --- |
| `_bpk_decode@8` (`bpk_decode`) | `src/bpk.s` | Full BPK LZW decompressor (9–12-bit variable-width codes with a 3-bit right-rotation on every output byte). Used across the entire game to unpack graphics, sprites, fonts, menus, and data from `.BPA` archives. |
| `_bpk_decode_slice@16` (`bpk_decode_slice`) | `src/bpk.s` | Windowed BPK LZW decompressor that skips the first `skip` decoded bytes and writes `size` bytes. Used heavily for track maps, palettes, car/shop sprite sheets, HUD panels, and shadow meshes. |

#### Software Triangle Rasterization (`src/triangle.s`) — 3 functions

| Symbol | Source | Purpose |
| --- | --- | --- |
| `_draw_solid_triangle@28` (`draw_solid_triangle`) | `src/triangle.s` | Flat-colored 2D triangle scanline rasterizer with 16.16 fixed-point edge interpolation. |
| `_draw_shaded_triangle@36` (`draw_shaded_triangle`) | `src/triangle.s` | Linearly shaded (Gouraud) 2D triangle scanline rasterizer interpolating shade values along edges and horizontal spans. |
| `_draw_shadow_triangle@28` (`draw_shadow_triangle`) | `src/triangle.s` | Translucent shadow triangle rasterizer that darkens existing framebuffer pixels using a shadow lookup table (used for 3D car/object shadows). |

#### Software Audio Mixer & Sample Conversion (`src/softmix.s`, `src/mixreset.s`, `src/mixcore.s`, `src/smpxor.s`) — 5 functions

| Symbol | Source | Purpose |
| --- | --- | --- |
| `render_software_mixer_` | `src/softmix.s` | Core 32-channel ESP software PCM mixer: mixes looped, one-shot, and ping-pong samples with panning, volume tables, optional linear interpolation, 8/16-bit mono/stereo output, clipping, and invokes tracker tick callbacks (`mixer_callback_a`, `mixer_callback_b`). Currently uses self-modifying x86 code; porting to C enables clean PCM streaming directly into an SDL audio callback. |
| `reset_mixer_channels_` | `src/mixreset.s` (included by `src/mixcore.s`) | Resets all 32 mixer channel state arrays (sample IDs to `0xFFFF`, modes, pitch, volume, flags, sample pointers). Called by `s3mplay.c`, `xmplay.c`, and `musicmod.c`. |
| `reset_software_mixer_` | `src/mixreset.s` (included by `src/softmix.s`) | Clears the 32 software mixer channel playback/interpolation history arrays (`_soft_history_a`, `_soft_history_b`, `_soft_history_flags`) and resets `_soft_tick_accumulator`. Called by `mixsetup.c`. |
| `build_software_mixer_tables_` | `src/mixreset.s` | Generates the volume lookup table (`_soft_volume_table`) scaled by `_soft_gain`. The DOS version also patches self-modifying code displacements (`_soft_volume_patch_slots`, `_soft_round_patch_slots`) into `softmix.s`; the C port keeps only table generation. |
| `xor_sample_bytes_` | `src/smpxor.s` | XORs a sample buffer with a byte mask (converts between signed and unsigned 8-bit PCM samples when loading audio). Called by `mixctl.c`. |

#### Driver Cleanup Callback Registry (`src/drvclean.s`) — 4 functions

| Symbol | Source | Purpose |
| --- | --- | --- |
| `compact_driver_cleanups_` | `src/drvclean.s` | Compacts the 64-entry `_driver_cleanup_callbacks` function pointer array, removing null holes. |
| `register_driver_cleanup_` | `src/drvclean.s` | Registers a shutdown callback pointer in `_driver_cleanup_callbacks` (if not already present). Called by `sndplay.c`, `mixer.c`, `snddac.c`. |
| `unregister_driver_cleanup_` | `src/drvclean.s` | Removes a shutdown callback pointer from `_driver_cleanup_callbacks` and compacts the array. |
| `run_driver_cleanups_` | `src/drvclean.s` | Iterates `_driver_cleanup_callbacks` in reverse (LIFO) order, invoking and clearing each registered cleanup handler. Called by `drvmem.c`. (Pure in-memory logic; ~30 lines of C.) |

---

### 1.2 Inline Assembly (`#pragma aux`) — 44 Definitions

#### Fixed-Point & Tracker Audio Math — 6 definitions

| Function | Source | Purpose |
| --- | --- | --- |
| `fixed_multiply` | `src/fixed.h:8` | Signed 16.16 fixed-point multiplication (`(int32_t)(((int64_t)a * b) >> 16)`). |
| `fixed_multiply_rounded` | `src/fixed.h:12` | Signed 16.16 fixed-point multiplication with `+0x8000` half-bit rounding. |
| `fixed_divide` | `src/fixed.h:18` | Signed 16.16 fixed-point division (`(int32_t)(((int64_t)a << 16) / b)`). |
| `reciprocal_tracker_rate` | `src/musfreq.c:33` | Computes rounded `(0x2820000 + rate / 2) / rate` (or `0` if `rate == 0`) for tracker frequency/period conversion. |
| `scale_s3m_rate` | `src/s3mload.c:33` | 64-bit scaled integer division (`((int64_t)c4spd * 0x6D3B << 13) / (rate * 0x5780)`, rounded) for S3M sample rate conversion. |
| `scale_s3m_rate` | `src/s3mplay.c:8` | Same S3M rate scaling formula as `s3mload.c` (with swapped parameter order); can be unified into one C helper. |

#### Bit Rotation / Archive Obfuscation — 2 definitions

| Function | Source | Purpose |
| --- | --- | --- |
| `rotate_byte_left` | `src/rotbyte.h:8` | Rotates a byte in memory left by `count` bits (`rol`). Used for `.BPA` archive / data obfuscation. |
| `rotate_byte_right` | `src/rotbyte.h:13` | Rotates a byte in memory right by `count` bits (`ror`). Used for `.BPA` archive / data decoding. |

#### Gameplay Collision Detection — 1 definition

| Function | Source | Purpose |
| --- | --- | --- |
| `check_car_wall_mask` | `src/racecore.c:1505` | Scans a 40×40 car sprite against the track collision mask; on the first solid sprite pixel (`> 3`) overlapping a wall pixel (`(mask & 15) < 4`), records `race_hit_cx`/`race_hit_cy` and returns the wall material value (or `15` if no collision). |

#### Software Framebuffer Blitting, Sprites, Text, HUD & Screen Effects — 34 definitions

| Function | Source | Purpose |
| --- | --- | --- |
| `copy_menu_frame_words` | `src/blit.h:32` | Opaque 32-bit-word rectangle blit into a 640-byte-stride menu framebuffer. |
| `copy_race_frame_words` | `src/blit.h:34` | Opaque 32-bit-word rectangle blit into a 512-byte-stride race framebuffer. |
| `copy_menu_frame_pixels` | `src/blit.h:38` | Color-keyed (index `0` transparent) byte rectangle blit into a 640-byte-stride menu framebuffer. |
| `copy_dwords` | `src/blit.h:58` | 32-bit word block copy (`rep movsd`; equivalent to `memcpy(dst, src, count * 4)`). |
| `fill_dwords` | `src/blit.h:63` | 32-bit word block fill (`stosd`). |
| `fill_words` | `src/blit.h:66` | 16-bit word block fill (`stosw`). |
| `copy_race_glyph` | `src/raceblit.h:7` | Color-keyed glyph blit (index `0` transparent) into a 512-byte-stride race framebuffer. |
| `clear_bright_pixels` | `src/raceblit.h:28` | Replaces pixels `>= 64` in a rectangular region of the 512-byte-stride race buffer with a fill color (HUD redraw cleanup). |
| `fill_race_rectangle` | `src/raceblit.h:50` | Solid color rectangle fill in the 512-byte-stride race framebuffer. |
| `draw_race_car_sprite` | `src/raceblit.h:69` | Vertically clipped 40×40 color-keyed car sprite blitter from `race_car_graphics` into `race_frame_buffer`. |
| `draw_burn_sprite` | `src/raceblit.h:108` | Vertically clipped 16×16 color-keyed fire/burn sprite blitter from `burn_graphics` into `race_frame_buffer`. |
| `draw_track_decoration_sprite` | `src/raceblit.h:149` | Vertically clipped variable-size color-keyed track decoration blitter from `track_scene_textures` into `race_frame_buffer`. |
| `copy_particle_rows` | `src/raceblit.h:191` | Copies a 4×4 pixel block (4 dwords with custom source/destination row strides) for particle/debris rendering. |
| `copy_small_glyph` | `src/ovltext.c:10` | Color-keyed glyph blit into a 204-byte-stride overlay buffer. |
| `copy_small_glyph` | `src/racecore.c:32` | Color-keyed glyph blit into a 320-byte-stride screen buffer. |
| `blit_obstacle_16` | `src/racecore.c:3193` | Color-keyed 16-pixel-wide obstacle sprite blitter into a 512-byte-stride race buffer. |
| `clear_speedometer_ray` | `src/racehud.c:186` | Bresenham/DDA-like vertical ray eraser that clears bright (`>= 64`) 2-pixel-wide speedometer needle pixels in the 512-byte-stride race HUD buffer. |
| `copy_race_glyph_sd` | `src/racehud.c:216` | Color-keyed glyph blit into a 512-byte-stride race buffer (source-first argument order). |
| `copy_race_frame_words` | `src/racehud.c:450` | File-local duplicate of `blit.h`'s 512-stride opaque dword rectangle blit. |
| `copy_small_glyph` | `src/racehud.c:557` | Color-keyed glyph blit into a 512-byte-stride race buffer. |
| `copy_warp_block` | `src/racehud.c:1651` | Copies a 2×2 pixel block from a 512-stride race buffer to a 320-stride screen buffer (race transition effect). |
| `clear_warp_block` | `src/racehud.c:1659` | Clears a 2×2 pixel block to `0` in a 320-stride screen buffer (race transition effect). |
| `blit_interlaced_frame` | `src/racehud.c:1748` | Copies every other pixel/row from the race buffer for an interlaced/checkerboard transition. **Note:** currently adds hardcoded `0xA0000` (VGA memory); the C port must target the software 320×200 framebuffer instead. |
| `clear_zoom_left` | `src/racehud.c:1928` | Clears up to 10 pixels on the left edge of a 256-pixel zoom row (clamped at `x >= 0`). |
| `scale_zoom_row` | `src/racehud.c:1944` | Horizontally scales a 256-pixel source row using fixed-point accumulator stepping for the zoom transition effect. |
| `clear_zoom_right` | `src/racehud.c:1957` | Clears up to 10 pixels on the right edge of a 256-pixel zoom row (clamped at `x <= 255`). |
| `copy_outro_block` | `src/racehud.c:2183` | Copies a 2×2 pixel block between two 320-stride buffers (outro dissolve effect). |
| `clear_outro_block` | `src/racehud.c:2191` | Clears a 2×2 pixel block to `0` in a 320-stride buffer (outro dissolve effect). |
| `copy_masked_menu_tile` | `src/mprank.c:606` | Masked blit in a 640-stride menu framebuffer: copies pixel from `src` (`edi`) to `dst` (`ebx`) wherever `mask` (`esi`) is non-zero. |
| `copy_menu_frame_words_sd` | `src/nethost.c:14` | Source-first variant of `copy_menu_frame_words` (640-stride opaque dword rectangle blit). |
| `copy_menu_words_sd` | `src/options.c:1141` | Duplicate of `copy_menu_frame_words_sd` (640-stride opaque dword rectangle blit). |
| `copy_menu_frame_pixels_sd` | `src/raceseq.c:21` | Source-first variant of `copy_menu_frame_pixels` (640-stride color-keyed rectangle blit). |
| `copy_menu_frame_words_sd` | `src/raceseq.c:42` | Duplicate of `copy_menu_frame_words_sd` (640-stride opaque dword rectangle blit). |
| `copy_menu_frame_pixels_sd` | `src/shopnav.c:231` | Duplicate of `copy_menu_frame_pixels_sd` (640-stride color-keyed rectangle blit). |

#### Software Audio Mixer Position — 1 definition

| Function | Source | Purpose |
| --- | --- | --- |
| `native_software_position` | `src/softpos.c:11` | Returns the current playback byte offset of a software-mixed audio channel from `_soft_history_a` and `_soft_history_flags`, handling both forward and ping-pong loop directions. |

---

## Part 2: Assembly Functions That WON'T Be Ported (and Why)

### 2.1 Standalone Assembly (`.s`) — 111 Functions

#### DPMI, Protected-Mode Exceptions, LDT Selectors, PIC Masks & IRQ Vectors — 35 functions

**Why not ported:** These manage 32-bit DOS extender (PMODE/W) protected-mode/real-mode interrupt vectors (`int 31h`, `int 21h`), x86 LDT segment descriptors (`0xA0000` VGA / `0xB8000` text VRAM), CPU exception hooks, and 8259 PIC masks (`0x21`/`0xA1`). Modern operating systems provide flat virtual memory and handle hardware interrupts in the kernel.

| Symbol | Source | Original Role |
| --- | --- | --- |
| `install_exception_handlers_` | `src/dpmihook.s` | Installs DPMI protected-mode exception handlers `0..17` and snapshots PM/RM/DOS IRQ vectors. |
| `exception_stub_0_` .. `exception_stub_17_` (18 functions) | `src/dpmihook.s` | Per-exception thunks that call `restore_exception_environment_` and chain to saved DPMI exception vectors. |
| `restore_exception_environment_` | `src/exclean.s` | Restores PIC masks, switches to VGA text mode 3 (`int 10h`), prints crash message (`int 21h`), and restores all 16 IRQ vectors. |
| `initialize_native_driver_` | `src/drvinit.s` | Queries DPMI PIC base vectors (`int 31h` AX=0400h), saves PIC masks, and allocates LDT selectors for `0xA0000` and `0xB8000`. |
| `finalize_native_driver_` | `src/drvinit.s` | Restores original PIC masks and frees the VGA/console LDT selectors. |
| `allocate_ldt_selector_` | `src/ldtdrv.s` | Allocates a DPMI LDT descriptor (`int 31h` AX=0000h). |
| `set_ldt_base_` | `src/ldtdrv.s` | Sets an LDT descriptor linear base address (`int 31h` AX=0007h). |
| `set_ldt_limit_` | `src/ldtdrv.s` | Sets an LDT descriptor segment limit (`int 31h` AX=0008h). |
| `free_ldt_selector_` | `src/ldtdrv.s` | Frees a DPMI LDT descriptor (`int 31h` AX=0001h). |
| `unmask_irq_` | `src/irqmask.s` | Clears an IRQ bit in the 8259 PIC mask registers (`0x21`/`0xA1`). |
| `mask_irq_` | `src/irqmask.s` | Sets an IRQ bit in the 8259 PIC mask registers (`0x21`/`0xA1`). |
| `restore_irq_mask_` | `src/irqmask.s` | Restores one IRQ bit from `_saved_pic_mask` to the 8259 PIC. |
| `get_pm_irq_vector_` | `src/irqvect.s` | Reads a protected-mode IRQ vector via DPMI (`int 31h` AX=0204h). |
| `set_pm_irq_vector_` | `src/irqvect.s` | Sets a protected-mode IRQ vector via DPMI (`int 31h` AX=0205h). |
| `get_rm_irq_vector_` | `src/irqvect.s` | Reads a real-mode IRQ vector via DPMI (`int 31h` AX=0200h). |
| `set_rm_irq_vector_` | `src/irqvect.s` | Sets a real-mode IRQ vector via DPMI (`int 31h` AX=0201h). |
| `get_dos_irq_vector_` | `src/irqvect.s` | Reads an interrupt vector via DOS (`int 21h` AH=35h). |
| `set_dos_irq_vector_` | `src/irqvect.s` | Sets an interrupt vector via DOS (`int 21h` AH=25h). |

#### PIT Hardware Timers & IRQ0 Handlers — 8 functions

**Why not ported:** Directly programs the PC 8253/8254 PIT (`0x40`/`0x43`) and hooks hardware IRQ0, including VGA-retrace-synchronized PIT rescheduling. Replaced by SDL timing (`SDL_GetTicks` / `SDL_GetPerformanceCounter` / SDL timers) and the SDL audio callback.

| Symbol | Source | Original Role |
| --- | --- | --- |
| `set_timer_rate_` | `src/timerset.s` | Hooks DOS IRQ0 with `timer_irq_handler_` and reprograms the PIT. |
| `install_protected_timer_` | `src/timerset.s` | Hooks PM and RM IRQ0 vectors for high-rate sound/timer polling and sets PIT divisor. |
| `timer_irq_handler_` | `src/timerirq.s` | IRQ0 ISR incrementing tick counters, invoking `_tick_timer_handlers[0..2]`, and chaining to the BIOS 18.2 Hz tick. |
| `poll_protected_timer_` | `src/timerirq.s` | Timer tick dispatch helper invoked from high-frequency PC-speaker/OPL IRQ0 handlers. |
| `shutdown_tick_timer_` | `src/timerend.s` | Disables timer callbacks, restores IRQ0 vectors, and resets PIT channel 0 to 18.2 Hz. |
| `restore_timer_vectors_` | `src/timerv.s` | Restores saved DOS/PM/RM IRQ0 vectors and PIC mask. |
| `program_pit_` | `src/pitprog.s` | Programs PIT channel 0 to a fixed rate or measures/locks it to VGA vertical retrace (`0x3DA`). |
| `adjust_pit_period_` | `src/pitadj.s` | Scales `_pit_period` by `2/3` (`0xAAAA >> 16`) and sets `_pit_sync_pending`. |

#### Keyboard & Game-Port Joystick Hardware Drivers — 7 functions

**Why not ported:** Hooks DOS keyboard IRQ1 (`int 21h` AH=25h/35h, vector 09h), reads PS/2 scancodes from port `0x60`, and busy-polls the analog ISA game port (`0x201`). Replaced by SDL keyboard and joystick/gamepad event handling. *(Note: `get_buffered_ascii_code_` and `get_buffered_scan_code_` will be replaced by thin C wrappers over the new SDL input queue rather than porting their `cli`/`sti` assembly.)*

| Symbol | Source | Original Role |
| --- | --- | --- |
| `install_keyboard_` | `src/kbdhook.s` | Saves and hooks INT 09h to `keyboard_irq_`. |
| `restore_keyboard_` | `src/kbdhook.s` | Restores the original INT 09h handler. |
| `keyboard_irq_` | `src/kbdirq.s` | IRQ1 ISR reading port `0x60`, tracking extended `0xE0` prefixes, updating `_keyboard_state`, translating ASCII/shift maps, and detecting Ctrl+Alt+Del. |
| `get_buffered_ascii_code_` | `src/kbdlow.s` | Atomically (`cli`/`sti`) reads and clears `_pending_ascii_code`. |
| `get_buffered_scan_code_` | `src/kbdlow.s` | Atomically (`cli`/`sti`) reads and clears `_pending_scan_code`. |
| `read_joystick_` | `src/joyport.s` | Disables interrupts and busy-polls ISA game port `0x201` to time X/Y capacitor discharge (menu joystick). |
| `read_race_joystick_` | `src/joyport.s` | Identical ISA game port `0x201` axis-timing loop compiled for the race module. |

#### VGA / SVGA / VESA Hardware I/O — 7 functions

**Why not ported:** Directly invokes VGA/VESA BIOS (`int 10h`) and writes VGA/SVGA I/O registers (DAC `0x3C8`/`0x3C9`, CRTC `0x3D4`, status `0x3DA`, Sequencer `0x3C4`, Graphics Controller `0x3CE`). Replaced by SDL window/renderer/texture presentation, software palette-to-RGBA conversion, and SDL VSync/frame pacing.

| Symbol | Source | Original Role |
| --- | --- | --- |
| `set_vga_mode_` | `src/vgaio.s` | Calls BIOS `int 10h` AX=0013h (320×200×256 VGA Mode 13h). |
| `restore_text_mode_` | `src/vgaio.s` | Calls BIOS `int 10h` AX=0003h (80×25 text mode). |
| `wait_vertical_retrace_` | `src/vgaio.s` | Busy-waits on VGA status port `0x3DA` bit 3 (vertical retrace). |
| `_set_palette_bgr@16` | `src/vgaio.s` | Writes a single 6-bit RGB entry to VGA DAC ports `0x3C8`/`0x3C9`. (In SDL, replaced by updating an in-memory 256-entry palette array.) |
| `_set_crt_start@4` | `src/vgaio.s` | Programs VGA CRTC registers 12/13 (`0x3D4`) for hardware display start offset (unused in retail C code). |
| `set_video_bank_` | `src/vgabank.s` | Switches 64 KB SVGA memory banks via VESA (`int 10h` AX=4F05h), Trident (`0x3C4`), or Cirrus (`0x3CE`) registers. |
| `wait_display_blank_intervals_` | `src/blankint.s` | Busy-waits for `N` VGA horizontal/display blank intervals on port `0x3DA` bit 0. |

#### ISA DMA Controller (`src/dmaio.s`) — 2 functions

**Why not ported:** Programs the 8237 ISA DMA controller ports for Sound Blaster and Gravis Ultrasound hardware transfers. SDL audio streaming handles all OS audio buffering.

| Symbol | Source | Original Role |
| --- | --- | --- |
| `program_dma_transfer_` | `src/dmaio.s` | Masks an ISA DMA channel, clears flip-flop, writes mode/page/address/count registers, and unmasks the channel. |
| `read_dma_remaining_` | `src/dmaio.s` | Reads the remaining transfer count from an ISA DMA channel's count port (with stability double-read). |

#### Sound Blaster Hardware Driver (`src/sbdsp.s`, `src/sbirq.s`) — 12 functions

**Why not ported:** Direct ISA Sound Blaster DSP/mixer port I/O, DMA double-buffering, and IRQ handling. Replaced by SDL audio consuming PCM directly from the ported C software mixer.

| Symbol | Source | Original Role |
| --- | --- | --- |
| `write_sb_dsp_command_` | `src/sbdsp.s` | Polls DSP write-status port and sends a command byte to the SB DSP. |
| `read_sb_dsp_` | `src/sbdsp.s` | Polls DSP read-status port and reads a data byte from the SB DSP. |
| `get_sb_dsp_version_` | `src/sbdsp.s` | Sends DSP command `0xE1` and reads major/minor SB DSP version bytes. |
| `configure_sb_stereo_` | `src/sbdsp.s` | Configures SB Pro mixer register `0x0E` for stereo/mono output. |
| `configure_sb_ports_` | `src/sbdsp.s` | Derives all SB mixer/DSP/ack I/O port addresses from the base port, IRQ, and DMA channel. |
| `start_sound_backend_sb_` | `src/sbdsp.s` | Initializes SB 1.x/2.x/Pro/16 DMA playback, programs sample rate and auto-init transfer, and installs the SB IRQ. |
| `service_sb_irq_` | `src/sbdsp.s` | Acknowledges 8/16-bit SB DSP interrupts and triggers `render_software_mixer_` for the next DMA half-buffer. |
| `sb_stream_tick_` | `src/sbdsp.s` | Polls DMA position / streams buffers for SB playback and invokes `render_software_mixer_`. |
| `sb_irq_handler_` | `src/sbirq.s` | Hardware ISR for Sound Blaster IRQ (sends PIC EOI and calls `service_sb_irq_`). |
| `install_sb_irq_` | `src/sbirq.s` | Saves and hooks the SB DOS IRQ vector and unmasks the IRQ on the PIC. |
| `restore_sb_irq_` | `src/sbirq.s` | Resets SB DSP, mutes speaker (`0xD3`), restores PIC mask, and restores the saved IRQ vector. |
| `reset_sb_dsp_` | `src/sbirq.s` | Pulses SB DSP reset port (`base+6`) and reads DSP version. |

#### Gravis Ultrasound (GUS) Hardware Driver (`src/gusdma.s`, `src/gusirq.s`, `src/gusport.s`, `src/gussvc.s`, `src/gusvoice.s`) — 27 functions

**Why not ported:** Direct Gravis Ultrasound GF1 synth, onboard DRAM, DMA, and hardware voice driver. On SDL, all S3M/XM music and PCM SFX are mixed uniformly by the ported C software mixer, eliminating the need for a separate hardware wavetable backend.

| Symbol | Source | Original Role |
| --- | --- | --- |
| `gus_prepare_dma_` | `src/gusdma.s` | Initializes GUS timer/IRQ control registers for DMA streaming. |
| `gus_configure_dma_` | `src/gusdma.s` | Programs GUS IRQ and DMA routing latches on the GF1 chip. |
| `stop_sound_backend_20_` | `src/gusdma.s` | Stops GUS playback, silences voices, and restores GUS IRQ/PIC state. |
| `gus_stop_all_voices_` | `src/gusdma.s` | Loops over all 32 GUS hardware voices and halts each one. |
| `gus_schedule_timer_` | `src/gusdma.s` | Programs the GUS onboard timer register for tracker tick interrupts. |
| `service_gus_dma_` | `src/gusdma.s` | Renders software-mixed audio and schedules GUS DMA uploads (GUS software-mixing mode). |
| `start_sound_backend_20_` | `src/gusdma.s` | Starts the GUS audio backend (hardware voice mixing or DMA streaming). |
| `gus_clear_irq_status_` | `src/gusdma.s` | Reads GUS IRQ, DMA, timer, and voice status registers to clear pending interrupts. |
| `gus_irq_entry_` | `src/gusirq.s` | GUS hardware ISR handling timer ticks (calling tracker callbacks + `service_gus_channels_`) and DMA completion IRQs. |
| `gus_wait_7_reads_` | `src/gusport.s` | Hardware timing delay via 7 ISA `in` reads from `_gus_base_port`. |
| `gus_wait_70_reads_` | `src/gusport.s` | Hardware timing delay via 10× `gus_wait_7_reads_`. |
| `gus_stop_voice_` | `src/gusport.s` | Halts the currently selected GF1 voice (register `0x00`). |
| `gus_get_current_address_` | `src/gusport.s` | Reads the current 20-bit DRAM playback address of a GUS voice (`0x8A`/`0x8B`). |
| `gus_finish_irq_setup_` | `src/gusport.s` | Enables GUS IRQ output via `_gus_control_port`. |
| `gus_read_dram_` | `src/gusport.s` | Reads one byte from GUS onboard DRAM (`0x43`/`0x44`/DRAM port). |
| `gus_write_dram_` | `src/gusport.s` | Writes one byte to GUS onboard DRAM. |
| `configure_gus_ports_` | `src/gusport.s` | Derives all GUS I/O port addresses from the base port, IRQ, and DMA channel. |
| `gus_upload_dram_` | `src/gusport.s` | Copies a sample buffer from host RAM into GUS onboard DRAM. |
| `gus_get_relative_position_` | `src/gusport.s` | Computes a GUS hardware voice's current sample offset (handling ping-pong direction). |
| `gus_read_aux_port_` | `src/gusport.s` | Reads one byte from `_gus_aux_port`. |
| `service_gus_channels_` | `src/gussvc.s` | Synchronizes the 32 logical mixer channels to GF1 hardware voice registers (triggers, loops, ping-pong, volume ramps, pan, frequency). |
| `gus_set_current_address_` | `src/gusvoice.s` | Sets GF1 voice current DRAM address (registers `0x0A`/`0x0B`). |
| `gus_set_start_address_` | `src/gusvoice.s` | Sets GF1 voice loop-start DRAM address (registers `0x02`/`0x03`). |
| `gus_set_end_address_` | `src/gusvoice.s` | Sets GF1 voice loop-end DRAM address (registers `0x04`/`0x05`). |
| `gus_set_pan_` | `src/gusvoice.s` | Sets GF1 voice stereo pan position (register `0x0C`). |
| `gus_set_frequency_` | `src/gusvoice.s` | Sets GF1 voice playback frequency control word (register `0x01`). |
| `gus_ramp_volume_` | `src/gusvoice.s` | Sets or smoothly ramps GF1 voice volume (registers `0x07`/`0x08`/`0x09`/`0x0D`). |

#### OPL/AdLib DAC & PC Speaker Hardware Drivers (`src/oplport.s`, `src/pcspkr.s`) — 8 functions

**Why not ported:** Low-end DOS PCM output hacks using the PC speaker PWM (`0x42`/`0x61`) and AdLib OPL2 carrier amplitude register (`0x388`/`0x389`) driven from high-rate timer IRQs (plus self-modifying code patching of the OPL wait loop). Not used for FM music; completely replaced by SDL audio.

| Symbol | Source | Original Role |
| --- | --- | --- |
| `write_opl_register_` | `src/oplport.s` | Writes an OPL2 register/value pair to `dx`/`dx+1` with ISA bus delay loops. |
| `activate_sound_service_` | `src/oplport.s` | Patches `NOP`s into `_opl_wait_patch_site` and `_opl_timer_patch_site` (self-modifying code). |
| `deactivate_sound_service_` | `src/oplport.s` | Restores the original bytes at `_opl_wait_patch_site` and `_opl_timer_patch_site`. |
| `reset_adlib_` | `src/oplport.s` | Initializes AdLib OPL2 (`0x388`) into the fixed carrier state used for 6-bit PCM DAC playback. |
| `pcspkr_irq_entry_` | `src/pcspkr.s` | High-rate IRQ0 handler outputting mixed PCM bytes to PIT channel 2 (`0x42`) for PC speaker audio and invoking `render_software_mixer_`. |
| `enable_pc_speaker_` | `src/pcspkr.s` | Enables PC speaker gate and PIT channel 2 one-shot mode (`0x43`/`0x61`). |
| `disable_pc_speaker_` | `src/pcspkr.s` | Disables PC speaker gate (`0x61`) and resets PIT channel 2 (`0x43`). |
| `opl_irq_entry_` | `src/pcspkr.s` | High-rate IRQ0 handler streaming mixed PCM bytes directly to AdLib port `0x389` and invoking `render_software_mixer_`. |

#### DOS Real-Mode Serial UART Interrupt (`src/rmirq.s`) — 1 function

**Why not ported:** 16-bit real-mode 8250/16550 UART serial COM-port ISR (copied into conventional DOS memory along with `_real_mode_acknowledgements`). Multiplatform multiplayer will use modern networking (UDP/TCP sockets or SDL_net) instead of DOS serial IRQs.

| Symbol | Source | Original Role |
| --- | --- | --- |
| `serial_real_mode_interrupt_` | `src/rmirq.s` | 16-bit real-mode UART ISR servicing TX/RX FIFOs and line/modem status into conventional-memory ring buffers. |

#### DOS Disk Cache, Debug & Unused Dead Code — 4 functions

**Why not ported:** DOS-specific (`SMARTDRV`) or completely unreferenced dead code retained only for byte-matching the original DOS binary.

| Symbol | Source | Original Role |
| --- | --- | --- |
| `flush_smartdrv_` | `src/smpxor.s` | Calls DOS multiplex `int 2Fh` AX=4A10h to flush the SMARTDRV disk cache (DOS-only, unreferenced). |
| `decode_delta_sample_8_` | `src/smpxor.s` | In-place 8-bit delta PCM decoder from the ESP sound library (unreferenced dead code). |
| `cycle_sound_debug_palette_` | `src/sndtest.s` | Debug timing loop that cycles VGA DAC color 0 via ports `0x3C8`/`0x3C9` (unreferenced). |
| `initialize_mixer_defaults_` | `src/mixcore.s` | Unused ESP library bootstrap (`mixer.c` initializes mixer state directly). |

---

### 2.2 Inline Assembly (`#pragma aux`) — 16 Definitions

| Function | Source | Original Role & Why Not Ported |
| --- | --- | --- |
| `set_vesa_640x480` | `src/config.c:687` | Calls VESA BIOS `int 10h` AX=4F02h BX=0101h (640×480×256). Replaced by SDL window/renderer. |
| `set_vesa_640x480` | `src/options.c:1091` | Duplicate of VESA 640×480 mode switch. Replaced by SDL. |
| `set_vesa_640x480` | `src/raceseq.c:17` | Duplicate of VESA 640×480 mode switch. Replaced by SDL. |
| `set_vesa_640x480` | `src/statscr.c:24` | Duplicate of VESA 640×480 mode switch. Replaced by SDL. |
| `set_vga_mode_13h` | `src/menugfx.c:153` | Calls VGA BIOS `int 10h` AX=0013h (320×200×256). Replaced by SDL. |
| `wait_vga_retrace` | `src/menugfx.c:158` | Disables interrupts and busy-waits on VGA status port `0x3DA` bit 3. Replaced by SDL VSync / frame pacing. |
| `_svb_vesa` | `src/menugfx.c:834` | VESA BIOS `int 10h` AX=4F05h bank switch. Replaced by flat SDL framebuffer/texture. |
| `_svb_trident` | `src/menugfx.c:845` | Trident SVGA bank switch (`0x3C4` reg `0x0E`). Replaced by SDL. |
| `_svb_cirrus` | `src/menugfx.c:856` | Cirrus Logic SVGA bank switch (`0x3CE` reg `0x09`/`0x08`). Replaced by SDL. |
| `_wait_hblank_one` | `src/racehud.c:1386` | Busy-waits for one VGA horizontal blank on port `0x3DA` bit 0. Replaced by SDL timing. |
| `set_error_text_mode` | `src/sndsel.c:19` | Calls VGA BIOS `int 10h` AX=0003h (text mode) before printing fatal errors. Replaced by standard stderr / SDL message box. |
| `probe_sb_reset` | `src/sbprobe.h:7` | Probes ISA Sound Blaster DSP reset port (`base+6`/`base+10`/`base+14`). Replaced by SDL audio. |
| `probe_sb_version` | `src/sbprobe.h:52` | Queries ISA Sound Blaster DSP version (`0xE1`). Replaced by SDL audio. |
| `invoke_ipx_real_mode` | `src/ipxint.h:15` | Invokes Novell IPX `int 7Ah` via DPMI real-mode call (`int 31h` AX=0300h). Replaced by modern sockets / SDL_net. |
| `disable_interrupts` | `src/netstart.c:526` | Raw x86 `cli` instruction around DOS network/timer setup. Illegal in user space on modern OSes; replaced by standard synchronization if needed. |
| `enable_interrupts` | `src/netstart.c:528` | Raw x86 `sti` instruction paired with `disable_interrupts`. Illegal in user space on modern OSes. |

---

## Summary Counts

| Category | Port to C | Do Not Port | Total |
| --- | ---: | ---: | ---: |
| Standalone assembly (`.s`) | 14 | 111 | **125** |
| Inline assembly (`#pragma aux` with instructions) | 44 | 16 | **60** |
| **Total** | **58** | **127** | **185** |
