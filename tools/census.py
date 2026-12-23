"""Scoped static control flow. Entries, extents, word ownership and evidence are independent."""

import argparse
import json
import struct
from collections import Counter, defaultdict
from pathlib import Path

import rabbitizer as rz

from layout import BASE, DELTA, OUT, layout, read_rom, require, rows
from native import records
from external_sdk import catalog as sdk_catalog
from pickups import audit

JR_RA = 0x03E00008
HANDLERS = {0x80095DD0: "exception_preamble", 0x80095DE0: "exception_handler"}
FIXED = {0x80000400: "startup", 0x80000450: "resident_entry", **HANDLERS}


# The one reviewed extent that contains another entry, 80096344.
EXCEPTION_HANDLER = "global", 0x80095DE0

def signed(w):
    return (w & 65535) - ((w & 32768) << 1)


def transfer(pc, w):
    """kind, static destination, delay policy, possible continuation after delay."""
    op, rs, rt = w >> 26, w >> 21 & 31, w >> 16 & 31
    if op in (2, 3):
        dest = ((pc + 4) & 0xF0000000) | ((w & 0x3FFFFFF) << 2)
        return ("call" if op == 3 else "jump", dest, "always", op == 3)
    if op == 0 and w & 63 in (8, 9):
        call = w & 63 == 9 and (w >> 11 & 31) != 0
        return (
            "return" if w == JR_RA else "jalr" if call else "jr",
            None,
            "always",
            call,
        )
    if w == 0x42000018 or op == 0 and w & 63 in (12, 13):
        return ("eret" if w == 0x42000018 else "trap", None, "none", False)
    regimm = op == 1 and rt in (0, 1, 2, 3, 16, 17, 18, 19)
    cop = op in (16, 17, 18) and rs == 8
    if op in (4, 5, 6, 7, 20, 21, 22, 23) or regimm or cop:
        likely = op >= 20 or (regimm or cop) and rt & 2
        call = regimm and rt >= 16
        unconditional = op in (4, 20) and rs == rt or regimm and rs == 0 and rt & 1
        return (
            "bal" if call else "branch",
            pc + 4 + 4 * signed(w),
            "taken" if likely else "always",
            call or not unconditional,
        )
    return None


def walk(code, start, stops, tables):
    todo, visited, body, edges = [start], set(), set(), []
    while todo:
        pc = todo.pop()
        if pc in visited:
            continue
        if pc not in code or pc != start and pc in stops:
            edges.append((pc - 4, "boundary", pc, "none"))
            continue
        visited.add(pc)
        body.add(pc)
        flow = transfer(pc, code[pc])
        if flow is None:
            todo.append(pc + 4)
            continue
        kind, target, delay, cont = flow
        if delay != "none":
            if pc + 4 not in code:
                edges.append((pc, "missing_slot", pc + 4, delay))
                continue
            body.add(pc + 4)
        fixed = {0x80000434: 0x80000450, 0x80095DD8: 0x80095DE0}
        # The exception helper saves its return address before the two nested calls.
        if (
            start == 0x80096344
            and pc == 0x800963F8
            and code[start] == 0x03E09021
            and code[pc] == 0x02400008
        ):
            edges.append((pc, "saved_return", None, delay))
        elif kind == "jr" and pc in fixed:
            edges.append((pc, "trampoline", fixed[pc], delay))
        elif kind == "jr" and pc in tables:
            for dest in sorted(set(tables[pc])):
                edges.append((pc, "case", dest, delay))
                if dest not in stops or dest == start:
                    todo.append(dest)
        else:
            if kind in ("branch", "jump"):
                if target not in code or target != start and target in stops:
                    kind = "tail_candidate" if kind == "jump" else "cross_branch"
                else:
                    todo.append(target)
            edges.append((pc, kind, target, delay))
        if cont:
            todo.append(pc + 8)
    return body, edges


HOISTED_TABLES = {
    0x80000AB4: 0x80000A78,
    0x8007994C: 0x8007992C,
    0x80048F14: 0x80048E18,
    0x8004A17C: 0x8004A114,
}


