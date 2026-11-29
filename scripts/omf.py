"""Strict reader for the flat 32-bit OMF subset emitted by the Watcom toolchain.

This is not a general OMF linker. Unsupported records, threaded fixups and
incompletely initialized non-BSS sections are rejected rather than ignored.
"""

from dataclasses import dataclass, field, replace
import struct
from typing import Optional


class Reader:
    def __init__(self, data):
        self.data = data
        self.position = 0

    def take(self, count):
        end = self.position + count
        if end > len(self.data):
            raise ValueError("Truncated OMF record")
        result = self.data[self.position:end]
        self.position = end
        return result

    def byte(self):
        return self.take(1)[0]

    def index(self):
        first = self.byte()
        return ((first & 0x7f) << 8) | self.byte() if first & 0x80 else first

    def name(self):
        return self.take(self.byte()).decode("ascii")

    def dword(self):
        return int.from_bytes(self.take(4), "little")

    def word(self):
        return int.from_bytes(self.take(2), "little")

    def more(self):
        return self.position < len(self.data)


def decode_iterated(data, limit, wide=True):
    reader = Reader(data)

    def block(available, depth, emit=True):
        if depth > 32:
            raise ValueError("OMF iterated data nesting is too deep")
        repeat = reader.dword() if wide else reader.word()
        children = int.from_bytes(reader.take(2), "little")
        if children:
            payload = bytearray()
            for _ in range(children):
                payload.extend(block(available - len(payload), depth + 1, emit and repeat != 0))
        else:
            payload = reader.take(reader.byte())
        if not emit or repeat == 0:
            return b""
        if len(payload) > available // repeat:
            raise ValueError("OMF iterated data exceeds segment")
        return payload * repeat

    output = bytearray()
    while reader.more():
        output.extend(block(limit - len(output), 0))
    return bytes(output)


@dataclass
class Fixup:
    offset: int
    symbol: str
    relative: bool
    relative_bias: int = 4
    displacement: int = 0
    width: int = 4


@dataclass(frozen=True)
class SelectorBinding:
    target_object: int
    sites: frozenset

    def __post_init__(self):
        if (type(self.target_object) is not int or self.target_object < 1
                or not isinstance(self.sites, frozenset) or not self.sites
                or any(type(site) is not int or not 0 <= site <= 0xfffffffe for site in self.sites)):
            raise ValueError("Invalid runtime selector binding")

    def resolve(self, address):
        if address not in self.sites:
            raise ValueError("Selector fixup is not at an original PMW runtime relocation")
        return 0


@dataclass(frozen=True)
class SectionPiece:
    offset: int
    size: int
    address: int


@dataclass(frozen=True)
class SectionBinding:
    size: int
    pieces: tuple

    def __post_init__(self):
        cursor = 0
        for piece in self.pieces:
            if (any(type(value) is not int for value in
                    (piece.offset, piece.size, piece.address))
                    or piece.offset != cursor or piece.size <= 0
                    or not 0 <= piece.address < piece.address + piece.size <= 0x100000000):
                raise ValueError("Section pieces must cover emitted data contiguously")
            cursor += piece.size
        if cursor != self.size:
            raise ValueError("Section pieces must cover every emitted byte")

    def resolve(self, offset):
        for piece in self.pieces:
            if piece.offset <= offset < piece.offset + piece.size:
                return piece.address + offset - piece.offset
        raise ValueError("Internal relocation target outside emitted section")


