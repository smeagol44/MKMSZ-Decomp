#!/usr/bin/env python3
"""Scoped whole-function comparative triage; reports evidence, never C or binary bytes."""
import argparse
from collections import Counter
import csv
from dataclasses import dataclass
import json
from pathlib import Path
import struct
import sys

from rapidfuzz import process
from rapidfuzz.distance import Levenshtein

HERE = Path(__file__).resolve().parent
# The sibling ghidra/ directory must not shadow JPype's Java package.
sys.path[:] = [p for p in sys.path if Path(p).resolve() != HERE]
sys.path[:0] = [str(HERE / "ghidra"), str(HERE.parent / "tools")]
import psx_analysis as psx
import layout
from census import census, transfer
from ports import pickup_checks, profile

# Explicitly scoped review holds. Update with coordinator before assigning work.
HOLD = {
    ("global", int(a, 16)) for a in
    "800009AC 8006D204 80064E90 8000322C 80034458 80071498 8003C5CC 8003C2E8 8003C42C 8007AD84 800786C0 8005EF5C".split()
} | {("overlay_water", 0x802F24E8)}


# Mark's PR #35 reservation for Opus is an interval, not just an entry.
HOLD_RANGES = {"global": [(0x80056A8C, 0x80056D50), (0x80083600, 0x80084000)]}


def held(scope, pc, size=1):
    return (scope, pc) in HOLD or overlaps(pc, pc + size, HOLD_RANGES.get(scope, ()))


def scope_ps(n):
    return "resident" if n == "global" else n.removeprefix("overlay_")


def hexva(a):
    return f"{a:08X}"


@dataclass
class Feature:
    pc: int
    size: int
    tokens: str
    literals: Counter
    fields: Counter
    flow: Counter
    branches: str
    calls: tuple
    status: str


def feature(pc, words, status):
    tokens, calls, branches = [], [], []
    literals, fields, flow = Counter(), Counter(), Counter()
    for i, w in enumerate(words):
        op, rs, imm = w >> 26, (w >> 21) & 31, w & 65535
        signed = imm - 65536 if imm & 32768 else imm
        if w:
            tokens.append(chr(64 + (w & 63) if op == 0 else op - 16 if 20 <= op <= 23 else op))
        # Distinctive immediates only, ignoring high halves of addresses, stack
        # frames, branch displacements, and small ubiquitous literals.
        if op in (8, 9, 10, 11, 12, 13, 14) and rs not in (28, 29, 30) and 4 <= abs(signed) <= 0x3FFF:
            literals[(op, signed)] += 1
        if op in (32, 33, 34, 35, 36, 37, 38, 40, 41, 42, 43, 46) and rs not in (0, 28, 29, 30):
            fields[(op, signed)] += 1
        edge = transfer(pc + i * 4, w)
        if edge:
            kind, target, _, _ = edge
            if kind == "call" and target is not None:
                calls.append(target)
            elif kind in ("branch", "jump"):
                backwards = target < pc + i * 4
                flow[(kind, "back" if backwards else "forward")] += 1
                branches.append(chr((0 if kind == "branch" else 2) + int(backwards)))
            else:
                flow[(kind, "")] += 1
    return Feature(pc, len(words) * 4, "".join(tokens), literals, fields, flow, "".join(branches), tuple(calls), status)


def dice(a, b):
    total = sum(a.values()) + sum(b.values())
    return 2 * sum((a & b).values()) / total if total else None


def overlaps(start, end, intervals):
    return any(start < hi and lo < end for lo, hi in intervals)


def n64_functions(rom):
    census(rom)  # authoritative current manifest and stock digest, never frozen frontier
    regions = {r.name: r for r in layout.layout()[0] if r.role == "cpu"}
    maintained = {(r["scope"], int(r["start"], 16)): r for r in layout.rows("config/functions.tsv")}
    intervals = {}
    for (scope, start), r in maintained.items():
        intervals.setdefault(scope, []).append((start, int(r["end"], 16)))
    # SDK/context are not unresolved game work, even when not in functions.tsv.
    for file in ("sdk.tsv", "sdk_external.tsv", "context.tsv"):
        for r in layout.rows("config/" + file):
            start = int(r["start"], 16)
            intervals.setdefault("global", []).append((start, start + int(r["size"])))
    out = {s: {} for s in regions}
    for r in layout.rows("build/entries.tsv"):
        s, pc, n = r["scope"], int(r["entry"], 16), int(r["bytes"])
        row = maintained.get((s, pc))
        if row:
            n = int(row["end"], 16) - pc
            status = row["status"]
        else:
            if r["ranges"] != f"{pc:08X}-{pc+n:08X}" or r["shared_bytes"] != "0" or r["open_edges"] != "0":
                continue
            if r["class"] not in ("direct_or_documented", "confirmed"):
                continue
            status = "excluded" if overlaps(pc, pc+n, intervals.get(s, [])) or r["class"] == "confirmed" else "unresolved"
        reg = regions[s]
        offset = reg.start + pc - reg.vma
        if not (reg.start <= offset < offset+n <= reg.end) or n % 4:
            continue
        out[s][pc] = feature(pc, struct.unpack_from(f">{n//4}I", rom, offset), status)
    return out