def switch(code, pc, data):
    """Recognize GCC bounded indexed jumps. Require a complete in-scope vector."""
    block = [code.get(pc - i * 4, 0) for i in range(1, 9)]
    load, add, hi, shift, branch, bound = block[:6]
    reg = code[pc] >> 21 & 31
    if load >> 26 != 35 or load >> 16 & 31 != reg or add & 0xFC0007FF != 0x21:
        return
    # Unguarded action dispatch and byte-indexed exception dispatch.
    # These are observed vector extents, not a proof of valid input indices.
    special = {0x80028FA4: (0x8009FA18, 25), 0x8009601C: (0x800B4320, 9)}
    if pc in special:
        base, count = special[pc]
        require(((hi & 65535) << 16) + signed(load) == base, "table base")
        entries = [data[base + 4 * i] for i in range(count)]
        require(
            all(x in code for x in entries) and data[base + 4 * count] not in code,
            "extent",
        )
        return base, entries
    if hi >> 26 == 15:
        if branch >> 26 not in (4, 20):
            branch, bound = block[5:7]
        # GCC hoisted these two limits above intervening stores/branches.
        if pc in (0x80095958, 0x8003C684):
            bound = code[0x80095924 if pc == 0x80095958 else 0x8003C628]
        base = ((hi & 65535) << 16) + signed(load)
        if not (
            hi >> 16 & 31 == add >> 21 & 31 == add >> 11 & 31 == load >> 21 & 31
            and add >> 16 & 31 == shift >> 11 & 31
        ):
            return
    else:
        # Hoisted bases require individual checks of the live register.
        if pc not in HOISTED_TABLES:
            return
        at = HOISTED_TABLES[pc]
        upper, lower = code[at], code[at + 4]
        if upper >> 26 != 15 or lower >> 26 != 9 or upper >> 16 & 31 != add >> 16 & 31:
            return
        base = ((upper & 65535) << 16) + signed(lower) + signed(load)
        shift, branch, bound = hi, block[3], block[4]
        if not branch:
            branch, bound = block[4:6]
    n = bound & 65535
    if not (
        bound >> 26 == 11
        and 1 < n <= 512
        and shift & 0xFC0007FF == 0x80
        and branch >> 26 in (4, 20)
        and branch >> 16 & 31 == 0
        and branch >> 21 & 31 == bound >> 16 & 31
        and shift >> 16 & 31 == bound >> 21 & 31
    ):
        return
    if all(base + i * 4 in data and data[base + i * 4] in code for i in range(n)):
        return base, [data[base + i * 4] for i in range(n)]


def unpack(rom, a, e, base):
    return {
        base + 4 * i: w for i, (w,) in enumerate(struct.iter_unpack(">I", rom[a:e]))
    }


def runs(values):
    spans = []
    for v in sorted(values):
        if spans and v == spans[-1][1]:
            spans[-1][1] += 4
        else:
            spans.append([v, v + 4])
    return spans


def fmt(addr):
    return "" if addr is None else f"{addr:08X}"


def detached_returns(code, owners):
    """Unclaimed restore sequences. Do not extend the preceding body to consume them."""
    found = set()
    for pc, w in code.items():
        if owners.get(pc) or w != JR_RA or pc + 4 not in code or owners.get(pc + 4):
            continue
        adjust = pc - 4 if code[pc + 4] == 0 else pc + 4
        if code.get(adjust, 0) >> 16 != 0x27BD or signed(code[adjust]) <= 0:
            continue
        last = min(adjust, pc) - 4
        pos = last
        while (
            pos in code and not owners.get(pos) and code[pos] >> 21 == 0x47D
        ):  # lw rt, n(sp)
            pos -= 4
        if pos < last and not owners.get(adjust):
            found.update(range(pos + 4, pc + 8, 4))
    return found


def slot_copy(code, pc, owners):
    """Find skipped copies of a load already executed in a branch delay slot."""
    if owners.get(pc) or code[pc] >> 26 != 35:
        return
    before = transfer(pc - 8, code.get(pc - 8, 0))
    if not before or before[0] not in ("jump", "branch") or before[3]:
        return
    for site in range(pc - 12, pc - 36, -4):
        if code.get(site + 4) != code[pc]:
            continue
        branch = transfer(site, code.get(site, 0))
        if (
            branch
            and branch[:2] == ("branch", pc + 4)
            and owners.get(site, set())
            & owners.get(pc - 8, set())
            & owners.get(pc + 4, set())
        ):
            return site