@dataclass
class Code:
    symbol: str
    data: bytes
    fixups: list
    sections: dict = field(default_factory=dict)
    segment: str = ""
    entry_offset: int = 0
    prefix: Optional["Code"] = None
    data_symbols: dict = field(default_factory=dict)
    code_symbols: dict = field(default_factory=dict)
    bss: dict = field(default_factory=dict)
    markers: set = field(default_factory=set)
    entry_point: Optional[tuple] = None
    stack_sections: set = field(default_factory=set)
    section_alignments: dict = field(default_factory=dict)
    section_classes: dict = field(default_factory=dict)

    def relocate(self, address, symbols):
        result = bytearray(self.data)
        used = set()
        for fixup in self.fixups:
            if (fixup.width not in (2, 4) or fixup.offset < 0
                    or fixup.offset + fixup.width > len(result)):
                raise ValueError("Relocation field is outside emitted bytes")
            span = set(range(fixup.offset, fixup.offset + fixup.width))
            if used & span:
                raise ValueError("Duplicate OMF fixup")
            used.update(span)
            if fixup.symbol not in symbols:
                raise ValueError(f"Unresolved external: {fixup.symbol}")
            target = symbols[fixup.symbol]
            encoded = int.from_bytes(result[fixup.offset:fixup.offset + fixup.width], "little")
            addend = encoded + fixup.displacement
            if isinstance(target, SelectorBinding):
                if fixup.width != 2 or fixup.relative or encoded or fixup.displacement:
                    raise ValueError("Runtime selector requires an absolute zero 16-bit field")
                value = target.resolve(address + fixup.offset)
            else:
                if fixup.width != 4:
                    raise ValueError("R_386_16 requires a verified runtime selector")
                value = target.resolve(addend) if isinstance(target, SectionBinding) else target + addend
            if fixup.relative:
                value -= address + fixup.offset + fixup.relative_bias
            struct.pack_into("<H" if fixup.width == 2 else "<I", result,
                             fixup.offset, value & (0xffff if fixup.width == 2 else 0xffffffff))
        return bytes(result)


@dataclass
class DataModule:
    sections: dict
    data_symbols: dict
    bss: dict
    markers: set = field(default_factory=set)


def read_code(data, symbol=None):
    return _read_object(data, symbol=symbol)


def read_module(data, code_segment=None):
    return _read_object(data, whole_module=True, primary_code=code_segment)


def read_data(data):
    return _read_object(data, data_only=True)


def _data_sections(segments, fixups, code_segment=None, extended=False):
    sections, bss = {}, {}
    for index, section in enumerate(segments[1:], 1):
        if index == code_segment or not section["bytes"]:
            continue
        if section["name"] in sections or section["name"] in bss:
            raise ValueError(f"Duplicate OMF section name: {section['name']}")
        if section["class"] == "BSS" or extended and section["class"] == "STACK":
            bss[section["name"]] = len(section["bytes"])
            continue
        if section["class"] != "DATA" and not (
                extended and section["class"] in ("BEGDATA", "CODE")):
            raise ValueError("Unsupported OMF data section class")
        if not all(section["present"]):
            raise ValueError(f"Uninitialized OMF section: {section['name']}")
        sections[section["name"]] = Code(
            "@section:" + section["name"], bytes(section["bytes"]),
            [fixup for source, fixup in fixups if source == index],
            segment=section["name"] if section["class"] == "CODE" else "")
    return sections, bss


