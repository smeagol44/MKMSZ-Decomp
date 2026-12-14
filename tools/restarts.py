"""Recover the constant-target form of a controller restart from stock code."""

from collections import Counter, defaultdict
from census import signed, unpack, transfer
from frontier import identity, write
from layout import BASE, OUT, layout, rows


def installed(code, site, joins):
    """Only accept a complete straight-line setup, including the jal delay slot.

    The two registers holding the controller and the new PC must stay distinct.
    Limit this recognizer to GCC's v0/a1 form. Other sequences need review.
    """
    start = site - 36
    if any(pc in joins for pc in range(start + 4, site + 8, 4)):
        return None
    if transfer(start - 4, code.get(start - 4, 0)):
        return None
    block = [code.get(pc) for pc in range(start, site + 8, 4)]
    if None in block:
        return None
    hi, lo = block[2:4]
    if hi >> 16 != 0x3C05 or lo >> 16 != 0x24A5:
        return None
    if block[:2] != [0x3C02802F, 0x8C42CE20]:  # g_current_controller
        return None
    if block[4:] != [
        0x24440008,  # a0 = &controller->entry
        0x24430620,  # restart stack (clone allocation uses +628)
        0xAC4506F0,  # retain the target
        0xAC43000C,
        0xAC430010,
        0x0C01F2E1,  # context_restart
        0xAC450008,  # install the target in the delay slot
    ]:
        return None
    target = ((hi << 16) + signed(lo)) & 0xFFFFFFFF
    return target if not target % 4 else None


def report(rom):
    entries = rows(OUT / "entries.tsv")
    roots = {identity(r): r["class"] for r in entries}
    joins = defaultdict(set)
    for scope, addr in roots:
        joins[scope].add(int(addr, 16))
    sites = []
    for edge in rows(OUT / "flow.tsv"):
        if edge["target"]:
            dest = int(edge["target"], 16)
            joins["global" if dest < BASE else edge["scope"]].add(dest)
        if edge["kind"] == "call" and edge["target"] == "8007CB84":
            sites.append((*identity(edge), int(edge["site"], 16)))
    banks = {
        r.name: unpack(rom, r.start, r.end, r.vma)
        for r in layout()[0]
        if r.role == "cpu"
    }
    evidence = []
    for scope, caller, site in sorted(sites):
        target = installed(banks[scope], site, joins[scope])
        owner = state = addr = "-"
        if target is not None:
            addr = f"{target:08X}"
            if target >= BASE and scope == "global":
                state = "bank-unknown"
            else:
                owner = "global" if target < BASE else scope
                state = roots.get(
                    (owner, addr), "unlisted" if target in banks[owner] else "outside"
                )
        evidence.append((scope, caller, f"{site:08X}", owner, addr, state))
    write(
        OUT / "restart_sites.tsv", "scope caller site owner target evidence", evidence
    )
    large = {identity(r): r for r in rows("experiments/task6_large.tsv")}
    hits = Counter((s, c) for s, c, *_ in evidence)
    known = Counter((s, c) for s, c, _, _, a, _ in evidence if a != "-")
    write(
        OUT / "restart_large.tsv",
        "scope entry bytes task6_edits calls constants",
        [
            (*k, large[k]["bytes"], large[k]["after"], hits[k], known[k])
            for k in sorted(hits.keys() & large.keys(), key=lambda k: (-known[k], k))
        ],
    )
    print(
        "Restart calls",
        len(sites),
        "constant setups",
        sum(known.values()),
        "historical large callers",
        len(hits.keys() & large.keys()),
    )


if __name__ == "__main__":
    import argparse
    from layout import read_rom

    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    report(read_rom(parser.parse_args().rom))
