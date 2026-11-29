# Building Death Rally

## Requirements

- Python 3.9 or later. Only the standard library is used.
- DOSBox-X or DOSBox, available in `PATH` or selected explicitly.
- GNU x86 assembler supporting `--32`:
  - On x86/x86_64 Linux, standard `binutils` (`/usr/bin/as`) works directly.
  - On Apple Silicon macOS or other non-x86 hosts, install `i686-elf-binutils`
    (`i686-elf-as`).
- Watcom C/C++ 10.6, containing `BINW`, `H`, and `LIB386`, specifically:
  - 32-bit C compiler and DOS extender (`BINW/WCC386.EXE`, `BINW/DOS4GW.EXE`,
    `BINW/W32RUN.EXE`)
  - Watcom C headers (`H/*.H` and `H/SYS/*.H`)
  - 32-bit DOS register-calling runtime libraries (`LIB386/DOS/CLIB3R.LIB`,
    `LIB386/DOS/EMU387.LIB`, `LIB386/DOS/GRAPH.LIB`, and `LIB386/MATH387R.LIB`)

PMODE/W v1.24 (`PMODEW.EXE`, `PMWSETUP.EXE`, `PMWBIND.EXE`, `PMWLITE.EXE`) is
MIT-licensed and included in [scripts/pmodew124/](scripts/pmodew124/).

The historical Watcom compiler and PMODE/W tools do the actual compilation and
executable compression. Python runs them in DOS and performs object layout and
OS/2 Linear Executable (LE) assembly.

The build checks the required Watcom and PMODE/W files against
[scripts/build.json](scripts/build.json). Different compiler or library releases
can produce different bytes even when the game behaves the same. The Watcom
installation is read, never modified.

## One-command build

From this directory:

```sh
python3 scripts/build.py --toolchain /path/to/WATCOM106
```

On Windows, use `py -3` instead of `python3` if appropriate:

```bat
py -3 scripts\build.py --toolchain C:\WATCOM106 --dosbox "C:\DOSBox-X\dosbox-x.exe"
```

For an emulator outside `PATH`:

```sh
python3 scripts/build.py --toolchain /path/to/WATCOM106 --dosbox /path/to/dosbox-x
```

On macOS, an application-bundle executable can be specified directly:

```sh
python3 scripts/build.py --toolchain /path/to/WATCOM106 \
  --dosbox /Applications/dosbox-x.app/Contents/MacOS/dosbox-x
```

You can set `WATCOM106`, `DOSBOX`, and `ASSEMBLER` environment variables instead
of passing those arguments each time. Run `python3 scripts/build.py --help` for
all options.

The working directory need not be the source directory: invoke the script by its
path. The default output is `build/RALLY.EXE` in the repository, regardless of
the working directory. The build creates `build/` automatically, and Git ignores
that directory. `--output PATH` selects another location; relative paths are
resolved against the working directory.

Build scripts, configuration, and regression tests live in `scripts/`. To run
the tests from the repository root:

```sh
python3 -B -m unittest discover -s scripts
```

## GitHub Actions

[Build and verify](.github/workflows/build.yml) runs on every push to `main`.
It runs the regression tests, compiles the game on Ubuntu using DOSBox under
Xvfb and the system GNU `as --32`, and checks the complete executable against
the SHA-256 in [scripts/build.json](scripts/build.json). A mismatch fails the
workflow; only a verified `RALLY.EXE` is uploaded as the `rally-exe` workflow
artifact, retained for seven days.

### Toolchain setup

Provide your own Watcom C/C++ 10.6 installation through the repository Actions
secret `WATCOM106_ARCHIVE_URL`. Set it to an HTTPS URL from which the runner can
download a gzip-compressed tar archive without interactive authentication (for
example, a private signed URL). Keep the URL valid for future builds. The
archive must contain uppercase `BINW/`, `H/`, and `LIB386/` directories at its
root, not inside an enclosing `WATCOM106/` directory:

```sh
tar -czf watcom106.tar.gz -C /path/to/WATCOM106 \
  BINW/WCC386.EXE BINW/DOS4GW.EXE BINW/W32RUN.EXE \
  H LIB386/DOS/CLIB3R.LIB LIB386/DOS/EMU387.LIB \
  LIB386/DOS/GRAPH.LIB LIB386/MATH387R.LIB
```

Use an installation that passes the normal build's toolchain checks. Store and
provide access to it only as permitted by its license. Do not commit the archive
or its URL. The workflow does not cache or upload the toolchain; it only uploads
the verified game executable. No original game executable is required.

### Tagged releases

