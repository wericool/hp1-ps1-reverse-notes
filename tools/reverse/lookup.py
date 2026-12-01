"""Search recovered code, original script instructions, campaign events and actor models."""
import argparse
from collections import Counter
import csv
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CATALOG = ROOT / "research" / "catalog"


def records(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        yield from csv.DictReader(stream, delimiter="\t")


def wad_name(value):
    name = value.upper().removesuffix(".WAD")
    short = re.fullmatch(r"M(\d)(\d)(\d)", name)
    if short:
        chapter, level, room = short.groups()
        name = f"T{chapter}L{level}M{int(room):03}"
    return name + ".WAD"


def show_stops(value):
    campaign = ROOT / "research/campaign"
    scan = json.loads((campaign / "transitions.json").read_text(encoding="utf-8"))["scan"]
    sites = scan["stop_sites"]
    if value.lower() == "all":
        reasons = Counter(site["reason"] for site in sites)
        for reason, count in reasons.most_common():
            print(f"{count} distinct stop site(s): {reason}")
    else:
        wad = wad_name(value)
        if wad not in {row["wad"] for row in records(campaign / "maps.tsv")}:
            print(f"Unknown WAD: {value}")
            return 1
        sites = [s for s in sites if s["wad"] == wad]
    for site in sites:
        op = f"low16={site['low16']} {site['name'] or '(unrecognized)'}" if "low16" in site else "outside code"
        print(f"{site['wad']} DPSX{site['offset']:+#x} | {', '.join(site['roots'])} | "
              f"{op} | {site['reason']} | contexts={site['contexts']}")
        for edge in site["incoming_cfg_edges"]:
            print(f"  incoming {edge['kind']} from DPSX{edge['from']:+#x}")
    if not sites:
        print("No recorded stops in this actor-root traversal.")
    return 0


def print_door(door):
    guards = ", ".join(f"bit {g['bit']} {'set' if g['required'] else 'clear'} @0x{g['read']:X}"
                       for g in door["guards"]) or "no progress bit in this lock test"
    if door.get("startup_lock_or") is not None:
        guards += f" | starts locked (actor field 27 at DPSX+0x{door['startup_lock_or']:X})"
    target = f"{door['target']}/{door['entrance']} @0x{door['request_site']:X}" if door["target"] else "no map request"
    print(f"{door['wad']} actor {door['actor']} door {door['own']} -> {target} | {guards}"
          f" | spawn 0x{door['spawn']:X}, child 0x{door['child_entry']:X}, initial mode {door['mode']}")


def show_transitions(value, doors_only=False, entrance=None):
    campaign = ROOT / "research/campaign"
    wad = wad_name(value)
    if wad not in {row["wad"] for row in records(campaign / "maps.tsv")}:
        print(f"Unknown WAD: {value}")
        return 1
    data = json.loads((campaign / "transitions.json").read_text(encoding="utf-8"))
    doors = [d for d in data["spawned_doors"] if d["wad"] == wad]
    if doors_only:
        if entrance is not None:
            doors = [d for d in doors if d["own"] == entrance]
        for door in doors:
            print_door(door)
            if entrance is not None:
                print(f"  arrival: scalar 0 == {entrance}, read at DPSX+0x{door['arrival_read']:X}")
        print(f"{len(doors)} recognized Door parent(s).")
        return 0
    scan = data["scan"]
    partial = next((w for w in scan["partial_wads"] if w["name"] == wad), None)
    print(f"{wad} | bounded stops: {partial['stop_count'] if partial else 0}"
          f" | state limit reached: {bool(partial and partial['truncated'])}")
    incoming = [p["source"] for p in data["candidate_edges"] if p["target"] == wad]
    outgoing = [p["target"] for p in data["candidate_edges"] if p["source"] == wad]
    print("Incoming static candidates:", ", ".join(incoming) or "none identified")
    print("Outgoing static candidates:", ", ".join(outgoing) or "none identified")
    for door in doors:
        if door["target"]:
            print_door(door)
    for site in data["sites"]:
        if site["wad"] != wad:
            continue
        print(f"  DPSX+0x{site['dpsx_offset']:X} op={site['opcode']} "
              f"{', '.join(site['roots'])} -> {', '.join(site['targets']) or 'no fixed target'}")
    for key in ("dynamic_property_triplets", "dynamic_state_byte_triplets", "dynamic_compact_triplet_sources"):
        for item in scan[key]:
            if item["wad"] == wad:
                print(key, {k: v for k, v in item.items() if k != "wad"})
    if wad in scan["zero_special_sources"]:
        print("Includes a special zero destination.")
    for note in data["route_notes"]:
        if wad not in (note["from"], note["to"]):
            continue
        print(f"{note['from']} -> {note['to']} entrance {note['entrance']} | "
              f"{note['actor']} #{note['record']}, script {note['script']} | "
              f"pair found by scan: {note['pair_found_by_scan']}")
        for key in ("condition", "progress", "proof", "transition", "blocked_if_set", "status", "played_evidence"):
            if key in note:
                print(f"  {key}: {note[key]}")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("kind", choices=("address", "opcode", "map", "module", "transition", "doors", "stops",
                                         "flag", "scalar", "uses", "script", "spawn", "model", "event", "origin"))
    parser.add_argument("value", help="Address, opcode, progress index, WAD or filename")
    parser.add_argument("--wad", help="limit script, model or progress searches to a WAD, e.g. M117")
    parser.add_argument("--entrance", type=int, help="find Door arrival handlers for this entrance number")
    parser.add_argument("--unresolved", action="store_true", help="also print accesses with unknown indices")
    parser.add_argument("--writes", action="store_true", help="only show writes to progress variables or flags")
    parser.add_argument("--operand", type=int, help="trace a stack input by depth (0 = top)")
    parser.add_argument("--via", help="trace a child instance from this parent spawn site (bank:word or DPSX offset)")
    args = parser.parse_args()
    if args.kind != "origin" and (args.operand is not None or args.via is not None):
        parser.error("--operand and --via apply to origin searches")
    if args.kind == "origin" and not args.wad:
        parser.error("origin requires --wad because script addresses are map-specific")
    if args.entrance is not None and args.kind != "doors":
        parser.error("--entrance applies to doors searches")
    if args.kind in ("flag", "scalar", "uses", "script", "spawn", "model", "event", "origin"):
        sys.path.insert(0, str(Path(__file__).resolve().parent))
        rows = list(records(ROOT / "research/campaign/maps.tsv"))
        if args.wad:
            rows = [r for r in rows if r["wad"] == wad_name(args.wad)]
            if not rows:
                parser.error(f"Unknown WAD: {args.wad}")
        if args.kind not in ("flag", "scalar"):
            if args.unresolved or args.writes:
                parser.error("--unresolved and --writes apply to progress searches")
            import script_search
            try:
                if args.kind == "origin":
                    scripts = script_search.MapScripts(rows[0], script_search.EuropeanASL(), origins=True)
                    for line in scripts.origins.explain(args.value, args.operand, args.via):
                        print(line)
                    return 0
                return script_search.search(args.kind, args.value, rows)
            except ValueError as exc:
                parser.exit(1, f"{exc}\n")
        import story_conditions
        limit = 0x160 * 8 if args.kind == "flag" else 0x21C
        try:
            number = int(args.value, 0)
        except ValueError:
            parser.error("Provide a decimal or hexadecimal progress index")
        if not 0 <= number < limit:
            parser.error(f"{args.kind} index must be between 0 and {limit - 1}")
        return story_conditions.show(args.kind, number, rows, args.unresolved, args.writes)
    if args.wad or args.unresolved or args.writes:
        parser.error("Use --wad for script, model or progress searches; --unresolved and --writes select progress accesses")
    if args.kind in ("transition", "doors"):
        return show_transitions(args.value, args.kind == "doors", args.entrance)
    if args.kind == "stops":
        return show_stops(args.value)
    if args.kind == "address":
        number = int(args.value, 16)
        sources = [(CATALOG / "functions.tsv", "address"), (CATALOG / "address-notes.tsv", "address")]
    elif args.kind == "opcode":
        number = int(args.value, 0)
        sources = [(CATALOG / "opcodes.tsv", "op_hex")]
    elif args.kind == "map":
        sources = [(ROOT / "research/campaign/maps.tsv", "wad")]
    else:
        sources = [(CATALOG / "modules.tsv", "name")]
    found = False
    for table, field in sources:
        for record in records(table):
            if args.kind in ("address", "opcode"):
                match = int(record[field], 16) == number
            else:
                match = args.value.casefold() in record[field].casefold()
            if match:
                found = True
                print(" | ".join(str(item) for item in record.values() if item))
    return 0 if found else 1


if __name__ == "__main__":
    raise SystemExit(main())