def clone_entry(code, site):
    """Recognize contiguous a1 setup with a side-effect-free a0 delay slot."""
    if code.get(site) != 0x0C00A0C3 or code.get(site + 4, 0) >> 16 != 0x2404:
        return None
    hi, lo = code.get(site - 8, 0), code.get(site - 4, 0)
    if hi >> 16 == 0x3C05 and lo >> 16 == 0x24A5:
        return ((hi & 65535) << 16) + signed(lo)


def clone_setup(code, site, joins):
    """Recover scheduled a1 constants in one linear predecessor, including the slot.

    Restrict new evidence to instructions with no alternate direct entry and
    a simple chain of GPR definitions. The type argument can remain dynamic.
    """
    if code.get(site) != 0x0C00A0C3 or site in joins or site + 4 in joins:
        return None
    values = {}
    start = site + 4
    for pc in range(site - 4, site - 52, -4):
        if pc not in code:
            break
        edge = transfer(pc, code[pc])
        if edge:
            # Don't carry a definition out of a call or annulled slot.
            if edge[2] != "none":
                start = pc + 8
            break
        start = pc
        if pc in joins:
            break
    if start < site and transfer(start - 4, code.get(start - 4, 0)):
        start += 4
    for pc in [*range(start, site, 4), site + 4]:
        if pc not in code or transfer(pc, code[pc]):
            return None
        w = code[pc]
        op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
        if op == 15:
            values[rt] = (w & 65535) << 16
        elif op in (9, 13) and (rs == 0 or rs in values):
            base = values[rs] if rs else 0
            values[rt] = ((base + signed(w)) & 0xFFFFFFFF if op == 9 else base | (w & 65535))
        elif op == 0 and w & 63 in (33, 37) and rt == 0 and rs in values:
            values[(w >> 11) & 31] = values[rs]
        else:
            ins = rz.Instruction(w)
            if not ins.isValid():
                return None
            if ins.modifiesRd():
                values.pop((w >> 11) & 31, None)
            if ins.modifiesRt():
                values.pop(rt, None)
            if ins.modifiesRs():
                values.pop(rs, None)
        values.pop(0, None)
    if 5 in values:
        return values[5], hex(values[4]) if 4 in values else "dynamic"


