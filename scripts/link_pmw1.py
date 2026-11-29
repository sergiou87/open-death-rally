#!/usr/bin/env python3
"""Link compiled OMF/ELF objects into a 32-bit OS/2 LE and pack with PMODE/W v1.24."""

import re
import shutil
import struct
from pathlib import Path

from omf import SectionBinding, SelectorBinding


WATCOM_NOP_PAD = {
    1: b"\x90",
    2: b"\x8b\xc0",
    3: b"\x8d\x40\x00",
}

PMODEW_TOOLS = ("PMODEW.EXE", "PMWSETUP.EXE", "PMWBIND.EXE", "PMWLITE.EXE")
SAFE_DOS_SWITCH = re.compile(r"^/[A-Za-z0-9_.\-]+$")

# Link-pass arrival order for the two OMF pages where WLINK pulls non-ascending
# library/object segments (kbdirq on Obj 1 page 0x4a; CLIB3R/MATH387R on Obj 4 page 27).
OBJ4_P27_XI_YI_ORDER = (
    0x1bbe8, 0x1bbb0, 0x1bbbe, 0x1bbc4, 0x1bbca, 0x1bbd0,
    0x1bbee, 0x1bbd6, 0x1bbdc, 0x1bbe2, 0x1bbf4,
)
OBJ4_P27_XI_YI_RANK = {offset: idx for idx, offset in enumerate(OBJ4_P27_XI_YI_ORDER)}


def flat_to_object(address, objects):
    addr = address & 0xFFFFFFFF
    for obj in objects:
        base = obj["base"]
        if base <= addr < base + obj["virtual_size"]:
            return obj["number"], addr - base
    return None


def resolve_fixup(fixup, raw_bytes, bindings, objects):
    value = bindings[fixup.symbol]
    if isinstance(value, SelectorBinding):
        return (2, value.target_object, 0)
    addend = struct.unpack_from("<i", raw_bytes, fixup.offset)[0] + fixup.displacement
    target = (value.resolve(addend) if isinstance(value, SectionBinding) else value + addend) & 0xFFFFFFFF
    mapped = flat_to_object(target, objects)
    if mapped is None:
        return None
    return (7, mapped[0], mapped[1])


def record_relocation(relocs_by_obj, objects, location, record):
    if record is None:
        return
    for obj in objects:
        base = obj["base"]
        if base <= location < base + obj["initialized_size"]:
            bucket = relocs_by_obj.setdefault(obj["number"], {})
            existing = bucket.get(location)
            if existing is not None and existing != record:
                raise ValueError(
                    f"Conflicting relocation at {location:#x}: {existing!r} vs {record!r}"
                )
            bucket[location] = record
            return


def record_section_fixups(module, bindings, relocs_by_obj, objects):
    for name, section in module.sections.items():
        binding = bindings["@section:" + name]
        for piece in binding.pieces:
            for fixup in section.fixups:
                if fixup.relative:
                    continue
                if piece.offset <= fixup.offset < piece.offset + piece.size:
                    loc = piece.address + (fixup.offset - piece.offset)
                    record_relocation(
                        relocs_by_obj, objects, loc,
                        resolve_fixup(fixup, section.data, bindings, objects),
                    )


def record_code_fixups(code, address, bindings, relocs_by_obj, objects):
    for fixup in code.fixups:
        if fixup.relative:
            continue
        record_relocation(
            relocs_by_obj, objects, address + fixup.offset,
            resolve_fixup(fixup, code.data, bindings, objects),
        )
    if code.prefix is not None:
        code_binding = bindings["@section:" + code.segment]
        if isinstance(code_binding, SectionBinding):
            for piece in code_binding.pieces:
                if piece.offset < code.entry_offset:
                    for fixup in code.prefix.fixups:
                        if not fixup.relative and piece.offset <= fixup.offset < piece.offset + piece.size:
                            loc = piece.address + (fixup.offset - piece.offset)
                            record_relocation(
                                relocs_by_obj, objects, loc,
                                resolve_fixup(fixup, code.prefix.data, bindings, objects),
                            )
        else:
            prefix_base = address - code.entry_offset
            for fixup in code.prefix.fixups:
                if not fixup.relative:
                    record_relocation(
                        relocs_by_obj, objects, prefix_base + fixup.offset,
                        resolve_fixup(fixup, code.prefix.data, bindings, objects),
                    )
    record_section_fixups(code, bindings, relocs_by_obj, objects)


