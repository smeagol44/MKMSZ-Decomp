"""Read-only boundary diagnostics for the three roadmap holds. TSV on stdout."""

import argparse
import csv
import struct
import sys

import extent
import review
from census import JR_RA, transfer
from frontier import identity, slice_at
from layout import OUT, layout, read_rom, require, rows

TARGETS = (("global", "80026B70"), ("global", "8003A2E4"), ("global", "8005D9EC"))


def candidates():
    selected = [r for r in rows("experiments/task8a_review.tsv") if identity(r) in TARGETS]
    require(sorted(map(identity, selected)) == sorted(TARGETS), "missing or duplicate hold")
    for r in selected:
        require((r["status"], r["tier"], r["accepted"], r["evidence"])
                == ("exact", "after_return", "0", "weak"), identity(r))
    return selected


def report(rom, plan):
    regions = layout()[0]
    regs = {r.name: r for r in regions}
    incoming, pointers = review.sources(rom, regions)
    slots = extent.table_slots(regs)
    stores = extent.stored_callbacks(rom, regs)
    starts, closed = extent.anchors()
    roots = {(r["scope"], int(r["entry"], 16)): r for r in rows(OUT / "entries.tsv")}

    def label(key):
        root = roots.get(key)
        return (root["evidence"] or root["class"]) if root else "-"

    def word(bank, pc):
        reg = regs[bank]
        return struct.unpack_from(">I", rom, reg.start + pc - reg.vma)[0]

    for row in plan:
        scope, entry = identity(row)
        body = slice_at(rom, regs, row)
        words = [w for w, in struct.iter_unpack(">I", body)]
        pc = int(entry, 16)
        end = pc + len(body)
        key, successor = (scope, pc), (scope, end)
        root = roots.get(key)
        require(len(words) >= 2, key)

        # Match review.boundary's external-site test, retaining the site and target.
        def external(target):
            for bank, site in sorted(incoming.get((scope, target), ())):
                if bank != scope or not pc <= site < end:
                    kind = transfer(site, word(bank, site))[0]
                    yield f"{bank}/{site:08X}/{kind}"

        entry_sites = list(external(pc))
        next_sites = list(external(end))

        # A call made only by this candidate cannot corroborate its own bounds.
        def anchored(target, sites):
            if target not in starts:
                return False
            tags = roots[target]["evidence"].split(",")
            return (bool({"match", "clone_entry", "pointer"}.intersection(tags))
                    or any(site.endswith("/call") for site in sites))

        successor_anchor = anchored(successor, next_sites)
        interior = range(pc + 4, end, 4)
        conflicts = [f"{site}->{t:08X}" for t in interior for site in external(t)]
        inside = [f"{t:08X}/{label((scope, t))}" for t in interior if (scope, t) in roots]
        offsets = [f"{a:X}" for a in pointers.get(key, ()) if a not in slots]
        callbacks = [f"{s}/{a:08X}" for s, a in sorted(stores.get(key, ()))]
        previous = pc >= regs[scope].vma + 8 and word(scope, pc - 8) == JR_RA
        terminal = words[-2] == JR_RA and words.count(JR_RA) == 1

        # Keep contradictions visible even when there are positive leads.
        reasons = []
        if conflicts:
            reasons.append("interior-transfer")
        if inside:
            reasons.append("interior-root")
        if not root or root["ranges"] != f"{pc:08X}-{end:08X}":
            reasons.append("census-range-mismatch")
        if root and int(root["shared_bytes"]):
            reasons.append("shared-flow")
        if root and int(root["open_edges"]):
            reasons.append("open-edges")
        if not (entry_sites or offsets or callbacks or anchored(key, entry_sites) or
                (key in closed and previous and len(words) > 2)):
            reasons.append("no-entry-lead")
        if not terminal:
            reasons.append("no-single-terminal-return")
        if not successor_anchor:
            reasons.append("no-successor-anchor")

        yield dict(scope=scope, entry=entry, bytes=len(body), end=f"{end:08X}",
                   entry_root=label(key), incoming=",".join(entry_sites) or "-",
                   pointer_rom=",".join(offsets) or "-", store_pc=",".join(callbacks) or "-",
                   closed_predecessor=int(key in closed), previous_return=int(previous),
                   terminal_return=int(terminal), successor_root=label(successor),
                   successor_incoming=",".join(next_sites) or "-", successor_anchor=int(successor_anchor),
                   interior_transfers=",".join(conflicts) or "-", interior_roots=",".join(inside) or "-",
                   hold_reason=",".join(reasons) or "manual-review")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", help="clean Rev 0 input used for make census")
    data = list(report(read_rom(parser.parse_args().rom), candidates()))
    writer = csv.DictWriter(sys.stdout, fieldnames=list(data[0]), delimiter="\t", lineterminator="\n")
    writer.writeheader()
    writer.writerows(data)


if __name__ == "__main__":
    main()