def census(rom, ghidra=None):
    OUT.mkdir(exist_ok=True)
    items = audit(rom)
    regions = layout()[0]
    text, data, tables, sources = {}, {}, defaultdict(dict), defaultdict(set)
    names, reviewed = {}, {}
    output = {
        "entries": [
            "scope\tentry\tclass\tname\tevidence\tbytes\tshared_bytes\tranges\topen_edges"
        ],
        "flow": ["scope\tentry\tsite\tkind\ttarget\tdelay"],
        "ownership": ["scope\tstart\tend\tclass\towners"],
        "process_entries": ["scope\tsite\ttype\towner\tentry"],
        "slot_copies": ["scope\tcopy\tbranch\tslot"],
        "post_return": [
            "scope\tentry\tbytes\tshared_bytes\tcalls\treturns\topen_edges"
        ],
        "switches": ["scope\tsite\ttable\tcount\tunique"],
    }

    def emit(file, *values):
        output[file].append("\t".join(map(str, values)))

    for r in regions:
        if r.role != "cpu":
            continue
        if r.name == "global":
            text[r.name] = unpack(rom, 0x1000, r.end, 0x80000400)
            data[r.name] = unpack(rom, 0x9B140, 0xB4FC0, DELTA + 0x9B140)
        else:
            end = next(x.end for x in regions if x.start == r.end)
            text[r.name] = unpack(rom, r.start, r.end, BASE)
            data[r.name] = unpack(rom, r.end, end, BASE + r.end - r.start)
    # The resident Fire-only dispatcher supplies these three overlay addresses.
    for i, pc in enumerate((0x802EED24, 0x802EEDD8, 0x802EEEB8)):
        hi, lo = struct.unpack_from(">II", rom, 0x80038720 + 16 * i - DELTA)
        require(
            hi == 0x3C05802F
            and lo >> 16 == 0x24A5
            and ((hi & 65535) << 16) + signed(lo) == pc,
            "Fire callback materialization",
        )
        sources["overlay_fire", pc].add("fire_dispatch")
    for pc, name in FIXED.items():
        sources["global", pc].add("system")
        names["global", pc] = name
    for row in records():
        key = row["scope"], int(row["start"], 16)
        names[key] = row["name"]
        sources[key].add(row["status"])
        if row["status"] == "match":
            reviewed[key] = int(row["end"], 16)
    for row in rows("config/context.tsv"):
        key = "global", int(row["start"], 16)
        sources[key].add("context_asm")
        reviewed[key] = key[1] + int(row["size"])
        names[key] = row["name"]
    for row in sdk_catalog():
        key = "global", int(row["start"], 16)
        require(key not in reviewed or reviewed[key] == key[1] + int(row["size"]), ("SDK extent conflict",key))
        sources[key].add("sdk_signature")
        reviewed[key] = key[1] + int(row["size"])
        names[key] = row["name"]
    for row in rows("config/wiki_pairs.tsv"):
        sources["global", int(row["n64"], 16)].add("wiki")
    for item in items:
        sources[item["owner"], item["callback"]].add("record")
    for scope, code in text.items():
        vectors = set()
        joins = {edge[1] for pc, w in code.items() if (edge := transfer(pc, w))}
        joins.update(pc for owner, pc in sources if owner == scope)

        def seed(pc, why):
            owner = "global" if pc < BASE else scope
            if pc in text[owner] and pc >= 0x80000450:
                sources[owner, pc].add(why)

        for pc, w in code.items():
            flow = transfer(pc, w)
            if flow and flow[0] in ("call", "bal"):
                seed(flow[1], flow[0])
                setup = clone_setup(code, pc, joins)
                if setup is not None:
                    entry, kind = setup
                    owner = "global" if entry < BASE else scope
                    if entry in text[owner]:
                        seed(entry, "clone_entry")
                        emit(
                            "process_entries",
                            scope,
                            fmt(pc),
                            kind,
                            owner,
                            fmt(entry),
                        )
            if flow and flow[0] == "jr":
                hit = switch(code, pc, data[scope])
                if hit:
                    base, targets = hit
                    vectors.update(range(base, base + len(targets) * 4, 4))
                    tables[scope][pc] = targets
                    emit(
                        "switches",
                        scope,
                        fmt(pc),
                        fmt(base),
                        len(targets),
                        len(set(targets)),
                    )
            if w >> 26 == 15:
                reg = w >> 16 & 31
                low = code.get(pc + 4, 0)
                if low >> 26 in (9, 13) and low >> 21 & 31 == reg:
                    seed(
                        ((w & 65535) << 16)
                        + (signed(low) if low >> 26 == 9 else low & 65535),
                        "address",
                    )
        for ptr, dest in data[scope].items():
            if ptr not in vectors:
                seed(dest, "pointer")
    # Weak evidence never splits a body reached from a stronger root.
    result, accepted = {}, set()
    graphs, coverage = {}, {}
    agenda = []
    for scope, code in text.items():
        owners, strong_words, direct_words = defaultdict(set), set(), set()
        groups = defaultdict(set)
        for (s, pc), why in sources.items():
            if s != scope:
                continue
            require(pc in code, (s, pc))
            if why & {"match", "system", "record", "sdk_signature", "context_asm"}:
                groups["confirmed"].add(pc)
            elif why & {"call", "bal", "wiki", "nonmatch", "clone_entry"}:
                groups["direct_or_documented"].add(pc)
            else:
                groups["address"].add(pc)
        # A raw 80008080 data word points at a saved-ra store, skipping
        # the preceding stack allocation immediately after a return slot.
        for pc in list(groups["address"]):
            if (
                code[pc] >> 16 == 0xAFBF
                and code.get(pc - 4, 0) >> 16 == 0x27BD
                and code.get(pc - 12) == JR_RA
            ):
                groups["address"].remove(pc)
                sources[scope, pc - 4].add("interior_pointer")
        for pc, w in code.items():
            if pc == BASE:
                groups["address"].add(pc)
                sources[scope, pc].add("text_start")
            if w >> 16 == 0x27BD and signed(w) < 0:
                groups["frame"].add(pc)
            if w == JR_RA:
                dest = pc + 8
                while dest in code and not code[dest]:
                    dest += 4
                if dest in code:
                    groups["after_return"].add(dest)
        # IDO emits a redundant li after a return. The taken branch
        # initializes t9 in its delay slot and jumps over this copy.
        duplicates = set()
        if scope == "global" and reviewed.get((scope, 0x800845D0)) == 0x80084628:
            require(
                code[0x800845F8] == code[0x80084618] == 0x24190001
                and code[0x80084610] == JR_RA
                and transfer(0x800845F4, code[0x800845F4])[1] == 0x8008461C,
                "IDO duplicate",
            )
            duplicates.add(0x80084618)
            groups["after_return"] -= duplicates
        stops, stats, edge_counts = set(), Counter(), Counter()
        for group in (
            "confirmed",
            "direct_or_documented",
            "address",
            "after_return",
            "frame",
        ):
            starts = groups[group] - stops
            if group not in ("confirmed", "direct_or_documented"):
                starts = {pc for pc in starts if pc not in owners and code[pc]}
            stops.update(starts)
            for pc in sorted(starts):
                key = scope, pc
                body, edges = walk(code, pc, stops, tables[scope])
                accepted.add(key)
                coverage[key] = body
                graphs[key] = {
                    ("global" if dest < BASE else scope, dest)
                    for _, kind, dest, _ in edges
                    if kind in ("call", "bal")
                }
                if group == "confirmed":
                    agenda.append(key)
                stats[group] += 1
                if group == "confirmed":
                    strong_words.update(body)
                if group in ("confirmed", "direct_or_documented"):
                    direct_words.update(body)
                for addr in body:
                    owners[addr].add(pc)
                for at, kind, dest, delay in edges:
                    emit("flow", scope, fmt(pc), fmt(at), kind, fmt(dest), delay)
                    edge_counts[kind] += 1
                groups[group, pc] = body, edges
        detached = detached_returns(code, owners)
        copies = set()
        for pc in code:
            site = slot_copy(code, pc, owners)
            if site is not None:
                # Review skipped IDO loads only at audited sites. Require
                # the full extent, stack offset, skip and exclusive owner.
                cases = {
                    # copy: (entry, end, branch, load, skip destination)
                    0x8007E3E0: (0x8007E31C, 0x8007E90C, 0x8007E3C0, 0x8FB90038, 0x8007E900),
                    0x800818D8: (0x800818B8, 0x80081928, 0x800818C8, 0x8FA40020, 0x80081918),
                    0x80088BD8: (0x80088B8C, 0x80088C3C, 0x80088BC8, 0x8FB00028, 0x80088C20),
                }
                case = cases.get(pc) if scope == "global" else None
                if case and reviewed.get((scope, case[0])) == case[1]:
                    entry, _, branch, load, dest = case
                    require(
                        site == branch and code[pc] == load
                        and owners[site] == owners[pc - 8] == owners[pc + 4] == {entry}
                        and transfer(pc - 8, code[pc - 8])[1] == dest,
                        ("IDO delay-slot copy", fmt(pc)),
                    )
                    duplicates.add(pc)
                else:
                    copies.add(pc)
                emit("slot_copies", scope, fmt(pc), fmt(site), fmt(site + 4))
        for pc in sorted(stops):
            (group,) = [g for g in stats if (g, pc) in groups]
            body, edges = groups[group, pc]
            key = scope, pc
            if key in reviewed:
                extent = set(range(pc, reviewed[key], 4))
                # The assembly exception handler wraps its own helper.
                nested = {a for a in extent - body if key == EXCEPTION_HANDLER and owners[a]
                          and all(pc < o < reviewed[key] for o in owners[a])}
                require(
                    body <= extent and extent - body <= detached | duplicates | nested,
                    ("reviewed extent", key),
                )
            unresolved = sum(
                k
                in (
                    "boundary",
                    "jr",
                    "jalr",
                    "tail_candidate",
                    "cross_branch",
                    "missing_slot",
                )
                for _, k, _, _ in edges
            )
            if group == "after_return":
                emit(
                    "post_return",
                    scope,
                    fmt(pc),
                    len(body) * 4,
                    4 * sum(len(owners[a]) > 1 for a in body),
                    sum(k in ("call", "jalr", "bal") for _, k, _, _ in edges),
                    sum(k in ("return", "saved_return") for _, k, _, _ in edges),
                    unresolved,
                )
            emit(
                "entries",
                scope,
                fmt(pc),
                group,
                names.get(key, ""),
                ",".join(sorted(sources[key])),
                len(body) * 4,
                4 * sum(len(owners[a]) > 1 for a in body),
                ",".join(fmt(a) + "-" + fmt(b) for a, b in runs(body)),
                unresolved,
            )
        classes, counts = {}, Counter()
        for pc, w in code.items():
            if pc < 0x80000450 and pc >= 0x8000043C:
                kind = "startup_alignment"
            elif pc in copies:
                kind = "slot_copy_candidate"
            elif pc in duplicates:
                require(not owners[pc], "reachable duplicate")
                kind = "detached_duplicate"
            elif pc in detached:
                kind = "detached_return"
            elif len(owners[pc]) > 1:
                kind = "shared"
            elif pc in strong_words:
                kind = "confirmed_root_flow"
            elif pc in direct_words:
                kind = "direct_root_flow"
            elif owners[pc]:
                kind = "weak_flow"
            else:
                kind = "unresolved" if w else "zero_candidate"
            counts[kind] += 4
            classes[pc] = kind, tuple(sorted(owners[pc]))
        start = min(code)
        for pc in range(start + 4, max(code) + 8, 4):
            if classes.get(pc) != classes[start]:
                kind, entries = classes[start]
                emit(
                    "ownership",
                    scope,
                    fmt(start),
                    fmt(pc),
                    kind,
                    ",".join(map(fmt, entries)),
                )
                start = pc
        result[scope] = dict(
            entries=stats,
            bytes=counts,
            edges=edge_counts,
            strong=len(strong_words) * 4,
            direct=len(direct_words) * 4,
        )
    linked = set()
    while agenda:
        key = agenda.pop()
        if key not in linked and key in graphs:
            linked.add(key)
            agenda.extend(graphs[key])
    for scope in text:
        result[scope]["linked_roots"] = sum(s == scope for s, _ in linked)
        result[scope]["linked_bytes"] = (
            len({p for key in linked if key[0] == scope for p in coverage[key]}) * 4
        )
    # Classify the known call sites by owner without turning unresolved targets into functions.
    insert = next(r for r in records() if r["name"] == "inventory_insert")
    sites = [
        line.split("\t")
        for line in output["flow"][1:]
        if line.split("\t")[3:5] == ["call", insert["start"]]
    ]
    require(
        len(sites) == 19 and all((s, int(pc, 16)) in names for s, pc, *_ in sites),
        "review callers of inventory_insert",
    )
    for key, lines in output.items():
        (OUT / (key + ".tsv")).write_text("\n".join(lines) + "\n")
    totals = {
        k: sum((Counter(v[k]) for v in result.values()), Counter())
        for k in ("entries", "bytes", "edges")
    }
    totals.update(
        {
            k: sum(v[k] for v in result.values())
            for k in ("strong", "direct", "linked_roots", "linked_bytes")
        }
    )
    require(
        sum(totals["bytes"].values()) == sum(len(v) * 4 for v in text.values()),
        "partition",
    )
    totals["reviewed_functions"] = len(reviewed)
    totals["reviewed_bytes"] = sum(end - key[1] for key, end in reviewed.items())
    totals["matching_outside_flow"] = sum(
        end - pc - 4 * len(coverage[scope, pc])
        for (scope, pc), end in reviewed.items()
        if "match" in sources[scope, pc]
    )
    totals["flow_bytes"] = sum(len(v) * 4 for v in text.values()) - sum(
        totals["bytes"][k]
        for k in (
            "detached_return",
            "detached_duplicate",
            "slot_copy_candidate",
            "startup_alignment",
            "unresolved",
            "zero_candidate",
        )
    )
    result["total"] = totals
    (OUT / "census.json").write_text(json.dumps(result, indent=2) + "\n")
    print(totals)
    if ghidra:
        from metadata import ingest

        labels = ingest(rom, ghidra)
        missing = [
            (s, fmt(p), n)
            for s, d in labels.items()
            for p, n in d.items()
            if (s, p) not in accepted
        ]
        (OUT / "ghidra_review.json").write_text(json.dumps(missing, indent=2) + "\n")
        print(len(missing), "Ghidra labels need review")
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    parser.add_argument("--ghidra", type=Path)
    args = parser.parse_args()
    census(read_rom(args.rom), args.ghidra)
