"""Disjoint N64 research inventory. No admission decision or new coverage."""

import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path

from census import census
from clone_uses import scan
from external_sdk import catalog
from frontier import identity, write
from held_boundaries import report as boundary_report
from layout import BASE, OUT, layout, read_rom, require, rows
from native import records
from restarts import report as restart_report

# Review annotations, never promotion rules. Scope is part of every key.
NOTES = {
    ("global", "80025ED4"): "reserved:task14",
    ("global", "80056A8C"): "reserved:omega2",
    ("global", "8002BADC"): "compiler+clone:omega13-collision",
    ("global", "80059D6C"): "compiler+owner:omega13-ice",
    ("global", "80044CB4"): "partner:omega12-contacts",
    ("global", "80047E10"): "partner:omega12-contacts",
    ("global", "80036964"): "replacement-actor:omega10-combat",
    ("global", "800304C0"): "allocation:omega13-animation",
    ("global", "80045A0C"): "partner:omega13-lifetime",
    ("global", "80060A3C"): "allocation:omega13-companions",
    ("overlay_earth", "802EF3F0"): "allocation:omega13-stages",
    ("overlay_temple", "802EF6DC"): "allocation:omega13-stages",
    ("global", "8005A198"): "allocation:omega11-collision",
    ("overlay_prison", "802F0754"): "allocation:omega10-prison",
    ("global", "80073588"): "shift:omega10-resident",
    ("global", "80080ADC"): "shift:omega2-parameters",
    ("global", "80082B7C"): "shift:omega2-parameters",
    ("global", "80083694"): "capacity:omega8-edit-space",
    ("global", "80084C44"): "callback:omega8-api",
    ("global", "80056420"): "allocation:delta5",
    ("global", "80062010"): "allocation:delta5",
    ("global", "8005E1FC"): "allocation:omega13-lifetime",
    ("overlay_fire", "802EDCE0"): "capacity:omega11-fire",
    ("overlay_water", "802EFD78"): "allocation:omega11-water",
    ("overlay_wind", "802EFB68"): "division+clone:omega11-holds",
    ("global", "8006BE3C"): "allocation:omega11-holds",
    ("overlay_earth", "802ED05C"): "allocation:omega13-stages",
    ("overlay_earth", "802ED364"): "allocation:omega13-stages",
}
CONTRACTS = {"8002830C": "clone", "800245A4": "actor", "800281A0": "selector",
             "80080D40": "sound"}


