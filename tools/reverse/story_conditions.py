"""Find ASL progress reads and writes in the verified European WADs."""
from collections import Counter, defaultdict

from asl import EuropeanASL, ROOT, read_wad_dpsx
from inspect_dpsx import (View, fixed_point_constant, format_state_byte_write_index,
                          format_state_byte_write_value, inspect_dpsx, state_byte_write_from_chain)
from door_conditions import spawned_doors

COMPARISONS = {0x4E: "==", 0x4F: "<", 0x53: ">", 0xBA: "!=", 0xBB: ">=", 0xBC: "<="}


def scan_wad(row, decoder):
    chunk, payload = read_wad_dpsx(row)
    result = inspect_dpsx(payload, chunk, 100_000, decoder.next_offset)
    result["spawned_doors"] = spawned_doors(row["wad"], result, View(payload))
    return result


def operand(node, actor, stores):
    if node is None:
        return None, "unknown stack source"
    at = f"@0x{node['offset']:X}"
    value = fixed_point_constant(node)
    if value is not None:
        return value, f"literal{at}"
    if node["opcode"] == 4:
        slot = node["immediate"]
        origin = f"local[{slot}]{at}"
        if slot in stores:
            return None, origin + " may change"
        if 0 <= slot < len(actor["initial_local_values"]):
            return actor["initial_local_values"][slot], origin + " (initial)"
    return None, f"dynamic op={node['opcode']}{at}"


def branches(test, yes, no):
    if not test or test["opcode"] not in (0x12, 0x13, 0x14, 0x15):
        return ""
    fall = test["next_offset"]
    jump = fall + 4 * test["immediate"]
    on_true, on_false = (jump, fall) if test["opcode"] in (0x13, 0x15) else (fall, jump)
    return f" | {yes} -> 0x{on_true:X}, {no} -> 0x{on_false:X}"


def signed32(raw):
    return ((raw + 2**31) % 2**32) - 2**31


def q12_text(raw):
    return f"{signed32(raw) / 4096:.12f}".rstrip("0").rstrip(".")


def stored_byte(raw):
    return ((raw >> 12) + 128) % 256 - 128


def scalar_write_at(pos, previous):
    tail = []

    def chain_before(count):
        while len(tail) < count:
            node = previous(tail[-1]["offset"] if tail else pos)
            if node is None:
                return None
            tail.append(node)
        return list(reversed(tail[:count]))

    write = state_byte_write_from_chain(chain_before)
    if write is None:
        return None
    # The archive report formats integer components. ASL arithmetic before
    # the byte store can also use signed or fractional Q12 constants.
    for field in ("value_addend", "value_subtract"):
        if field in write:
            constant = q12_text(fixed_point_constant(tail[1]))
            write[field] = f"({constant})" if constant.startswith("-") else constant
    return write, tail


def describe_scalar_write(match, actor, stores):
    write, tail = match
    if write["index_source"] == "relative-slot-dereference":
        number = None
        origin = format_state_byte_write_index(write)
    else:
        raw, origin = operand(tail[-1], actor, stores)
        number = signed32(raw) >> 12 if raw is not None else None

    value = format_state_byte_write_value(write)
    if write["value_source"] in ("constant", "local"):
        raw, source = operand(tail[0], actor, stores)
        if raw is not None:
            value = str(stored_byte(raw))
        origin += f" | value from {source}"
    else:
        origin += f" | expression ends @0x{tail[0]['offset']:X}"
        if "value_state_byte_index_local_index" in write:
            # The input scalar and the output can use different local slots.
            raw, source = operand(tail[-2], actor, stores)
            if raw is not None:
                slot = write["value_state_byte_index_local_index"]
                value = value.replace(f"state[local[{slot}]]", f"state[{signed32(raw) >> 12}]")
            origin += f" | input index from {source}"
    return number, f"write {value}", origin


def accesses(result, kind):
    cfg = result["cfg"]
    nodes = {n["offset"]: n for n in cfg["nodes"]}
    incoming = defaultdict(list)
    for edge in cfg["edges"]:
        incoming[edge["to"]].append(edge)
    roots = {r["root_dpsx_offset"]: r["name"] for r in cfg["root_summaries"]}
    actors = defaultdict(list)
    stores = defaultdict(set)
    for actor in result["actors"]:
        actors[actor["script_dpsx_offset"]].append(actor)
    for node in nodes.values():
        if node["opcode"] == 0x41 or (kind == "scalar" and node["opcode"] == 0x08):
            for root in node["reachable_from_roots"]:
                stores[root].add(node["immediate"])

    def previous(offset):
        edges = incoming[offset]
        if offset in roots or len(edges) != 1 or edges[0]["kind"] != "next":
            return None
        return nodes[edges[0]["from"]]

    read, write = (0x174, 0x176) if kind == "flag" else (0x173, 0x175)
    for pos, node in nodes.items():
        op = node["opcode"]
        if op not in (read, write):
            continue
        top = previous(pos)
        index = top
        following = nodes.get(node["next_offset"])
        matched = scalar_write_at(pos, previous) if op == 0x175 else None
        if op == write:
            # Only step over a value instruction known to push one item
            # without consuming the index underneath it.
            index = previous(top["offset"]) if top and top["opcode"] in (4, 5, 6, 68, 69) else None
        for root in node["reachable_from_roots"]:
            for actor in actors[root]:
                if matched:
                    number, action, origin = describe_scalar_write(matched, actor, stores[root])
                    yield number, pos, root, roots[root], actor["index"], action, origin
                    continue
                raw, origin = operand(index, actor, stores[root])
                # The VM uses signed arithmetic right shift by 12 for progress IDs.
                number = None if raw is None else signed32(raw) >> 12
                action = "read"
                branch = ""
                if op == write:
                    value, source = operand(top, actor, stores[root])
                    if value is None:
                        action = "write unknown"
                    elif kind == "flag":
                        action = "set" if value else "clear"
                    else:
                        action = f"write {stored_byte(value)}"
                    origin += f" | value from {source}"
                elif kind == "flag":
                    branch = branches(following, "set", "clear")
                elif following and following["opcode"] in (4, 68, 69):
                    compare = nodes.get(following["next_offset"])
                    rhs, source = operand(following, actor, stores[root])
                    if compare and compare["opcode"] in COMPARISONS and rhs is not None:
                        condition = COMPARISONS[compare["opcode"]]
                        branch = branches(nodes.get(compare["next_offset"]), "true", "false")
                        origin += f" | {condition} {q12_text(rhs)} from {source}"
                yield number, pos, root, roots[root], actor["index"], action, origin + branch


