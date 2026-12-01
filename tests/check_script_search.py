"""Verify resource IDs, command boundaries and spawned entries on original EU maps."""
import struct
import sys
import unittest
from fixture_bank import script_bytes
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/reverse"))
from asl import EuropeanASL
from lookup import records
from script_search import MapScripts
from event_search import EventIndex


class ScriptSearch(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        maps = {r["wad"]: r for r in records(ROOT / "research/campaign/maps.tsv")}
        cls.corridor = MapScripts(maps["T1L4M002.WAD"], EuropeanASL(), events=True)
        cls.book = MapScripts(maps["T1L1M007.WAD"], EuropeanASL())

    def test_mirror_children_from_exported_script(self):
        m = self.corridor
        data = script_bytes("T1L4M002", 43)
        start, end = m.banks[43]
        self.assertEqual(end - start, len(data))
        for word, bank, name in [(31, 52, "SpawnableMusicStreamer"), (41, 53, "CutSceneTalking")]:
            target, opcode = struct.unpack_from("<II", data, (word - 1) * 4)
            self.assertEqual(opcode, 217)
            self.assertEqual(m.spawns[start + word * 4], {target})
            self.assertEqual((m.bank(target), m.entry_names[target]), (bank, name))
            self.assertIn("spawn", m.entries[target])
            self.assertNotIn(start + (word + 1) * 4, m.ops)

    def test_mirror_models(self):
        m = self.corridor
        for name, pos, model in [("MirrorCutscene", 0x86418, 19), ("HarryInMirror", 0x869F0, 20)]:
            self.assertEqual(m.binds[pos], {model})
            self.assertEqual(m.owners(pos), name)
            lines = list(m.model_sites(name.casefold()))
            self.assertTrue(any(f"bind model {model}" in line for line in lines))
            self.assertTrue(any(f"T1L4M002_{model}.OBJ" in line for line in lines))
        self.assertEqual(m.models[20], 0x1A468)
        self.assertTrue(any(None in values for values in m.binds.values()))

    def test_mirror_event_and_registration(self):
        m = self.corridor
        code = 0x0044D000
        registrations = [e for e in m.events.events if e.role == "receive" and e.code == code]
        self.assertEqual(len(registrations), 7)
        sender = next(e for e in m.events.events if e.site == m.starts[53] + 152 * 4)
        self.assertEqual((sender.role, sender.code, sender.detail), ("notify", code, "actor=actor-field[129]"))
        raw = script_bytes("T1L4M002", 11)
        displacement, slot = struct.unpack_from("<iI", raw, 260 * 4)
        typ, event, delta = struct.unpack_from("<IIi", raw, (261 + displacement) * 4)
        self.assertEqual((typ, event, slot, 261 + delta), (8, code, 0, 98))
        registration = m.starts[11] + 259 * 4
        self.assertIn(registration, {e.site for e in registrations})
        self.assertEqual(m.triggers[registration], m.starts[11] + 98 * 4)
        lines = list(m.events.lines(m, "mirrorcutscene"))
        self.assertTrue(any("same-code candidate" in line and m.site(registration) in line for line in lines))
        self.assertTrue(any("word 98" in line and "can spawn ActualCutScene" in line for line in lines))

    def test_mirror_exit_guards_and_writers(self):
        m = self.corridor
        p = m.starts[43]
        eq = (p+55*4, "global[38]", "==", "scene[137]", p+56*4, p+64*4)
        lt = (p+59*4, "global[38]", "<", "global[39]", p+60*4, p+63*4)
        self.assertIn(eq, m.events.guards)
        self.assertIn(lt, m.events.guards)
        self.assertEqual(m.events.outcomes[lt[0], lt[-1]], {"map request at 0x86504"})
        self.assertIn((m.starts[54]+1326*4, "global[38]", "scene[137]"), m.events.writes)

    def test_event_ambiguous_code_and_presence_probe(self):
        def node(pos, op, imm=0):
            return {"offset": pos, "opcode": op, "immediate": imm, "reachable_from_roots": [0]}
        nodes = {0: node(0, 0x154), 4: node(4, 68, -1), 8: node(8, 0x1F9)}
        edges = [{"from": 0, "to": 4, "kind": "next"}, {"from": 4, "to": 8, "kind": "next"}]
        index = EventIndex()
        index.collect({"edges": edges}, nodes, [0])
        probe, = index.events
        self.assertEqual((probe.role, probe.code, probe.detail), ("probe", 0xFFFFFFFF, "actor=self"))
        edges.append({"from": 0, "to": 8, "kind": "branch"})
        nodes[8] = node(8, 0x1E6)
        index = EventIndex()
        index.collect({"edges": edges}, nodes, [0])
        broadcast, = index.events
        self.assertEqual((broadcast.role, broadcast.code), ("broadcast", None))

    def test_book_callback_and_placed_entries(self):
        m = self.book
        start, end = m.banks[1]
        self.assertIn("trigger", m.entries[start + 26 * 4])
        self.assertIn(start + 26 * 4, m.triggers.values())
        self.assertEqual(m.entry_names[start + 52 * 4], "StoryBookPage")
        self.assertIn(6, m.actors[start + 61 * 4])
        self.assertEqual(m.ops[start + 228 * 4], 513)
        self.assertNotIn(start + 98 * 4, m.ops)
        self.assertIsNone(m.bank(start + 1))
        self.assertIsNone(m.bank(end))


if __name__ == "__main__":
    unittest.main()
