"""Local result-use screen for direct controller allocations. No path or safety proof."""

import struct

import rabbitizer as rz

from census import signed, transfer
from divergence import effects
from frontier import identity
from layout import require


def first_use(words):
    """Inspect up to 16 words after the allocating call's own delay slot.

    Follow a plain register copy, stop at any other use. At most the always
    executed delay slot of the next transfer is examined. No successor paths.
    """
    aliases = {2}  # v0 on return
    slot = False
    for i, word in enumerate(words[:16]):
        ins = rz.Instruction(word)
        if not ins.isValid():
            return "unsupported", i, None, slot
        uses, defs = effects(word)
        base, rt = word >> 21 & 31, word >> 16 & 31
        edge = transfer(4 * i, word)
        if slot and edge:
            return "unsupported", i, None, slot
        if uses & aliases:
            if base in aliases and word >> 26 in (32, 33, 35, 36, 37, 40, 41, 43):
                return ("store" if word >> 26 >= 40 else "load"), i, signed(word), slot
            if word >> 26 == 0 and word & 63 in (33, 37) and 0 in (base, rt):
                aliases.update(defs)  # addu/or with zero
            else:
                return "other-use", i, None, slot
        else:
            aliases.difference_update(defs)
        if not aliases:
            return "overwritten", i, None, slot
        if slot or (edge and edge[2] != "always"):
            return "control", i, None, slot
        if edge:
            if edge[0] in ("call", "jalr", "bal"):
                link = word >> 11 & 31 if edge[0] == "jalr" else 31
                aliases.discard(link)
            slot = True
    return "limit", None, None, False


def scan(rom, regions, entries, flow, keys):
    """Do not read across a fragment boundary, shared body, or bank end."""
    by_name = {r.name: r for r in regions if r.role == "cpu"}
    for edge in flow:
        key = identity(edge)
        if key not in keys or edge["kind"] != "call" or edge["target"] != "8002830C":
            continue
        row = entries[key]
        scope, entry = key
        site = int(edge["site"], 16)
        region = by_name[scope]
        start = int(entry, 16)
        end = start + int(row["bytes"])
        if int(row["shared_bytes"]) or row["ranges"] != f"{start:08X}-{end:08X}":
            yield scope, entry, edge["site"], "extent", "", None, 0
            continue
        require(region.vma <= start <= site < end <= region.vma + region.end - region.start,
                "call outside owner")
        pos = region.start + site - region.vma
        call, = struct.unpack_from(">I", rom, pos)
        require(transfer(site, call) == ("call", 0x8002830C, "always", True), "wrong allocation site")
        size = max(0, min(64, end - site - 8))
        words = struct.unpack_from(f">{size // 4}I", rom, pos + 8) if size else ()
        kind, index, offset, slot = first_use(words)
        pc = "" if index is None else f"{site + 8 + index * 4:08X}"
        yield scope, entry, edge["site"], kind, pc, offset, int(slot)
