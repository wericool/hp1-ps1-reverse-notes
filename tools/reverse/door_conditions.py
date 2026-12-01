"""Parameter flow of the EU Door bank and its spawned controller."""
from hashlib import sha256
import re

from inspect_dpsx import compact_location_destination, location_wad_name


def verify_program(view, base, size, operands, digest, end):
    if base < 0 or base % 4 or base + size > end:
        raise ValueError(f"Door script at {base:#x} outside Strategy data")
    data = bytearray(view.data[base:base + size])
    for word in operands:
        data[4 * word:4 * word + 4] = bytes(4)
    if sha256(data).hexdigest() != digest:
        raise ValueError(f"Unsupported Door script at DPSX+0x{base:X}")


def spawned_doors(wad, result, view):
    """Offsets refer to the layout shared with M141 scripts 4 and 44."""
    roots = {r["root_dpsx_offset"] for r in result["cfg"]["root_summaries"] if r["name"] == "Door"}
    end = result["level_block_dpsx_offset"]
    doors = []
    for root in sorted(roots):
        parent = root - 8
        # Compare all words except the map's 3 resources and the child entry.
        verify_program(view, parent, 140, (6, 9, 12, 27),
                       "8a2970579602e3a94f0348ee09257d91f5620ab89cc2d20c9bcec0dacf101004", end)
        entry = view.u32(parent + 27 * 4)
        child = entry - 1380 * 4
        # Map-specific inline operands of D2, B1 and 1B3 are resource,
        # script or sound IDs. All control flow and progress operands match.
        verify_program(view, child, 5888, (76, 87, 99, 180, 240, 255, 554, 639, 1325, 1332, 1344, 1358),
                       "740aae45555fbd737055bcdae610a2153dd61cad48e76e48e393daf634e51ad1", end)
        for actor in result["actors"]:
            if actor["script_dpsx_offset"] != root:
                continue
            record = actor["record_dpsx_offset"]
            if view.u16(record + 60) & 0x400:
                continue  # skipped by the map actor constructor
            values = actor["initial_local_values"]
            if (len(values) != 8 or view.u32(record + 36) != 11
                    or any(v & 4095 for v in values)):
                raise ValueError(f"Unsupported Door parameters in {wad} actor {actor['index']}")
            # D9 copies parent locals 0..7 to child locals 3..10 in order.
            dest, own, entrance, _, _, mode, primary, lock = [v >> 12 for v in values]
            effective = mode - 5 if mode > 5 else mode
            guards = []
            if effective in (2, 3):
                guards.append({"bit": primary, "required": effective == 2,
                               "read": child + 4 * (292 if effective == 2 else 308)})
            if lock:
                guards.append({"bit": lock, "required": False, "read": child + 4 * 321})
            target = None
            if dest:
                chapter = int(re.match(r"T(\d+)", wad)[1])
                target = location_wad_name(compact_location_destination(values[0]), chapter)
            # Startup words 1128..1138 OR the locked flag into actor field 27
            # for effective modes 1 and 4, even without any progress-bit guard.
            # Later events can change that field; this is an initial condition.
            startup_lock = child + 4 * 1138 if effective in (1, 4) else None
            doors.append({"wad": wad, "actor": actor["index"], "own": own, "mode": mode,
                          "startup_lock_or": startup_lock,
                          "target": target, "entrance": entrance, "guards": guards,
                          "spawn": parent + 4 * 28, "child_entry": entry, "arrival_read": child + 4 * 1451,
                          "request_site": child + 4 * 511 if dest else None})
    return doors
