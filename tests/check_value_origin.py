"""Backward ASL traces on original European WADs."""
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/reverse"))
from asl import EuropeanASL
from lookup import records
from script_search import MapScripts


class ValueOriginTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        maps = {r["wad"]: r for r in records(ROOT / "research/campaign/maps.tsv")}
        decoder = EuropeanASL()
        cls.mirror = MapScripts(maps["T1L4M002.WAD"], decoder, origins=True).origins
        cls.training = MapScripts(maps["T1L3M005.WAD"], decoder, origins=True).origins

    def test_child_entry_and_argument_order(self):
        lines = list(self.mirror.explain("43:41"))
        self.assertIn("DPSX+0x89258", lines[lines.index("  child entry") + 1])
        self.assertIn("Q12 0", lines[lines.index("  child local[1]") + 1])
        self.assertIn("Q12 31", lines[lines.index("  child local[0]") + 2])

    def test_mirror_parameter_through_selected_parent(self):
        lines = list(self.mirror.explain("53:19", via="43:41"))
        self.assertEqual(lines, list(self.mirror.explain("0x8909C", via="0x86494")))
        self.assertEqual(sum("spawn argument " in l for l in lines), 1)
        self.assertIn("WAD actor 190 initial local[0] at DPSX+0xA6420: 0x0001F000 (Q12 31)", lines[-1])

    def test_model_via_store_and_parent_argument(self):
        self.assertIn(None, self.mirror.m.binds[self.mirror.address("50:1400")])
        trace = "\n".join(self.mirror.explain("50:1400", via="4:28"))
        self.assertIn("assignment local[8] at script_0004 word 7", trace)
        self.assertIn("DPSX+0x80C (model 0)", trace)

    def test_mirror_runtime_observer_ids_match_wad(self):
        m = self.mirror.m
        root, = (r for r, actors in m.actors.items() if 191 in actors)
        self.assertEqual(m.bank(root), 11)
        start, count = self.mirror.initial[191]
        self.assertGreater(count, 0)
        self.assertEqual(self.mirror.view.u32(start), 31 * 4096)
        child = m.starts[54] + 1148 * 4
        self.assertEqual(m.spawns[self.mirror.address("11:117")], {child})
        self.assertEqual(m.entry_names[child], "ActualCutScene")

    def test_branch_assignments_including_loop(self):
        lines = list(self.mirror.explain("3:234"))
        self.assertTrue(any("alternative sources for local[4]" in l for l in lines))
        sites = [l.split(" word ")[1].split()[0] for l in lines if "assignment local[4]" in l]
        self.assertEqual(sites, ["154", "240", "264"])
        self.assertEqual([l.rsplit("Q12 ", 1)[1] for l in lines if "literal " in l], ["0)", "0)", "2)"])

    def test_field_and_global_assignments(self):
        field = "\n".join(self.mirror.explain("3:962"))
        self.assertIn("assignment actor field[27] at script_0003 word 961", field)
        self.assertIn("Q12 3)", field)
        glob = "\n".join(self.mirror.explain("5:59"))
        self.assertIn("alternative sources for global[41]", glob)
        self.assertIn("runtime local[3] on callback entry", glob)

    def test_runtime_buffer_index_stays_open(self):
        trace = "\n".join(self.training.explain("0x4253C", operand=1))
        self.assertIn("read_word_buffer_reference", trace)
        self.assertIn("runtime script word at DPSX+0x41604", trace)
        self.assertIn("unresolved local[12] across return", trace)

    def test_invalid_queries(self):
        for args in [("43:42",), ("-1:0",), ("43:-1",), ("53:19", None, "43:31"), ("43:41", -1)]:
            with self.subTest(args=args), self.assertRaises(ValueError):
                list(self.mirror.explain(*args))
