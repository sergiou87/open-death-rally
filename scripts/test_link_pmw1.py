#!/usr/bin/env python3
"""Unit tests for OS/2 LE linking and PMODE/W v1.24 packing helpers."""

import struct
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import link_pmw1


class LinkPmw1Tests(unittest.TestCase):
    def test_fill_watcom_intra_tu_pads_respects_tu_and_alignment_rules(self):
        obj1 = {"number": 1, "base": 0x1000, "initialized_size": 0x40}
        image = bytearray(0x1040)
        # Covered spans leaving 1B (0x1003), 2B (0x1006), 3B (0x1009),
        # inter-TU zero gap (0x1011..0x1014), inline-asm gap (0x101d..0x1020),
        # and non-4B-aligned gap (0x1025..0x1027).
        coverage = [
            (0x1000, 0x1003), (0x1004, 0x1006), (0x1008, 0x1009), (0x100c, 0x1011),
            (0x1014, 0x101d), (0x1020, 0x1025), (0x1027, 0x1040),
        ]
        c_coverage = [
            (0x1000, 0x1003), (0x1004, 0x1006), (0x1008, 0x1009), (0x100c, 0x1011),
            (0x1014, 0x101d), (0x1027, 0x1040),
        ]
        link_pmw1.fill_watcom_intra_tu_pads(
            image, coverage, c_coverage, obj1,
            inter_tu_zero_pads=(0x1011,),
            inline_asm_nop_pads=(0x101d,),
        )
        self.assertEqual(bytes(image[0x1003:0x1004]), b"\x90")
        self.assertEqual(bytes(image[0x1006:0x1008]), b"\x8b\xc0")
        self.assertEqual(bytes(image[0x1009:0x100c]), b"\x8d\x40\x00")
        self.assertEqual(bytes(image[0x1011:0x1014]), b"\x00\x00\x00")
        self.assertEqual(bytes(image[0x101d:0x1020]), b"\x8d\x40\x00")
        self.assertEqual(bytes(image[0x1025:0x1027]), b"\x00\x00")

    def test_build_unrelocated_objects_writes_fixups_and_trims_bss_zero_tail(self):
        objects = [
            {"number": 1, "base": 0x1000, "virtual_size": 0x20, "initialized_size": 0x10, "flags": 0x2045},
            {"number": 4, "base": 0x2000, "virtual_size": 0x20, "initialized_size": 0x07, "flags": 0x2043},
        ]
        image = bytearray(0x2020)
        image[0x1000:0x1010] = b"\xaa" * 0x10
        image[0x2000:0x2007] = b"\xbb" * 0x07
        relocs = {
            1: {0x1002: (7, 4, 0x12345), 0x1008: (2, 4, 0)},
            # Dword at offset 4 ends at byte 8; byte 7 is 0x00 and truncated cleanly.
            4: {0x2004: (7, 1, 0x0006ead7)},
        }
        objs = link_pmw1.build_unrelocated_objects(image, objects, relocs)
        self.assertEqual(struct.unpack_from("<I", objs[1], 2)[0], 0x12345)
        self.assertEqual(struct.unpack_from("<H", objs[1], 8)[0], 0)
        self.assertEqual(objs[4][4:7], b"\xd7\xea\x06")
        self.assertEqual(len(objs[4]), 7)

        # Non-zero trailing byte past initialized_size must fail.
        relocs_bad = {4: {0x2004: (7, 1, 0x0106ead7)}}
        with self.assertRaises(ValueError):
            link_pmw1.build_unrelocated_objects(image, objects, relocs_bad)

    def test_encode_le_page_fixups_splits_512_byte_lifo_and_duplicates_page_crossing(self):
        base = 0x1000
        # 60 9-byte fixups (540B > 512B): 56 in first chunk (504B), 4 in second (36B).
        relocs = {base + i * 4: (7, 1, 0x20000 + i) for i in range(60)}
        # Add a page-crossing fixup at 0xffe (spans into page 1 at offset -2).
        relocs[base + 0xffe] = (7, 4, 0x1234)
        blobs = link_pmw1.encode_le_page_fixups(1, base, relocs, 2)
        self.assertEqual(len(blobs), 2)
        # First record on page 0 must be the start of the second LIFO chunk (index 56 -> offset 224).
        st, fl, so, to, toff = struct.unpack_from("<BBhBI", blobs[0], 0)
        self.assertEqual((st, fl, so, to, toff), (7, 0x10, 56 * 4, 1, 0x20000 + 56))
        # Page 1 must hold the duplicated cross-page record at signed offset -2.
        st1, fl1, so1, to1, toff1 = struct.unpack_from("<BBhBH", blobs[1], 0)
        self.assertEqual((st1, fl1, so1, to1, toff1), (7, 0x00, -2, 4, 0x1234))

    def test_build_le_header_and_layout(self):
        objects = [
            {"number": 1, "base": 0x1000, "virtual_size": 0x100, "initialized_size": 0x100, "flags": 0x2045},
            {"number": 2, "base": 0x2000, "virtual_size": 0x80, "initialized_size": 0x20, "flags": 0x2043},
        ]
        objs_data = {1: b"\x90" * 0x100, 2: b"\x01" * 0x20}
        relocs = {1: {0x1004: (7, 2, 0x10)}}
        le = link_pmw1.build_le(
            objects, objs_data, relocs,
            entry={"object": 1, "offset": 0x10},
            stack={"object": 2, "offset": 0x80},
        )
        self.assertEqual(le[:2], b"LE")
        total_pages, cs, eip, ss, esp = struct.unpack_from("<5I", le, 0x14)
        self.assertEqual((total_pages, cs, eip, ss, esp), (2, 1, 0x10, 2, 0x80))
        page_sz, last_sz = struct.unpack_from("<II", le, 0x28)
        self.assertEqual((page_sz, last_sz), (4096, 0x20))
        data_off = struct.unpack_from("<I", le, 0x80)[0]
        # Non-final object is padded to 4096 bytes; final object keeps exact initialized length.
        self.assertEqual(len(le) - data_off, 4096 + 0x20)

    def test_record_relocation_rejects_conflicting_target(self):
        objects = [{"number": 1, "base": 0x1000, "virtual_size": 0x100, "initialized_size": 0x100}]
        bucket = {}
        link_pmw1.record_relocation(bucket, objects, 0x1010, (7, 4, 0x20))
        link_pmw1.record_relocation(bucket, objects, 0x1010, (7, 4, 0x20))
        with self.assertRaises(ValueError):
            link_pmw1.record_relocation(bucket, objects, 0x1010, (7, 4, 0x24))

    def test_pack_pmw1_rejects_unsafe_switches_and_paths(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            with self.assertRaises(ValueError):
                link_pmw1.pack_pmw1(
                    root, Path("dosbox"), root / "work", b"LE",
                    {"pmodew_dir": "../outside", "pmwsetup_flags": [], "pmwlite_flags": []},
                    lambda *a: None,
                )
            (root / "pmw").mkdir()
            with self.assertRaises(ValueError):
                link_pmw1.pack_pmw1(
                    root, Path("dosbox"), root / "work", b"LE",
                    {"pmodew_dir": "pmw", "pmwsetup_flags": ["/Q & del *"], "pmwlite_flags": []},
                    lambda *a: None,
                )


if __name__ == "__main__":
    unittest.main()
