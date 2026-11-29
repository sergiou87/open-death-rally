import struct
import unittest

from elf import read_elf_code, read_elf_module
from omf import Code, Fixup, SelectorBinding


def elf_object(function_size=11, second_relocation=2, second_offset=6, code_bytes=None,
               function_offset=0, extra_functions=(), second_symbol=4):
    names = ["", ".text", ".data", ".bss", ".rel.text", ".symtab", ".strtab", ".shstrtab"]
    section_strings = b"\0"
    offsets = {"": 0}
    for name in names[1:]:
        offsets[name] = len(section_strings)
        section_strings += name.encode() + b"\0"
    strings = b"\0foo_\0_state\0_scratch\0callee_\0"
    for name, _, _ in extra_functions:
        strings += name.encode() + b"\0"
    def symbol(name, value, size, info, section):
        return struct.pack("<IIIBBH", strings.index(name.encode() + b"\0"),
                           value, size, info, 0, section)
    symbols = b"\0" * 16
    symbols += symbol("foo_", function_offset, function_size, 0x12, 1)
    symbols += symbol("_state", 0, 4, 0x11, 2)
    symbols += symbol("_scratch", 0, 4, 0x11, 3)
    symbols += symbol("callee_", 0, 0, 0x10, 0)
    for name, offset, size in extra_functions:
        symbols += symbol(name, offset, size, 0x12, 1)
    if code_bytes is None:
        code_bytes = b"\xa1\0\0\0\0\xe8\xfc\xff\xff\xff\xc3"
    payloads = [b"", code_bytes, b"DATA", b"",
                struct.pack("<IIII", 1, 2 << 8 | 1, second_offset, second_symbol << 8 | second_relocation),
                symbols, strings, section_strings]
    kinds = [0, 1, 1, 8, 9, 2, 3, 3]
    flags = [0, 6, 3, 3, 0, 0, 0, 0]
    result = bytearray(52)
    sections = [b"\0" * 40]
    for index in range(1, len(names)):
        result.extend(b"\0" * (-len(result) % 4))
        offset = len(result)
        result.extend(payloads[index])
        sections.append(struct.pack(
            "<10I", offsets[names[index]], kinds[index], flags[index], 0, offset,
            4 if index == 3 else len(payloads[index]),
            5 if index == 4 else 6 if index == 5 else 0,
            1 if index in (4, 5) else 0, 4, 8 if index == 4 else 16 if index == 5 else 0))
    result.extend(b"\0" * (-len(result) % 4))
    table = len(result)
    result.extend(b"".join(sections))
    result[:52] = struct.pack("<16sHHIIIIIHHHHHH", b"\x7fELF\x01\x01\x01" + b"\0" * 9,
                              1, 3, 1, 0, 0, table, 0, 52, 0, 0, 40, 8, 7)
    return bytes(result)


