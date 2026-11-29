#!/usr/bin/env python3
"""Build Death Rally with Watcom C 10.6, GNU as, and PMODE/W 1.24."""

import argparse
from dataclasses import replace
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True

SCRIPTS = Path(__file__).resolve().parent
ROOT = SCRIPTS.parent
if str(SCRIPTS) not in sys.path:
    sys.path.insert(0, str(SCRIPTS))

from elf import read_elf_code, read_elf_module
from link_pmw1 import (
    build_le,
    build_unrelocated_objects,
    fill_watcom_intra_tu_pads,
    pack_pmw1,
    record_code_fixups,
    record_section_fixups,
)
from omf import Code, SectionBinding, SectionPiece, SelectorBinding, read_code, read_data, read_library, read_module


def digest(data):
    return hashlib.sha256(data).hexdigest()


def dos_path(path):
    text = str(path.resolve())
    if any(character in text for character in '"\r\n'):
        raise ValueError("DOSBox mount paths cannot contain quotes or newlines")
    return '"' + text + '"'


def run_dos(work_dir, script, emulator, mounts=()):
    work_dir = Path(work_dir)
    conf_lines = [
        "[sdl]",
        "fullscreen=false",
        "output=surface",
        "[dosbox]",
        "memsize=63",
        "[cpu]",
        "core=normal",
        "cputype=auto",
        "cycles=max",
        "[mixer]",
        "nosound=true",
        "[midi]",
        "mpu401=none",
        "[sblaster]",
        "sbtype=none",
        "[autoexec]",
        "@echo off",
        "mount c " + dos_path(work_dir),
    ]
    for drive, path in mounts:
        conf_lines.append(f"mount {drive} " + dos_path(path))
    conf_lines.extend(["C:", f"call {script}", "exit", ""])
    config_path = work_dir / "DOSBOX.CONF"
    config_path.write_text("\n".join(conf_lines), encoding="utf-8")

    env = dict(os.environ, SDL_AUDIODRIVER="dummy")
    command = [str(emulator), "-conf", str(config_path), "-noconsole"]
    if "dosbox-x" in emulator.name.lower():
        env.setdefault("SDL_VIDEODRIVER", "dummy")
        command.extend(["-silent", "-nogui", "-nomenu", "-fastlaunch", "-nopromptfolder"])
    result = subprocess.run(
        command,
        cwd=work_dir,
        env=env,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        timeout=600,
    )
    if result.returncode:
        raise RuntimeError(
            "DOSBox exited with status %d:\n%s"
            % (result.returncode, result.stdout.decode("utf-8", errors="replace"))
        )


def find_assembler():
    for name in ("i686-elf-as", "i386-elf-as", "x86_64-elf-as"):
        path = shutil.which(name)
        if path:
            return Path(path)
    system_as = shutil.which("as")
    if system_as:
        probe = subprocess.run(
            [system_as, "--32", "-o", os.devnull, "-"],
            input=b"",
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        )
        if probe.returncode == 0:
            return Path(system_as)
    raise ValueError("GNU x86 assembler required; install binutils or i686-elf-binutils, or pass --assembler")


def source_language(item):
    source = item["source"]
    if not re.fullmatch(r"[a-zA-Z0-9_]{1,8}\.(?:c|s)", source):
        raise ValueError(f"Expected DOS 8.3 C or assembly source name: {source}")
    return "assembly" if source.endswith(".s") else "c"


def compiler_flags(config, item):
    flags = item.get("compiler_flags", config["compiler_flags"]) + item.get("extra_flags", [])
    if any(not re.fullmatch(r"-[A-Za-z0-9_=]+\+?", flag) for flag in flags):
        raise ValueError("Invalid Watcom compiler flag")
    return flags


def assembler_flags(config, item):
    flags = config.get("assembler_flags", []) + item.get("assembler_flags", [])
    if any(not re.fullmatch(r"-{1,2}[A-Za-z0-9_=]+", flag) for flag in flags):
        raise ValueError("Invalid GNU assembler flag")
    return flags


def place_bytes(candidate, coverage, address, data):
    if type(address) is not int or address < 0 or not data:
        raise ValueError("Invalid placement address or empty byte range")
    end = address + len(data)
    for start, stop in coverage:
        left, right = max(start, address), min(stop, end)
        if left < right and candidate[left:right] != data[left - address:right - address]:
            raise ValueError(f"Conflicting byte ranges at {left:#x}..{right:#x}")
    if end > len(candidate):
        candidate.extend(b"\0" * (end - len(candidate)))
    candidate[address:end] = data
    coverage.append([address, end])


