import io
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/reverse"))
from troll_trace import check, compare


class TrollTraceTests(unittest.TestCase):
    def setUp(self):
        self.corridor = ("scene,checkpoint,bit160,activations,actor,request,update,kind\n"
                         "T1L4M002.WAD,8,1,0,0,-1,1,walk\n"
                         "T1L4M002.WAD,5,1,0,139,144,370,chase_entry\n")
        self.chase = "update,scene_update,entrance,scalar40,bit160,chase_cursor,camera_cursor,hub_cursor\n" + "".join(
            f"{u},{u-370},5,{int(u >= 373)},1,{'773,985,1222' if u >= 373 else '767,979,1216'}\n" for u in range(371, 494))
        self.log = ("PC_SCENE_ACTIVATED filename=T1L4M004.WAD owner=1\n"
                    "SOURCE_CPU_BOOTSTRAP_RENDER actor_loop_fabricated=0 scene=T1L4M004.WAD ordinal=371\n"
                    "M142_TRACE_SAMPLE update=372 scene=T1L4M004.WAD activation=1\n"
                    "VMW actor=21 word=314 op=45 sp=2 top=163840 pos=0,0,0\n"
                    "VMW actor=21 word=316 op=44 sp=3 top=4096 pos=0,0,0\n"
                    "PROGRESS_SCALAR id=40 value=1 cursor=317 locals=10\n"
                    "VMW actor=21 word=317 op=175 sp=1 top=0 pos=0,0,0\n")

    def read(self, chase=None, log=None):
        return compare(io.StringIO(self.corridor), io.StringIO(chase or self.chase),
                       io.StringIO(self.log if log is None else log))

    def test_pal_writer_matches_native_witness(self):
        import struct
        from asl import read_wad_dpsx
        from lookup import records
        from inspect_dpsx import View, locate_actor_table, locate_level_header
        root = Path(__file__).resolve().parents[1]
        wad = next(r for r in records(root / "research/campaign/maps.tsv") if r["wad"] == "T1L4M004.WAD")
        _, data = read_wad_dpsx(wad)
        view = View(data)
        flags, _, header = locate_level_header(view)
        _, actors = locate_actor_table(view, flags, header)
        self.assertEqual(view.u32(actors + 21 * 64 + 24), 0x3E6E4)
        self.assertEqual(struct.unpack_from("<4I", data, 0x3E97C), (0x45, 40 * 4096, 0x10000044, 0x175))
        self.assertEqual(0x3E494 + 317 * 4, 0x3E988)

    def test_captured_corridor_to_chase(self):
        archive = Path(__file__).resolve().parents[1] / "docs/verification/m144-troll-start"
        self.assertEqual(check(archive), (370, 371, 1009, 1129))

    def test_ordered_native_write(self):
        self.assertEqual(self.read(), (370, 371, 373, 493))

    def test_first_input_can_follow_first_render(self):
        later = self.chase.replace("371,1,5,0,1,767,979,1216\n", "")
        self.assertEqual(self.read(chase=later), (370, 371, 373, 493))
        with self.assertRaises(ValueError):
            self.read(chase=later, log=self.log.replace("ordinal=371", "ordinal=370"))

    def test_missing_or_unrelated_writer(self):
        for log in ("", self.log.replace("actor=21", "actor=22"),
                    self.log.replace("value=1", "value=2"), self.log.replace("update=372", "update=371")):
            with self.subTest(log=log), self.assertRaises(ValueError):
                self.read(log=log)

    def test_consumers_must_leave_their_own_wait_loops(self):
        with self.assertRaises(ValueError):
            self.read(chase=self.chase.replace(",985,1222", ",979,1222"))

    def test_existing_progress_and_gaps_are_rejected(self):
        for chase in (self.chase.replace("371,1,5,0", "371,1,5,1"),
                      self.chase.replace("390,20,5,1,1,773,985,1222\n391,21,5,1,1,773,985,1222\n", "")):
            with self.subTest(chase=chase), self.assertRaises(ValueError):
                self.read(chase=chase)
