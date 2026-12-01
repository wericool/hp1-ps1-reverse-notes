"""Trace ASL operand sources within a selected EU WAD."""
from collections import defaultdict

from script_search import SPAWN
from inspect_dpsx import fixed_point_constant, relative_slot_offset
from story_conditions import q12_text


# Stack effects for operations the tracer follows backwards. Unknown effects
# stop that path: an opcode's encoded width says nothing about its stack use.
PUSH = {4, 5, 6, 7, 8, 0x0A, 0x0B, 0x18, 0x19, 0x1A, 0x1C, 0x24, 0x44, 0x45, 0xB1, 0xD2, 0x154}
UNARY = {0x46, 0xD4, 0x173, 0x174, 0x1AF}
BINARY = {0x49, 0x4A, 0x4B, 0x4C, 0x4E, 0x4F, 0x53, 0xB5, 0xB6, 0xB7, 0xBA, 0xBB, 0xBC, 0xD6, 0xD7}
POP_ONE = {0x12, 0x13, 0x14, 0x15, 0x40, 0x41, 0x42, 0x43, 0x54, 0x201}
POP_TWO = {0x175, 0x176, 0x1E5, 0x1E6, 0x1F4}
NO_EFFECT = {0x0C, 0x16, 0x2B, 0xCF}
# Reader, direct writer and reference-producing opcode for each slot family.
SLOTS = {
    4: ("local", 0x41, 8),
    6: ("global", 0x43, 0x0A),
    7: ("actor field", 0x40, 0x0B),
}
SLOT_WRITERS = {writer for _, writer, _ in SLOTS.values()}
SLOT_REFERENCES = {ref for _, _, ref in SLOTS.values()}


def effect(n):
    op = n["opcode"]
    if op in PUSH:
        return 0, 1
    if op in UNARY:
        return 1, 1
    if op in BINARY:
        return 2, 1
    if op in POP_ONE:
        return 1, 0
    if op in POP_TWO:
        return 2, 0
    if op in SPAWN:
        return n["words"][1] + 1, 0
    if op in NO_EFFECT:
        return 0, 0
    return None


class ValueOrigins:
    def __init__(self, scripts, view, decoder):
        self.m = scripts
        self.view = view
        self.names = decoder.names
        self.initial = {}
        self.nodes = {}
        self.roots = defaultdict(set)
        self.incoming = defaultdict(set)
        self.writes = set()
        self.references = set()
        self.truncated = set()

    def record(self, actor, record, level_block):
        count = self.view.u32(record + 0x1C)
        disp = self.view.s32(record + 0x20)
        if disp != -1:
            start = level_block + 8 + disp
            self.view.require(start, count * 4, "actor initial parameters")
            self.initial[actor] = (start, count)

    def collect(self, cfg, nodes):
        if cfg["truncated"]:
            self.truncated.update(cfg["root_offsets"])
        self.nodes.update(nodes)
        for p, n in nodes.items():
            self.roots[p].update(n["reachable_from_roots"])
            op = n["opcode"]
            if op in SLOT_WRITERS:
                self.writes.add((self.m.bank(p), op, n["immediate"]))
            elif op in SLOT_REFERENCES:
                self.references.add((self.m.bank(p), op, n["immediate"]))
        for edge in cfg["edges"]:
            p, target = edge["from"], edge["to"]
            if target not in nodes:
                continue
            for root in nodes[p]["reachable_from_roots"]:
                if root in nodes[target]["reachable_from_roots"]:
                    self.incoming[root, target].add((p, edge["kind"]))

    def address(self, query):
        if ":" in query:
            bank, word = (int(s, 10) for s in query.split(":", 1))
            if not 0 <= bank < len(self.m.banks):
                raise ValueError("Script bank outside selected WAD")
            start, end = self.m.banks[bank]
            pos = start + word * 4
            if not start <= pos < end:
                raise ValueError("Word outside selected script bank")
        else:
            pos = int(query, 0)
        if pos not in self.nodes:
            raise ValueError(f"DPSX+0x{pos:X} is not a reached instruction boundary")
        return pos

    def explain(self, query, operand=None, via=None):
        pos = self.address(query)
        n = self.nodes[pos]
        op = n["opcode"]
        roots = self.roots[pos]
        spawn_site = self.address(via) if via is not None else None
        if spawn_site is not None:
            roots = roots.intersection(self.m.spawns.get(spawn_site, ()))
            if not roots:
                raise ValueError("Selected spawn does not target a known entry reaching this instruction")
        if operand is not None:
            if operand < 0:
                raise ValueError("Operand depth must be non-negative (0 = top before instruction)")
            items = [(f"stack[{operand}]", operand)]
        elif op in PUSH:
            items = [("loaded value", None)]
        else:
            layout = effect(n)
            if layout is None or layout[0] == 0:
                raise ValueError("No traced input layout here; select a pre-instruction stack slot with --operand")
            labels = {0x175: ["value", "scalar index"], 0x176: ["value", "flag index"],
                      0x54: ["model"], 0x201: ["destination"], 0x1E5: ["event code", "recipient"]}
            if op in SPAWN:
                names = ["child entry"] + [f"child local[{i}]" for i in reversed(range(n["words"][1]))]
            else:
                names = labels.get(op, [f"stack[{i}]" for i in range(layout[0])])
            items = [(name, depth) for depth, name in enumerate(names)]
        yield f"{self.m.map} {self.m.site(pos)} | {self.names[op]}"
        yield "Static candidates on decoded paths. Other actors and native code can change live state."
        for root in sorted(roots):
            yield f"entry {self.m.entry_names.get(root, 'unnamed')} DPSX+0x{root:X}"
            if root in self.truncated:
                yield "  unresolved paths: CFG exploration limit reached"
            for label, depth in items:
                yield f"  {label}"
                trace = _Trace(self, root, spawn_site)
                if depth is None:
                    trace.value(pos, root, 2)
                else:
                    trace.stack(pos, depth, root, 2)
                yield from trace.lines