def section_binding(section, layout):
    if type(layout) is int:
        pieces = (SectionPiece(0, len(section.data), layout),)
    elif isinstance(layout, list):
        pieces = tuple(SectionPiece(**piece) for piece in layout)
    else:
        raise ValueError("Section layout must be an address or explicit pieces")
    return SectionBinding(len(section.data), pieces)


def bss_binding(size, layout, objects):
    if type(size) is not int or size <= 0:
        raise ValueError("Invalid BSS size")
    binding = section_binding(Code("@bss", bytes(size), []), layout)
    ranges = sorted((piece.address, piece.address + piece.size) for piece in binding.pieces)
    if any(end > following for (_, end), (following, _) in zip(ranges, ranges[1:])):
        raise ValueError("BSS pieces overlap in memory")
    for piece in binding.pieces:
        start, end = piece.address, piece.address + piece.size
        if not any(
            obj["base"] + obj["initialized_size"] <= start < end <= obj["base"] + obj["virtual_size"]
            for obj in objects
        ):
            raise ValueError(f"BSS range {start:#x}..{end:#x} is outside object BSS")
    return binding


def section_piece_bytes(section, piece, bindings):
    start, end = piece.offset, piece.offset + piece.size
    fixups = []
    for fixup in section.fixups:
        if fixup.offset < end and start < fixup.offset + fixup.width:
            if not start <= fixup.offset < fixup.offset + fixup.width <= end:
                raise ValueError("Section layout splits a relocation field")
            fixups.append(replace(fixup, offset=fixup.offset - start))
    return Code(section.symbol, section.data[start:end], fixups).relocate(piece.address, bindings)


def storage_bindings(module, item, objects):
    bindings, defined = {}, {}
    for name, address in item.get("section_markers", {}).items():
        if name not in module.markers or type(address) is not int:
            raise ValueError(f"Invalid empty-section marker: {name}")
        bindings["@section:" + name] = address
    layouts = item.get("section_addresses", {})
    if layouts.keys() != module.sections.keys():
        raise ValueError("Section bindings do not match emitted sections")
    for name, layout in layouts.items():
        bindings["@section:" + name] = section_binding(module.sections[name], layout)
    bss = item.get("bss_addresses", {})
    if bss.keys() != module.bss.keys():
        raise ValueError("BSS bindings do not match emitted sections")
    for name, size in module.bss.items():
        bindings["@section:" + name] = bss_binding(size, bss[name], objects)
    for name, (section, offset) in module.data_symbols.items():
        location = bindings["@section:" + section].resolve(offset)
        bindings[name] = location
        defined[name] = location
    return bindings, defined


def place_initialized_sections(module, bindings, objects, candidate, coverage):
    placed = []
    for name, section in module.sections.items():
        for piece in bindings["@section:" + name].pieces:
            data = section_piece_bytes(section, piece, bindings)
            location = piece.address
            end = location + len(data)
            owner = next(
                (
                    obj for obj in objects
                    if obj["base"] <= location < end <= obj["base"] + obj["virtual_size"]
                ),
                None,
            )
            if owner is None or (
                end > owner["base"] + owner["initialized_size"]
                and any(data[max(0, owner["base"] + owner["initialized_size"] - location):])
            ):
                raise ValueError(f"Section {name} at {location:#x}..{end:#x} is outside initialized objects")
            place_bytes(candidate, coverage, location, data)
            placed.append((location, end))
    return placed


def module_bindings(code, item, address, symbols, objects):
    bindings = dict(symbols)
    bindings.update(item.get("symbol_bindings", {}))
    base = address - code.entry_offset
    code_layout = None
    if "code_prefix_address" in item:
        if (
            "source" not in item
            or source_language(item) != "c"
            or code.prefix is None
            or len(code.prefix.data) != code.entry_offset
        ):
            raise ValueError("A separate code prefix requires complete emitted C prefix bytes")
        prefix_pieces = section_binding(code.prefix, item["code_prefix_address"]).pieces
        code_layout = SectionBinding(
            code.entry_offset + len(code.data),
            (*prefix_pieces, SectionPiece(code.entry_offset, len(code.data), address)),
        )
    bindings["@section:" + code.segment] = code_layout or base
    storage, defined = storage_bindings(code, item, objects)
    for name, location in defined.items():
        if name in bindings and bindings[name] != location:
            raise ValueError(f"Public data binding conflicts for {name}")
    bindings.update(storage)
    for name, alignment in code.section_alignments.items():
        binding = bindings["@section:" + name]
        start = binding.resolve(0) if isinstance(binding, SectionBinding) else binding
        if start % alignment:
            raise ValueError(f"OMF segment alignment is not preserved: {name}")
    for name, offset in code.code_symbols.items():
        location = code_layout.resolve(offset) if code_layout is not None else base + offset
        if name in bindings and bindings[name] != location:
            raise ValueError(f"Code symbol binding conflicts for {name}")
        bindings[name] = location
    return bindings, defined