def target_gap(total, exact, goal=80):
    require(isinstance(goal, int) and 1 <= goal <= 100, "invalid percentage")
    require(total % 4 == exact % 4 == 0 and 0 <= exact <= total, "invalid byte counts")
    target = ((total * goal + 399) // 400) * 4
    return target, max(0, target - exact)


def index(data):
    result = {identity(r): r for r in data}
    require(len(result) == len(data), "duplicate scoped entry")
    return result


def history(manifest, ledger):
    """Never count a past draft at a now-maintained entry a second time."""
    exact = {(r["scope"], r["start"]) for r in manifest if r["status"] == "match"}
    return {k: r for k, r in index(ledger).items() if k not in exact}


def partition(regions, ownership, manifest, sdk, context):
    """Return fixed producers and exclusively owned residual bytes per scoped root."""
    words = {}
    for region in regions:
        if region.role in ("cpu", "asm"):
            bank = "global" if region.role == "asm" else region.name
            for pc in range(region.vma, region.vma + region.end - region.start, 4):
                require((bank, pc) not in words, "overlapping mapped code")
                words[bank, pc] = "assembly" if region.role == "asm" else None

    def claim(scope, start, size, label):
        require(start % 4 == size % 4 == 0 and size > 0, "unaligned interval")
        for pc in range(start, start + size, 4):
            key = (scope, pc)
            require(key in words and words[key] is None, f"invalid claim {key}")
            words[key] = label

    for r in manifest:
        a = int(r["start"], 16)
        claim(r["scope"], a, int(r["end"], 16) - a,
              "exact" if r["status"] == "match" else "fallback")
    for r in context:
        claim("global", int(r["start"], 16), int(r["size"]), "assembly")
    for r in sdk:
        # Only the locally compiled queue function also has an external producer.
        if r["start"] == "8008ECA0" and any(
                m["scope"] == "global" and m["start"] == r["start"] and
                m["status"] == "match" and int(m["end"], 16) - int(m["start"], 16) == int(r["size"])
                for m in manifest):
            continue
        claim("global", int(r["start"], 16), int(r["size"]), "sdk")

    fixed, remaining = Counter(), Counter()
    for r in ownership:
        start, end = int(r["start"], 16), int(r["end"], 16)
        require(start < end and start % 4 == end % 4 == 0, "invalid census interval")
        for pc in range(start, end, 4):
            key = (r["scope"], pc)
            require(key in words, f"duplicate or unmapped census word {key}")
            producer = words.pop(key)
            if producer:
                fixed[producer] += 4
            elif not r["owners"]:
                fixed["unowned"] += 4
            elif "," in r["owners"]:
                fixed["shared"] += 4
            else:
                remaining[r["scope"], r["owners"]] += 4
    require(not words, "incomplete ownership partition")
    return fixed, remaining


def evidence(flow, processes, restarts):
    """Index static references by destination and enclosing caller, retaining banks."""
    registrations = {(r["scope"], r["site"]): (r["owner"], r["entry"]) for r in processes}
    sources, risks, cases = defaultdict(set), defaultdict(set), defaultdict(set)
    for r in restarts:
        if r["owner"] != "-":
            caller = r["scope"], r["caller"]
            sources[r["owner"], r["target"]].add((caller, r["site"], "restart"))
    for edge in flow:
        caller = identity(edge)
        scope, site = edge["scope"], edge["site"]
        if edge["kind"] == "case":
            cases[caller].add(site)
        if edge["kind"] not in ("call", "bal"):
            continue
        target = edge["target"]
        if target in CONTRACTS:
            risks[caller].add(CONTRACTS[target])
        dest = ("global" if int(target, 16) < BASE else scope, target)
        sources[dest].add((caller, site, "call"))
        if (scope, site) in registrations:
            sources[registrations[scope, site]].add((caller, site, "process"))
    return sources, risks, cases


def support(edges, eligible):
    return sorted(f"{bank}/{site}/{kind}" for (bank, pc), site, kind in edges
                  if (bank, pc) in eligible)


def route(entry, size, note, anchored, risks):
    if note:
        return "reserved" if note.startswith("reserved:") else "hold"
    if int(entry["shared_bytes"]) or int(entry["open_edges"]):
        return "flow-review"
    pc = int(entry["entry"], 16)
    if size != int(entry["bytes"]) or entry["ranges"] != f"{pc:08X}-{pc+size:08X}":
        return "extent-review"
    if not anchored:
        return "entry-review"
    if entry["scope"] == "global" and pc >= 0x80088D00:
        return "library-review"
    return "contract-review" if risks else "anchored"


def second_step(primary, sources):
    """Hypothetical supporting callers from the first two review groups only."""
    first = {k for k, kind in primary.items() if kind in ("anchored", "contract-review")}
    return {key: sorted({f"{bank}/{pc}" for (bank, pc), _, _ in sources.get(key, ())
                         if (bank, pc) in first})
            for key, kind in primary.items() if kind == "entry-review"}


def audit(rom, goal=80):
    snapshot = census(rom)
    require(snapshot == json.loads(Path("config/census.json").read_text()), "census drift")
    manifest = records()
    entries = index(rows(OUT / "entries.tsv"))
    fixed, remaining = partition(layout()[0], rows(OUT / "ownership.tsv"), manifest,
                                 catalog(), rows("config/context.tsv"))
    exact = {(r["scope"], r["start"]) for r in manifest if r["status"] == "match"}
    restart_report(rom)
    flow = rows(OUT / "flow.tsv")
    sources, risks, cases = evidence(flow, rows(OUT / "process_entries.tsv"),
                                     rows(OUT / "restart_sites.tsv"))
    uses = sorted(scan(rom, layout()[0], entries, flow, remaining))
    write(OUT / "clone-uses.tsv", "scope entry call result site offset delay_slot", uses)
    stores = Counter((bank, entry) for bank, entry, _, kind, *_ in uses if kind == "store")
    print("Clone sites", Counter(item[3] for item in uses))
    print("First stores", sum(stores.values()), "in", len(stores), "roots,",
          sum(remaining[k] for k in stores), "exclusive bytes,",
          sum(x[6] for x in uses if x[3] == "store"), "delay slots")
    old = history(manifest, rows("experiments/task6_baseline.tsv"))
    unlinked = history(manifest, rows("experiments/task8a_unlinked.tsv"))
    residual = history(manifest, rows("experiments/task8a_review.tsv"))
    for name, group in (("Task 6", old), ("Task 8A unlinked", unlinked), ("Task 8A review", residual)):
        stale = [key for key, r in group.items() if key not in entries or entries[key]["bytes"] != r["bytes"]]
        print(name, len(group), "prior entries without a current match,", len(stale), "missing or resized")
    holds = [r for r in residual.values() if r["accepted"] == "0"]
    boundaries = list(boundary_report(rom, holds))
    path = OUT / "prior-boundaries.tsv"
    if boundaries:
        write(path, " ".join(boundaries[0]), [r.values() for r in boundaries])
    else:
        path.unlink(missing_ok=True)
    reasons = {identity(r): r["hold_reason"] for r in boundaries}
    print("Prior held rewrites", len(holds), sum(int(r["bytes"]) for r in holds), "historical bytes")
    print("Boundary review", Counter(reasons.values()))

    # One hypothetical step only. No circular references or secondary leads
    # can make a caller appear matched, or support another secondary lead.
    notes = {**reasons, **NOTES}
    primary = {}
    for key, size in remaining.items():
        primary[key] = route(entries[key], size, notes.get(key), support(sources[key], exact), risks[key])
    conditional = second_step(primary, sources)
    candidates = []
    for key, size in sorted(remaining.items(), key=lambda p: (-p[1], p[0])):
        row, group = entries[key], primary[key]
        sites = support(sources[key], exact)
        possible = conditional.get(key, [])
        if possible and route(row, size, None, True, risks[key]) != "library-review":
            group = "conditional"
        fixed[group] += size
        prior, past = old.get(key, {}), unlinked.get(key, {})
        candidates.append((*key, size, group, notes.get(key), row["evidence"], row["open_edges"],
                           ",".join(sorted(risks[key])), stores[key], len(cases[key]), len(sites),
                           ",".join(sites), ",".join(possible), prior.get("bytes"), prior.get("best"),
                           prior.get("profile"), past.get("bytes"), past.get("result"), past.get("edits")))
    write(OUT / "remaining.tsv",
          "scope entry exclusive_bytes review note evidence open_edges contracts clone_stores switches "
          "matched_sites sites possible_callers task6_bytes task6_edits task6_profile "
          "task8a_bytes task8a_result task8a_edits", candidates)
    total = sum(fixed.values())
    require(total == 811908, "denominator drift")
    require(fixed["exact"] == sum(int(r["end"], 16) - int(r["start"], 16)
                                  for r in manifest if r["status"] == "match"), "manifest drift")
    target, delta = target_gap(total, fixed["exact"], goal)
    print("Disjoint mapped bytes", dict(sorted(fixed.items())))
    print(f"Manifest {fixed['exact']}/{total}, {goal}% threshold {target}, gap {delta}")
    first = fixed["anchored"] + fixed["contract-review"]
    print("First two review groups", first, "conditional step", fixed["conditional"],
          "combined", first + fixed["conditional"])
    print("Research inventory only. No coverage awarded.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("--goal", type=int, default=80, help="whole percent, rounded up to an instruction")
    args = parser.parse_args()
    audit(read_rom(args.rom), args.goal)
