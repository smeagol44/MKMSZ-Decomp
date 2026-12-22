"""Prism III: shared engine code, platform code and a candidate seam between them.

Builds the correspondence map (prism_atlas), runs every pair on one synthetic
world (prism_pairs) and writes the ledgers in ps1/prism3. Read-only for both
media. Needs build/entries.tsv from `make census`.

  prism_report.py --rom Z64 --ps1 ZIP            write the ledgers and a summary
  prism_report.py --rom Z64 --ps1 ZIP --check    recompute and compare
  prism_report.py --rom Z64 --ps1 ZIP --controls edited and wrong partners, records, earlier pairs
"""

import argparse
from collections import Counter, defaultdict
import csv
import io
from multiprocessing import Pool
from pathlib import Path

from layout import BASE, read_rom, rows
from ports import OVR
import prism_atlas as atlas_tool
from prism_atlas import CARRIER, alignment, narrowed
import prism_pairs as pairs_tool

OUT = Path("ps1/prism3")
SMALL, WIDE = range(3), range(3, 8)        # classes use only the small synthetic inputs
DECIDE = len(SMALL)                         # verdicts are listed small inputs first
HALF = .5
ORDER = "control", "numbers", "unknown", "agree", "stopped", "unstable"
CLASSES = "same", "partial", "constants", "changed", "open", "replaced", "unpaired"


class Study:
    def __init__(self, rom, ps1):
        rom = read_rom(rom)
        self.n64 = atlas_tool.n64_functions(rom)
        self.ps1, images = atlas_tool.ps1_functions(ps1)
        self.atlas = atlas_tool.build(self.n64, self.ps1)
        self.images = pairs_tool.Images(rom, images, self.atlas)
        self.subsystem, self.standing = {}, {}
        for path in sorted(Path("config/semantics").glob("*.tsv")):
            for r in rows(path):
                key = r["scope"], int(r["start"], 16)
                self.subsystem[key], self.standing[key] = r["subsystem"], r["class"]


def worst(verdicts):
    seen = {v.result for v in verdicts}
    return next(r for r in ORDER if r in seen)


STUDY = None


def judged(images, a, b):
    """Verdicts for the small and the wide inputs. Neither set influences the other."""
    return [v for seeds in (SMALL, WIDE) for v in pairs_tool.compare(images, a, b, seeds)]


def run_pair(key):
    s = STUDY
    return key, judged(s.images, s.n64[key], s.ps1[s.atlas.pairs[key]])


def parallel(work, items):
    """Results in item order. Workers share the study through fork."""
    with Pool(4) as pool:
        return pool.map(work, items, chunksize=8)


def swaps(f):
    """A body that turns a little-endian word around: shifts by 24 both ways and both inner masks."""
    shifts = {(w & 63, w >> 6 & 31) for w in f.code if w >> 26 == 0}
    masks = {(w >> 26, w & 0xFFFF) for w in f.code}
    return (0, 24) in shifts and (2, 24) in shifts and (12, 0xFF00) in masks and (15, 0xFF) in masks


def covered(study, key, verdicts):
    """Share of the N64 body executed by those of the given inputs on which both sides agreed."""
    seen = 0
    for v in verdicts:
        if v.result == "agree":
            seen |= v.visited
    return seen.bit_count() / len(study.n64[key].code)


def classify(study, key, verdicts):
    """One class per N64 body, from the small inputs alone. The rules are in docs/campaigns/prism/prism3.md."""
    if key not in study.atlas.pairs:
        return "unpaired"
    verdicts = verdicts[:DECIDE]
    result = worst(verdicts)
    alike = study.atlas.score[key] >= CARRIER
    if (result == "agree" and any(v.complete for v in verdicts)
            and covered(study, key, verdicts) >= HALF):
        return "same"
    if not alike:
        return "replaced"
    if result == "agree":
        return "partial"                      # equal, but the runs stopped early or saw under half the body
    if swaps(study.n64[key]):
        return "open"                         # synthetic words are native on both sides, stock ones are not
    return {"numbers": "constants", "control": "changed"}.get(result, "open")


def subsystem(study, key):
    if study.n64[key].kind == "sdk":
        return "Nintendo 64 SDK"
    return study.subsystem.get(key) or ("Unclassified" if key[0] == "global" else "Unclassified, stage overlay")