def validate_toolchain(toolchain, config):
    for relpath, expected in config["toolchain"].items():
        file_path = toolchain / relpath
        if not file_path.is_file():
            raise ValueError(f"Missing Watcom 10.6 toolchain file: {file_path}")
        if digest(file_path.read_bytes()) != expected:
            raise ValueError(f"Unsupported Watcom 10.6 toolchain version: {file_path}")
    pmodew_dir = (ROOT / config["executable_link"]["pmodew_dir"]).resolve()
    for name, expected in config["pmodew"].items():
        file_path = pmodew_dir / name
        if not file_path.is_file():
            raise ValueError(f"Missing PMODE/W tool: {file_path}")
        if digest(file_path.read_bytes()) != expected:
            raise ValueError(f"Unexpected PMODE/W tool checksum: {file_path}")


def build(toolchain, emulator, output, assembler=None):
    config = json.loads((SCRIPTS / "build.json").read_text())
    validate_toolchain(toolchain, config)

    link_config = config["executable_link"]
    objects = link_config["objects"]
    obj1_cfg = next(obj for obj in objects if obj["number"] == 1)
    o1_base, o1_end = obj1_cfg["base"], obj1_cfg["base"] + obj1_cfg["initialized_size"]

    selectors = {
        name: SelectorBinding(spec["target_object"], frozenset(spec["sites"]))
        for name, spec in config["runtime_selectors"].items()
    }
    symbols = {**config["symbols"], **selectors}

    compile_units = []
    for index, item in enumerate(config["functions"]):
        if "library" not in item:
            compile_units.append((f"F{index:04d}", item))
    for index, item in enumerate(config["source_modules"]):
        compile_units.append((f"M{index:04d}", item))
    for index, item in enumerate(config["data_modules"]):
        compile_units.append((f"D{index:04d}", item))

    has_asm = any(source_language(item) == "assembly" for _, item in compile_units)
    asm_exe = (assembler or find_assembler()) if has_asm else None

    with tempfile.TemporaryDirectory(prefix="drally-") as temporary:
        work = Path(temporary)
        (work / "OBJ").mkdir()
        (work / "LOGS").mkdir()

        print("Compiling C sources and assembling hardware routines...", flush=True)
        batch = [
            "@echo off",
            "set WATCOM=W:\\",
            "set PATH=W:\\BINW",
            "set INCLUDE=S:;W:\\H",
        ]
        for name, item in compile_units:
            language = source_language(item)
            obj_path = work / "OBJ" / f"{name}.OBJ"
            if language == "assembly":
                log_path = work / "LOGS" / f"{name}.LOG"
                command = [
                    str(asm_exe),
                    *assembler_flags(config, item),
                    "--32",
                    "-o",
                    str(obj_path),
                    str(ROOT / "src" / item["source"]),
                ]
                with log_path.open("w") as stream:
                    try:
                        subprocess.run(
                            command,
                            cwd=ROOT,
                            stdout=stream,
                            stderr=subprocess.STDOUT,
                            check=True,
                            timeout=30,
                        )
                    except subprocess.CalledProcessError as error:
                        raise RuntimeError(
                            f"Assembly failed for {item['source']}:\n"
                            f"{log_path.read_text(errors='replace')}"
                        ) from error
                continue
            flags = " ".join(compiler_flags(config, item))
            source = item["source"].replace("/", "\\")
            batch.extend([
                f"wcc386 {flags} -fo=OBJ\\{name}.OBJ S:\\{source} > LOGS\\{name}.LOG",
                "if errorlevel 1 goto failed",
            ])
        batch.extend([
            "echo OK > SUCCESS.TXT",
            "goto end",
            ":failed",
            "echo FAILED > FAILED.TXT",
            ":end",
        ])
        (work / "BUILD.BAT").write_bytes(("\r\n".join(batch) + "\r\n").encode("ascii"))
        run_dos(work, "BUILD.BAT", emulator, mounts=[("w", toolchain), ("s", ROOT / "src")])
        if not (work / "SUCCESS.TXT").exists() or (work / "FAILED.TXT").exists():
            logs = "\n".join(
                path.read_text(errors="replace")
                for path in sorted((work / "LOGS").glob("*.LOG"))
            )
            raise RuntimeError(f"Watcom compilation failed:\n{logs}")

        print("Resolving symbols, linking LE, and packing with PMODE/W 1.24...", flush=True)
        candidate = bytearray()
        coverage = []
        relocs_by_obj = {}
        c_coverage = []
        libraries = {}

        def get_library(relpath):
            lib_path = (toolchain / relpath).resolve()
            if not lib_path.is_relative_to(toolchain.resolve()):
                raise ValueError(f"Library path escapes toolchain directory: {relpath}")
            if lib_path not in libraries:
                libraries[lib_path] = read_library(lib_path.read_bytes())
            return libraries[lib_path]

        data_units = [
            (item, read_data((work / "OBJ" / f"D{index:04d}.OBJ").read_bytes()))
            for index, item in enumerate(config["data_modules"])
        ]
        for item in config["runtime_data_modules"]:
            lib = get_library(item["library"])
            data_units.append((item, read_data(lib[item["module"]])))

        prepared_data = []
        public_data = set()
        for item, module in data_units:
            local, defined = storage_bindings(module, item, objects)
            for name, location in defined.items():
                if name.startswith("@local:"):
                    continue
                if name in public_data:
                    raise ValueError(f"Duplicate data-unit definition: {name}")
                if name in symbols and symbols[name] != location:
                    raise ValueError(f"Data-unit public binding conflicts for {name}")
                public_data.add(name)
                symbols[name] = location
            prepared_data.append((item, module, local, defined))

        for item, module, local, _ in prepared_data:
            unit_bindings = {**symbols, **item.get("symbol_bindings", {}), **local}
            placed = place_initialized_sections(module, unit_bindings, objects, candidate, coverage)
            record_section_fixups(module, unit_bindings, relocs_by_obj, objects)
            if str(item.get("source", "")).endswith(".c"):
                for start, end in placed:
                    if o1_base <= start < o1_end:
                        c_coverage.append((start, end))

        for index, item in enumerate(config["functions"]):
            if "library" in item:
                code = read_code(get_library(item["library"])[item["module"]], item["symbol"])
            else:
                obj_bytes = (work / "OBJ" / f"F{index:04d}.OBJ").read_bytes()
                code = (
                    read_elf_code(obj_bytes, item["symbol"], selectors)
                    if source_language(item) == "assembly"
                    else read_code(obj_bytes, item["symbol"])
                )
            address = item["address"]
            bindings, _ = module_bindings(code, item, address, symbols, objects)
            compiled = code.relocate(address, bindings)
            end = address + len(compiled)
            place_bytes(candidate, coverage, address, compiled)
            record_code_fixups(code, address, bindings, relocs_by_obj, objects)
            is_c = "source" in item and source_language(item) == "c"
            if is_c and o1_base <= address < o1_end:
                c_coverage.append((address, end))
            if code.prefix is not None:
                if "code_prefix_address" in item:
                    for piece in section_binding(code.prefix, item["code_prefix_address"]).pieces:
                        pdata = section_piece_bytes(code.prefix, piece, bindings)
                        place_bytes(candidate, coverage, piece.address, pdata)
                        if is_c and o1_base <= piece.address < o1_end:
                            c_coverage.append((piece.address, piece.address + len(pdata)))
                else:
                    loc = address - code.entry_offset
                    pdata = code.prefix.relocate(loc, bindings)
                    place_bytes(candidate, coverage, loc, pdata)
                    if is_c and o1_base <= loc < o1_end:
                        c_coverage.append((loc, loc + len(pdata)))
            placed = place_initialized_sections(code, bindings, objects, candidate, coverage)
            if is_c:
                for start, stop in placed:
                    if o1_base <= start < o1_end:
                        c_coverage.append((start, stop))

        module_inputs = [
            (
                item,
                read_elf_module((work / "OBJ" / f"M{index:04d}.OBJ").read_bytes(), selectors)
                if source_language(item) == "assembly"
                else read_module((work / "OBJ" / f"M{index:04d}.OBJ").read_bytes()),
                source_language(item) == "c",
            )
            for index, item in enumerate(config["source_modules"])
        ]
        for item in config["runtime_modules"]:
            code = read_module(get_library(item["library"])[item["module"]], item.get("code_segment"))
            module_inputs.append((item, code, False))

        for item, code, is_c in module_inputs:
            address = item["address"]
            bindings, _ = module_bindings(code, item, address, symbols, objects)
            compiled = code.relocate(address, bindings)
            place_bytes(candidate, coverage, address, compiled)
            placed = place_initialized_sections(code, bindings, objects, candidate, coverage)
            record_code_fixups(code, address, bindings, relocs_by_obj, objects)
            if is_c:
                if o1_base <= address < o1_end:
                    c_coverage.append((address, address + len(compiled)))
                for start, stop in placed:
                    if o1_base <= start < o1_end:
                        c_coverage.append((start, stop))

        fill_watcom_intra_tu_pads(
            candidate,
            coverage,
            c_coverage,
            obj1_cfg,
            link_config.get("inter_tu_zero_pads", ()),
            link_config.get("inline_asm_nop_pads", ()),
        )
        objs_data = build_unrelocated_objects(candidate, objects, relocs_by_obj)
        le_bytes = build_le(objects, objs_data, relocs_by_obj, link_config["entry"], link_config["stack"])

        def run_pack_dos(_root, dosbox_exe, pack_dir, script_name):
            run_dos(pack_dir, script_name, dosbox_exe)

        executable = pack_pmw1(ROOT, emulator, work / "PMW1", le_bytes, link_config, run_pack_dos)
        actual = digest(executable)
        if actual != config["sha256"] or len(executable) != config["size"]:
            raise ValueError(
                "Executable does not match Death Rally.\n"
                f"Expected: {config['sha256']} ({config['size']} bytes)\n"
                f"Actual:   {actual} ({len(executable)} bytes)"
            )

        output.parent.mkdir(parents=True, exist_ok=True)
        pending = None
        try:
            with tempfile.NamedTemporaryFile(dir=output.parent, prefix=".rally-", delete=False) as publish:
                pending = Path(publish.name)
                publish.write(executable)
                publish.flush()
                os.fsync(publish.fileno())
            os.replace(pending, output)
        finally:
            if pending is not None:
                pending.unlink(missing_ok=True)

    print("Verified: " + str(output))
    print("SHA-256: " + actual)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--toolchain",
        default=os.environ.get("WATCOM106"),
        help="Watcom C 10.6 directory containing BINW, H, and LIB386 (or WATCOM106)",
    )
    parser.add_argument(
        "--dosbox",
        default=os.environ.get("DOSBOX"),
        help="DOSBox-X or DOSBox executable (or DOSBOX; otherwise searched in PATH)",
    )
    parser.add_argument(
        "--assembler",
        default=os.environ.get("ASSEMBLER"),
        help="GNU x86 assembler for .s sources (or ASSEMBLER; auto-detected if omitted)",
    )
    parser.add_argument(
        "--output",
        type=Path,
        default=ROOT / "build" / "RALLY.EXE",
        help="verified output path (default: build/RALLY.EXE in the repository)",
    )
    args = parser.parse_args()
    if not args.toolchain:
        parser.error("supply --toolchain PATH or set WATCOM106")
    emulator = args.dosbox or shutil.which("dosbox-x") or shutil.which("dosbox")
    if not emulator:
        parser.error("install DOSBox-X/DOSBox, or supply --dosbox PATH")
    resolved_dosbox = shutil.which(emulator)
    if not resolved_dosbox:
        parser.error("DOSBox executable not found: " + emulator)
    resolved_asm = None
    if args.assembler:
        resolved = shutil.which(args.assembler)
        if not resolved:
            parser.error("Assembler executable not found: " + args.assembler)
        resolved_asm = Path(resolved).resolve()
    try:
        build(
            Path(args.toolchain).expanduser().resolve(),
            Path(resolved_dosbox).resolve(),
            args.output.expanduser().resolve(),
            assembler=resolved_asm,
        )
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError) as error:
        print(str(error), file=sys.stderr)
        return 1
    except KeyboardInterrupt:
        print("Build interrupted; temporary files removed.", file=sys.stderr)
        return 130
    return 0


if __name__ == "__main__":
    sys.exit(main())