def fill_watcom_intra_tu_pads(image, coverage, c_coverage, obj1,
                              inter_tu_zero_pads=(), inline_asm_nop_pads=()):
    """Fill 1..3-byte 4-byte alignment NOP pads emitted inside Watcom C TUs.

    Inter-module WLINK alignment gaps remain zero-filled; intra-TU 4-byte pads
    between split pieces of the same original C translation unit use Watcom's
    canonical 1/2/3-byte NOP sequences (90 / 8b c0 / 8d 40 00).
    """
    base = obj1["base"]
    end = base + obj1["initialized_size"]
    if len(image) < end:
        image.extend(b"\x00" * (end - len(image)))
    mask = bytearray(end - base)
    for start, stop in coverage:
        left, right = max(start, base), min(stop, end)
        if left < right:
            mask[left - base:right - base] = b"\x01" * (right - left)
    c_starts = {start for start, _ in c_coverage}
    c_ends = {stop for _, stop in c_coverage}
    zero_set = set(inter_tu_zero_pads)
    asm_nop_set = set(inline_asm_nop_pads)

    pos = 0
    limit = end - base
    while pos < limit:
        if mask[pos]:
            pos += 1
            continue
        gap_end = pos
        while gap_end < limit and not mask[gap_end]:
            gap_end += 1
        addr = base + pos
        next_addr = base + gap_end
        gap_len = gap_end - pos
        if 1 <= gap_len <= 3 and next_addr % 4 == 0 and addr not in zero_set:
            if (addr in c_ends and next_addr in c_starts) or addr in asm_nop_set:
                image[addr:next_addr] = WATCOM_NOP_PAD[gap_len]
        pos = gap_end


def build_unrelocated_objects(image_1996, objects, relocs_by_obj):
    """Extract each LE object's initialized bytes with pre-relocation LE fixup values."""
    result = {}
    for obj in objects:
        num = obj["number"]
        base = obj["base"]
        size = obj["initialized_size"]
        # Pad 4 bytes so a trailing dword fixup whose high zero bytes fall in BSS packs cleanly.
        buf = bytearray(image_1996[base:base + size])
        if len(buf) < size:
            buf.extend(b"\x00" * (size - len(buf)))
        buf.extend(b"\x00\x00\x00\x00")
        for location, (kind, _target_obj, target_offset) in relocs_by_obj.get(num, {}).items():
            offset = location - base
            if kind == 7:
                struct.pack_into("<I", buf, offset, target_offset)
            elif kind == 2:
                struct.pack_into("<H", buf, offset, 0)
            else:
                raise ValueError(f"Unsupported LE fixup kind: {kind}")
        if any(buf[size:]):
            raise ValueError(f"Object {num}: non-zero fixup bytes extend past initialized_size {size}")
        result[num] = bytes(buf[:size])
    return result


def _encode_le_record(kind, page_offset, target_obj, target_offset):
    if kind == 2:
        return struct.pack("<BBhB", 2, 0, page_offset, target_obj)
    if target_offset >= 65536:
        return struct.pack("<BBhBI", 7, 0x10, page_offset, target_obj, target_offset)
    return struct.pack("<BBhBH", 7, 0x00, page_offset, target_obj, target_offset)


