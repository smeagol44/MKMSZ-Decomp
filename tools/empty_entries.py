"""Check why each uncalled empty return is a function of its own.

A bare `jr ra; nop` after a finished return cannot belong to the function
before it, because GCC emits one return per function. Nothing calls most of
these entries, so this tool records what else is known about them.
config/empty_entries.tsv lists runs of adjacent entries with one basis each:

  returns     PS1 has the same number of equal returns between the
              counterparts of the two functions that enclose the run
  places      PS1 has consecutive working routines in the same places. The
              run is fixed at both ends, by the counterpart of an enclosing
              function or by a called entry, and every called entry in
              between is paired with the routine in its own place
  neighbours  no PS1 counterpart. Only the enclosing functions are known

Boundaries are checked without the entries' own manifest rows. Their extents must
be free in the manifest at BEFORE, the last revision without them, between
functions that already matched there. No branch, jump or stored address in the
image may lead into an entry, except to the start of a called one, and the words
before a run must finish a return.

The counterparts come from ps1/prism3/correspondences.tsv, which was derived
from calls and code, not from these entries.

  empty_entries.py ROM [--ps1 ZIP]
"""

import argparse
import csv
import struct
import subprocess
from pathlib import Path

from layout import layout, read_rom, require, rows
from ports import PS, load_ps

CATALOG = Path("config/empty_entries.tsv")
BEFORE = "2da8c95"                      # main before Omega XVII added the rows
CODE = 0x1000, 0x80000400               # resident ROM offset and address
RETURN = 0x03E00008                     # jr ra
SLOTS = 0, 0x24024000                   # nop, or `li v0, 0x4000`
JUMPS = 2, 3
BRANCHES = {1, 4, 5, 6, 7, 20, 21, 22, 23}
LUI, ADDIU, ORI = 15, 9, 13


def catalog():
    out = []
    for r in rows(CATALOG):
        require(r["basis"] in ("returns", "places", "neighbours"), f"{r['first']}: unknown basis")
        require((r["ps1"] == "-") == (r["basis"] == "neighbours"), f"{r['first']}: PS1 address and basis disagree")
        out.append((int(r["first"], 16), int(r["count"]), None if r["ps1"] == "-" else int(r["ps1"], 16), r["basis"]))
    return out


def references(words, targets):
    """Targets named by a jump, a stored pointer or a nearby address pair."""
    found, high = set(), {}
    for i, w in enumerate(words):
        op, rs, rt, low = w >> 26, w >> 21 & 31, w >> 16 & 31, w & 0xFFFF
        if w in targets:
            found.add(w)
        if op in JUMPS and (0x80000000 | (w & 0x3FFFFFF) << 2) in targets:
            found.add(0x80000000 | (w & 0x3FFFFFF) << 2)
        if op == LUI:
            high[rt] = i, low << 16
        elif op in (ADDIU, ORI) and rs in high and i - high[rs][0] < 32:
            value = high[rs][1] + (low - 0x10000 if op == ADDIU and low & 0x8000 else low) & 0xFFFFFFFF
            if value in targets:
                found.add(value)
    return found


def enclosing(functions, first, end):
    """Functions right before and after a run, allowing alignment after it."""
    before = [s for s, e in functions.items() if first - 8 <= e <= first]
    after = [s for s in functions if end <= s < end + 16]
    require(before and after, f"{first:08X}: run is not enclosed by known functions")
    return max(before), min(after)


def earlier():
    """Resident extents that already matched before the entries had rows."""
    text = subprocess.run(["git", "show", f"{BEFORE}:config/functions.tsv"], capture_output=True, text=True, check=True).stdout
    return {int(r["start"], 16): int(r["end"], 16) for r in csv.DictReader(text.splitlines(), delimiter="\t")
            if r["scope"] == "global" and r["status"] == "match"}


def branch_targets(word, start, end):
    """Every branch target in the resident code, whatever function holds the branch."""
    found = set()
    for pc in range(start, end, 4):
        w = word(pc)
        op = w >> 26
        if op in BRANCHES or op == 17 and w >> 21 & 31 == 8:
            low = w & 0xFFFF
            found.add(pc + 4 + ((low ^ 0x8000) - 0x8000) * 4)
    return found