def _read_object(data, symbol=None, data_only=False, whole_module=False, primary_code=None):
    if primary_code is not None and (not whole_module or not isinstance(primary_code, str)
                                     or not primary_code):
        raise ValueError("An explicit primary code segment requires a whole module")
    source = Reader(data)
    names = [None]
    segments = [None]
    groups = [None]
    externals = [None]
    public = []
    fixups = []
    last_data = None
    last_iterated = False
    ended = False
    easy_omf = False
    entry_point = None
    while source.more():
        start = source.position
        kind = source.byte()
        length = int.from_bytes(source.take(2), "little")
        if length < 1:
            raise ValueError("Empty OMF record")
        raw = source.take(length)
        if sum(data[start:source.position]) & 255:
            if not (kind == 0x88 and raw[-1] == 0):
                raise ValueError(f"Invalid OMF checksum at {start:#x}")
        record = Reader(raw[:-1])
        if ended:
            raise ValueError("Trailing records after OMF MODEND")
        if kind in (0x80, 0x88):
            if kind == 0x88 and record.data == b"\x80\xaa80386":
                if len(segments) != 1:
                    raise ValueError("Late Easy OMF 80386 marker")
                easy_omf = True
            continue
        if kind in (0x8a, 0x8b):
            entry_type = record.byte()
            if entry_type == 0:
                if record.more():
                    raise ValueError("Unsupported OMF module entry point")
            elif primary_code is not None and entry_type == 0xc1:
                if record.byte() != 0x50:
                    raise ValueError("Unsupported OMF startup entry frame")
                index = record.index()
                offset = record.dword() if kind & 1 or easy_omf else record.word()
                if (record.more() or not 0 < index < len(segments)
                        or segments[index]["class"] != "CODE"
                        or not 0 <= offset < len(segments[index]["bytes"])):
                    raise ValueError("Invalid OMF startup entry point")
                entry_point = (segments[index]["name"], offset)
            else:
                raise ValueError("Unsupported OMF module entry point")
            ended = True
        elif kind == 0x96:
            while record.more():
                names.append(record.name())
        elif kind in (0x98, 0x99):
            attributes = record.byte()
            if not (attributes & 1 or easy_omf) or attributes >> 5 == 0:
                raise ValueError("Expected relocatable USE32 segment")
            if attributes & 2:
                raise ValueError("Unsupported OMF big segment")
            size = record.dword() if kind == 0x99 or easy_omf else record.word()
            name, cls, overlay = record.index(), record.index(), record.index()
            segments.append({"name": names[name], "class": names[cls],
                             "bytes": bytearray(size), "present": bytearray(size),
                             "alignment": {1: 1, 2: 2, 3: 16, 4: 256, 5: 4}.get(attributes >> 5)})
        elif kind == 0x9a:
            record.index()
            members = []
            while record.more():
                if record.byte() != 0xff:
                    raise ValueError("Unsupported OMF group")
                members.append(record.index())
            groups.append(members)
        elif kind in (0x94, 0x95):
            group, segment = record.index(), record.index()
            if not 0 < segment < len(segments) or segments[segment]["class"] != "CODE":
                raise ValueError("Invalid OMF line-number segment")
            if group and (group >= len(groups) or segment not in groups[group]):
                raise ValueError("Invalid OMF line-number group")
            while record.more():
                record.word()
                offset = record.dword() if kind & 1 or easy_omf else record.word()
                if offset > len(segments[segment]["bytes"]):
                    raise ValueError("OMF line number outside code segment")
        elif kind in (0x8c, 0xb4):
            while record.more():
                name = record.name()
                externals.append("@local:" + name if kind == 0xb4 else name)
                record.index()
        elif kind in (0x90, 0x91, 0xb6, 0xb7):
            record.index()
            segment = record.index()
            if not segment:
                record.word()
            while record.more():
                name = record.name()
                offset = record.dword() if kind & 1 or easy_omf else record.word()
                record.index()
                if segment:
                    if kind in (0xb6, 0xb7):
                        name = "@local:" + name
                    public.append((name, segment, offset))
        elif kind in (0xa0, 0xa1, 0xa2, 0xa3):
            segment = record.index()
            offset = record.dword() if kind & 1 or easy_omf else record.word()
            payload = record.take(len(record.data) - record.position)
            target = segments[segment]
            if target["class"] not in ("CODE", "DATA") and not (
                    primary_code is not None and target["class"] == "BEGDATA"):
                raise ValueError("Unsupported initialized OMF segment class")
            if offset > len(target["bytes"]):
                raise ValueError("OMF data outside segment")
            if kind in (0xa2, 0xa3):
                payload = decode_iterated(payload, len(target["bytes"]) - offset,
                                          wide=bool(kind & 1 or easy_omf))
            if offset + len(payload) > len(target["bytes"]):
                raise ValueError("OMF data outside segment")
            if any(target["present"][offset:offset + len(payload)]):
                raise ValueError("Overlapping OMF data records")
            target["bytes"][offset:offset + len(payload)] = payload
            target["present"][offset:offset + len(payload)] = b"\1" * len(payload)
            last_data = (segment, offset, len(payload))
            last_iterated = kind in (0xa2, 0xa3)
        elif kind in (0x9c, 0x9d):
            if last_data is None:
                raise ValueError("OMF fixup without LEDATA")
            if last_iterated:
                raise ValueError("Relocations on iterated OMF data are not supported yet")
            while record.more():
                location = record.byte()
                location_type = (location >> 2) & 15
                if not location & 0x80 or location_type != (5 if easy_omf else 9):
                    raise ValueError("Only unthreaded 32-bit OMF offsets supported")
                offset = ((location & 3) << 8) | record.byte()
                fixdata = record.byte()
                if fixdata & 0x88 or fixdata & 3 not in (0, 2):
                    raise ValueError("Only explicit segment or external OMF targets supported")
                frame = (fixdata >> 4) & 7
                if frame <= 2:
                    record.index()
                elif frame not in (4, 5):
                    raise ValueError("Unsupported OMF frame")
                target = record.index()
                displacement = 0
                if not fixdata & 4:
                    displacement = record.dword() if kind == 0x9d or easy_omf else record.word()
                segment, base, size = last_data
                if offset + 4 > size:
                    raise ValueError("OMF fixup outside preceding LEDATA")
                if fixdata & 3 == 2:
                    target_name = externals[target]
                else:
                    target_name = "@section:" + segments[target]["name"]
                fixups.append((segment, Fixup(base + offset, target_name,
                                             not bool(location & 0x40),
                                             displacement=displacement)))
        else:
            raise ValueError(f"Unsupported OMF record: {kind:#x}")
    code_segments = [i for i, segment in enumerate(segments[1:], 1)
                     if segment["class"] == "CODE"]
    markers = {section["name"] for section in segments[1:] if not section["bytes"]}
    if data_only:
        if not ended:
            raise ValueError("Expected complete OMF data module")
        if any(segments[index]["bytes"] for index in code_segments):
            raise ValueError("Data-only OMF module contains code")
        data_symbols = {}
        for name, index, offset in public:
            section = segments[index]
            if (section["class"] not in ("DATA", "BSS")
                    or not 0 <= offset < len(section["bytes"])
                    or name in data_symbols):
                raise ValueError("Invalid public data symbol")
            data_symbols[name] = (section["name"], offset)
        sections, bss = _data_sections(segments, fixups)
        if not sections and not bss:
            raise ValueError("Data-only OMF module contains no storage")
        return DataModule(sections, data_symbols, bss, markers)
    if not ended or not code_segments or (primary_code is None and len(code_segments) != 1):
        raise ValueError("Expected one complete OMF code module")
    if primary_code is None:
        segment = code_segments[0]
    else:
        choices = [index for index in code_segments if segments[index]["name"] == primary_code]
        if len(choices) != 1:
            raise ValueError("Primary OMF code segment is missing or ambiguous")
        segment = choices[0]
    code = segments[segment]
    if not code["bytes"] or not all(code["present"]):
        raise ValueError("OMF code has uninitialized bytes")
    data_symbols = {}
    code_public = []
    storage_classes = {"DATA", "BSS"}
    if primary_code is not None:
        storage_classes.update(("BEGDATA", "CODE", "STACK"))
    for name, index, offset in public:
        if index == segment:
            code_public.append((name, index, offset))
        else:
            section = segments[index]
            if (section["class"] not in storage_classes
                    or not 0 <= offset < len(section["bytes"])
                    or name in data_symbols):
                raise ValueError("Invalid public data symbol")
            data_symbols[name] = (section["name"], offset)
    if not code_public:
        raise ValueError("Expected one exported function")
    offsets = sorted({item[2] for item in code_public})
    if not whole_module and symbol is None and len(offsets) != 1:
        raise ValueError("Select an explicit library function for a multi-function module")
    selected = next((item for item in code_public if item[0] == symbol), None)
    if symbol is not None and selected is None:
        raise ValueError(f"OMF function does not export {symbol}")
    entry_offset = 0 if whole_module else selected[2] if selected else offsets[0]
    entry_end = min((offset for offset in offsets if offset > entry_offset),
                    default=len(code["bytes"]))
    if not 0 <= entry_offset < len(code["bytes"]):
        raise ValueError("Public function entry is outside code segment")
    if not whole_module and symbol is None and len(code_public) != 1:
        raise ValueError("Select an explicit symbol for an aliased library function")
    code_symbols = {}
    for name, _, offset in code_public:
        valid_offset = (0 <= offset <= len(code["bytes"]) if primary_code is not None
                        else 0 <= offset < len(code["bytes"]))
        if name in code_symbols or not valid_offset:
            raise ValueError("Invalid or duplicate OMF code symbol")
        code_symbols[name] = offset
    sections, bss = _data_sections(segments, fixups, segment, extended=primary_code is not None)
    if whole_module:
        alignments = {}
        if primary_code is not None:
            for section in segments[1:]:
                if section["bytes"]:
                    if section["alignment"] is None:
                        raise ValueError("Unsupported OMF startup segment alignment")
                    alignments[section["name"]] = section["alignment"]
        return Code(
            "@module", bytes(code["bytes"]),
            [fixup for source, fixup in fixups if source == segment], sections,
            code["name"], data_symbols=data_symbols, code_symbols=code_symbols, bss=bss,
            markers=markers, entry_point=entry_point,
            stack_sections={section["name"] for section in segments[1:]
                            if section["class"] == "STACK" and section["bytes"]},
            section_alignments=alignments,
            section_classes={section["name"]: section["class"] for section in segments[1:]
                             if primary_code is not None and section["bytes"]})
    body_fixups, prefix_fixups = [], []
    has_prefix = entry_offset > 0 and entry_offset == offsets[0]
    for source, fixup in fixups:
        if source != segment:
            continue
        if (fixup.offset < entry_offset < fixup.offset + fixup.width
                or fixup.offset < entry_end < fixup.offset + fixup.width):
            raise ValueError("Public entry splits a relocation field")
        if has_prefix and fixup.offset < entry_offset:
            prefix_fixups.append(fixup)
        elif entry_offset <= fixup.offset < entry_end:
            body_fixups.append(replace(fixup, offset=fixup.offset - entry_offset))
    prefix = (Code("@prefix:" + code["name"], bytes(code["bytes"][:entry_offset]), prefix_fixups)
              if has_prefix else None)
    return Code(symbol or code_public[0][0], bytes(code["bytes"][entry_offset:entry_end]),
                body_fixups, sections, code["name"], entry_offset, prefix, data_symbols,
                code_symbols, bss, markers)