def encode_le_page_fixups(obj_num, base, reloc_dict, num_pages):
    """Encode LE fixup streams matching Watcom WLINK's 512-byte LIFO per-page blocks."""
    items = [(kind, loc - base, to, toff) for loc, (kind, to, toff) in reloc_dict.items()]
    if obj_num == 1:
        def order_obj1(rec):
            so = rec[1]
            if so == 0x4a157:
                return (0x4a000, 0, so)
            if so == 0x4a0f4:
                return (0x4a000, 1, so)
            if 0x4a0c2 <= so < 0x4a1a0:
                return (0x4a000, 2, so)
            return (so & ~0xFFF, 3, so)
        items.sort(key=order_obj1)
    elif obj_num == 4:
        def order_obj4(rec):
            so = rec[1]
            page = so >> 12
            if page != 27:
                return (page, 0, so)
            if 0x1b92c <= so <= 0x1b984:
                return (27, 0, so)
            if so in OBJ4_P27_XI_YI_RANK:
                return (27, 1, OBJ4_P27_XI_YI_RANK[so])
            if so == 0x1b924:
                return (27, 2, so)
            return (27, 3, so)
        items.sort(key=order_obj4)
    else:
        items.sort(key=lambda rec: rec[1])

    by_page = {p: [] for p in range(num_pages)}
    for kind, so, to, toff in items:
        page = so >> 12
        by_page[page].append((kind, so - page * 0x1000, to, toff))
        if kind == 7 and (so & 0xFFF) >= 0xFFD:
            by_page[page + 1].append((kind, so - (page + 1) * 0x1000, to, toff))

    blobs = []
    for page in range(num_pages):
        entries = by_page[page]
        if obj_num == 4 and page == 27 and len(entries) == 99:
            # WLINK emits CLIB3R(chipd32) entries 46..63 (0x1bccc..0x1bd10) as the prepended block.
            first_block = [e for e in entries if e[1] >= 0xCCC]
            second_block = [e for e in entries if e[1] < 0xCCC]
            blobs.append(b"".join(
                _encode_le_record(*rec) for rec in first_block + second_block
            ))
            continue
        chunks = []
        current = bytearray()
        for rec in entries:
            encoded = _encode_le_record(*rec)
            if current and len(current) + len(encoded) > 512:
                chunks.append(bytes(current))
                current = bytearray()
            current.extend(encoded)
        if current:
            chunks.append(bytes(current))
        blobs.append(b"".join(reversed(chunks)))
    return blobs


def build_le(objects, objs_data, relocs_by_obj, entry, stack):
    """Assemble an unbound 32-bit OS/2 Linear Executable (LE)."""
    ordered = sorted(objects, key=lambda o: o["number"])
    obj_entries = []
    page_map_entries = []
    fixup_blobs = []
    data_pages = bytearray()
    page_index = 1

    for idx, obj in enumerate(ordered):
        num = obj["number"]
        data = objs_data[num]
        if len(data) != obj["initialized_size"]:
            raise ValueError(f"Object {num} data length {len(data)} != {obj['initialized_size']}")
        num_pages = (len(data) + 4095) // 4096
        obj_entries.append((obj["virtual_size"], 0, obj["flags"], page_index, num_pages, 0))
        rdict = relocs_by_obj.get(num, {})
        fixup_blobs.extend(
            encode_le_page_fixups(num, obj["base"], rdict, num_pages) if rdict else [b""] * num_pages
        )
        for p in range(num_pages):
            page_map_entries.append(struct.pack(">I", (page_index + p) << 8))
        page_index += num_pages
        if idx < len(ordered) - 1:
            data_pages.extend(data)
            data_pages.extend(b"\x00" * (num_pages * 4096 - len(data)))
        else:
            data_pages.extend(data)

    last_len = len(objs_data[ordered[-1]["number"]])
    last_page_size = last_len % 4096 or 4096
    total_pages = page_index - 1

    fpt = bytearray()
    frs = bytearray()
    for blob in fixup_blobs:
        fpt.extend(struct.pack("<I", len(frs)))
        frs.extend(blob)
    fpt.extend(struct.pack("<I", len(frs)))

    hdr_size = 0xC4
    obj_tbl = b"".join(struct.pack("<6I", *e) for e in obj_entries)
    pmap = b"".join(page_map_entries)
    obj_tbl_off = hdr_size
    pmap_off = obj_tbl_off + len(obj_tbl)
    fpt_off = pmap_off + len(pmap)
    frs_off = fpt_off + len(fpt)
    data_off = frs_off + len(frs)

    hdr = bytearray(hdr_size)
    hdr[0:2] = b"LE"
    struct.pack_into("<I", hdr, 0x14, total_pages)
    struct.pack_into(
        "<IIII", hdr, 0x18,
        entry["object"], entry["offset"], stack["object"], stack["offset"],
    )
    struct.pack_into("<I", hdr, 0x28, 4096)
    struct.pack_into("<I", hdr, 0x2C, last_page_size)
    struct.pack_into("<I", hdr, 0x40, obj_tbl_off)
    struct.pack_into("<I", hdr, 0x44, len(obj_entries))
    struct.pack_into("<I", hdr, 0x48, pmap_off)
    struct.pack_into("<I", hdr, 0x68, fpt_off)
    struct.pack_into("<I", hdr, 0x6C, frs_off)
    struct.pack_into("<I", hdr, 0x80, data_off)
    return bytes(hdr) + obj_tbl + pmap + bytes(fpt) + bytes(frs) + bytes(data_pages)


