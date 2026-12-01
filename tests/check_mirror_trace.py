import csv
import io
import json
from pathlib import Path
import struct
import sys
import unittest
from fixture_bank import script_bytes

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/reverse"))
from mirror_trace import BOOK, CORRIDOR, MirrorZones, compare, read_trace


FIELDS = ("update", "scene", "activations", "checkpoint", "locked", "health", "bit160",
          "mirror_cursor", "scene31_child", "return_control_updates")
# Constructed observations for ordering and negative tests.
COMPLETE = [
    (3, CORRIDOR, 0, 3, 0, 32768, 0, 14, -1, 0),
    (23, CORRIDOR, 0, 3, 1, 32768, 0, 54, 241, 0),
    (30, BOOK, 1, 8, 1, 32768, 0, -1, -1, 0),
    (34, BOOK, 1, 8, 1, 32768, 1, -1, -1, 0),
    (36, CORRIDOR, 2, 8, 0, 32768, 1, 0, -1, 0),
    (156, CORRIDOR, 2, 8, 0, 32768, 1, 0, -1, 120),
]


def stream(rows, width=len(FIELDS), tail=""):
    output = io.StringIO()
    writer = csv.writer(output)
    writer.writerow(FIELDS[:width])
    writer.writerows(row[:width] for row in rows)
    output.write(tail)
    output.seek(0)
    return output


