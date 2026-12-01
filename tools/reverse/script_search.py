"""Search EU Strategy banks, reachable instructions, spawns and actor models."""
from bisect import bisect_right
from collections import Counter, defaultdict
from pathlib import Path

from asl import EuropeanASL, ROOT, read_wad_dpsx
from event_search import EventIndex
from inspect_dpsx import (FormatError, View, build_strategy_cfg, fixed_point_constant,
                          locate_actor_table, locate_level_header)

SPAWN = {0x93, 0xD9, 0x1E8}


class MapScripts:
    def __init__(self, row, decoder, *, events=False, origins=False):
        self.map = Path(row["wad"]).stem
        _, payload = read_wad_dpsx(row)
        view = View(payload)
        self.banks = []
        self.models = []
        flags, level_block, level = locate_level_header(view, model_headers=self.models, script_ranges=self.banks)
        self.starts = [start for start, _ in self.banks]
        self.names = defaultdict(set)
        self.entry_names = {}
        self.resource_roots = defaultdict(set)
        self.actors = defaultdict(list)
        self.entries = defaultdict(set)
        self.ops = {}
        self.spawns = defaultdict(set)
        self.model_refs = {}
        self.binds = defaultdict(set)
        self.triggers = {}
        self.events = EventIndex() if events else None
        self.origins = None
        if origins:
            from value_origin import ValueOrigins
            self.origins = ValueOrigins(self, view, decoder)
        self.stops = set()
        self.unknown_words = {}
        model_ids = {address: i for i, address in enumerate(self.models)}
        count, table = locate_actor_table(view, flags, level)
        for i in range(count):
            record = table + 64 * i
            entry = view.u32(record + 24)
            if entry and not view.u16(record + 60) & 0x400:
                if self.bank(entry) is None:
                    raise ValueError(f"{self.map} actor {i}: invalid script entry {entry:#x}")
                self.actors[entry].append(i)
                if self.origins is not None:
                    self.origins.record(i, record, level_block)
                self.entries[entry].add("placed")

        pending = set(self.entries)
        visited = set()
        while pending:
            batch = defaultdict(list)
            for entry in sorted(pending):
                batch[self.bank(entry)].append(entry)
            visited.update(pending)
            pending.clear()
            for bank, roots in batch.items():
                start, end = self.banks[bank]

                def decode(v, pos, limit):
                    if pos < start:
                        raise FormatError("target before script bank")
                    return decoder.next_offset(v, pos, limit)

                cfg = build_strategy_cfg(view, roots, end, 100_000, decode)
                for stop in cfg["stops"]:
                    self.stops.add((stop["offset"], stop["reason"]))
                    p = stop["offset"]
                    if start <= p <= end - 4 and p % 4 == 0:
                        raw = view.u32(p)
                        if raw & 65535 not in decoder.names:
                            self.unknown_words[p] = raw
                for root in cfg["root_summaries"]:
                    if root["name"]:
                        self.names[bank].add(root["name"])
                        self.entry_names[root["root_dpsx_offset"]] = root["name"]
                nodes = {n["offset"]: n for n in cfg["nodes"]}
                if self.origins is not None:
                    self.origins.collect(cfg, nodes)
                if self.events is not None:
                    self.events.collect(cfg, nodes, roots)
                consumers = {p for p, n in nodes.items() if n["opcode"] in SPAWN or n["opcode"] == 0x54}
                inputs = defaultdict(set)
                for edge in cfg["edges"]:
                    if edge["to"] not in consumers:
                        continue
                    producer = nodes[edge["from"]]
                    raw = None
                    if edge["kind"] == "next":
                        if producer["opcode"] == 0xB1:
                            raw = producer["words"][1]
                        elif fixed_point_constant(producer) == 0:
                            raw = 0
                    inputs[edge["to"]].add(raw)
                for p, n in nodes.items():
                    op = n["opcode"]
                    self.ops[p] = op
                    if op == 0xB1 and n["words"][1] in model_ids:
                        self.model_refs[p] = model_ids[n["words"][1]]
                    if p in self.model_refs or p in consumers:
                        self.resource_roots[p].update(n["reachable_from_roots"])
                    if p in consumers and (p in roots or not inputs[p]):
                        inputs[p].add(None)
                    targets = []
                    if op in SPAWN:
                        for raw in inputs[p]:
                            if raw is not None and self.bank(raw) is not None and n["words"][1] <= n["words"][2]:
                                self.spawns[p].add(raw)
                                targets.append((raw, "spawn"))
                            else:
                                self.spawns[p].add(None)
                    elif op == 0x54:
                        for raw in inputs[p]:
                            self.binds[p].add("clear" if raw == 0 else model_ids.get(raw))
                    elif op == 0x0C:
                        # The descriptor and continuation both use the base after operand one.
                        base = p + 8
                        desc = base + 4 * view.s32(p + 4)
                        if start <= desc <= end - 16 and n["words"][2] < 64:
                            target = base + 4 * view.s32(desc + 8)
                            if start <= target < end:
                                self.triggers[p] = target
                                if self.events is not None:
                                    self.events.registration(p, desc, target, n, view)
                                targets.append((target, "trigger"))
                        if p not in self.triggers:
                            self.stops.add((p, "invalid trigger descriptor or continuation"))
                    for target, reason in targets:
                        self.entries[target].add(reason)
                        if target not in visited:
                            pending.add(target)

    def bank(self, pos):
        i = bisect_right(self.starts, pos) - 1
        if i >= 0 and pos % 4 == 0 and pos < self.banks[i][1]:
            return i
        return None

    def label(self, bank):
        return ",".join(sorted(self.names.get(bank, ()))) or "unnamed"

    def site(self, pos):
        bank = self.bank(pos)
        return f"script_{bank:04} word {(pos-self.starts[bank])//4} DPSX+0x{pos:X}"

    def owners(self, pos):
        return ",".join(self.entry_names.get(e, f"entry@0x{e:X}") for e in sorted(self.resource_roots[pos]))

    def matches(self, bank, query):
        return (query == "all" or query in (str(bank), f"script_{bank:04}", f"script_{bank:04}.bin")
                or any(query in n.casefold() for n in self.names.get(bank, ())))

    def scripts(self, query):
        for bank, (start, end) in enumerate(self.banks):
            if self.matches(bank, query):
                path = ROOT / "extracted/assets/scripts" / self.map / f"script_{bank:04}.bin"
                yield f"script_{bank:04} | {self.label(bank)} | {path if path.is_file() else 'export unavailable'}"
                entries = sorted(e for e in self.entries if start <= e < end)
                for e in entries:
                    actors = ",".join(map(str, self.actors.get(e, ())))
                    yield (f"{self.site(e)} | {self.entry_names.get(e, 'unnamed entry')} | {','.join(sorted(self.entries[e]))}"
                           + (f" actors {actors}" if actors else ""))
                if not entries:
                    yield f"script_{bank:04} DPSX+0x{start:X} | no recovered entry"

    def spawn_sites(self, query):
        for p, targets in sorted(self.spawns.items()):
            if self.matches(self.bank(p), query):
                for target in sorted(targets, key=lambda x: -1 if x is None else x):
                    dest = ("dynamic or invalid target" if target is None else
                            f"{self.site(target)} {self.entry_names.get(target, 'unnamed entry')}")
                    yield f"{self.site(p)} | {self.owners(p)} -> {dest}"

    def model_sites(self, query):
        uses = defaultdict(list)
        for p, i in self.model_refs.items():
            uses[i].append((p, "reference"))
        for p, values in self.binds.items():
            for i in values:
                uses[i].append((p, "bind"))
        for i, addr in enumerate(self.models):
            match_id = query in ("all", str(i))
            found = [(p, use) for p, use in uses[i] if match_id or
                     (not query.isdecimal() and any(query in self.entry_names.get(e, '').casefold()
                                                    for e in self.resource_roots[p]))]
            if not match_id and not found:
                continue
            obj = ROOT / "extracted/assets/models" / self.map / f"{self.map}_{i}.OBJ"
            yield f"model {i} DPSX+0x{addr:X} | {obj if obj.is_file() else f'{obj.name} (OBJ unavailable)'}"
            for p, use in sorted(found):
                yield f"  {use} model {i} | {self.site(p)} | {self.owners(p)}"
        if query in ("unknown", "clear"):
            for p, _ in sorted(uses[None if query == "unknown" else "clear"]):
                yield f"{self.site(p)} | {self.label(self.bank(p))} | bind {query}"


