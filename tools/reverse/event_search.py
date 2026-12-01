"""Static type-8 event registrations, sends, presence checks and shared-state guards."""
from collections import defaultdict
from dataclasses import dataclass

from inspect_dpsx import fixed_point_constant

OPERATIONS = {0x1E5: "notify", 0x1E6: "broadcast", 0x1F4: "filtered broadcast", 0x1F9: "probe"}
COMPARE = {0x4E: "==", 0xBA: "!=", 0x4F: "<", 0x53: ">", 0xBB: ">=", 0xBC: "<="}


def operand(n):
    if not n:
        return "dynamic"
    raw = fixed_point_constant(n)
    if raw is not None:
        return f"0x{raw & 0xFFFFFFFF:X}"
    op, i = n["opcode"], n["immediate"]
    if op in (4, 6, 7, 0x1C):
        if op == 7 and i == 137:
            return "scene[137]"
        name = {4: "local", 6: "global", 7: "actor-field", 0x1C: "root-field"}[op]
        return f"{name}[{i}]"
    return "self" if op == 0x154 else "dynamic"


@dataclass(frozen=True)
class Event:
    site: int
    role: str
    code: int | None
    detail: str


class EventIndex:
    def __init__(self):
        self.events = defaultdict(set)  # Event -> originating entry points
        self.guards = defaultdict(set)
        self.outcomes = defaultdict(set)
        self.writes = defaultdict(set)
        self.callback_parents = defaultdict(set)

    def registration(self, site, desc, continuation, node, view):
        roots = node["reachable_from_roots"]
        self.callback_parents[continuation].update(roots)
        if view.u32(desc) == 8:
            detail = f"slot {node['words'][2]} descriptor DPSX+0x{desc:X} -> callback DPSX+0x{continuation:X}"
            self.events[Event(site, "receive", view.u32(desc + 4), detail)].update(roots)

    def collect(self, cfg, nodes, roots):
        incoming = defaultdict(list)
        outgoing = defaultdict(list)
        for edge in cfg["edges"]:
            incoming[edge["to"]].append(edge)
            outgoing[edge["from"]].append(edge)
        entries = set(roots)

        def previous(n):
            if not n or n["offset"] in entries:
                return None
            edges = incoming[n["offset"]]
            if len(edges) == 1 and edges[0]["kind"] == "next":
                return nodes[edges[0]["from"]]
            return None

        def branch_result(pos):
            # Follow one straight-line path, including unconditional jumps.
            # Stop before a call or another decision instead of guessing its return.
            seen = set()
            while pos in nodes and pos not in seen and len(seen) < 64:
                seen.add(pos)
                op = nodes[pos]["opcode"]
                if op in (370, 513):
                    return f"map request at 0x{pos:X}"
                if op in (0x12, 0x13, 0x14, 0x15):
                    return f"branch at 0x{pos:X}"
                edges = outgoing[pos]
                if len(edges) != 1 or edges[0]["kind"] not in ("next", "jump", "jump-yield", "yield"):
                    break
                pos = edges[0]["to"]
            return ""

        for site, n in nodes.items():
            op = n["opcode"]
            origins = n["reachable_from_roots"]
            if op in OPERATIONS:
                top = previous(n)
                raw = fixed_point_constant(top) if top else None
                code = raw & 0xFFFFFFFF if raw is not None else None
                # Only a single push leaves the first operand just below it.
                value = operand(top)
                first = operand(previous(top)) if value != "dynamic" else "dynamic"
                arg = "mask" if op in (0x1E6, 0x1F4) else "actor"
                detail = f"{arg}={first}"
                if code is None:
                    detail += f" code from {value}"
                self.events[Event(site, OPERATIONS[op], code, detail)].update(origins)
            elif op in (0x12, 0x13, 0x14, 0x15):
                cmp = previous(n)
                if not cmp or cmp["opcode"] not in COMPARE:
                    continue
                rhs = previous(cmp)
                left, right = operand(previous(rhs)), operand(rhs)
                if "dynamic" in (left, right) or not any(x.startswith("global[") for x in (left, right)):
                    continue
                fall = n["next_offset"]
                jump = fall + 4 * n["immediate"]
                yes, no = (jump, fall) if op in (0x13, 0x15) else (fall, jump)
                self.guards[site, left, COMPARE[cmp["opcode"]], right, yes, no].update(origins)
                for pos in (yes, no):
                    outcome = branch_result(pos)
                    if outcome:
                        self.outcomes[site, pos].add(outcome)
            elif op == 0x43:
                self.writes[site, f"global[{n['immediate']}]", operand(previous(n))].update(origins)
            elif op in (0x47, 0x48):
                ref = previous(n)
                if ref and ref["opcode"] == 0x0A:
                    self.writes[site, f"global[{ref['immediate']}]", "+= 1 (Q12)" if op == 0x47 else "-= 1 (Q12)"].update(origins)

    def owners(self, m):
        # A registered callback runs for its registering actor. Spawning starts
        # a different actor and deliberately does not propagate ownership.
        owners = defaultdict(set)
        for e, roles in m.entries.items():
            if roles & {"placed", "spawn"}:
                owners[e].add(e)
        changed = True
        while changed:
            changed = False
            for callback, parents in self.callback_parents.items():
                before = len(owners[callback])
                for parent in parents:
                    owners[callback].update(owners[parent])
                changed |= len(owners[callback]) != before
        return owners

    def lines(self, m, query):
        owners = self.owners(m)

        def actors(roots):
            return {owner for r in roots for owner in (owners[r] or {r})}

        def label(roots):
            return ", ".join(f"{m.entry_names.get(e, 'unnamed')}@0x{e:X}" for e in sorted(actors(roots)))

        try:
            wanted = int(query, 0)
        except ValueError:
            wanted = None
        by_name = wanted is None and query not in ("all", "unknown")
        selected = {e for e, name in m.entry_names.items() if by_name and query in name.casefold()}
        children = set()
        for site, targets in sorted(m.spawns.items()):
            if selected & actors(m.resource_roots[site]):
                for t in sorted(x for x in targets if x is not None):
                    children.add(t)
                    yield f"spawn {label(m.resource_roots[site])} | {m.site(site)} -> {m.entry_names.get(t, 'unnamed')} | {m.site(t)}"
        focus = selected | children
        direct = {e for e, roots in self.events.items() if query == "all" or
                  (query == "unknown" and e.code is None) or (wanted is not None and e.code == wanted)
                  or (by_name and actors(roots) & focus)}
        senders = defaultdict(list)
        listeners = defaultdict(list)
        # A child can listen to unrelated messages (e.g. background music).
        # Look up senders to those registrations when that child is itself selected.
        if by_name:
            for e in direct:
                if e.code is None:
                    continue
                if e.role != "receive":
                    senders[e.code].append(e)
                elif selected & actors(self.events[e]):
                    listeners[e.code].append(e)

        def compatible(send, listener):
            return (send.detail != "actor=self" or
                    bool(actors(self.events[send]) & actors(self.events[listener])))

        for e, roots in sorted(self.events.items(), key=lambda item: (item[0] not in direct, item[0].site, item[0].detail)):
            if e not in direct:
                linked = (any(compatible(s, e) for s in senders.get(e.code, ())) if e.role == "receive" else
                          any(compatible(e, r) for r in listeners.get(e.code, ())))
                if not linked:
                    continue
            code = "dynamic" if e.code is None else f"0x{e.code:08X}"
            tag = " [same-code candidate]" if e not in direct else ""
            yield f"{e.role} {code}{tag} | {label(roots)} | {m.site(e.site)} | {e.detail}"
            if e.role == "receive" and query != "all":
                callback = m.triggers[e.site]
                for site, targets in sorted(m.spawns.items()):
                    if callback in m.resource_roots[site]:
                        names = ", ".join(sorted(m.entry_names.get(t, f"entry@0x{t:X}") for t in targets if t is not None))
                        yield f"  callback {m.site(callback)} can spawn {names or 'dynamic target'} | {m.site(site)}"
        globals_used = set()
        for (site, left, cmp, right, yes, no), roots in sorted(self.guards.items()):
            if by_name and selected & actors(roots):
                globals_used.update(x for x in (left, right) if x.startswith("global["))
                def dest(pos):
                    outcomes = ", ".join(sorted(self.outcomes[site, pos]))
                    return f"0x{pos:X}" + (f" ({outcomes})" if outcomes else "")
                yield f"guard {left} {cmp} {right} | {m.site(site)} | true -> {dest(yes)}, false -> {dest(no)}"
        for (site, key, value), roots in sorted(self.writes.items()):
            if key in globals_used:
                yield f"possible writer {key}: {value} | {label(roots)} | {m.site(site)}"