class ElfTests(unittest.TestCase):
    def test_whole_module_retains_shared_code_multiple_entries_and_all_storage(self):
        data = elf_object(function_size=5, extra_functions=(("tail_", 10, 1),), second_symbol=5)
        with self.assertRaisesRegex(ValueError, "complete selected"):
            read_elf_code(data, "foo_")
        code = read_elf_module(data)
        self.assertEqual(code.symbol, "@module")
        self.assertEqual(code.code_symbols, {"foo_": 0, "tail_": 10})
        self.assertEqual(code.relocate(0x1000, {"_state": 0x2000, "tail_": 0x100a}),
                         b"\xa1\0\x20\0\0\xe8\0\0\0\0\xc3")
        self.assertEqual(code.sections[".data"].data, b"DATA")
        self.assertEqual(code.bss, {".bss": 4})
        self.assertEqual(code.data_symbols, {"_state": (".data", 0), "_scratch": (".bss", 0)})

    def test_whole_module_cold_prefix_does_not_weaken_function_or_fixup_validation(self):
        data = elf_object(function_offset=10, function_size=1)
        with self.assertRaisesRegex(ValueError, "complete selected"):
            read_elf_code(data, "foo_")
        code = read_elf_module(data)
        self.assertEqual(code.code_symbols, {"foo_": 10})
        self.assertEqual(len(code.data), 11)
        for data in (elf_object(function_size=0),
                     elf_object(extra_functions=(("tail_", 10, 0),))):
            with self.assertRaisesRegex(ValueError, "nonempty exported"):
                read_elf_module(data)
        with self.assertRaisesRegex(ValueError, "Overlapping"):
            read_elf_module(elf_object(second_offset=2))
        with self.assertRaisesRegex(ValueError, "R_386_32"):
            read_elf_module(elf_object(second_relocation=20))

    def test_narrow_fixup_requires_explicit_verified_selector_and_original_site(self):
        body = b"\xa1\0\0\0\0\x66\xb8\0\0\x90\xc3"
        data = elf_object(second_relocation=20, second_offset=7, code_bytes=body)
        with self.assertRaisesRegex(ValueError, "R_386_32"):
            read_elf_code(data, "foo_")
        code = read_elf_code(data, "foo_", selector_symbols={"callee_"})
        selector = SelectorBinding(4, frozenset({0x1007}))
        bindings = {"_state": 0x2000, "callee_": selector}
        self.assertEqual(code.fixups[1].width, 2)
        self.assertEqual(code.relocate(0x1000, bindings),
                         b"\xa1\0\x20\0\0\x66\xb8\0\0\x90\xc3")
        with self.assertRaisesRegex(ValueError, "verified runtime selector"):
            code.relocate(0x1000, {**bindings, "callee_": 0})
        with self.assertRaisesRegex(ValueError, "original PMW runtime relocation"):
            code.relocate(0x1001, bindings)
        bad = read_elf_code(
            elf_object(second_relocation=20, second_offset=7,
                       code_bytes=body[:7] + b"\1" + body[8:]),
            "foo_", selector_symbols={"callee_"})
        with self.assertRaisesRegex(ValueError, "absolute zero 16-bit"):
            bad.relocate(0x1000, bindings)
        for fixup in (Fixup(0, "selector", True, width=2),
                      Fixup(0, "selector", False),
                      Fixup(0, "selector", False, displacement=1, width=2)):
            with self.subTest(fixup=fixup), self.assertRaisesRegex(
                    ValueError, "absolute zero 16-bit"):
                Code("test", bytes(4), [fixup]).relocate(
                    0x1007, {"selector": selector})

    def test_function_and_real_absolute_relative_relocations(self):
        code = read_elf_code(elf_object(), "foo_")
        self.assertEqual(code.code_symbols, {"foo_": 0})
        self.assertEqual(code.data_symbols, {"_state": (".data", 0), "_scratch": (".bss", 0)})
        self.assertEqual(code.bss, {".bss": 4})
        self.assertEqual(code.sections[".data"].data, b"DATA")
        self.assertEqual(code.relocate(0x1000, {"_state": 0x2000, "callee_": 0x1100}),
                         b"\xa1\0\x20\0\0\xe8\xf6\0\0\0\xc3")
        with self.assertRaisesRegex(ValueError, "Unresolved external"):
            code.relocate(0x1000, {"_state": 0x2000})

    def test_architecture_extent_and_selected_function_are_strict(self):
        bad = bytearray(elf_object())
        struct.pack_into("<H", bad, 18, 40)
        with self.assertRaisesRegex(ValueError, "i386"):
            read_elf_code(bad, "foo_")
        for size in (0, 10):
            with self.subTest(size=size), self.assertRaisesRegex(ValueError, "complete selected"):
                read_elf_code(elf_object(function_size=size), "foo_")
        with self.assertRaisesRegex(ValueError, "complete selected"):
            read_elf_code(elf_object(), "other_")
        with self.assertRaisesRegex(ValueError, "outside object"):
            read_elf_code(elf_object()[:-1], "foo_")

    def test_unmodeled_overlapping_and_out_of_bounds_fixups_fail(self):
        for arguments, message in [
                ({"second_relocation": 20}, "R_386_32"),
                ({"second_offset": 2}, "Overlapping"),
                ({"second_offset": 9}, "outside section")]:
            with self.subTest(arguments=arguments), self.assertRaisesRegex(ValueError, message):
                read_elf_code(elf_object(**arguments), "foo_")


if __name__ == "__main__":
    unittest.main()