class _Trace:
    def __init__(self, index, root, spawn_site):
        self.i = index
        self.selected_entry = root
        self.spawn_site = spawn_site
        self.lines = []
        self.visited = set()

    def line(self, indent, text):
        if len(self.lines) < 120:
            self.lines.append("  " * indent + text)
        elif len(self.lines) == 120:
            self.lines.append("    unresolved: output limit")

    def enter(self, key, indent):
        if len(self.lines) >= 120 or len(self.visited) >= 1500 or indent > 28:
            self.line(indent, "unresolved: trace limit")
            return False
        key = (*key, self.spawn_site)
        if key in self.visited:
            self.line(indent, f"source already visited at DPSX+0x{key[1]:X} (shared path or loop)")
            return False
        self.visited.add(key)
        return True

    def stack(self, pos, depth, root, indent):
        # Skip instructions that only supplied values above the requested slot.
        while self.enter(("stack", pos, depth, root), indent):
            edges = sorted(self.i.incoming[root, pos])
            if pos == root or not edges:
                self.line(indent, f"unresolved: incoming stack at DPSX+0x{pos:X}")
            if not edges:
                return
            follow = []
            for p, kind in edges:
                n = self.i.nodes[p]
                layout = effect(n)
                if layout is None or kind in ("call", "call-yield", "return"):
                    self.line(indent, f"unresolved at {self.i.m.site(p)} ({self.i.names[n['opcode']]}, {kind})")
                elif depth < layout[1]:
                    self.value(p, root, indent)
                else:
                    follow.append((p, depth - layout[1] + layout[0]))
            if len(follow) != 1:
                for p, d in follow:
                    self.stack(p, d, root, indent + 1)
                return
            pos, depth = follow[0]

    def value(self, p, root, indent):
        n = self.i.nodes[p]
        op, slot = n["opcode"], n["immediate"]
        prefix = self.i.m.site(p) + " | "
        raw = fixed_point_constant(n)
        if op == 0xD2:
            raw = n["words"][1]
        if raw is not None:
            self.line(indent, prefix + f"literal 0x{raw & 0xFFFFFFFF:08X} (Q12 {q12_text(raw)})")
        elif op == 0xB1:
            ref = n["words"][1]
            desc = f"scene reference DPSX+0x{ref:X}"
            if ref in self.i.m.models:
                desc += f" (model {self.i.m.models.index(ref)})"
            elif self.i.m.bank(ref) is not None:
                desc += f" ({self.i.m.site(ref)})"
            self.line(indent, prefix + desc)
        elif op in SLOTS:
            self.line(indent, prefix + f"load {SLOTS[op][0]}[{slot}]")
            self.slot_sources(p, slot, root, indent + 1)
        elif op in UNARY or op in BINARY:
            self.line(indent, prefix + self.i.names[op])
            for d in reversed(range(effect(n)[0])):
                self.stack(p, d, root, indent + 1)
        elif op == 5:
            self.line(indent, prefix + f"runtime script word at DPSX+0x{relative_slot_offset(n):X}")
        else:
            self.line(indent, prefix + f"runtime source {self.i.names[op]} (immediate {slot})")

    def slot_sources(self, pos, slot, root, indent):
        if not self.enter(("slot", pos, slot, root), indent):
            return
        reader = self.i.nodes[pos]["opcode"]
        family, writer, ref = SLOTS[reader]
        name = f"{family}[{slot}]"
        bank = self.i.m.bank(pos)
        alias = (bank, ref, slot) in self.i.references
        if alias:
            self.line(indent, f"{name} is addressed by reference in this bank; other writes possible")
        def entry_value():
            if reader == 4:
                self.entry_local(root, slot, indent)
            else:
                self.line(indent, f"runtime {name} on script entry")
        if (bank, writer, slot) not in self.i.writes and not alias:
            entry_value()
            return
        pending = [pos]
        seen, definitions, barriers = set(), set(), set()
        initial = False
        while pending and len(seen) < 10000:
            p = pending.pop()
            if p in seen:
                continue
            seen.add(p)
            initial |= p == root
            for prev, kind in self.i.incoming[root, p]:
                n = self.i.nodes[prev]
                if n["opcode"] == writer and n["immediate"] == slot:
                    definitions.add(prev)
                elif kind in ("call", "call-yield", "return") or (n["opcode"] == ref and n["immediate"] == slot):
                    barriers.add(prev)
                else:
                    pending.append(prev)
        if len(definitions) + len(barriers) + int(initial) > 1:
            self.line(indent, f"alternative sources for {name}")
        for p in sorted(definitions):
            self.line(indent, f"assignment {name} at {self.i.m.site(p)}")
            self.stack(p, 0, root, indent + 1)
        for p in sorted(barriers):
            self.line(indent, f"unresolved {name} across {self.i.names[self.i.nodes[p]['opcode']]} at {self.i.m.site(p)}")
        if initial:
            entry_value()
        if pending or not (initial or definitions or barriers):
            self.line(indent, "unresolved: bounded definition search")

    def entry_local(self, root, slot, indent):
        m = self.i.m
        if not self.enter(("entry", root, slot), indent):
            return
        scoped = self.spawn_site is not None and root == self.selected_entry
        for actor in ([] if scoped else m.actors.get(root, [])):
            start, count = self.i.initial.get(actor, (0, 0))
            if 0 <= slot < count:
                at = start + 4 * slot
                raw = self.i.view.u32(at)
                self.line(indent, f"WAD actor {actor} initial local[{slot}] at DPSX+0x{at:X}: 0x{raw:08X} (Q12 {q12_text(raw)})")
            else:
                self.line(indent, f"WAD actor {actor}: local[{slot}] not supplied")
        if "spawn" in m.entries[root]:
            for site, targets in sorted(m.spawns.items()):
                if root not in targets or (scoped and site != self.spawn_site):
                    continue
                count = self.i.nodes[site]["words"][1]
                if not 0 <= slot < count:
                    self.line(indent, f"local[{slot}] not passed by spawn at {m.site(site)}")
                    continue
                self.line(indent, f"spawn argument {slot} at {m.site(site)}")
                # The caller constraint applies only to the queried child.
                selected_site = self.spawn_site
                self.spawn_site = None
                for caller in sorted(self.i.roots[site]):
                    self.stack(site, count - slot, caller, indent + 1)
                self.spawn_site = selected_site
        if not scoped and "trigger" in m.entries[root]:
            self.line(indent, f"runtime local[{slot}] on callback entry {m.site(root)}")