def boundaries(n64, words, before, runs, end):
    """Free extents with no way in. Returns (run, previous extent, next start)."""
    branched, out = branch_targets(n64, CODE[1], end), []
    for first, count, _, basis in runs:
        stop = first + 8 * count
        known = {s: e for s, e in before.items() if s < stop and e > first}
        silent = [a for a in range(first, stop, 8) if a not in known]
        require(all(s in range(first, stop, 8) and e == s + 8 for s, e in known.items()),
                f"{first:08X}: an earlier extent crosses the run")
        previous, after = enclosing({s: e for s, e in before.items() if s not in known}, first, stop)
        last = before[previous]
        require(n64(last - 8) == RETURN and not any(n64(a) for a in range(last, first, 4)),
                f"{first:08X}: the words before the run do not finish a return")
        inside = {a for a in range(first, stop, 4) if a not in known}
        require(not inside & branched, f"{first:08X}: a branch enters the run")
        require(not references(words, inside), f"{first:08X}: an address leads into the run")
        out.append((first, count, len(silent), basis, previous, last, after))
    return out


def routines(word, start, end):
    """Starts of consecutive PS1 routines, each ended by its only return."""
    out, at = [], start
    while at < end:
        out.append(at)
        while word(at) != RETURN:
            at += 4
        at += 8
    require(at == end, f"{start:08X}: PS1 routines do not end at the next counterpart")
    return out


def check(rom, exe=None):
    manifest = {int(r["start"], 16): (int(r["end"], 16), r) for r in rows("config/functions.tsv") if r["scope"] == "global"}
    functions = {start: end for start, (end, _) in manifest.items()}
    pairs = {int(r["n64"], 16): (int(r["ps1"], 16), int(r["ps1_bytes"]))
             for r in rows("ps1/prism3/correspondences.tsv") if r["scope"] == "global" and r["ps1"] != "-"}
    n64 = lambda a: struct.unpack_from(">I", rom, a - CODE[1] + CODE[0])[0]
    ps1 = exe and (lambda a: struct.unpack_from("<I", exe, a - PS)[0])
    runs, entries = catalog(), {}
    for first, count, partner, basis in runs:
        for start in range(first, first + 8 * count, 8):
            require(n64(start) == RETURN and n64(start + 4) in SLOTS, f"{start:08X}: not an empty return")
            require(functions.get(start) == start + 8, f"{start:08X}: no function of its own in the manifest")
            entries[start] = basis
        before, after = enclosing(functions, first, first + 8 * count)
        if not ps1 or basis == "neighbours":
            continue
        require(after in pairs, f"{first:08X}: next function has no counterpart")
        end = pairs[after][0]
        if basis == "returns":
            require(before in pairs and sum(pairs[before]) == partner, f"{first:08X}: previous counterpart does not end at the run")
            require(end == partner + 8 * count, f"{first:08X}: PS1 run has another length")
            for i in range(count):
                same = ps1(partner + 8 * i) == RETURN and ps1(partner + 8 * i + 4) == n64(first + 8 * i + 4)
                require(same, f"{first + 8 * i:08X}: PS1 has no equal return in this place")
        else:
            places = routines(ps1, partner, end)
            require(len(places) >= count, f"{first:08X}: PS1 has {len(places)} routines for {count} entries")
            anchors = [i for i in range(count) if first + 8 * i in pairs]
            for i in anchors:
                require(pairs[first + 8 * i][0] == places[i], f"{first + 8 * i:08X}: called entry is paired with another place")
            opens = 0 in anchors or before in pairs and sum(pairs[before]) == partner
            closes = count - 1 in anchors or len(places) == count
            require(anchors and opens and closes, f"{first:08X}: the places are not fixed at both ends")
    words = struct.unpack(f">{len(rom) // 4}I", rom[:len(rom) // 4 * 4])
    called = references(words, set(entries))
    resident = next(r for r in layout()[0] if r.role == "cpu" and r.name == "global")
    found = boundaries(n64, words, earlier(), runs, resident.vma + resident.end - resident.start)
    return entries, called, found


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    parser.add_argument("--ps1")
    args = parser.parse_args()
    entries, called, found = check(read_rom(args.rom), args.ps1 and load_ps(args.ps1)[0])
    silent = [a for a in entries if a not in called]
    print(f"empty entries: {len(entries)} in {len(catalog())} runs, {len(called)} referenced, {len(silent)} without any reference")
    print(f"free before {BEFORE} and never entered: {sum(f[2] for f in found)}")
    for first, count, unused, basis, previous, last, after in found:
        if basis == "neighbours":
            print(f"  {first:08X}-{first + 8 * count:08X} {unused} of {count}: {previous:08X} ends at {last:08X}, {after:08X} follows")
    for basis in ("returns", "places", "neighbours"):
        print(f"  {basis}: {sum(entries[a] == basis for a in silent)} unreferenced"
              + ("" if args.ps1 or basis == "neighbours" else " (PS1 side not checked)"))


if __name__ == "__main__":
    main()
