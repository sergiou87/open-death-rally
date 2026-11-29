#!/usr/bin/env python3
"""Regression tests for scripts/build.py and scripts/build.json."""

import json
from pathlib import Path
import sys
import tempfile
import unittest

SCRIPTS = Path(__file__).resolve().parent
ROOT = SCRIPTS.parent
if str(SCRIPTS) not in sys.path:
    sys.path.insert(0, str(SCRIPTS))

import build


class BuildConfigTests(unittest.TestCase):
    def setUp(self):
        self.config = json.loads((SCRIPTS / "build.json").read_text())

    def test_expected_hash_and_size(self):
        self.assertEqual(
            self.config["sha256"],
            "590bfe5891ea3b3e3e6c15f3cb937c7b3de176b95c5021ce5881b5ddfff42b9a",
        )
        self.assertEqual(self.config["size"], 374621)

    def test_all_declared_sources_exist_and_are_dos_8_3(self):
        items = (
            [x for x in self.config["functions"] if "source" in x]
            + self.config["source_modules"]
            + self.config["data_modules"]
        )
        self.assertGreater(len(items), 100)
        for item in items:
            lang = build.source_language(item)
            self.assertIn(lang, ("c", "assembly"))
            src = ROOT / "src" / item["source"]
            self.assertTrue(src.is_file(), f"Missing source file: {src}")

    def test_pmodew_tools_match_declared_checksums(self):
        pmodew_dir = (ROOT / self.config["executable_link"]["pmodew_dir"]).resolve()
        self.assertTrue(pmodew_dir.is_dir())
        for name, expected in self.config["pmodew"].items():
            path = pmodew_dir / name
            self.assertTrue(path.is_file(), f"Missing PMODE/W tool: {path}")
            self.assertEqual(build.digest(path.read_bytes()), expected)

    def test_validate_toolchain_rejects_missing_or_mismatched_files(self):
        with tempfile.TemporaryDirectory() as tmp:
            tc = Path(tmp)
            with self.assertRaisesRegex(ValueError, "Missing Watcom 10.6 toolchain file"):
                build.validate_toolchain(tc, self.config)
            for rel in self.config["toolchain"]:
                p = tc / rel
                p.parent.mkdir(parents=True, exist_ok=True)
                p.write_bytes(b"wrong")
            with self.assertRaisesRegex(ValueError, "Unsupported Watcom 10.6 toolchain version"):
                build.validate_toolchain(tc, self.config)


class BuildHelpersTests(unittest.TestCase):
    def test_dos_path_rejects_quotes_and_newlines(self):
        self.assertTrue(build.dos_path(ROOT).startswith('"'))
        with self.assertRaises(ValueError):
            build.dos_path(Path('bad"name'))

    def test_source_language_rejects_non_8_3(self):
        self.assertEqual(build.source_language({"source": "main.c"}), "c")
        self.assertEqual(build.source_language({"source": "kbdirq.s"}), "assembly")
        with self.assertRaises(ValueError):
            build.source_language({"source": "toolongname.c"})
        with self.assertRaises(ValueError):
            build.source_language({"source": "sub/main.c"})

    def test_compiler_and_assembler_flags_validation(self):
        cfg = {"compiler_flags": ["-3r", "-ox"], "assembler_flags": []}
        self.assertEqual(build.compiler_flags(cfg, {"extra_flags": ["-5r"]}), ["-3r", "-ox", "-5r"])
        with self.assertRaises(ValueError):
            build.compiler_flags(cfg, {"extra_flags": ["-ox; rm -rf /"]})
        with self.assertRaises(ValueError):
            build.assembler_flags(cfg, {"assembler_flags": ["bad flag"]})

    def test_place_bytes_detects_conflicts(self):
        buf = bytearray()
        cov = []
        build.place_bytes(buf, cov, 16, b"\x01\x02\x03")
        build.place_bytes(buf, cov, 17, b"\x02\x03\x04")
        self.assertEqual(bytes(buf[16:20]), b"\x01\x02\x03\x04")
        with self.assertRaisesRegex(ValueError, "Conflicting byte ranges"):
            build.place_bytes(buf, cov, 17, b"\xff")

    def test_bss_binding_enforces_object_bss_bounds(self):
        objects = [{"number": 4, "base": 0x1000, "initialized_size": 0x100, "virtual_size": 0x200}]
        binding = build.bss_binding(0x20, 0x1100, objects)
        self.assertEqual(binding.resolve(0), 0x1100)
        with self.assertRaisesRegex(ValueError, "outside object BSS"):
            build.bss_binding(0x20, 0x10F0, objects)
        with self.assertRaisesRegex(ValueError, "overlap"):
            build.bss_binding(
                0x20,
                [{"offset": 0, "size": 0x10, "address": 0x1100},
                 {"offset": 0x10, "size": 0x10, "address": 0x1108}],
                objects,
            )


if __name__ == "__main__":
    unittest.main()