def ps1_functions(work, scope, manifest):
    item = psx.choose(manifest, scope) or manifest["exe"]
    raw = psx.checked((work / "input" / item["file"]).read_bytes(), item)
    data = raw[2048:] if scope == "resident" else raw
    base = int(item["base"], 0)
    eligible, exact = {}, {}
    with psx.open_program(work, scope, manifest) as p:
        listing = p.getListing()
        for f in p.getFunctionManager().getFunctions(True):
            addr, body = f.getEntryPoint(), f.getBody()
            if psx.owner(addr, scope, manifest) != scope:
                continue
            pc = int(addr.getOffset())
            n = int(body.getNumAddresses())
            exact[pc] = n
            if body.getNumAddressRanges() != 1 or int(body.getMinAddress().getOffset()) != pc:
                continue
            if not (base + item.get("table_bytes", 0) <= pc < pc+n <= base+len(data)) or n % 4:
                continue
            if sum(1 for _ in listing.getInstructions(body, True)) != n//4:
                continue
            eligible[pc] = feature(pc, struct.unpack_from(f"<{n//4}I", data, pc-base), "ghidra")
    return eligible, exact


def best_two(left, right):
    seq = {pc: f.tokens for pc, f in right.items() if len(f.tokens) >= 5}
    return {pc: process.extract(f.tokens, seq, scorer=Levenshtein.normalized_similarity, limit=2)
            for pc, f in left.items() if len(f.tokens) >= 5}


def links(n, p, mapping, scope):
    """Address pairs for observed distinct direct-callee relationships."""
    keys = {("global" if a < layout.BASE else scope, a) for a in n.calls}
    return ",".join(f"{k[0]}:{hexva(k[1])}>{scope_ps(k[0])}:{hexva(mapping[k])}"
                    for k in sorted(keys) if k in mapping and mapping[k] in p.calls)


def pair_features(n, p, anchors, scope):
    mapped = Counter()
    for target in n.calls:
        t = anchors.get(("global" if target < layout.BASE else scope, target))
        if t is not None:
            mapped[t] += 1
    agreements = sum((mapped & Counter(p.calls)).values())
    return (dice(n.literals, p.literals), dice(n.fields, p.fields), dice(n.flow, p.flow),
            sum(mapped.values()), agreements)


def pairs(n64, ps1, anchors):
    out = []
    for scope, nset in n64.items():
        pset = ps1.get(scope_ps(scope), {})
        if len(pset) < 2 or len(nset) < 2:
            continue
        forward, reverse = best_two(nset, pset), best_two(pset, nset)
        for a, hits in forward.items():
            if len(hits) < 2:
                continue
            _, score, b = hits[0]
            back = reverse[b]
            if len(back) < 2 or back[0][2] != a:
                continue
            margin = score - max(hits[1][1], back[1][1])
            if score < .78 or margin < .035:
                continue
            n, p = nset[a], pset[b]
            c, m, f, mapped, agree = pair_features(n, p, anchors, scope)
            out.append(dict(scope=scope, n64=hexva(a), ps1_scope=scope_ps(scope), ps1=hexva(b),
                            n_bytes=n.size, p_bytes=p.size, status=n.status, held=held(scope, a, n.size),
                            shape=score, margin=margin, literal=c, field=m, flow=f,
                            branch_order=Levenshtein.normalized_similarity(n.branches, p.branches) if n.branches or p.branches else None,
                            n_calls=len(n.calls), p_calls=len(p.calls), anchor_calls=mapped, agree=agree))
    return out


def tier(r):
    # Strong is still a structural lead, not independently confirmed behavior.
    def good(key, threshold):
        return r[key] is not None and r[key] >= threshold
    if (r["shape"] >= .85 and r["margin"] >= .06 and good("flow", .75)
            and (good("field", .65) or good("literal", .70))
            and r["agree"] >= 1 and r["agree"] == r["anchor_calls"]):
        return "anchor_supported"
    if (r["shape"] >= .85 and r["margin"] >= .06 and good("flow", .75)
            and (good("field", .65) or good("literal", .70))
            and r["context_agree"] >= 2 and r["context_agree"] == r["context_calls"]
            and r["agree"] == r["anchor_calls"]):
        return "context_supported"
    if (r["shape"] >= .85 and r["margin"] >= .06 and good("flow", .70)
            and (good("field", .60) or good("literal", .65)) and r["agree"] == r["anchor_calls"]):
        return "structural"
    return "exploratory"