def correspondences(study, runs):
    for key in sorted(study.n64):
        f, b = study.n64[key], study.atlas.pairs.get(key)
        v = runs.get(key)
        g = study.ps1.get(b)
        yield dict(
            scope=key[0], n64=f"{key[1]:08X}", name=f.name or "-", bytes=f.size,
            subsystem=subsystem(study, key), kind=classify(study, key, v),
            ps1=f"{b[1]:08X}" if b else "-", ps1_bytes=g.size if b else "-",
            evidence=study.atlas.why.get(key, "-"),
            similarity=f"{study.atlas.score[key]:.2f}" if b else "-",
            run=worst(v[:DECIDE]) if b else "-", wide=worst(v[DECIDE:]) if b else "-",
            covered=f"{covered(study, key, v[:DECIDE]):.2f}" if b else "-",
            covered_all=f"{covered(study, key, v):.2f}" if b else "-",
            returned="yes" if b and any(x.complete for x in v[:DECIDE]) else "no" if b else "-",
            entered=max(x.entered for x in v[:DECIDE]) if b else "-",
            note="little-endian data" if swaps(f) else "-")


def interfaces(study, runs):
    """Direct calls from similar bodies into `replaced` or `unpaired` ones: a candidate seam.

    Chosen by body similarity alone, so game routines are listed too. `aligned`
    counts the sites with a PS1 call at the same place. Indirect calls are not seen.
    """
    seam, sites = defaultdict(lambda: [set(), 0]), defaultdict(Counter)
    kind = {k: classify(study, k, runs.get(k)) for k in study.n64}
    for key, b in study.atlas.pairs.items():
        if study.atlas.score[key] < CARRIER:
            continue
        f, g = study.n64[key], study.ps1[b]
        partner = dict(alignment(f, g))
        for i, target in f.calls.items():
            name = (key[0] if target >= BASE else "global"), target
            if name not in study.n64 or kind[name] not in ("replaced", "unpaired"):
                continue
            entry = seam[name]
            entry[0].add(key)
            entry[1] += 1
            j = partner.get(i)
            if j in g.calls:
                t = g.calls[j]
                sites[name][(b[0] if t >= OVR else "resident"), t] += 1
    for name in sorted(seam):
        f, (callers, count) = study.n64[name], seam[name]
        best = sites[name].most_common(1)
        b = study.atlas.pairs.get(name) or (best[0][0] if best and best[0][1] * 2 > count else None)
        if kind[name] == "unpaired" and b and b in study.atlas.back:
            b = None                          # that PS1 body already belongs to another routine
        g = study.ps1.get(b)
        yield dict(scope=name[0], n64=f"{name[1]:08X}", name=f.name or "-", bytes=f.size,
                   subsystem=subsystem(study, name), kind=kind[name],
                   ps1=f"{b[1]:08X}" if b else "-", ps1_bytes=g.size if g else "-",
                   callers=len(callers), sites=count, aligned=sum(sites[name].values()))


def literals(f):
    """Numbers a body builds from its own immediates."""
    out, high = {0}, {}
    for w in f.code:
        op, rs, rt, low = w >> 26, w >> 21 & 31, w >> 16 & 31, w & 0xFFFF
        if op == 15:
            high[rt] = low << 16
            out.add(low << 16)
        elif op in (9, 13):
            base = 0 if rs == 0 else high.get(rs)
            if base is not None:
                out.add((base + atlas_tool.signed(low) if op == 9 else base | low) & 0xFFFFFFFF)
    return out


def constants(study, runs):
    """Unequal literals both platforms hand to the same callee or store in the same field."""
    found = defaultdict(set)
    for key, verdicts in runs.items():
        if study.atlas.score[key] < CARRIER:
            continue
        left, right = literals(study.n64[key]), literals(study.ps1[study.atlas.pairs[key]])
        for v in verdicts[:DECIDE]:
            for row in v.numbers:
                x, y = row[-2:]
                if x not in left or y not in right or x >> 28 == 8 or y >> 28 == 8:
                    continue                  # derived, or an address
                if row[0] == "result":
                    continue
                if row[0] == "argument":
                    where = "argument", f"{row[1]:08X}", f"a{row[2]}"
                elif row[1] == "global":
                    where = "store", f"{row[2]:08X}", "-"
                else:
                    where = "store", "record", f"+{row[3] + row[4]:X}"
                found[where + (x, y)].add(key)
    for (role, target, place, x, y), users in sorted(found.items()):
        if role == "store" and users & found.get((role, target, place, y, x), set()):
            continue                          # two halves of a word, placed in the other order
        name = study.n64.get(("global", int(target, 16)) if role == "argument" else None)
        yield dict(role=role, target=target, name=name.name if name and name.name else "-", place=place,
                   n64=number(x), ps1=number(y),
                   functions=" ".join(f"{k[0].removeprefix('overlay_')}:{k[1]:08X}" for k in sorted(users)[:4]),
                   users=len(users))


