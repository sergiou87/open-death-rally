# Death Rally (DOS)

A source reconstruction of **Death Rally by Remedy Entertainment** (DOS Full
Version 1.1, 1996) that builds a byte-for-byte match of the original retail DOS
executable.

The game is written in reconstructed C and 32-bit x86 assembly. The compiler and
runtime libraries are from Watcom C/C++ 10.6, and the DOS extender and packer are
from PMODE/W v1.24. This is not a modern PC port, and the source-file
organization is reconstructed rather than recovered from the original developer.

## Building

Install Python 3.9 or later, DOSBox-X (or DOSBox), a GNU x86 assembler
(`binutils` / `i686-elf-binutils`), and provide a Watcom C/C++ 10.6 installation.
Then run:

```sh
python3 scripts/build.py --toolchain /path/to/WATCOM106
```

No Python packages, Node.js, or original game executable are needed. See
[BUILD.md](BUILD.md) for setup and troubleshooting.

The build publishes `build/RALLY.EXE` only after its SHA-256 matches.
The `build/` directory is ignored by Git.

```text
590bfe5891ea3b3e3e6c15f3cb937c7b3de176b95c5021ce5881b5ddfff42b9a
```

The expected executable is 374,621 bytes, including the PMODE/W v1.24 DOS
extender stub, compressed Linear Executable (LE) objects, and relocation tables.
Temporary files are removed on success, failure, or an ordinary keyboard
interrupt. No build history or tracing is retained.

## What is included

- [src/](src/): C, headers, 32-bit x86 assembly, and initialized game data.
- [scripts/build.py](scripts/build.py): a fresh compile, assembly, LE link,
  PMODE/W pack, and SHA-256 verification.
- [scripts/omf.py](scripts/omf.py) and [scripts/elf.py](scripts/elf.py): OMF and
  ELF32 object readers and relocation resolvers.
- [scripts/link_pmw1.py](scripts/link_pmw1.py): 32-bit OS/2 Linear Executable
  (LE) builder, Watcom intra-TU alignment pad filler, and PMODE/W v1.24 packer
  driver.
- [scripts/pmodew124/](scripts/pmodew124/): MIT-licensed PMODE/W v1.24 extender
  and packing tools (`PMODEW.EXE`, `PMWSETUP.EXE`, `PMWBIND.EXE`, `PMWLITE.EXE`).
- [scripts/build.json](scripts/build.json): compiler flags, object layout,
  symbol bindings, toolchain checksums, and required Watcom 10.6 runtime modules.
- Hardware and low-level driver routines remain in 32-bit x86 assembly (`.s`)
  for keyboard/timer/Sound Blaster/GUS IRQs, DMA, DPMI, VGA, OPL, PC speaker,
  BPK decompression, and software triangle rasterization. See
  [BUILD.md](BUILD.md#hardware-assembly).

The Python tools reproduce object placement, relocation ordering, and LE/PMW1
packaging that would otherwise depend on the original link arrangement. They do
not copy game instructions or data from an original executable.

## Running

Use the rebuilt `RALLY.EXE` with the data files (`.BPA`, `.PCX`, etc.) from your
own Death Rally distribution. The external graphics, track, and sound assets are
not included. Building does not launch the game or establish gameplay-test
coverage.

## Credits and rights

Death Rally was created by Remedy Entertainment and published by Apogee Software
/ 3D Realms. This is an unofficial reconstruction, not a claim of authorship of
the original game or an endorsement by its creators. Original game content and
Watcom tools retain their respective rights. No Watcom compiler binaries or
runtime libraries are distributed here. PMODE/W v1.24 is distributed under its
MIT license (see [scripts/pmodew124/LICENSE.txt](scripts/pmodew124/LICENSE.txt)).