[Release](.github/workflows/release.yml) runs for pushed tags beginning with `v`.
It requires a complete SemVer tag, such as `v1.0.0`, `v1.0.0-rc.1`, or
`v1.0.0+build.1`; malformed `v` tags fail before building. Other tags are
ignored. The workflow calls the same build-and-verify workflow at the tagged
revision. Only after that succeeds does it create a GitHub release on the
existing tag, using the version without the `v` prefix as the release title,
generated release notes, and `RALLY.EXE` as an asset. SemVer prerelease tags are
marked as GitHub prereleases. The version labels the release; it does not alter
the executable.

After these workflows are on `main` and the secret is configured:

```sh
git tag v1.0.0
git push origin v1.0.0
```

Only the publishing job has `contents: write` permission, using the built-in
`GITHUB_TOKEN`; no personal access token is needed. Repository or organization
policy must allow release creation. Existing releases are not overwritten:
publishing the same tag again fails rather than replacing its assets.

## What happens

1. Validate the selected Watcom C 10.6 and PMODE/W v1.24 tool checksums.
2. Compile every C unit with `WCC386.EXE` in DOSBox and assemble every `.s`
   routine with GNU `as --32` inside a fresh temporary directory.
3. Extract the declared Watcom 10.6 runtime modules from `CLIB3R.LIB`,
   `EMU387.LIB`, `GRAPH.LIB`, and `MATH387R.LIB`.
4. Bind symbols, validate segment alignment and non-overlapping initialized/BSS
   extents, resolve relocations, and fill Watcom's canonical 1/2/3-byte
   intra-translation-unit alignment NOPs (`90`, `8b c0`, `8d 40 00`).
5. Assemble an unbound 32-bit OS/2 Linear Executable (`RALLY.LE`) reproducing
   Watcom `WLINK`'s 4 KB page fixup chunking.
6. Configure the PMODE/W v1.24 stub (`PMWSETUP /Q /B0 /L65535`), bind `RALLY.LE`
   (`PMWBIND /B /O`), and compress with `PMWLITE /C0`.
7. Verify the complete executable's SHA-256 and byte length. Only an exact match
   publishes `build/RALLY.EXE`.

The reference executable is **not** an input. All application code and
initialized data come from this repository; native runtime modules come from
your Watcom 10.6 installation.

## Hardware assembly

Low-level hardware, interrupt, DPMI, and rasterization routines stay in 32-bit
x86 assembly (`.s`) using DOS 8.3 filenames:

| Area | Sources | Purpose |
| --- | --- | --- |
| Keyboard & Joystick | `kbdhook.s`, `kbdirq.s`, `kbdlow.s`, `joyport.s` | IRQ1 installation/handler, scan-code queue, and game-port axis timing. |
| Timers & IRQs | `timerirq.s`, `timerset.s`, `timerend.s`, `timerv.s`, `pitadj.s`, `pitprog.s`, `irqmask.s`, `irqvect.s`, `rmirq.s`, `blankint.s` | PIT programming, protected/real-mode IRQ hooks, PIC masks, and timer callbacks. |
| DPMI & Driver Core | `dpmihook.s`, `drvinit.s`, `drvclean.s`, `exclean.s`, `ldtdrv.s`, `dmaio.s` | DPMI real-mode callbacks, LDT descriptors, DMA channels, and cleanup. |
| Sound Blaster & GUS | `sbdsp.s`, `sbirq.s`, `sndtest.s`, `gusdma.s`, `gusirq.s`, `gusport.s`, `gussvc.s`, `gusvoice.s` | Sound Blaster DSP/IRQ probing and Gravis Ultrasound voice/DMA drivers. |
| OPL, PC Speaker & Mixer | `oplport.s`, `pcspkr.s`, `mixcore.s`, `mixreset.s`, `softmix.s`, `smpxor.s` | FM synth port writes, PC speaker driver, software mixer loops, and sample XOR decoding. |
| Video & Graphics | `vgabank.s`, `vgaio.s`, `triangle.s`, `bpk.s` | VGA bank switching/I/O, software triangle rasterizer, and BPK decompression. |

## Errors and cleanup

Compiler, assembler, linker, and packer errors are printed to the terminal. A
mismatch returns a nonzero exit status and leaves any previously published
executable unchanged. All temporary objects, logs, `RALLY.LE`, and emulator
configuration files are removed when the build finishes.

An emulator window may appear during compilation. Leave it running until the
build completes. There are no background workers or persistent build caches.
Build scratch directories use the `drally-` prefix in the system temporary
directory.

This build intentionally enforces the original SHA-256. Source modifications
that change the executable are rejected rather than reported as a matching
build.