def neighbours(study):
    """Overlay routines that resident code reaches, with the overlay they belong to.

    A resident call carries only an address, and every overlay shares it. The
    PS1 call at the same site gives a second address. One overlay pairs both.
    """
    found = defaultdict(set)
    for key, b in study.atlas.pairs.items():
        if key[0] != "global" or study.atlas.score[key] < CARRIER:
            continue
        f, g = study.n64[key], study.ps1[b]
        for i, j in alignment(f, g):
            for left, right in ((f.calls, g.calls), (f.addresses, g.addresses)):
                if i in left and j in right and left[i] >= BASE and right[j] >= OVR:
                    scopes = [k for k, v in study.atlas.pairs.items() if k[1] == left[i] and v[1] == right[j]]
                    if len(scopes) == 1:
                        found[key].add(scopes[0])
    for key in sorted(found):
        for scope, start in sorted(found[key]):
            yield dict(n64=f"{key[1]:08X}", name=study.n64[key].name or "-", overlay=scope,
                       target=f"{start:08X}", target_name=study.n64[scope, start].name or "-",
                       candidates=sum(k[1] == start for k in study.n64))


def results(study):
    """Callees whose callers disagree about the width of the result, on both platforms."""
    seen = defaultdict(lambda: [Counter(), Counter(), 0, 0])
    for key, b in study.atlas.pairs.items():
        if study.atlas.score[key] < CARRIER:
            continue
        f, g = study.n64[key], study.ps1[b]
        for i, j in alignment(f, g):
            if i in f.calls and j in g.calls:
                x, y = narrowed(f, i), narrowed(g, j)
                entry = seen[(key[0] if f.calls[i] >= BASE else "global"), f.calls[i]]
                entry[0][x] += 1
                entry[1][y] += 1
                if "unseen" not in (x, y):
                    entry[2] += 1
                    entry[3] += x == y
    cut = {"u16", "s16", "u8", "s8"}
    for key in sorted(seen):
        left, right, both, same = seen[key]
        if key in study.n64 and cut & left.keys() and left["whole"]:
            show = lambda c: " ".join(f"{k}:{c[k]}" for k in sorted(c) if k != "unseen")
            yield dict(scope=key[0], n64=f"{key[1]:08X}", name=study.n64[key].name or "-",
                       n64_uses=show(left), ps1_uses=show(right) or "-", compared=both, equal=same)


def accesses(study):
    """Aligned record accesses with N64 and PS1 offset, width and direction."""
    for key, b in study.atlas.pairs.items():
        if study.atlas.score[key] < CARRIER:
            continue
        f, g = study.n64[key], study.ps1[b]
        for i, j in alignment(f, g):
            if i in f.fields and j in g.fields:
                (x, width, store), (y, other, kept) = f.fields[i], g.fields[j]
                shifted = y + pairs_tool.SHIFT
                if x in pairs_tool.CONTROLLER and shifted & ~3 == x & ~3:
                    y, moved = shifted, True
                else:
                    moved = False
                if (width, store) != (other, kept):
                    how = "different width"
                elif x == y:
                    how = "controller word, N64 minus 0x300" if moved else "same offset"
                elif width < 4 and x & ~3 == y & ~3:
                    how = "other half of the same word"
                else:
                    how = "other"
                yield key, x, y, width, store, how


def records(study):
    """Offsets of aligned record accesses, by how far the two platforms are apart."""
    return Counter(how for *_, how in accesses(study))


def halves(study):
    """Sub-word reads and writes of a word that both platforms store whole.

    The number is the same and the byte offset is not: these views follow the
    byte order of the machine, so a little-endian host needs the PS1 offset.
    """
    seen = Counter((key, x, y, width, store) for key, x, y, width, store, how in accesses(study)
                   if how == "other half of the same word")
    for (key, x, y, width, store), count in sorted(seen.items()):
        yield dict(scope=key[0], n64=f"{key[1]:08X}", name=study.n64[key].name or "-", offset=f"+{x:X}",
                   little_endian=f"+{y:X}", width=width, access="store" if store else "load", sites=count)


HELD = ("ps1/prism1/correspondences.tsv", "ps1/prism2/correspondences.tsv", "ps1/panel.tsv",
        "ps1/task3/expansion.tsv", "ps1/task3/large-backlog.tsv", "config/wiki_pairs.tsv")


def earlier(study):
    """Pairs established by earlier campaigns. None of them is an input to this map."""
    for path in HELD:
        tally, off = Counter(), []
        for r in rows(path):
            try:
                x, y = int(r["n64"], 16), int(r["ps1"], 16)
            except ValueError:
                continue
            scope = "global" if x < BASE else "overlay_" + r.get("scope", "").removeprefix("overlay_")
            if (scope, x) not in study.n64:
                tally["not an entry"] += 1
                continue
            found = study.atlas.pairs.get((scope, x))
            result = "absent" if not found else "same" if found[1] == y else "different"
            tally[result] += 1
            if result == "different":
                off.append(f"{x:08X} {y:08X} here {found[1]:08X}")
        yield path, tally, off