def read_library(data):
    """Return original OMF modules from a Watcom static library."""
    header = Reader(data)
    if header.byte() != 0xf0:
        raise ValueError("Expected OMF library header")
    page = int.from_bytes(header.take(2), "little") + 3
    if page < 16 or page & (page - 1):
        raise ValueError("Invalid OMF library page size")
    cursor = page
    modules = {}
    while cursor < len(data):
        if data[cursor] == 0xf1:
            return modules
        start = cursor
        reader = Reader(data[start:])
        if reader.byte() != 0x80:
            raise ValueError("Expected OMF module header")
        length = int.from_bytes(reader.take(2), "little")
        name = Reader(reader.take(length)[:-1]).name()
        if name in modules:
            raise ValueError(f"Duplicate library module {name}")
        cursor = start
        while cursor + 3 <= len(data):
            kind = data[cursor]
            length = int.from_bytes(data[cursor + 1:cursor + 3], "little")
            end = cursor + length + 3
            if length < 1 or end > len(data):
                raise ValueError("Truncated OMF library module")
            if sum(data[cursor:end]) & 255:
                raise ValueError("Invalid OMF library module checksum")
            cursor = end
            if kind == 0x8a:
                modules[name] = data[start:end]
                cursor = (cursor + page - 1) // page * page
                break
        else:
            raise ValueError("OMF library module has no MODEND")
    raise ValueError("OMF library has no end record")
