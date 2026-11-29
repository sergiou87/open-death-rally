import struct
import unittest

from omf import (Code, Fixup, SectionBinding, SectionPiece, decode_iterated,
                 read_code, read_data, read_library, read_module)


def record(kind, data):
    head = bytes([kind]) + struct.pack("<H", len(data) + 1) + data
    return head + bytes([-sum(head) & 255])


def object_file(payload, fixups=b"", public_offset=0):
    return b"".join([
        record(0x80, b"\4test"),
        record(0x96, b"\0\4CODE\5_TEXT"),
        record(0x99, b"\x69" + struct.pack("<I", len(payload)) + b"\3\2\1"),
        record(0x8c, b"\6callee\0\6global\0"),
        record(0xa1, b"\1" + struct.pack("<I", 0) + payload),
        record(0x9d, fixups),
        record(0x91, b"\0\1\5test_" + struct.pack("<I", public_offset) + b"\0"),
        record(0x8a, b"\0"),
    ])


def startup_object():
    names = ("", "CODE", "_TEXT", "DATA", "_DATA", "BEGTEXT", "BEGDATA", "_NULL", "STACK")
    return b"".join([
        record(0x80, b"\7startup"),
        record(0x96, b"".join(bytes([len(name)]) + name.encode() for name in names)),
        record(0x98, b"\xa9\13\0\3\2\1"),
        record(0x98, b"\xa9\10\0\5\4\1"),
        record(0x98, b"\x69\20\0\6\2\1"),
        record(0x98, b"\x69\4\0\10\7\1"),
        record(0x98, b"\x75\20\0\11\11\1"),
        record(0x8c, b"\4_end\0"),
        record(0xa0, b"\1\0\0\xb8\3\0\0\0\xba\0\0\0\0\xc3"),
        record(0x9c, b"\xe4\1\x54\3\xe4\6\x56\1"),
        record(0xa0, b"\2\0\0\0\0\0\0\x20\0\0\0"),
        record(0xa0, b"\3\0\0\xcc\xeb\xfd" + b"\x90" * 13),
        record(0xa0, b"\4\0\0\1\1\1\0"),
        record(0x90, b"\0\1\6start_\0\0\0\4end_\13\0\0"),
        record(0x90, b"\0\3\6begin_\3\0\0"),
        record(0x90, b"\0\4\5null_\0\0\0"),
        record(0x8a, b"\xc1\x50\1\0\0"),
    ])


