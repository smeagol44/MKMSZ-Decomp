"""Independent evidence for short leaf functions in the live census."""

from layout import OUT, rows
from review import JR_RA


def anchors():
    """A single closed range from a direct caller is also a usable neighbour."""
    starts, ends = set(), set()
    for r in rows(OUT / "entries.tsv"):
        tags = set(r["evidence"].split(","))
        scope, pc = r["scope"], int(r["entry"], 16)
        end = pc + int(r["bytes"])
        if not tags.intersection({"call", "clone_entry", "match", "pointer"}):
            continue
        starts.add((scope, pc))
        if (tags.intersection({"call", "clone_entry", "match"}) and
                r["ranges"] == f"{pc:08X}-{end:08X}" and
                r["shared_bytes"] == "0" and (r["open_edges"] == "0" or "match" in tags)):
            ends.add((scope, end))
    return starts, ends


def table_slots(regions):
    slots = set()
    for r in rows(OUT / "switches.tsv"):
        reg = regions[r["scope"]]
        off = reg.start + int(r["table"], 16) - reg.vma
        slots.update(range(off, off + int(r["count"]) * 4, 4))
    return slots


def leaf(key, words, pointers, starts, ends, previous):
    """No inferred starts inside runs of unreferenced returns."""
    scope, pc = key
    end = (scope, pc + 4 * len(words))
    if words[-2] != JR_RA or words.count(JR_RA) != 1 or end not in starts:
        return "weak"
    if pointers.get(key):
        return "referenced-return"
    if len(words) > 2 and key in ends and previous == JR_RA:
        return "closed-gap"
    return "weak"


def stored_callbacks(rom, regions):
    """Find address materializations stored into the observed +0x70c slot.

    The only intervening operation allowed is a jal before its delay slot.
    Require a distinct base register and a matched caller in the same bank.
    """
    import struct
    from collections import defaultdict
    from layout import BASE

    sites = defaultdict(set)
    for r in rows("config/functions.tsv"):
        if r["status"] != "match":
            continue
        reg = regions[r["scope"]]
        pc = int(r["start"], 16)
        off = reg.start + pc - reg.vma
        end = int(r["end"], 16)
        words = [w for w, in struct.iter_unpack(">I", rom[off:off + end - pc])]
        for i, high in enumerate(words[:-2]):
            rt = high >> 16 & 31
            if high >> 26 != 15 or rt in (0, 31):
                continue
            low = words[i + 1]
            if low >> 16 != (9 << 10 | rt << 5 | rt):
                continue
            j = i + 2 + (words[i + 2] >> 26 == 3)
            if j == len(words):
                continue
            store = words[j]
            if (store >> 26 == 43 and store >> 21 & 31 != rt
                    and store & 0x1FFFFF == rt << 16 | 0x70C):
                addr = ((high & 65535) << 16) + ((low & 65535) ^ 32768) - 32768
                scope = "global" if addr < BASE else reg.name
                sites[scope, addr].add((reg.name, pc + 4 * j))
    return sites