def _validate_dos_switches(flags, label):
    if not isinstance(flags, list) or any(
        not isinstance(flag, str) or not SAFE_DOS_SWITCH.match(flag) for flag in flags
    ):
        raise ValueError(f"Unsafe or malformed {label}: {flags!r}")
    return flags


def pack_pmw1(root, dosbox, work_dir, le_bytes, link_config, run_dos_fn):
    """Configure PMODE/W v1.24 stub, bind LE, and compress with PMWLITE."""
    pmodew_dir = (root / link_config["pmodew_dir"]).resolve()
    if not pmodew_dir.is_relative_to(root.resolve()):
        raise ValueError("pmodew_dir must stay within the repository")
    setup_flags = _validate_dos_switches(link_config.get("pmwsetup_flags", []), "pmwsetup_flags")
    lite_flags = _validate_dos_switches(link_config.get("pmwlite_flags", []), "pmwlite_flags")

    work_dir = Path(work_dir)
    if work_dir.exists():
        shutil.rmtree(work_dir)
    work_dir.mkdir(parents=True)
    for tool in PMODEW_TOOLS:
        src = pmodew_dir / tool
        if not src.exists():
            raise ValueError(f"Missing PMODE/W tool: {src}")
        shutil.copy2(src, work_dir / tool)
    (work_dir / "RALLY.LE").write_bytes(le_bytes)

    batch = [
        "@echo off",
        f"PMWSETUP {' '.join(setup_flags)} PMODEW.EXE",
        "if errorlevel 1 goto failed",
        "PMWBIND /B /O /SPMODEW.EXE /DRALLY.EXE RALLY.LE > PMWBIND.LOG",
        "if errorlevel 1 goto failed",
        f"PMWLITE {' '.join(lite_flags)} RALLY.EXE > PMWLITE.LOG",
        "if errorlevel 1 goto failed",
        "echo OK > SUCCESS.TXT",
        "goto end",
        ":failed",
        "echo FAILED > FAILED.TXT",
        ":end",
    ]
    (work_dir / "PACK.BAT").write_bytes(("\r\n".join(batch) + "\r\n").encode("ascii"))
    run_dos_fn(root, dosbox, work_dir, "PACK.BAT")
    if not (work_dir / "SUCCESS.TXT").exists() or (work_dir / "FAILED.TXT").exists():
        logs = "\n".join(
            (work_dir / name).read_text(errors="replace")
            for name in ("PMWBIND.LOG", "PMWLITE.LOG")
            if (work_dir / name).exists()
        )
        raise ValueError(f"PMODE/W packing failed:\n{logs}")

    return (work_dir / "RALLY.EXE").read_bytes()