class OmfTests(unittest.TestCase):
    def test_line_numbers_preserve_code_relocations_and_require_valid_segments_and_offsets(self):
        fixups = b"\xa4\1\x56\1"
        data = object_file(b"\xe8\0\0\0\0\xc3", fixups)
        before_fixups = record(0x9d, fixups)
        expected = read_code(data).relocate(0x1000, {"callee": 0x2000})
        for kind, entries in ((0x94, struct.pack("<4H", 10, 0, 20, 6)),
                              (0x95, struct.pack("<HIHI", 10, 0, 20, 6))):
            with self.subTest(kind=kind):
                annotated = data.replace(before_fixups, record(kind, b"\0\1" + entries) + before_fixups)
                self.assertEqual(read_code(annotated).relocate(0x1000, {"callee": 0x2000}), expected)
        group = record(0x9a, b"\2\xff\1")
        grouped = data.replace(before_fixups, group + record(0x95, b"\1\1" + struct.pack("<HI", 10, 6))
                               + before_fixups)
        self.assertEqual(read_code(grouped).relocate(0x1000, {"callee": 0x2000}), expected)
        for prefix, payload, error in (
                (b"", b"\0\0" + struct.pack("<HI", 10, 0), "line-number segment"),
                (b"", b"\0\2" + struct.pack("<HI", 10, 0), "line-number segment"),
                (b"", b"\1\1" + struct.pack("<HI", 10, 0), "line-number group"),
                (record(0x9a, b"\2"), b"\1\1" + struct.pack("<HI", 10, 0), "line-number group"),
                (b"", b"\0\1" + struct.pack("<HI", 10, 7), "outside code segment"),
                (b"", b"\0\1\12", "Truncated")):
            with self.subTest(payload=payload), self.assertRaisesRegex(ValueError, error):
                read_code(data.replace(before_fixups, prefix + record(0x95, payload) + before_fixups))
        easy = object_file(b"\xc3").replace(
            record(0x80, b"\4test"), record(0x80, b"\4test") + record(0x88, b"\x80\xaa80386"))
        easy = easy.replace(record(0x8a, b"\0"),
                            record(0x94, b"\0\1" + struct.pack("<HI", 10, 1)) + record(0x8a, b"\0"))
        self.assertEqual(read_code(easy).data, b"\xc3")
        uninitialized = object_file(b"\xc3").replace(
            record(0x99, b"\x69\1\0\0\0\3\2\1"), record(0x99, b"\x69\2\0\0\0\3\2\1"))
        uninitialized = uninitialized.replace(
            record(0x8a, b"\0"), record(0x95, b"\0\1" + struct.pack("<HI", 10, 2)) + record(0x8a, b"\0"))
        with self.assertRaisesRegex(ValueError, "uninitialized bytes"):
            read_code(uninitialized)

    def test_explicit_startup_retains_secondary_code_null_data_stack_and_end_marker(self):
        module = startup_object()
        with self.assertRaises(ValueError):
            read_module(module)
        code = read_module(module, "_TEXT")
        self.assertEqual(len(code.data), 11)
        self.assertEqual(code.code_symbols, {"start_": 0, "end_": 11})
        self.assertEqual(code.sections["BEGTEXT"].segment, "BEGTEXT")
        self.assertEqual(code.sections["BEGTEXT"].data, b"\xcc\xeb\xfd" + b"\x90" * 13)
        self.assertEqual(code.sections["_NULL"].data, b"\1\1\1\0")
        self.assertEqual(code.data_symbols, {"begin_": ("BEGTEXT", 3), "null_": ("_NULL", 0)})
        self.assertEqual(code.bss, {"STACK": 16})
        self.assertEqual(code.stack_sections, {"STACK"})
        self.assertEqual(code.entry_point, ("_TEXT", 0))
        self.assertEqual(code.section_alignments,
                         {"_TEXT": 4, "_DATA": 4, "BEGTEXT": 16, "_NULL": 16, "STACK": 16})
        self.assertEqual(code.relocate(0x40, {"@section:BEGTEXT": 0x20, "_end": 0x83}),
                         b"\xb8\x23\0\0\0\xba\x83\0\0\0\xc3")
        with self.assertRaisesRegex(ValueError, "missing or ambiguous"):
            read_module(module, "missing")

    def test_startup_rejects_secondary_holes_initialized_stack_and_invalid_entry(self):
        module = startup_object()
        for old, new, error in (
                (record(0x98, b"\x69\20\0\6\2\1"),
                 record(0x98, b"\x69\21\0\6\2\1"), "Uninitialized OMF section"),
                (record(0x8a, b"\xc1\x50\1\0\0"),
                 record(0xa0, b"\5\0\0X") + record(0x8a, b"\xc1\x50\1\0\0"),
                 "Unsupported initialized"),
                (record(0x8a, b"\xc1\x50\1\0\0"),
                 record(0x8a, b"\xc1\x50\4\0\0"), "Invalid OMF startup entry"),
                (record(0x8a, b"\xc1\x50\1\0\0"),
                 record(0x8a, b"\xc1\x50\1\13\0"), "Invalid OMF startup entry"),
                (record(0x8a, b"\xc1\x50\1\0\0"),
                 record(0x8a, b"\xc1\x54\1\0\0"), "Unsupported OMF startup entry frame")):
            with self.subTest(error=error), self.assertRaisesRegex(ValueError, error):
                read_module(module.replace(old, new), "_TEXT")
        wide = module.replace(record(0x8a, b"\xc1\x50\1\0\0"),
                              record(0x8b, b"\xc1\x50\1\0\0\0\0"))
        self.assertEqual(read_module(wide, "_TEXT").entry_point, ("_TEXT", 0))

    def test_sixteen_bit_records_can_describe_use32_code_and_iterated_data(self):
        module = b"".join([
            record(0x80, b"\4test"),
            record(0x96, b"\0\4CODE\5_TEXT\4DATA\5_DATA"),
            record(0x98, b"\x69\6\0\3\2\1"),
            record(0x98, b"\xa9\4\0\5\4\1"),
            record(0x8c, b"\6target\0"),
            record(0xa0, b"\1\0\0\xb8\0\0\0\0\xc3"),
            record(0x9c, b"\xe4\1\x56\1"),
            record(0xa2, b"\2\0\0" + struct.pack("<HHB", 4, 0, 1) + b"X"),
            record(0x90, b"\0\1\5test_\0\0\0"),
            record(0xb6, b"\0\2\5_seed\0\0\0"),
            record(0x8a, b"\0"),
        ])
        code = read_code(module, "test_")
        self.assertEqual(code.relocate(0x1000, {"target": 0x2000}), b"\xb8\0\x20\0\0\xc3")
        self.assertEqual(code.sections["_DATA"].data, b"XXXX")
        self.assertEqual(code.data_symbols, {"@local:_seed": ("_DATA", 0)})
        displaced = module.replace(record(0x9c, b"\xe4\1\x56\1"),
                                   record(0x9c, b"\xe4\1\x52\1\3\0"))
        self.assertEqual(read_code(displaced, "test_").relocate(0x1000, {"target": 0x2000}),
                         b"\xb8\3\x20\0\0\xc3")
        with self.assertRaisesRegex(ValueError, "USE32"):
            read_module(module.replace(record(0x98, b"\x69\6\0\3\2\1"),
                                       record(0x98, b"\x68\6\0\3\2\1")))

    def test_easy_80386_marker_controls_widths_and_explicit_relocation_displacement(self):
        marker = record(0x88, b"\x80\xaa80386")
        module = b"".join([
            record(0x80, b"\4test"), marker,
            record(0x96, b"\0\4CODE\5_TEXT"),
            record(0x98, b"\x68\10\0\0\0\3\2\1"),
            record(0x8c, b"\6target\0"),
            record(0xa0, b"\1\0\0\0\0\x90\x90\xb8\0\0\0\0\xc3"),
            record(0x9c, b"\xd4\3\x52\1\3\0\0\0"),
            record(0x90, b"\0\1\5test_\2\0\0\0\0"),
            record(0x8a, b"\0"),
        ])
        code = read_code(module)
        self.assertEqual(code.entry_offset, 2)
        self.assertEqual(code.prefix.data, b"\x90\x90")
        self.assertEqual(code.fixups[0].displacement, 3)
        self.assertEqual(code.relocate(0x1002, {"target": 0x2000}), b"\xb8\3\x20\0\0\xc3")
        self.assertEqual(read_module(module).data, b"\x90\x90\xb8\0\0\0\0\xc3")
        with self.assertRaisesRegex(ValueError, "USE32"):
            read_module(module.replace(marker, b""))
        with self.assertRaisesRegex(ValueError, "Only unthreaded 32-bit"):
            read_module(module.replace(record(0x9c, b"\xd4\3\x52\1\3\0\0\0"),
                                       record(0x9c, b"\xc4\3\x56\1")))

    def test_data_only_object_exports_initialized_and_bss_storage(self):
        module = b"".join([
            record(0x80, b"\4test"),
            record(0x96, b"\0\4CODE\5_TEXT\4DATA\5_DATA\3BSS\4_BSS"),
            record(0x99, b"\x69" + struct.pack("<I", 0) + b"\3\2\1"),
            record(0x99, b"\xa9" + struct.pack("<I", 8) + b"\5\4\1"),
            record(0x99, b"\xa9" + struct.pack("<I", 4) + b"\7\6\1"),
            record(0x8c, b"\6target\0"),
            record(0xa1, b"\2\0\0\0\0\0\0\0\0DATA"),
            record(0x9d, b"\xe4\0\x56\1"),
            record(0x91, b"\0\2\6_table\0\0\0\0\0"),
            record(0xb7, b"\0\3\6_state\0\0\0\0\0"),
            record(0x8a, b"\0"),
        ])
        data = read_data(module)
        self.assertEqual(data.bss, {"_BSS": 4})
        self.assertEqual(data.data_symbols,
                         {"_table": ("_DATA", 0), "@local:_state": ("_BSS", 0)})
        self.assertEqual(data.sections["_DATA"].relocate(0x1000, {"target": 0x2000}),
                         b"\0\x20\0\0DATA")
        with self.assertRaisesRegex(ValueError, "uninitialized"):
            read_code(module)
        incomplete = module.replace(
            record(0x99, b"\xa9" + struct.pack("<I", 8) + b"\5\4\1"),
            record(0x99, b"\xa9" + struct.pack("<I", 9) + b"\5\4\1"))
        with self.assertRaisesRegex(ValueError, "Uninitialized OMF section"):
            read_data(incomplete)
        with self.assertRaisesRegex(ValueError, "contains code"):
            read_data(object_file(b"\xc3"))
        with self.assertRaisesRegex(ValueError, "no storage"):
            read_data(record(0x80, b"\4test") + record(0x8a, b"\0"))

    def test_bss_exports_storage_without_manufacturing_initialized_bytes(self):
        module = b"".join([
            record(0x80, b"\4test"),
            record(0x96, b"\0\4CODE\5_TEXT\3BSS\4_BSS"),
            record(0x99, b"\x69" + struct.pack("<I", 6) + b"\3\2\1"),
            record(0x99, b"\xa9" + struct.pack("<I", 4) + b"\5\4\1"),
            record(0xa1, b"\1\0\0\0\0\xb8\0\0\0\0\xc3"),
            record(0x9d, b"\xe4\1\x54\2"),
            record(0x91, b"\0\1\5test_\0\0\0\0\0"),
            record(0x91, b"\0\2\6_state\0\0\0\0\0"),
            record(0x8a, b"\0"),
        ])
        code = read_code(module)
        self.assertEqual(code.bss, {"_BSS": 4})
        self.assertEqual(code.sections, {})
        self.assertEqual(code.data_symbols, {"_state": ("_BSS", 0)})
        self.assertEqual(code.relocate(0x1000, {"@section:_BSS": 0x9000}),
                         b"\xb8\0\x90\0\0\xc3")
        initialized = module.replace(record(0x8a, b"\0"),
                                     record(0xa1, b"\2\0\0\0\0X") + record(0x8a, b"\0"))
        with self.assertRaisesRegex(ValueError, "Unsupported initialized"):
            read_code(initialized)

    def test_library_functions_use_export_boundaries_and_local_symbol_scope(self):
        module = b"".join([
            record(0x80, b"\4test"),
            record(0x96, b"\0\4CODE\5_TEXT\4DATA\5_DATA"),
            record(0x99, b"\x69" + struct.pack("<I", 13) + b"\3\2\1"),
            record(0x99, b"\xa9" + struct.pack("<I", 4) + b"\5\4\1"),
            record(0xb4, b"\5_seed\0\7helper_\0"),
            record(0xa1, b"\2\0\0\0\0\1\0\0\0"),
            record(0xa1, b"\1\0\0\0\0\xb8\0\0\0\0\xc3\xe8\0\0\0\0\xc3\xc3"),
            record(0x9d, b"\xe4\1\x56\1\xa4\7\x56\2"),
            record(0xb7, b"\0\1\7helper_\0\0\0\0\0"),
            record(0x91, b"\0\1\4foo_\6\0\0\0\0\4bar_\x0c\0\0\0\0"),
            record(0xb7, b"\0\2\5_seed\0\0\0\0\0"),
            record(0x8a, b"\0"),
        ])
        with self.assertRaisesRegex(ValueError, "explicit library function"):
            read_code(module)
        code = read_code(module, "foo_")
        self.assertEqual(len(code.data), 6)
        self.assertEqual(code.entry_offset, 6)
        self.assertIsNone(code.prefix)
        self.assertEqual(code.code_symbols, {"@local:helper_": 0, "foo_": 6, "bar_": 12})
        self.assertEqual(code.data_symbols, {"@local:_seed": ("_DATA", 0)})
        self.assertEqual(code.relocate(0x1006, {"@local:helper_": 0x1000}),
                         b"\xe8\xf5\xff\xff\xff\xc3")
        helper = read_code(module, "@local:helper_")
        self.assertEqual(helper.relocate(0x1000, {"@local:_seed": 0x2000}),
                         b"\xb8\0\x20\0\0\xc3")
        self.assertEqual(read_code(module, "bar_").data, b"\xc3")

    def test_nested_iterated_data_is_bounded_and_zero_repeats_are_not_expanded(self):
        first = struct.pack("<IHB", 3, 0, 1) + b"A"
        second = struct.pack("<IHB", 1, 0, 1) + b"B"
        nested = struct.pack("<IH", 2, 2) + first + second
        self.assertEqual(decode_iterated(nested, 8), b"AAABAAAB")
        with self.assertRaisesRegex(ValueError, "exceeds segment"):
            decode_iterated(nested, 7)
        skipped = struct.pack("<IH", 0, 1) + struct.pack("<IHB", 0xffffffff, 0, 1) + b"X"
        self.assertEqual(decode_iterated(skipped, 0), b"")
        with self.assertRaisesRegex(ValueError, "Truncated"):
            decode_iterated(nested[:-1], 8)

    def test_initialized_global_array_can_be_exported_next_to_a_function(self):
        data = struct.pack("<IHB", 8, 0, 1) + b"A"
        module = b"".join([
            record(0x80, b"\4test"),
            record(0x96, b"\0\4CODE\5_TEXT\4DATA\5_DATA"),
            record(0x99, b"\x69" + struct.pack("<I", 6) + b"\3\2\1"),
            record(0x99, b"\xa9" + struct.pack("<I", 8) + b"\5\4\1"),
            record(0xa3, b"\2\0\0\0\0" + data),
            record(0xa1, b"\1\0\0\0\0\xb8\0\0\0\0\xc3"),
            record(0x9d, b"\xe4\1\x54\2"),
            record(0x91, b"\0\1\5test_\0\0\0\0\0"),
            record(0x91, b"\0\2\10_message\0\0\0\0\0"),
            record(0x8a, b"\0"),
        ])
        code = read_code(module)
        self.assertEqual(code.sections["_DATA"].data, b"A" * 8)
        self.assertEqual(code.data_symbols, {"_message": ("_DATA", 0)})
        self.assertEqual(code.relocate(0x1000, {"@section:_DATA": 0x9000}),
                         b"\xb8\0\x90\0\0\xc3")
        bad = module.replace(record(0xa3, b"\2\0\0\0\0" + data),
                             record(0xa3, b"\2\0\0\0\0" + data)
                             + record(0x9d, b"\xe4\0\x54\2"))
        with self.assertRaisesRegex(ValueError, "Relocations on iterated"):
            read_code(bad)

    def test_compiler_jump_table_prefix_and_internal_code_fixups(self):
        module = b"".join([
            record(0x80, b"\4test"),
            record(0x96, b"\0\4CODE\5_TEXT"),
            record(0x99, b"\x69" + struct.pack("<I", 10) + b"\3\2\1"),
            record(0xa1, b"\1\0\0\0\0\4\0\0\0\xff\x25\0\0\0\0"),
            record(0x9d, b"\xe4\0\x54\1\xe4\6\x54\1"),
            record(0x91, b"\0\1\5test_\4\0\0\0\0"),
            record(0x8a, b"\0"),
        ])
        code = read_code(module)
        self.assertEqual(code.entry_offset, 4)
        self.assertEqual(code.segment, "_TEXT")
        bindings = {"@section:_TEXT": 0x1000}
        self.assertEqual(code.relocate(0x1004, bindings), b"\xff\x25\0\x10\0\0")
        self.assertEqual(code.prefix.relocate(0x1000, bindings), b"\4\x10\0\0")

    def test_scattered_literals_resolve_from_compiler_offsets(self):
        binding = SectionBinding(7, (SectionPiece(0, 4, 0x9000),
                                     SectionPiece(4, 3, 0xa000)))
        code = Code("test", b"\xb8\5\0\0\0\xa1\1\0\0\0\xc3",
                    [Fixup(1, "@section:CONST", False),
                     Fixup(6, "@section:CONST", False)])
        self.assertEqual(code.relocate(0x1000, {"@section:CONST": binding}),
                         b"\xb8\1\xa0\0\0\xa1\1\x90\0\0\xc3")
        with self.assertRaisesRegex(ValueError, "outside"):
            binding.resolve(7)
        for pieces in [(SectionPiece(1, 7, 0x9000),),
                       (SectionPiece(0, 4, 0x9000),)]:
            with self.subTest(pieces=pieces), self.assertRaises(ValueError):
                SectionBinding(7, pieces)

    def test_compiler_generated_constant_section_and_internal_relocation(self):
        module = b"".join([
            record(0x80, b"\4test"),
            record(0x96, b"\0\4CODE\5_TEXT\4DATA\5CONST"),
            record(0x99, b"\x69" + struct.pack("<I", 6) + b"\3\2\1"),
            record(0x99, b"\xa9" + struct.pack("<I", 3) + b"\5\4\1"),
            record(0xa1, b"\1\0\0\0\0\xb8\0\0\0\0\xc3"),
            record(0x9d, b"\xe4\1\x54\2"),
            record(0xa1, b"\2\0\0\0\0hi\0"),
            record(0x91, b"\0\1\5test_\0\0\0\0\0"),
            record(0x8a, b"\0"),
        ])
        code = read_code(module)
        self.assertEqual(code.sections["CONST"].data, b"hi\0")
        self.assertEqual(code.relocate(0x1000, {"@section:CONST": 0x9000}),
                         b"\xb8\0\x90\0\0\xc3")
        with self.assertRaisesRegex(ValueError, "Unresolved external"):
            code.relocate(0x1000, {})
        incomplete = module.replace(
            record(0x99, b"\xa9" + struct.pack("<I", 3) + b"\5\4\1"),
            record(0x99, b"\xa9" + struct.pack("<I", 4) + b"\5\4\1"))
        with self.assertRaisesRegex(ValueError, "Uninitialized OMF section"):
            read_code(incomplete)

    def test_library_modules_and_explicit_alias_selection(self):
        data = object_file(b"\xc3")
        # Replace the public record with two names at the same function entry.
        original_public = record(0x91, b"\0\1\5test_\0\0\0\0\0")
        alias_public = record(0x91, b"\0\1\5test_\0\0\0\0\0\5alias\0\0\0\0\0")
        data = data.replace(original_public, alias_public)
        library = record(0xf0, b"\0" * 12) + data
        library += b"\0" * (-len(library) % 16)
        library += record(0xf1, b"\0" * 12)
        modules = read_library(library)
        self.assertEqual(read_code(modules["test"], "alias").data, b"\xc3")
        with self.assertRaisesRegex(ValueError, "explicit symbol"):
            read_code(modules["test"])
        with self.assertRaisesRegex(ValueError, "does not export"):
            read_code(modules["test"], "unknown")
        with self.assertRaisesRegex(ValueError, "end record"):
            read_library(library[:-16])

    def test_external_relative_and_absolute_fixups_keep_addends(self):
        payload = b"\xe8\0\0\0\0\xa1\4\0\0\0\xc3"
        # Explicit frame=target; external target, no displacement.
        fixups = b"\xa4\1\x56\1\xe4\6\x56\2"
        code = read_code(object_file(payload, fixups))
        built = code.relocate(0x1000, {"callee": 0x1200, "global": 0x9000})
        self.assertEqual(code.symbol, "test_")
        self.assertEqual(built, b"\xe8" + struct.pack("<I", 0x1fb)
                         + b"\xa1" + struct.pack("<I", 0x9004) + b"\xc3")
        self.assertEqual(code.data, payload)

    def test_unresolved_symbol_and_bad_checksum_fail(self):
        data = object_file(b"\xe8\0\0\0\0\xc3", b"\xa4\1\x56\1")
        with self.assertRaisesRegex(ValueError, "Unresolved external"):
            read_code(data).relocate(0x1000, {})
        damaged = bytearray(data)
        damaged[5] ^= 1
        with self.assertRaisesRegex(ValueError, "checksum"):
            read_code(damaged)

    def test_unsupported_fixups_and_unknown_records_fail(self):
        for fixup in (b"\0", b"\xe0\0\x56\1", b"\xa4\1\x5a"):
            with self.subTest(fixup=fixup), self.assertRaises(ValueError):
                read_code(object_file(b"\0" * 8, fixup))
        with self.assertRaisesRegex(ValueError, "Unsupported OMF record"):
            read_code(record(0xb0, b"\0"))

    def test_missing_data_truncation_and_nonzero_public_fail(self):
        with self.assertRaisesRegex(ValueError, "outside code"):
            read_code(object_file(b"\xc3", public_offset=1))
        with self.assertRaisesRegex(ValueError, "Truncated"):
            read_code(object_file(b"\xc3")[:-1])
        broken = record(0x96, b"\0\4CODE\5_TEXT")
        broken += record(0x99, b"\x69" + struct.pack("<I", 2) + b"\3\2\1")
        broken += record(0x91, b"\0\1\5test_\0\0\0\0\0")
        broken += record(0x8a, b"\0")
        with self.assertRaisesRegex(ValueError, "uninitialized"):
            read_code(broken)


    def test_zero_checksum_coment_record_allowed(self):
        # Watcom C 10.6 emits 0x88 COMENT records with a 0x00 checksum byte
        # (indicating no checksum computed per the OMF spec) in large >32KB OBJs.
        payload = b"\xc3"
        data = object_file(payload)
        coment_body = b"\x00\x00" + b"WATCOM"
        zero_csum_coment = bytes([0x88]) + struct.pack("<H", len(coment_body) + 1) + coment_body + b"\x00"
        self.assertNotEqual(sum(zero_csum_coment) & 255, 0)
        mod = read_code(zero_csum_coment + data)
        self.assertEqual(mod.data, payload)
        bad_coment = zero_csum_coment[:-1] + b"\x01"
        with self.assertRaisesRegex(ValueError, "checksum"):
            read_code(bad_coment + data)

    def test_absolute_pubdef_record_allowed(self):
        # Watcom CLIB3R.LIB(fltused) defines absolute public _fltused_ (seg=0, frame=0)
        # alongside its 6-byte XI initializer record.
        data = b"".join([
            record(0x80, b"\7fltused"),
            record(0x96, b"\0\4CODE\5_TEXT\4DATA\2XI"),
            record(0x99, b"\x49" + struct.pack("<I", 0) + b"\3\2\1"),
            record(0x99, b"\x49" + struct.pack("<I", 6) + b"\5\4\1"),
            record(0x8c, b"\14__setEFGfmt_\0"),
            record(0x90, b"\0\0\0\0\11_fltused_\0\0\0"),
            record(0xa0, b"\2\0\0\0\x20\0\0\0\0"),
            record(0x9d, b"\xe4\x02\x56\x01"),
            record(0x8a, b"\0"),
        ])
        mod = read_data(data)
        self.assertIn("XI", mod.sections)
        self.assertEqual(
            mod.sections["XI"].relocate(0x12bbc8, {"__setEFGfmt_": 0x06c3a4}),
            b"\x00\x20\xa4\xc3\x06\x00",
        )


if __name__ == "__main__":
    unittest.main()