class MirrorTraceTests(unittest.TestCase):
    def test_zone_filter_matches_european_script(self):
        data = script_bytes("T1L4M002", 43)
        self.assertEqual(len(data), 72 * 4)
        self.assertEqual(struct.unpack_from("<5I", data, 14 * 4),
                         (0x6E001C, 0x6E0007, 0xBA, 0x10014, 0xFFFB002B))

    def test_zone_comparisons_require_one_observed_execution(self):
        sample = "M142_TRACE_SAMPLE update=51 scene=T1L4M002.WAD activation=0\n"
        def word(cursor, op, depth, value):
            return f"VMW actor=190 word={cursor} op={op} sp={depth} top={value} pos=9830,4096,96256\n"
        player = word(14, "1C", 1, 32768)
        mirror = word(15, "7", 2, 20480)
        unequal = word(16, "BA", 1, 1)
        records = MirrorZones()
        records.read(io.StringIO(
            player + mirror + unequal + sample + player + sample + mirror + unequal
            + player + mirror + unequal
            + word(14, "1C", 1, 20480) + mirror + word(16, "BA", 1, 0)
            + sample.replace("activation=0", "activation=2") + player + mirror + unequal))
        self.assertEqual(records.pairs, {(32768, 20480): 1, (20480, 20480): 1})
        self.assertEqual(records.first_equal[:4], (51, 20480, 20480, 0))
        self.assertIsNone(records.first_disagreement)
        records.read(io.StringIO(sample + player + mirror + word(16, "BA", 1, 0)))
        self.assertEqual(records.first_disagreement[:4], (51, 32768, 20480, 0))

    def test_saved_route(self):
        result = read_trace(ROOT / "docs/verification/m142-key78")
        self.assertEqual((result.samples, result.last["update"]), (2630, 5259))
        self.assertEqual(result.prefix, [])
        self.assertIn("2253", result.approach)
        self.assertEqual(result.last["mirror_cursor"], 14)

    def test_native_shelf_run_and_executed_comparisons(self):
        run = read_trace(ROOT / "docs/verification/m142-key88")
        self.assertIn("7477", run.shelf_key)
        self.assertEqual((run.last["update"], run.last["key"]), (9081, 1))
        self.assertEqual(run.zones.last_return, (7643, 177, 8))
        self.assertEqual(run.zones.pairs.total(), 9091)
        self.assertEqual({mirror for _, mirror in run.zones.pairs}, {5 * 4096})
        self.assertIsNone(run.zones.first_equal)
        self.assertIsNone(run.zones.first_disagreement)
        self.assertEqual(run.prefix, [])

    def test_cloak_refresh_requires_local_timer_increase(self):
        names = (*FIELDS, "x", "y", "z", "cloak_timer")
        for x, timer, expected in [(51200, 2027520, 3), (51200, 100000, None), (40000, 2027520, None)]:
            out = io.StringIO()
            writer = csv.writer(out)
            writer.writerow(names)
            for u, t in [(1, 200000), (3, timer)]:
                writer.writerow((u, *COMPLETE[0][1:], x, 4129, 112640, t))
            out.seek(0)
            self.assertEqual(compare(out).cloak_pickups.get(16), expected)

    def test_shelf_pickup_requires_inventory_change_at_key(self):
        names = (*FIELDS, "x", "y", "z", "key")
        for at, was, now, confirmed in [((124796, 5650, 112966), 0, 1, True),
                                         ((116932, 5512, 14410), 0, 1, False),
                                         ((124796, 5650, 112966), 1, 1, False)]:
            samples = io.StringIO()
            writer = csv.writer(samples)
            writer.writerow(names)
            for base, key in zip(COMPLETE[:2], (was, now)):
                writer.writerow((*base, *at, key))
            samples.seek(0)
            with self.subTest(at=at, was=was, now=now):
                self.assertEqual(compare(samples).shelf_key is not None, confirmed)

    def test_two_native_door89_runs(self):
        cloak = read_trace(ROOT / "docs/verification/m142-cloak85-door89")
        self.assertEqual((cloak.shelf_cloak, cloak.door89_unlock, cloak.door89_crossing),
                         (7493, 7863, 7915))
        self.assertEqual(cloak.prefix, [])
        ground = read_trace(ROOT / "docs/verification/m142-ground89")
        self.assertIsNone(ground.shelf_cloak)
        self.assertEqual((ground.door89_unlock, ground.door89_crossing), (10593, 10645))
        self.assertEqual(ground.prefix, [])

    def test_door89_unlock_and_transfer_are_separate(self):
        names = (*FIELDS, "kind", "actor", "x", "z", "key", "gate_cursor")
        def route(actor=89, dest=(104448, 63488), keys=(1, 0), gap=2, cursor=561):
            out = io.StringIO()
            writer = csv.writer(out)
            writer.writerow(names)
            for u, pos, key, pc in [(100, (120832, 125747), keys[0], 1478),
                                    (102, (120832, 125747), keys[1], cursor),
                                    (102 + gap, dest, keys[1], 1478)]:
                writer.writerow((u, *COMPLETE[0][1:], "door", actor, *pos, key, pc))
            out.seek(0)
            return compare(out)
        both = route()
        self.assertEqual((both.door89_unlock, both.door89_crossing), (102, 104))
        self.assertIsNone(route(actor=79).door89_crossing)
        self.assertIsNone(route(dest=(67584, 8192)).door89_crossing)
        self.assertIsNone(route(gap=50).door89_crossing)
        self.assertIsNone(route(cursor=1478).door89_unlock)
        reopened = route(keys=(0, 0))
        self.assertIsNone(reopened.door89_unlock)
        self.assertEqual(reopened.door89_crossing, 104)

    def test_route_door_destinations_match_placed_pal_waypoints(self):
        from asl import read_wad_dpsx
        from lookup import records
        from inspect_dpsx import View, locate_actor_table, locate_level_header
        wad = next(r for r in records(ROOT / "research/campaign/maps.tsv") if r["wad"] == CORRIDOR)
        _, payload = read_wad_dpsx(wad)
        view = View(payload)
        flags, _, header = locate_level_header(view)
        count, actors = locate_actor_table(view, flags, header)
        waypoint_count = view.u32(header + 32)
        waypoints = actors - waypoint_count * 36
        base = ROOT / "tests/routes/m142"
        portals = json.loads((base / "portals.json").read_bytes())
        by_child = {}
        for record, portal in portals.items():
            self.assertLess(int(record), count)
            offset = view.u32(actors + int(record) * 64 + 52)
            self.assertLess(offset, waypoint_count * 36)
            self.assertEqual(offset, portal["wp"] * 36)
            position = struct.unpack_from("<3i", payload, waypoints + offset + 16)
            self.assertEqual(list(position), portal["dest"])
            self.assertNotIn(portal["child"], by_child)
            by_child[portal["child"]] = position
        with (base / "mirror-token-stool.csv").open(newline="") as stream:
            for r in csv.DictReader(stream):
                if r["kind"] == "door":
                    x, _, z = by_child[int(r["record"])]
                    self.assertEqual((int(r["dest_x"]), int(r["dest_z"])), (x, z))

    def test_key82_capture_and_independent_door83_observations(self):
        run = read_trace(ROOT / "docs/verification/m142-key82")
        self.assertEqual(run.key_pickups.get(82), 3199)
        self.assertIsNone(run.door_unlocks.get(83))
        self.assertIsNone(run.door_crossings.get(83))
        names = (*FIELDS, "kind", "actor", "x", "z", "key", "gate_cursor")
        for destination, expected in [((79872, 43008), 104), ((71680, 38912), None)]:
            out = io.StringIO()
            writer = csv.writer(out)
            writer.writerow(names)
            for u, pos, key, pc in [(100, (47104, 6963), 1, 1478), (102, (47104, 6963), 0, 561),
                                    (104, destination, 0, 1478)]:
                writer.writerow((u, *COMPLETE[0][1:], "door", 83, *pos, key, pc))
            out.seek(0)
            result = compare(out)
            self.assertEqual(result.door_unlocks.get(83), 102)
            self.assertEqual(result.door_crossings.get(83), expected)
            self.assertIsNone(result.door89_crossing)

    def test_restore_key82_cross_door83_and_find_key80(self):
        run = read_trace(ROOT / "docs/verification/m142-door83")
        self.assertNotIn(82, run.key_pickups)  # Present in the input save.
        self.assertEqual(run.cloak_pickups.get(55), 3105)
        self.assertNotIn(16, run.cloak_pickups)
        self.assertEqual(run.door_unlocks[83], 3363)
        self.assertEqual(run.door_crossings[83], 3415)
        self.assertEqual(run.key_pickups[80], 3987)
        self.assertNotIn(81, run.door_crossings)
        self.assertEqual(run.prefix, [])

    def test_scene_dispatch_and_first_book_write_need_ordered_native_evidence(self):
        def marker(update, scene, activation):
            return f"M142_TRACE_SAMPLE update={update} scene={scene} activation={activation}\n"
        target = "VMW actor=191 word=115 op=B1 sp=3 top=566968 pos=11501,4096,96260\n"
        spawn = "VMW actor=191 word=117 op=D9 sp=1 top=265 pos=11501,4096,96260\n"
        activate = f"PC_SCENE_ACTIVATED filename={BOOK} owner=1\n"
        write = "PROGRESS_BIT id=160 value=1\n"
        rows = [COMPLETE[0], (29, CORRIDOR, 0, 8, 1, 32768, 0, 52, -1, 0),
                (30, BOOK, 1, 8, 1, 32768, 1, -1, -1, 0), *COMPLETE[4:]]
        for vm, expected in [(target + spawn + activate + write, 5),
                             (spawn + activate + write, 0),
                             (target + marker(28, CORRIDOR, 0) + spawn + activate + write, 0),
                             (target + spawn + write + activate, 2),
                             (target + spawn + activate.replace(BOOK, CORRIDOR) + write, 2),
                             (target + spawn + activate, 2)]:
            zones = MirrorZones()
            zones.read(io.StringIO(marker(29, CORRIDOR, 0) + vm + marker(30, BOOK, 1)))
            self.assertEqual(len(compare(stream(rows), zones=zones).prefix), expected)
        zones = MirrorZones()
        zones.read(io.StringIO(marker(29, CORRIDOR, 0) + target + spawn + activate + write + marker(30, BOOK, 1)))
        already_set = [rows[0], (*rows[1][:6], 1, *rows[1][7:]), *rows[2:]]
        self.assertNotIn(2, compare(stream(already_set), zones=zones).observed)

    def test_mirror_book_return_observed_from_key80(self):
        run = read_trace(ROOT / "docs/verification/m142-mirror-return")
        self.assertEqual(run.cloak_pickups[16], 3839)
        self.assertEqual((run.door_unlocks[81], run.door_crossings[81]), (3993, 4045))
        self.assertEqual(run.zones.first_equal[0], 4583)
        self.assertEqual(run.last["return_control_updates"], 120)
        self.assertEqual((run.last["scene"], run.last["checkpoint"], run.last["bit160"]), (CORRIDOR, 8, 1))
        self.assertEqual(run.prefix, [])  # This capture has no direct scene 31 witness.

    def test_recorded_mirror_dispatch_reaches_all_five_stages(self):
        run = read_trace(ROOT / "docs/verification/m142-mirror-dispatch")
        self.assertEqual(len(run.prefix), 5)
        self.assertEqual(run.zones.dispatch.scene_spawn[0], 4583)
        self.assertEqual(run.zones.dispatch.book_write[0], 5054)
        self.assertEqual(run.last["return_control_updates"], 120)

    def test_walk_approach_uses_current_attempt_and_reachable_height(self):
        names = (*FIELDS, "step", "kind", "attempt", "x", "y", "z")
        route = [("walk", 400, 1033, 0)]
        out = io.StringIO()
        writer = csv.writer(out)
        writer.writerow(names)
        for u, attempt, x, y in [(1, 0, 400, 1033), (3, 0, 399, 1033),
                                  (5, 1, 400, 1033), (7, 1, 400, 4129), (9, 1, 800, 1033)]:
            writer.writerow((u, *COMPLETE[0][1:], 0, "walk", attempt, x, y, 0))
        out.seek(0)
        result = compare(out, route)
        self.assertEqual(result.walk.closest[0], 400)
        self.assertEqual(result.walk.closest[1]["update"], 9)

    def test_each_prefix_and_evidence_locations(self):
        for count in range(6):
            with self.subTest(count=count):
                result = compare(stream(COMPLETE[:count + 1]))
                self.assertEqual(len(result.prefix), count)
                if count:
                    self.assertIn(f"строка {count + 2}", result.prefix[-1])

    def test_later_map_and_preexisting_bit_cannot_fill_missing_events(self):
        rows = [list(row) for row in COMPLETE]
        rows[1][8] = -1
        rows[2][6] = 1
        result = compare(stream(rows))
        self.assertEqual(result.prefix, [])
        self.assertEqual(set(result.observed), {1, 3, 4})

    def test_wrong_entrance_and_request_do_not_establish_arrival(self):
        rows = [list(row) for row in COMPLETE]
        rows[1][3] = 8  # scalar already updated on the source map
        rows[2][3] = 4  # the first sample in the destination
        result = compare(stream(rows))
        self.assertEqual(len(result.prefix), 1)
        self.assertNotIn(1, result.observed)

    def test_control_requires_full_interval_and_unlocked_living_player(self):
        for locked, health, span in [(1, 32768, 120), (0, 0, 120), (0, 32768, 119)]:
            row = list(COMPLETE[-1])
            row[4], row[5], row[9] = locked, health, span
            with self.subTest(row=row):
                self.assertEqual(len(compare(stream([*COMPLETE[:-1], row])).prefix), 4)

    def test_legacy_control_interval_cannot_bridge_gaps_or_lock(self):
        base = COMPLETE[4]
        rows = [*COMPLETE[:4], *((u, *base[1:]) for u in range(36, 157))]
        self.assertIn(4, compare(stream(rows, 8)).observed)
        del rows[-10]
        self.assertNotIn(4, compare(stream(rows, 8)).observed)
        rows.insert(-9, (147, *base[1:4], 1, *base[5:]))
        self.assertNotIn(4, compare(stream(rows, 8)).observed)

    def test_interrupted_tail_and_invalid_logs(self):
        partial = compare(stream(COMPLETE[:2], tail="30,T1L1M007.WAD,1,8,"))
        self.assertTrue(partial.partial_tail)
        self.assertEqual(len(partial.prefix), 1)
        for bad in [stream([], tail="abc\n"), stream([]), stream([COMPLETE[1], COMPLETE[0]]),
                    io.StringIO("different,columns\n")]:
            with self.assertRaises(ValueError):
                compare(bad)
