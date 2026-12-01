"""Rebuild or verify the European HP1 campaign transition index."""
import argparse
import csv
import json
import os
from pathlib import Path
import sys
import struct
import tempfile

ROOT = Path(__file__).resolve().parents[2]
CAMPAIGN = ROOT / "research/campaign"
REPORT = CAMPAIGN / "transitions.json"
REVISION = "37d0b04494ad6e75a6de641c37d6c3b0da180c21"
LIMIT = 100_000
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(ROOT / "tools/reverse/hp1recomp"))
sys.path.insert(0, str(ROOT / "tools/hp1_assets"))
import inspect_dpsx
from asl import CATALOG, EuropeanASL
from door_conditions import spawned_doors
from extract_hp1 import ARCHIVE_RECORD, sha256_file


def load(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def inspect_europe(temp):
    disc = ROOT / "extracted/disc"
    inventory = load(ROOT / "research/assets/asset_inventory.json")
    hashes = {}
    for name in ("POTTER.DAT", "POTTER.DIR"):
        expected = next(row["sha256"] for row in inventory["disc_files"] if row["path"] == name)
        hashes[name] = sha256_file(disc / name)
        if hashes[name] != expected:
            raise ValueError(f"{name} differs from the European asset inventory")

    # Read the index from the verified disc directory. The upstream CSV takes byte offsets.
    directory = (disc / "POTTER.DIR").read_bytes()
    count, = struct.unpack_from("<I", directory)
    entries = [(name.rstrip(b"\0").decode("ascii"), offset, size)
               for name, size, offset in ARCHIVE_RECORD.iter_unpack(directory[4:])]
    manifest = [(x["path"], x["offset"], x["size"]) for x in inventory["archive_files"]]
    if len(entries) != count or entries != manifest:
        raise ValueError("POTTER.DIR and the extracted archive index disagree")
    index = temp / "index.csv"
    with index.open("w", encoding="utf-8", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(("name", "offset", "size"))
        writer.writerows(entries)
    decoder = EuropeanASL()
    stops = []
    doors = []

    def collect_doors(wad, result, view):
        doors.extend(spawned_doors(wad, result, view))

    def collect_stops(wad, cfg, view, limit):
        roots = {r["root_dpsx_offset"]: r["name"] for r in cfg["root_summaries"]}
        grouped = {}
        for stop in cfg["stops"]:
            pos = stop["offset"]
            reason = stop["reason"]
            # One site can stop in many call contexts and be shared by actors.
            key = (reason, pos, stop.get("target"))
            if key not in grouped:
                row = {"wad": wad, "offset": pos, "reason": reason, "contexts": 0, "roots": set()}
                if 0 <= pos <= limit - 4 and pos % 4 == 0:
                    word = view.u32(pos, "stop word")
                    row.update(raw=word, low16=word & 65535, name=decoder.names.get(word & 65535))
                if "target" in stop:
                    row["target"] = stop["target"]
                grouped[key] = row
            row = grouped[key]
            row["contexts"] += 1
            root = stop["root_offset"]
            row["roots"].add(f"{roots[root] or '?'}@0x{root:X}")
        incoming = {row["offset"]: [] for row in grouped.values()}
        for edge in cfg["edges"]:
            if edge["to"] in incoming:
                incoming[edge["to"]].append({"from": edge["from"], "kind": edge["kind"]})
        for row in grouped.values():
            row["roots"] = sorted(row["roots"])
            row["incoming_cfg_edges"] = incoming[row["offset"]]
            stops.append(row)

    report = inspect_dpsx.inspect_archive_opcodes(disc / "POTTER.DAT", index, {370, 513}, LIMIT,
                                                 decoder.next_offset, collect_stops, collect_doors)
    if report["errors"] or report["inspected_wad_count"] != report["candidate_wad_count"]:
        raise ValueError(f"Incomplete WAD scan: {report['errors']}")
    report["decoder"] = {"catalog_sha256": sha256_file(CATALOG), "registered_opcodes": len(decoder.widths)}
    report["stop_sites"] = sorted(stops, key=lambda x: (x["wad"], x["offset"], x["reason"]))
    report["spawned_doors"] = doors
    return report, hashes


def site_targets(site):
    """Keep the upstream value classifications when associating a pair with a script site."""
    candidates = [site]
    candidates.extend(x for x in site.get("initial_local_candidates", [])
                      if x["value_origin"] != "initial-overwritten")
    for flow in site.get("local_flows", []):
        if flow["classification"] == "root-bounded-constant":
            candidates.extend(flow["store_definitions"])
    for flow in site.get("local_destination_flows", []):
        if site.get("compact_source_local") is not None and not flow["compact_source_stores"]:
            candidates.extend(flow["compact_source_candidates"])
    return sorted({x["target_name"] for x in candidates if x.get("target_present")})


def route_notes():
    source = load(CAMPAIGN / "source-cloak-next-edges.json")
    receipt = "research/evidence/source-postcloak-book151-door3-result.json"
    played = load(ROOT / receipt)
    mirror_receipt = "docs/verification/m142-mirror-return/run.json"
    events = load(ROOT / mirror_receipt)["events"]
    mirror_crossings = {}
    for before, after in (("last_corridor_sample", "book_arrival"), ("book_arrival", "corridor_return")):
        previous, arrival = events[before], events[after]
        if int(previous["update"]) >= int(arrival["update"]) or int(arrival["bit160"]) != 1:
            raise ValueError("Invalid mirror transition in the native run record")
        mirror_crossings[previous["scene"], arrival["scene"], int(arrival["checkpoint"])] = int(arrival["update"])
    notes = []
    for edge in [*source["edges"], source["after_return"]["adjacent_candidate"]]:
        note = {"from": edge["from"] + ".WAD", "to": edge["to"] + ".WAD",
                "entrance": edge["destination_entrance"], "actor": edge["source"]["name"],
                "record": edge["source"]["record"], "script": edge["source"]["script"]}
        for key in ("condition", "progress", "proof", "transition", "blocked_if_set", "status"):
            if key in edge:
                note[key] = edge[key]
        if (note["from"], note["to"], note["entrance"]) == ("T1L4M001.WAD", "T1L4M002.WAD", 3):
            door = played["door"]
            if not (played["post_cloak_door3"] and door["destination_map"] == 142
                    and door["destination_entrance"] == 3):
                raise ValueError("Post-cloak door evidence disagrees with the annotated route")
            note["played_evidence"] = receipt
        crossing = mirror_crossings.get((note["from"], note["to"], note["entrance"]))
        if crossing is not None:
            note["played_evidence"] = mirror_receipt
            note["arrival_update"] = crossing
        if "played_evidence" in edge:
            evidence = edge["played_evidence"]
            crossing = load(ROOT / evidence)["transition"]
            if (crossing["source"], crossing["target"], crossing["entrance"], crossing["doorway"]) != (
                    note["from"], note["to"], note["entrance"], note["record"]):
                raise ValueError("Played doorway and original map record differ")
            note["played_evidence"] = evidence
            note["arrival_update"] = crossing["first_render_update"]
        notes.append(note)
    return notes


def campaign_report(raw, hashes):
    # Keep one site even when it can choose several destinations or has no constant target.
    sites = []
    pairs = set()
    for occurrence in raw["occurrences"]:
        targets = site_targets(occurrence)
        name = occurrence["name"]
        site = {"wad": name, "dpsx_offset": occurrence["dpsx_offset"], "opcode": occurrence["opcode"],
                "roots": occurrence["roots"], "targets": targets}
        for key in ("state_byte_indices", "direct_property_operands"):
            if occurrence.get(key):
                site[key] = occurrence[key]
        sites.append(site)
        pairs.update((name, target) for target in targets)
    expected = {(edge["source"], edge["target"]) for edge in raw["candidate_edges"]}
    if pairs != expected:
        raise ValueError(f"Site attribution differs from upstream for {sorted(pairs ^ expected)}")
    mirror = ("T1L4M002.WAD", "T1L1M007.WAD")
    if not any(s["wad"] == mirror[0] and mirror[1] in s["targets"]
               and "MirrorCutscene" in s["roots"] for s in sites):
        raise ValueError("The European MirrorCutscene reference transition was not recovered")
    book = [o for o in raw["occurrences"] if o["name"] == mirror[1] and o["opcode"] == 513
            and o["dpsx_offset"] == 5032 and "StoryBook" in o["roots"]]
    if not any(c.get("actor_index") == 6 and c.get("target_name") == mirror[0]
               and c.get("value_origin") == "initial-root-invariant"
               for o in book for c in o.get("initial_local_candidates", [])):
        raise ValueError("The European StoryBook actor 6 return was not recovered")
    doors = raw["spawned_doors"]
    present = {row["path"] for row in load(ROOT / "research/assets/asset_inventory.json")["archive_files"]}
    fixed_doors = [d for d in doors if d["target"] in present]
    pairs.update((d["wad"], d["target"]) for d in fixed_doors)
    notes = route_notes()
    for note in notes:
        note["pair_found_by_scan"] = (note["from"], note["to"]) in pairs
        if note["actor"] == "Door":
            matching = [d for d in fixed_doors if d["wad"] == note["from"] and d["actor"] == note["record"]
                        and d["target"] == note["to"] and d["entrance"] == note["entrance"]]
            note["door_record_found_by_scan"] = bool(matching)
            if "played_evidence" in note:
                guards = {(g["bit"], g["required"]) for d in matching for g in d["guards"]}
                if guards != {(9, True), (160, False)}:
                    raise ValueError("Spawned Door differs from the accepted M141/3 evidence")
    fields = ("decoder", "stop_sites", "inspected_wad_count", "partial_wad_count", "truncated_wad_count",
              "context_state_limit_per_wad", "error_count", "opcode_counts", "partial_wads",
              "truncated_opcode_bounds", "dynamic_property_triplets", "dynamic_state_byte_triplets",
              "dynamic_compact_triplet_sources", "zero_special_sources", "missing_candidate_edges")
    return {"region": "SLES-03662", "upstream_commit": REVISION, "sha256": hashes,
            "scan": {key: raw[key] for key in fields}, "placed_root_pair_count": len(expected),
            "candidate_edges": [{"source": s, "target": t} for s, t in sorted(pairs)],
            "spawned_doors": doors,
            "sites": sites, "annotation_source": "research/campaign/source-cloak-next-edges.json",
            "route_notes": notes}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="compare with the saved index")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="hp1-dpsx-") as work:
        raw, hashes = inspect_europe(Path(work))
    result = campaign_report(raw, hashes)
    if args.check:
        if not REPORT.is_file() or load(REPORT) != result:
            sys.exit("Campaign index differs. Run again without --check to regenerate.")
    else:
        # Replace only a complete report, including under concurrent rebuilds.
        with tempfile.NamedTemporaryFile(dir=CAMPAIGN, delete=False) as stream:
            pending = Path(stream.name)
        try:
            pending.write_text(json.dumps(result, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
            os.replace(pending, REPORT)
        finally:
            pending.unlink(missing_ok=True)
    sites = {(s["wad"], s["dpsx_offset"]) for s in result["sites"]}
    sites.update((d["wad"], d["request_site"]) for d in result["spawned_doors"] if d["target"])
    print(f"{raw['inspected_wad_count']} WADs, {len(sites)} distinct request sites, "
          f"{len(result['spawned_doors'])} Door parents, "
          f"{len(result['candidate_edges'])} candidate transitions; "
          f"{raw['partial_wad_count']} partially explored WADs.")


if __name__ == "__main__":
    main()