def number(x):
    return x - (1 << 32) if x >> 31 else x


def table(records):
    records = list(records)
    out = io.StringIO()
    w = csv.DictWriter(out, records[0].keys(), delimiter="\t", lineterminator="\n")
    w.writeheader()
    w.writerows(records)
    return out.getvalue()


LAYERS = (("Boot, display, pads and packages", 0x80000400), ("Enemy decisions", 0x80003B54),
          ("Stage start and frame loop", 0x8000D080), ("Renderer", 0x80017180),
          ("Actors, combat, scenes, menus", 0x80024520), ("Audio and libultra", 0x8007C000),
          ("Stage overlays", BASE))


def layer(record):
    """Link-order region. The bounds are where the paired share changes, not original files."""
    start = int(record["n64"], 16)
    return next(name for name, low in reversed(LAYERS) if start >= low)


def summary(records, group):
    """Bytes and routines per group and class, against every mapped N64 body."""
    count, size = defaultdict(Counter), defaultdict(Counter)
    for r in records:
        for name in (group(r), "Total"):
            count[name][r["kind"]] += 1
            size[name][r["kind"]] += r["bytes"]
    order = sorted(count, key=lambda s: (s == "Total", -sum(size[s].values())))
    for s in order:
        yield dict(group=s, functions=sum(count[s].values()), bytes=sum(size[s].values()),
                   **{c: count[s][c] for c in CLASSES}, **{c + "_bytes": size[s][c] for c in CLASSES})


def edited(key):
    s = STUDY
    return list(pairs_tool.sensitivity(s.images, s.n64[key], s.ps1[s.atlas.pairs[key]], (SMALL, WIDE)))


def shuffled(pair):
    s = STUDY
    a, b = pair
    v = judged(s.images, s.n64[a], s.ps1[s.atlas.pairs[b]])
    return all(x.result == "agree" for x in v[:DECIDE]), all(x.result == "agree" for x in v)


def controls(study, runs):
    """How often one edit is noticed, and how often a wrong partner passes.

    Measured on pairs that agree and return for all eight inputs, once with the
    small inputs that decide the class and once with all eight.
    """
    good = [k for k in sorted(runs) if all(v.result == "agree" and v.complete for v in runs[k])]
    tally = defaultdict(Counter)
    for found in parallel(edited, good):
        for kind, small, every, *_ in found:
            tally[kind].update(total=1, small=small, every=every)
    for kind, n in sorted(tally.items()):
        print(f"edited {kind:11} noticed {n['small']:4} small, {n['every']:4} all, of {n['total']}")
    pools = defaultdict(list)
    for k in good:
        pools[k[0], study.n64[k].size // 64].append(k)
    wrong = [(k, p[(i + 1) % len(p)]) for p in pools.values() if len(p) > 1 for i, k in enumerate(p)]
    passed = defaultdict(Counter)
    for (a, _), (small, every) in zip(wrong, parallel(shuffled, wrong)):
        band = "under 128 bytes" if study.n64[a].size < 128 else "128 bytes and more"
        passed[band].update(total=1, small=small, every=every)
    for band, n in sorted(passed.items()):
        print(f"wrong partner {band:18} accepted {n['small']:3} small, {n['every']:3} all, of {n['total']}")
    print("record accesses", dict(records(study)))
    for path, tally, off in earlier(study):
        print(path, dict(tally), *off, sep="  ")


def main():
    global STUDY
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--rom", required=True)
    p.add_argument("--ps1", required=True)
    p.add_argument("--check", action="store_true")
    p.add_argument("--controls", action="store_true")
    a = p.parse_args()
    STUDY = study = Study(a.rom, a.ps1)
    runs = dict(parallel(run_pair, sorted(study.atlas.pairs)))
    if a.controls:
        controls(study, runs)
        return
    records = list(correspondences(study, runs))
    files = {"correspondences.tsv": table(records), "subsystems.tsv": table(summary(records, lambda r: r["subsystem"])),
             "layers.tsv": table(summary(records, layer)),
             "interfaces.tsv": table(interfaces(study, runs)), "constants.tsv": table(constants(study, runs)),
             "results.tsv": table(results(study)), "halves.tsv": table(halves(study)), "resident-overlay.tsv": table(neighbours(study))}
    if a.check:
        stale = [n for n, text in files.items() if (OUT / n).read_text() != text]
        if stale:
            raise SystemExit("stale: " + ", ".join(stale))
        print("ledgers reproduce")
        return
    OUT.mkdir(parents=True, exist_ok=True)
    for name, text in files.items():
        (OUT / name).write_text(text)
    print(files["layers.tsv"])


if __name__ == "__main__":
    main()