def search(kind, query, rows):
    decoder = EuropeanASL()
    query = query.casefold()
    if kind == "uses" and query not in ("all", "unknown"):
        op = next((i for i, name in decoder.names.items() if name.casefold() == query), None)
        if op is None:
            try:
                op = int(query, 0)
            except ValueError:
                raise ValueError(f"Unknown ASL opcode: {query}") from None
            if op not in decoder.names:
                raise ValueError(f"No verified EU layout for opcode {op}")
    total = Counter()
    counts = Counter()
    stops = Counter()
    printed = False
    for row in rows:
        m = MapScripts(row, decoder, events=kind == "event")
        total.update(maps=1, banks=len(m.banks), commands=len(m.ops), spawns=len(m.spawns),
                     models=len(m.models), unknown_spawns=sum(None in v for v in m.spawns.values()))
        stops.update(reason for _, reason in m.stops)
        counts.update(m.ops.values())
        if kind == "uses" and query == "all":
            continue
        elif kind == "uses" and query == "unknown":
            lines = (f"{m.site(p)} | raw 0x{raw:08X}, low16 {raw & 65535} | unrecognized traversal target"
                     for p, raw in sorted(m.unknown_words.items()))
        elif kind == "uses":
            lines = (f"{m.site(p)} | bank: {m.label(m.bank(p))} | {decoder.names[op]}"
                     for p, value in sorted(m.ops.items()) if value == op)
        elif kind == "script":
            lines = m.scripts(query)
        elif kind == "spawn":
            lines = m.spawn_sites(query)
        elif kind == "event":
            events = m.events.events
            total["receivers"] += len({e.site for e in events if e.role == "receive"})
            total["probes"] += len({e.site for e in events if e.role == "probe"})
            total["sends"] += len({e.site for e in events if e.role not in ("receive", "probe")})
            total["dynamic_sends"] += len({e.site for e in events if e.code is None and e.role != "probe"})
            lines = m.events.lines(m, query)
        else:
            lines = m.model_sites(query)
        for line in lines:
            print(f"{m.map} {line}")
            printed = True
    if kind == "uses" and query == "all":
        for i, name in sorted(decoder.names.items()):
            print(f"{i:#05x} {name} | {counts[i]} decoded sites")
    elif not printed:
        print("No matching sites or resources in selected WADs.")
    print(f"{total['maps']} WADs, {total['banks']} script banks, {total['commands']} decoded instruction sites, "
          f"{total['spawns']} spawn sites ({total['unknown_spawns']} with unresolved inputs), "
          f"{total['models']} actor models. Seen {len(counts)}/{len(decoder.names)} registered opcodes.")
    if stops:
        print("Traversal stops: " + ", ".join(f"{reason} ({n})" for reason, n in stops.most_common()))
    if kind == "event":
        print(f"Type-8 sites in scanned WADs: {total['receivers']} registrations, {total['sends']} sends "
              f"({total['dynamic_sends']} with a dynamic event code), {total['probes']} presence checks.")
    return 0
