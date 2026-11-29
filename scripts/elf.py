"""Strict i386 ELF reader for original assembly functions and whole modules."""

import struct

from omf import Code, Fixup


def read_elf_code(data, symbol, selector_symbols=()):
    return _read_elf_object(data, symbol, selector_symbols)


def read_elf_module(data, selector_symbols=()):
    return _read_elf_object(data, None, selector_symbols, whole_module=True)


def _read_elf_object(data, symbol, selector_symbols, whole_module=False):
    def region(offset, size):
        if not 0 <= offset <= offset + size <= len(data):
            raise ValueError("ELF data outside object")
        return data[offset:offset + size]

    header = struct.unpack("<16sHHIIIIIHHHHHH", region(0, 52))
    ident, kind, machine, version, entry, program, table, flags, size, _, programs, stride, count, names = header
    if (ident[:7] != b"\x7fELF\x01\x01\x01" or kind != 1 or machine != 3
            or version != 1 or entry or program or programs or flags or size != 52
            or stride != 40 or not count or not 0 < names < count):
        raise ValueError("Expected relocatable little-endian i386 ELF object")
    raw_sections = region(table, count * stride)
    sections = [struct.unpack_from("<10I", raw_sections, index * stride)
                for index in range(count)]

    def contents(index):
        if not 0 <= index < count:
            raise ValueError("ELF section index outside object")
        section = sections[index]
        if section[1] == 8:
            raise ValueError("ELF BSS has no initialized bytes")
        return region(section[4], section[5])

    def string(strings, offset):
        if not 0 <= offset < len(strings) or b"\0" not in strings[offset:]:
            raise ValueError("Invalid ELF string")
        return strings[offset:].split(b"\0", 1)[0].decode("ascii")

    if sections[names][1] != 3:
        raise ValueError("Expected ELF section-name string table")
    name_strings = contents(names)
    if not name_strings.startswith(b"\0"):
        raise ValueError("Invalid ELF section-name string table")
    section_names = [string(name_strings, section[0]) for section in sections]
    allocated, code_indexes = {}, []
    allocated_names = set()
    for index, section in enumerate(sections):
        _, section_type, section_flags, address, _, length, _, _, _, _ = section
        if section_flags & 4 and not section_flags & 2:
            raise ValueError("Non-allocated executable ELF section")
        if not section_flags & 2:
            continue
        name = section_names[index]
        if (section_flags & ~7 or address or section_type not in (1, 8)
                or not name or name in allocated_names):
            raise ValueError("Unsupported allocated ELF section")
        allocated_names.add(name)
        if section_flags & 4:
            if section_type != 1 or not length:
                raise ValueError("Expected initialized ELF code")
            code_indexes.append(index)
        elif not length:
            continue
        allocated[index] = (name, None if section_type == 8 else contents(index))
    if len(code_indexes) != 1:
        raise ValueError("Expected one ELF code section")
    code_index = code_indexes[0]
    tables = [index for index, section in enumerate(sections) if section[1] == 2]
    if len(tables) != 1:
        raise ValueError("Expected one ELF symbol table")
    symbols_index = tables[0]
    symbols_section = sections[symbols_index]
    if (symbols_section[9] != 16 or symbols_section[5] % 16
            or not 0 <= symbols_section[6] < count or sections[symbols_section[6]][1] != 3):
        raise ValueError("Invalid ELF symbol table")
    symbol_strings = contents(symbols_section[6])
    if not symbol_strings.startswith(b"\0"):
        raise ValueError("Invalid ELF symbol-name string table")
    raw_symbols = contents(symbols_index)
    symbols = [struct.unpack_from("<IIIBBH", raw_symbols, offset)
               for offset in range(0, len(raw_symbols), 16)]
    code_symbols, data_symbols, functions = {}, {}, []
    keys = {}
    for index, (name_offset, offset, length, info, _, section_index) in enumerate(symbols):
        name = string(symbol_strings, name_offset)
        binding, symbol_type = info >> 4, info & 15
        if section_index == 0:
            if name:
                if binding not in (1, 2) or symbol_type not in (0, 1, 2):
                    raise ValueError("Unsupported undefined ELF symbol")
                keys[index] = name
            continue
        if section_index not in allocated:
            continue
        section_name, payload = allocated[section_index]
        if symbol_type == 3:
            keys[index] = "@section:" + section_name
            continue
        if not name or binding not in (0, 1, 2):
            raise ValueError("Unsupported allocated ELF symbol")
        if not 0 <= offset < sections[section_index][5] or offset + length > sections[section_index][5]:
            raise ValueError("ELF symbol outside section")
        key = "@local:" + name if binding == 0 else name
        if key in code_symbols or key in data_symbols:
            raise ValueError("Duplicate allocated ELF symbol")
        keys[index] = key
        if section_index == code_index:
            if binding != 0:
                if symbol_type != 2:
                    raise ValueError("Exported ELF code symbol must be a function")
                functions.append((name, offset, length))
            code_symbols[key] = offset
        else:
            if symbol_type not in (0, 1):
                raise ValueError("Unsupported ELF data symbol")
            data_symbols[key] = (section_name, offset)
    payload = allocated[code_index][1]
    if whole_module:
        if not functions or any(length == 0 for _, _, length in functions):
            raise ValueError("Whole assembly module requires nonempty exported functions")
        symbol = "@module"
    elif functions != [(symbol, 0, len(payload))]:
        raise ValueError("Assembly object must contain exactly the complete selected function")
    fixups = {index: [] for index in allocated}
    occupied = {index: set() for index in allocated}
    for section in sections:
        if section[1] not in (4, 9) or section[7] not in allocated:
            continue
        target = section[7]
        if (section[1] != 9 or section[9] != 8 or section[5] % 8
                or section[6] != symbols_index or allocated[target][1] is None):
            raise ValueError("Unsupported ELF relocation section")
        for offset in range(section[4], section[4] + section[5], 8):
            location, info = struct.unpack("<II", region(offset, 8))
            symbol_index, relocation = info >> 8, info & 255
            if symbol_index not in keys or (
                    relocation not in (1, 2)
                    and not (relocation == 20 and keys[symbol_index] in selector_symbols)):
                raise ValueError("Only symbolic R_386_32 and R_386_PC32 relocations supported")
            width = 2 if relocation == 20 else 4
            if location + width > len(allocated[target][1]):
                raise ValueError("ELF relocation outside section")
            span = set(range(location, location + width))
            if occupied[target] & span:
                raise ValueError("Overlapping ELF relocations")
            occupied[target].update(span)
            fixups[target].append(Fixup(location, keys[symbol_index], relocation == 2, 0,
                                       width=width))
    initialized, bss = {}, {}
    for index, (name, data_bytes) in allocated.items():
        if index == code_index:
            continue
        if data_bytes is None:
            bss[name] = sections[index][5]
        else:
            initialized[name] = Code("@section:" + name, data_bytes, fixups[index])
    return Code(symbol, payload, fixups[code_index], initialized, allocated[code_index][0],
                data_symbols=data_symbols, code_symbols=code_symbols, bss=bss)