def additional_scalar_writes(scripts, placed_sites):
    """Report writes reached from a registered handler or a spawned script entry."""
    origins = scripts.origins
    registrations = defaultdict(list)
    for site, handler in scripts.triggers.items():
        registrations[handler].append(site)
    for pos, roots in sorted(origins.roots.items()):
        if pos in placed_sites or scripts.ops[pos] != 0x175:
            continue
        for root in sorted(roots):
            def previous(offset):
                incoming = origins.incoming.get((root, offset), ())
                if offset == root or len(incoming) != 1:
                    return None
                parent, kind = next(iter(incoming))
                return origins.nodes[parent] if kind == "next" else None

            match = scalar_write_at(pos, previous)
            if match:
                # The handler may run well after initialization. Keep locals
                # symbolic unless the incoming instructions supply a literal.
                number, action, origin = describe_scalar_write(match, {"initial_local_values": []}, set())
            else:
                number, action, origin = None, "write unknown", "unresolved stack operands"
            via = []
            for site in sorted(registrations[root]):
                via.append(f"registered at {scripts.site(site)}")
            entry = "/".join(sorted(scripts.entries[root]))
            context = f"{entry} entry DPSX+0x{root:X}"
            if via:
                context += " (" + ", ".join(via) + ")"
            yield number, pos, context, action, origin


def show(kind, number, rows, details, writes_only=False):
    decoder = EuropeanASL()
    counts = Counter()
    incomplete = []
    for row in rows:
        result = scan_wad(row, decoder)
        cfg = result["cfg"]
        if cfg["stops"] or cfg["truncated"]:
            incomplete.append(row["wad"])
        grouped = defaultdict(list)
        placed_accesses = list(accesses(result, kind))
        for found, pos, root, name, actor, action, origin in placed_accesses:
            if writes_only and action == "read":
                continue
            if found is None:
                counts["unknown"] += 1
                if not details:
                    continue
            elif found != number:
                continue
            else:
                counts["matches"] += 1
            grouped[(pos, root, name, action, origin, found)].append(actor)
        for (pos, root, name, action, origin, found), actors in grouped.items():
            label = str(number) if found is not None else "?"
            ids = ",".join(map(str, actors))
            print(f"{row['wad']} DPSX+0x{pos:X} | {name or '?'} @0x{root:X} actors {ids}"
                  f" | {kind} {label}: {action} | {origin}")
        if kind == "scalar":
            from script_search import MapScripts
            scripts = MapScripts(row, decoder, origins=True)
            placed_sites = {r[1] for r in placed_accesses}
            if (scripts.stops or scripts.origins.truncated) and row["wad"] not in incomplete:
                incomplete.append(row["wad"])
            for found, pos, context, action, origin in additional_scalar_writes(scripts, placed_sites):
                if found is None:
                    counts["extra_unknown"] += 1
                    if not details:
                        continue
                elif found != number:
                    continue
                else:
                    counts["extra_matches"] += 1
                print(f"{row['wad']} {scripts.site(pos)} | {scripts.label(scripts.bank(pos))} | {context}"
                      f" | scalar {found if found is not None else '?'}: {action} | {origin}")
        for door in result["spawned_doors"]:
            if kind == "flag":
                if writes_only:
                    continue
                for guard in door["guards"]:
                    if guard["bit"] == number:
                        counts["door_reads"] += 1
                        expected = "set" if guard["required"] else "clear"
                        print(f"{row['wad']} DPSX+0x{guard['read']:X} | spawned Door from actor {door['actor']}"
                              f" (door {door['own']}) | flag {number}: read, lock test requires {expected}")
            elif number == 0:
                if not writes_only:
                    counts["door_reads"] += 1
                    print(f"{row['wad']} DPSX+0x{door['arrival_read']:X} | spawned Door from actor {door['actor']}"
                          f" | scalar 0: read, arrival compares with {door['own']}")
                if door["target"]:
                    counts["door_reads"] += 1
                    # The verified controller stores the entrance two words before the request.
                    print(f"{row['wad']} DPSX+0x{door['request_site'] - 8:X} | spawned Door from actor {door['actor']}"
                          f" | scalar 0: write {door['entrance']} on request for {door['target']}")
    if kind == "scalar":
        print(f"Additional script-entry writes: {counts['extra_matches']} matching site/entry pair(s), "
              f"{counts['extra_unknown']} with unresolved index.")
    print(f"{len(rows)} WAD(s), {counts['matches']} matching actor/site pair(s), "
          f"{counts['door_reads']} spawned Door access(es), {counts['unknown']} placed pair(s) with unresolved index. "
          f"Partial CFGs: {', '.join(incomplete) or 'none'}.")
    return 0
