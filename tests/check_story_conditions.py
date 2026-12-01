"""Verify progress dataflow on EU scripts and ambiguous control flow."""
import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/reverse"))
from lookup import records
from story_conditions import EuropeanASL, accesses, scan_wad
from door_conditions import spawned_doors
from inspect_dpsx import View, chunks


class StoryConditions(unittest.TestCase):
    def scan(self, wad):
        row = next(r for r in records(ROOT / "research/campaign/maps.tsv") if r["wad"] == wad)
        return scan_wad(row, EuropeanASL())

    def test_book_entry_and_return(self):
        result = self.scan("T1L1M007.WAD")
        flags = [(pos, actor, action) for num, pos, _, _, actor, action, _ in accesses(result, "flag")
                 if num == 160]
        self.assertEqual(flags, [(0x115C, 6, "set")])
        scalars = [(pos, action, origin) for num, pos, _, _, actor, action, origin in accesses(result, "scalar")
                   if num == 0 and actor == 6]
        self.assertTrue(any(pos == 0x111C and "!= 8" in origin and "false -> 0x1130" in origin
                            for pos, _, origin in scalars))
        self.assertTrue(any(pos == 0x13A0 and action == "write 8" for pos, action, _ in scalars))

    def test_m142_key_pickup_in_registered_handler(self):
        from script_search import MapScripts
        from story_conditions import additional_scalar_writes
        row = next(r for r in records(ROOT / "research/campaign/maps.tsv") if r["wad"] == "T1L4M002.WAD")
        scripts = MapScripts(row, EuropeanASL(), origins=True)
        placed = {item[1] for item in accesses(self.scan(row["wad"]), "scalar")}
        hits = [item for item in additional_scalar_writes(scripts, placed) if item[0] == 30]
        key = next(item for item in hits if item[1] == 0x79244)
        self.assertEqual(key[3], "write 1")
        self.assertIn("registered at script_0024 word 87", key[2])
        self.assertIn("literal@0x79238", key[4])
        self.assertNotIn(0x79508, [item[1] for item in hits])  # Already covered by LockedDoor.

    def test_corridor_door_starts_locked_without_a_story_bit(self):
        result = self.scan("T1L4M002.WAD")
        doors = {door["actor"]: door for door in result["spawned_doors"]}
        locked = doors[56]
        self.assertEqual((locked["mode"], locked["guards"]), (4, []))
        self.assertEqual(locked["startup_lock_or"], locked["child_entry"] + (1138 - 1380) * 4)
        self.assertIsNone(doors[11]["startup_lock_or"])

    def test_corridor_wait(self):
        result = self.scan("T1L4M002.WAD")
        reads = {(name, actor, pos): origin for num, pos, _, name, actor, action, origin
                 in accesses(result, "flag") if num == 160 and action == "read"}
        self.assertIn(("Ron", 22, 0x7104C), reads)
        self.assertIn("clear -> 0x72ACC", reads["Doorway", 27, 0x72AD0])
        arrivals = [d for d in result["spawned_doors"] if d["own"] == 8]
        self.assertEqual([(d["actor"], d["target"], d["arrival_read"]) for d in arrivals],
                         [(189, None, 0x88944)])

    def test_troll_chase_progress(self):
        hits = {(pos, actor): (action, origin) for num, pos, _, _, actor, action, origin
                in accesses(self.scan("T1L4M004.WAD"), "scalar") if num == 40}
        self.assertIn("> 0 from", hits[0x3E740, 21][1])
        self.assertEqual(hits[0x3E988, 21][0], "write 1")
        self.assertIn("== 1 from", hits[0x35944, 2][1])
        self.assertIn("false -> 0x3593C", hits[0x35944, 2][1])
        self.assertEqual(hits[0x361F4, 64][0], "write 2")

    def test_computed_write_and_control_flow_join(self):
        result = self.scan("T1L7M001.WAD")
        site = 0x4A878
        def find():
            return next(row for row in accesses(result, "scalar") if row[1] == site and row[4] == 16)
        row = find()
        self.assertEqual((row[0], row[5]), (30, "write property[153]-1"))
        # Fractional and negative operands must survive until the final byte conversion.
        amount = next(n for n in result["cfg"]["nodes"] if n["offset"] == site - 8)
        amount["immediate"] = -2048
        self.assertEqual(find()[5], "write property[153]-(-0.5)")
        result["cfg"]["edges"].append({"from": site, "kind": "branch", "to": site - 4})
        row = find()
        self.assertEqual((row[0], row[5]), (None, "write unknown"))

    def test_card_book_copy(self):
        hits = [row for row in accesses(self.scan("T1L1M009.WAD"), "scalar")
                if row[1] == 0x3EBA8 and row[4] == 8]
        self.assertEqual([(r[0], r[5]) for r in hits], [(0, "write state[34]")])

    def test_indexed_quidditch_writes(self):
        result = self.scan("T1L3M005.WAD")
        hits = {row[1]: row for row in accesses(result, "scalar") if row[4] == 3}
        for pos, minimum in [(0x4253C, 3), (0x42598, 2), (0x425E8, 1)]:
            row = hits[pos]
            self.assertIsNone(row[0])
            self.assertEqual(row[5], f"write max(state[word(relative-slot[0x41604], local[12])], {minimum})")
            self.assertIn("word(relative-slot[0x41604], local[12])", row[6])

    def test_spawned_lock_against_played_door(self):
        wad = "T1L4M001.WAD"
        result = self.scan(wad)
        played = json.loads((ROOT / "research/evidence/source-postcloak-book151-door3-result.json").read_text())
        door = next(d for d in result["spawned_doors"] if d["actor"] == 6)
        self.assertTrue(played["post_cloak_door3"])
        self.assertEqual(door["own"], played["door"]["origin_own"])
        self.assertEqual(door["entrance"], played["door"]["destination_entrance"])
        self.assertEqual(door["target"], "T1L4M002.WAD")
        self.assertEqual([(g["bit"], g["required"]) for g in door["guards"]], [(9, True), (160, False)])
        self.assertEqual(door["request_site"], 0x81B40)
        # Another instance of the same child program uses the opposite sense for bit 160.
        other = next(d for d in result["spawned_doors"] if d["actor"] == 5)
        self.assertEqual((other["guards"][0]["bit"], other["guards"][0]["required"]), (160, True))
        # A modified branch cannot inherit the EU lock or transition annotations.
        data = (ROOT / "extracted/archive" / wad).read_bytes()
        chunk = next(c for c in chunks(data) if c.tag == "DPSX")
        payload = bytearray(data[chunk.payload_offset:chunk.payload_offset + chunk.payload_size])
        payload[door["guards"][0]["read"] + 4] ^= 1
        with self.assertRaisesRegex(ValueError, "Unsupported Door script"):
            spawned_doors(wad, result, View(payload))

    def test_uncertain_operands(self):
        result = self.scan("T1L1M007.WAD")
        cfg = result["cfg"]
        # A second incoming path makes the stack index ambiguous.
        cfg["edges"].append({"from": 0x111C, "kind": "branch", "to": 0x1158})
        def book_index():
            return next(row[0] for row in accesses(result, "flag") if row[1] == 0x115C and row[4] == 6)
        self.assertIsNone(book_index())
        cfg["edges"].pop()
        # A reachable store prevents inference from that actor's initial field.
        cfg["nodes"].append(dict(offset=-4, opcode=65, immediate=5, reachable_from_roots=[0x110C]))
        self.assertIsNone(book_index())


if __name__ == "__main__":
    unittest.main()
