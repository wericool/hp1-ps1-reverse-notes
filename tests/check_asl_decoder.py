"""Verify EU instruction boundaries against r713 and regress the real book return."""
import re
import struct
import sys
import unittest
from fixture_bank import script_bytes
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/reverse"))
from asl import EuropeanASL, FormatError, View
import inspect_dpsx


def words(*values):
    return View(struct.pack(f"<{len(values)}I", *values))


class Boundaries(unittest.TestCase):
    def setUp(self):
        self.decoder = EuropeanASL()

    def test_native_registry(self):
        code = (ROOT / "engine/full-src/recovered_gameplay.cpp").read_text(encoding="utf-8-sig")
        entries = re.findall(r'\{\s*(0x[\da-fA-F]+)\s*,\s*(\d+)\s*,\s*0x[\da-fA-F]+\s*,\s*"([^"]+)"\s*\}', code)
        expected = {int(op, 16): (int(width), name) for op, width, name in entries}
        self.assertEqual(expected, {op: (n, self.decoder.names[op]) for op, n in self.decoder.widths.items()})

    def test_fixed_widths(self):
        for op, width in self.decoder.widths.items():
            if op in (2, 3):
                continue
            with self.subTest(op=op):
                view = words(op | 0x80000000, *([0xFFFFFFFF] * width), 513)
                end = self.decoder.next_offset(view, 0, len(view.data))
                self.assertEqual(view.u32(end), 513)
                with self.assertRaises(FormatError):
                    self.decoder.next_offset(view, 0, end - 1)

    def test_counted_tables(self):
        for op in (2, 3):
            view = words(op, 3, 0x45, 217, 0x800000E2, 513, 4, 179)
            self.assertEqual(self.decoder.next_offset(view, 0, 32), 28)
            self.assertEqual(self.decoder.next_offset(words(op, 0), 0, 8), 8)
            for truncated in (words(op), words(op, 1), words(op, 1, 0xE2)):
                with self.assertRaises(FormatError):
                    self.decoder.next_offset(truncated, 0, len(truncated.data))
        with self.assertRaises(FormatError):
            self.decoder.next_offset(words(91), 0, 4)

    def test_storybook(self):
        script = View(script_bytes("T1L1M007", 1))
        self.assertEqual(script.u32(94 * 4) & 65535, 217)
        self.assertEqual(self.decoder.next_offset(script, 94 * 4, len(script.data)), 100 * 4)
        wad = (ROOT / "extracted/archive/T1L1M007.WAD").read_bytes()
        chunk = next(c for c in inspect_dpsx.chunks(wad) if c.tag == "DPSX")
        payload = wad[chunk.payload_offset:chunk.payload_offset + chunk.payload_size]
        base = payload.index(script.data)
        result = inspect_dpsx.inspect_dpsx(payload, chunk, 100000, self.decoder.next_offset)
        root = result["actors"][6]["script_dpsx_offset"]
        nodes = {n["offset"]: n for n in result["cfg"]["nodes"] if root in n["reachable_from_roots"]}
        self.assertNotIn(base + 98 * 4, nodes)  # Inside spawn_actor's operands.
        self.assertEqual(nodes[base + 228 * 4]["opcode"], 513)
        upper = inspect_dpsx.context_insensitive_strategy_nodes(
            View(payload), [root], result["level_block_dpsx_offset"], self.decoder.next_offset)
        self.assertIn(base + 228 * 4, upper["node_offsets"])
        self.assertNotIn(base + 98 * 4, upper["node_offsets"])


if __name__ == "__main__":
    unittest.main()