def tsv(path, data):
    if not data:
        path.write_text("")
        return
    with path.open("w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=list(data[0]), delimiter="\t", lineterminator="\n")
        writer.writeheader()
        for r in data:
            writer.writerow({k: f"{v:.4f}" if isinstance(v, float) else v for k, v in r.items()})


def validate(work, manifest, selected, ps1):
    """Query existing Ghidra projects and retain only metadata/counts, not C."""
    import pyghidra
    from ghidra.app.decompiler import DecompInterface
    results = []
    for scope in sorted({r["ps1_scope"] for r in selected}):
        with psx.open_program(work, scope, manifest) as program:
            dec = DecompInterface()
            try:
                if not dec.openProgram(program):
                    raise RuntimeError("decompiler open failed")
                for row in [r for r in selected if r["ps1_scope"] == scope]:
                    pc = int(row["ps1"], 16)
                    f = program.getFunctionManager().getFunctionAt(psx.address(program, pc))
                    description = psx.describe_function(program, f, scope, manifest, full=False)
                    xrefs = {int(r["to"]["va"], 16) for r in description["calls"]}
                    raw = set(ps1[scope][pc].calls)
                    d = dec.decompileFunction(f, 45, pyghidra.task_monitor(50))
                    ok = bool(d.decompileCompleted()) and d.getDecompiledFunction() is not None
                    high = d.getHighFunction() if ok else None
                    results.append(dict(scope=row["scope"], n64=row["n64"], ps1_scope=scope, ps1=row["ps1"],
                                        tier=row["tier"], held=row["held"], decompile_complete=ok,
                                        high_blocks=len(high.getBasicBlocks()) if high else None,
                                        database_params=len(description["parameters"]),
                                        high_params=int(high.getFunctionPrototype().getNumParams()) if high else None,
                                        signature_source=description["signature_source"],
                                        raw_direct_targets=len(raw), ghidra_call_targets=len(xrefs),
                                        direct_target_agreement=len(raw & xrefs),
                                        diagnostic_present=bool(str(d.getErrorMessage() or "").strip())))
            finally:
                dec.dispose()
    return results


def expansion_rows(scored, panel):
    """Exclude either previously occupied scoped endpoint, even if its partner changed."""
    prior_n64 = {(r["scope"], int(r["n64"], 16)) for r in panel}
    prior_ps1 = {(scope_ps(r["scope"]), int(r["ps1"], 16)) for r in panel}
    return [r for r in scored
            if (r["scope"], int(r["n64"], 16)) not in prior_n64
            and (r["ps1_scope"], int(r["ps1"], 16)) not in prior_ps1
            and not r["held"] and r["n_bytes"] >= 128
            and (r["tier"] in ("anchor_supported", "context_supported") or r["matched_c_context"])
            and r["status"] in ("match", "unresolved")]


def main():
    ap = argparse.ArgumentParser(__doc__)
    ap.add_argument("rom", type=Path)
    ap.add_argument("--work", required=True, type=Path)
    ap.add_argument("--scopes", nargs="+", default=["resident"],
                    choices=["resident", "bridge", "earth", "fire", "fortress", "prison", "temple", "water", "wind"])
    ap.add_argument("--myth", required=True, type=Path, help="pinned MythologyKombat checkout")
    ap.add_argument("--validate", type=int, default=0, help="decompile top N leads and held diagnostic examples")
    args = ap.parse_args()
    work = psx.secure_work(args.work)
    manifest = json.loads(psx.DEFAULT.read_text())
    rom = layout.read_rom(args.rom)
    n64 = n64_functions(rom)
    exe = psx.checked((work/"input"/manifest["exe"]["file"]).read_bytes(), manifest["exe"])[2048:]
    pickup_checks(rom, exe)
    overlays = {item["file"]: psx.checked((work/"input"/item["file"]).read_bytes(), item)
                for item in manifest["overlays"]}
    seeds, images = profile(args.myth, exe, overlays)
    external = {"resident": seeds}
    for item in manifest["overlays"]:
        external[item["scope"]] = images[item["file"]][1]
    panel = list(layout.rows(HERE/"panel.tsv"))
    anchors = {("global", int(r["n64"], 16)): int(r["ps1"], 16) for r in panel if r["rank"] == "oracle"}
    for r in layout.rows("config/wiki_pairs.tsv"):
        anchors["global", int(r["n64"], 16)] = int(r["ps1"], 16)
    ps1, exact = {}, {}
    for s in args.scopes:
        ps1[s], exact[s] = ps1_functions(work, s, manifest)
        print(s, len(exact[s]), len(ps1[s]), flush=True)
    scored = pairs(n64, ps1, anchors)
    # Freeze purely shape-ranked pairs. Only matched N64 C extents can supply
    # secondary inferred graph links, and they never feed back into pair ranking.
    context = {(r["scope"], int(r["n64"],16)): int(r["ps1"],16) for r in scored
               if r["status"] == "match" and r["shape"] >= .90 and r["margin"] >= .10
               and (r["flow"] or 0) >= .85 and max(r["literal"] or 0, r["field"] or 0) >= .75
               and r["agree"] == r["anchor_calls"]
               and (r["scope"], int(r["n64"],16)) not in anchors}
    print("matched context links", len(context))
    for r in scored:
        nf = n64[r["scope"]][int(r["n64"],16)]
        pf = ps1[r["ps1_scope"]][int(r["ps1"],16)]
        # Distinct secondary callees, not multiple calls to a single function.
        expected = {context[k] for a in nf.calls
                    if (k := ("global" if a < layout.BASE else r["scope"], a)) in context}
        r["context_calls"] = len(expected)
        r["context_agree"] = len(expected & set(pf.calls))
        r["myth_hint"] = pf.pc in external[r["ps1_scope"]]
        r["anchor_links"] = links(nf, pf, anchors, r["scope"])
        r["context_links"] = links(nf, pf, context, r["scope"])
    # Oracle pairs are not imposed on the shape ranking.
    by_n = {(r["scope"], r["n64"]): r for r in scored}
    panel_report = []
    for r in panel:
        s, a, b = r["scope"], int(r["n64"], 16), int(r["ps1"], 16)
        pscope = scope_ps(s)
        m = by_n.get((s, r["n64"]))
        nf, pf = n64[s].get(a), ps1.get(pscope, {}).get(b)
        panel_report.append(dict(scope=s, n64=r["n64"], ps1_scope=pscope, ps1=r["ps1"], prior_rank=r["rank"],
                                 n_status=nf.status if nf else "unbounded",
                                 ps1_entry="not_run" if pscope not in exact else "exact" if b in exact[pscope] else "not_exact",
                                 n_bytes=nf.size if nf else None, p_bytes=exact.get(pscope, {}).get(b),
                                 whole_shape=Levenshtein.normalized_similarity(nf.tokens, pf.tokens) if nf and pf else None,
                                 reciprocal="same" if m and m["ps1"] == r["ps1"] else "different" if m else "none"))
    prior = {(r["scope"], r["n64"], r["ps1"]) for r in panel}
    for r in scored:
        r["tier"] = tier(r)
        r["matched_c_context"] = (r["scope"], int(r["n64"], 16)) in context
        r["prior_panel"] = (r["scope"], r["n64"], r["ps1"]) in prior
    order = {"anchor_supported": 0, "context_supported": 1, "structural": 2, "exploratory": 3}
    backlog = sorted((r for r in scored if r["status"] == "unresolved" and not r["held"] and r["n_bytes"] > 512),
                     key=lambda r: (order[r["tier"]], -r["shape"], -r["n_bytes"], r["scope"], r["n64"]))
    tsv(work/"panel-audit.tsv", panel_report)
    tsv(work/"whole-pairs.tsv", scored)
    tsv(work/"large-backlog.tsv", backlog)
    reserved = sorted((r for r in scored if r["status"] == "unresolved" and r["held"] and r["n_bytes"] > 512),
                      key=lambda r: (r["scope"], r["n64"]))
    tsv(work/"held-backlog.tsv", reserved)
    expansion = expansion_rows(scored, panel)
    tsv(work/"expansion.tsv", expansion)
    print("new expansion rows", len(expansion), flush=True)
    if args.validate:
        selected = backlog[:args.validate]
        extra = sorted((r for r in backlog if r["tier"] == "structural" and r not in selected),
                       key=lambda r: -r["n_bytes"])[:2]
        diagnostics = [r for r in scored if r["held"] and r["scope"] == "global"
                       and r["n64"] in ("8005EF5C", "800786C0")]
        tsv(work/"validation.tsv", validate(work, manifest, selected + extra + diagnostics, ps1))
    print("population", {s: len(n64[s]) for s in n64})
    print("panel", dict(Counter((r["ps1_entry"], r["reciprocal"]) for r in panel_report)))
    print("pairs", len(scored), "backlog", len(backlog), dict(Counter(r["tier"] for r in backlog)))
    print("bytes", {k: sum(r["n_bytes"] for r in backlog if r["tier"] == k) for k in order})


if __name__ == "__main__":
    main()
