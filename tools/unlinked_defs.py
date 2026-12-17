"""Reaching writes for one unresolved GPR in a Task 8A unlinked trial.

Call reaching_writes(goal, pc, block_pc, "s0") with the big-endian bytes
and entry used by unlinked.attempt. No ROM, draft or ledger access here.
Assume a single entry, jr ra returns and ordinary returning o32 calls.
Reject an open edge or unsupported instruction anywhere reachable.
"""

import rabbitizer as rz

from census import transfer
from divergence import GPRS, VOLATILE, analyze, effects


# Only unconditional, full GPR writes or instructions with no GPR write.
# In particular, Rabbitizer also reports destinations for movz and lwl.
PLAIN = set("""
    nop move negu not
    addu subu addiu and or xor nor andi ori xori lui slt sltu slti sltiu
    sll srl sra sllv srlv srav mult multu div divu mfhi mflo
    lb lbu lh lhu lw lwu ld sb sh sw sd
""".split())


def _step(word, pc, reg, sources):
    ins = rz.Instruction(word)
    if not ins.isValid() or ins.getOpcodeName() not in PLAIN:
        raise ValueError(f"unsupported instruction at {pc:08X}")
    return {pc} if reg in effects(word)[1] else sources


def _successors(block, reg, sources, start, end, cases):
    pc, stop = int(block["pc"], 16), int(block["end"], 16)
    kind, words = block["exit"], block["words"]
    if kind != "fall":
        if kind not in ("branch", "jump", "call", "return") and not (
                kind == "jr" and stop - 8 in cases):
            raise ValueError(f"unsupported {kind} in block {pc:08X}")
        # analyze clips a missing slot at the end of the supplied bytes.
        if len(words) < 2 or not transfer(stop - 8, words[-2]):
            raise ValueError(f"missing delay slot in block {pc:08X}")
        if not rz.Instruction(words[-2]).isValid():
            raise ValueError(f"invalid transfer at {stop - 8:08X}")
        words, slot = words[:-2], words[-1]

    for i, word in enumerate(words):
        sources = _step(word, pc + 4 * i, reg, sources)
    if kind == "fall":
        yield stop, sources
        return

    after = _step(slot, stop - 4, reg, sources)
    if kind == "return":
        return
    if kind == "jr":
        for dest in set(cases[stop - 8]):
            yield dest, after
        return
    target = int(block["target"], 16)
    if kind == "call":
        if start <= target < end:
            raise ValueError(f"intra-body call at {stop - 8:08X}")
        # The callee runs after the slot. A subsequent full write can
        # replace this uncertainty, but a bypass path cannot cancel it.
        yield stop, {"clobbered"} if reg in VOLATILE else after
        return
    yield target, after
    if block["continues"]:
        yield stop, sources if block["delay"] == "taken" else after


def reaching_writes(body: bytes, start: int, block_pc: int, register: str, *, cases=None):
    """Report possible last writes just BEFORE a reachable block's first word.

    'entry-only' means no local write, 'mixed' includes both the entry and
    local writes, 'all-written' means every modeled path has a local write.
    Writes are absolute instruction addresses. Even one site says nothing
    about the value, its inputs or C type. Edges follow the census without
    testing path feasibility. A separately targeted slot starts its own
    block only on direct entry.
    """
    end = start + len(body)
    if not body or len(body) % 4 or start % 4 or not 0 <= start < end <= 2**32:
        return dict(status="unknown", reason="invalid body or address")
    if register not in GPRS[2:26]:
        return dict(status="unknown", reason="expected a v, a, t or s register")
    reg = GPRS.index(register)
    cases = cases or {}
    try:
        blocks = {int(b["pc"], 16): b for b in analyze(body, start, cases=cases)["blocks"]}
    except ValueError as error:
        return dict(status="unknown", reason=str(error))
    incoming = {start: {"entry"}}
    todo = [start]
    # Sets only grow. Revisit a join when a new source arrives, including
    # through a back edge. Check all reachable exits even after seeing it.
    while todo:
        pc = todo.pop()
        if pc not in blocks:
            return dict(status="unknown", reason=f"out-of-body edge to {pc:08X}")
        try:
            for dest, sources in _successors(blocks[pc], reg, incoming[pc], start, end, cases):
                seen = incoming.setdefault(dest, set())
                if not sources <= seen:
                    seen.update(sources)
                    todo.append(dest)
        except ValueError as error:
            return dict(status="unknown", reason=str(error))

    if block_pc not in incoming:
        return dict(status="unknown", reason="not a reachable block entry")
    sources = incoming[block_pc]
    if "clobbered" in sources:
        return dict(status="unknown", reason="caller-clobbered register")
    writes = sorted(sources - {"entry"})
    status = "all-written"
    if "entry" in sources:
        status = "mixed" if writes else "entry-only"
    return dict(status=status, writes=writes)
