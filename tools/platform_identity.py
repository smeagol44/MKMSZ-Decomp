"""Identify unrecovered target routines that are platform code, not game code. Read-only.

Operation Delta IX. The native readiness graph (Delta VIII) classified every
reference to an address outside recovered C as "unrecovered target code",
which reads as reverse engineering still to do. Some of those addresses are
libultra and C library routines that the SDK manifests do not name yet, and
compiler runtime helpers. A host build replaces them with a platform layer or
the host runtime; nobody has to recover them as game code.

experiments/delta9/platform_identities.tsv names each such routine with a
structural rule. The rules are exact predicates over the routine's decoded
instructions (coprocessor 0 registers, cache operations, hardware register
addresses, calls), so a reviewer can check every identification against the
user's own ROM without a disassembler package:

    python3 tools/platform_identity.py --rom baserom.z64          # verify the table
    python3 tools/platform_identity.py --rom baserom.z64 --scan   # rules over every unrecovered routine

Without --rom the table is only parsed and listed. No ROM byte, instruction
or derived listing is written anywhere: the output is names, addresses and
rule verdicts. An identification is structural ("this routine reads COP0
Count and returns it"); byte equality with an SDK object is a separate,
stronger check that external_sdk.py performs for routines it can compile.
"""

import argparse
from dataclasses import dataclass
from pathlib import Path
import csv
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
TABLE = ROOT / "experiments/delta9/platform_identities.tsv"
FRONTIER = ROOT / "config/frontier_task5.tsv"
CLASSES = ("libultra", "libc", "interrupt", "runtime")

REG = ["zero", "at", "v0", "v1", "a0", "a1", "a2", "a3", "t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7",
       "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "t8", "t9", "k0", "k1", "gp", "sp", "fp", "ra"]
COP0_COUNT, COP0_STATUS = 9, 12
MI_INTR_MASK_HI = 0xA430      # MI_INTR_MASK_REG is 0xA430000C
CACHE = dict(INDEX_INVALIDATE_I=0x00, INDEX_WB_INVALIDATE_D=0x01, HIT_INVALIDATE_I=0x10,
             HIT_INVALIDATE_D=0x11, HIT_WB_INVALIDATE_D=0x15, HIT_WB_D=0x19)


@dataclass(frozen=True)
class Ins:
    """One decoded MIPS III word. Only the fields the rules need."""
    word: int
    pc: int

    @property
    def op(self): return self.word >> 26
    @property
    def rs(self): return (self.word >> 21) & 31
    @property
    def rt(self): return (self.word >> 16) & 31
    @property
    def rd(self): return (self.word >> 11) & 31
    @property
    def funct(self): return self.word & 63
    @property
    def imm(self): return self.word & 0xFFFF
    @property
    def simm(self): return self.imm - 0x10000 if self.imm & 0x8000 else self.imm

    def mnemonic(self):
        op, f = self.op, self.funct
        if self.word == 0:
            return "nop"
        if op == 0:
            return {8: "jr", 9: "jalr", 33: "addu", 35: "subu", 36: "and", 37: "or", 38: "xor", 39: "nor",
                    42: "slt", 43: "sltu", 0: "sll", 2: "srl", 3: "sra"}.get(f, f"special{f}")
        if op == 16:
            return {0: "mfc0", 4: "mtc0"}.get(self.rs, "cop0")
        return {2: "j", 3: "jal", 4: "beq", 5: "bne", 6: "blez", 7: "bgtz", 9: "addiu", 12: "andi", 13: "ori",
                14: "xori", 15: "lui", 32: "lb", 33: "lh", 35: "lw", 36: "lbu", 37: "lhu", 40: "sb", 41: "sh",
                43: "sw", 47: "cache"}.get(op, f"op{op}")

    def target(self):
        """Absolute target of j/jal."""
        return (self.pc & 0xF0000000) | ((self.word & 0x3FFFFFF) << 2)


def decode(words, start):
    return [Ins(w, start + 4 * i) for i, w in enumerate(words)]


def _m(code):
    return [i.mnemonic() for i in code]


def cop0(code, kind, reg):
    return [i for i in code if i.mnemonic() == kind and i.rd == reg]


def caches(code):
    return {i.rt for i in code if i.op == 47}


def reads(code, reg):
    """Does any instruction use register reg as a source operand before it is written?"""
    written = set()
    for i in code:
        m = i.mnemonic()
        srcs = []
        if i.op == 0:
            srcs = [i.rs, i.rt]
        elif m in ("beq", "bne"):
            srcs = [i.rs, i.rt]
        elif m in ("sw", "sh", "sb"):
            srcs = [i.rs, i.rt]
        elif m in ("blez", "bgtz", "addiu", "andi", "ori", "xori", "lw", "lh", "lhu", "lb", "lbu", "cache"):
            srcs = [i.rs]
        elif m == "mtc0":
            srcs = [i.rt]
        if reg in srcs and reg not in written:
            return True
        dest = i.rd if i.op == 0 else i.rt if m in ("addiu", "andi", "ori", "xori", "lui", "lw", "lh", "lhu",
                                                       "lb", "lbu", "mfc0") else None
        if dest is not None:
            written.add(dest)
    return False


def returns(code):
    return any(i.mnemonic() == "jr" and i.rs == 31 for i in code)


def calls(code):
    return [i.target() for i in code if i.mnemonic() == "jal"]


def lui_values(code):
    return {i.imm for i in code if i.mnemonic() == "lui"}


def stores_to_mi_mask(code):
    """sw to MI_INTR_MASK_REG through a lui 0xA430 base."""
    bases = {i.rt for i in code if i.mnemonic() == "lui" and i.imm == MI_INTR_MASK_HI}
    return any(i.mnemonic() == "sw" and i.rs in bases and i.simm == 0xC for i in code)


def loads_mi_mask(code):
    bases = {i.rt for i in code if i.mnemonic() == "lui" and i.imm == MI_INTR_MASK_HI}
    return any(i.mnemonic() == "lw" and i.rs in bases and i.simm == 0xC for i in code)


# Each rule takes the decoded routine and returns True or False. A rule states the
# routine's whole observable contract, not a byte pattern, so it survives register
# allocation differences between libultra releases but rejects any other routine.

def r_get_count(code):
    return _m(code) == ["mfc0", "jr", "nop"] and code[0].rd == COP0_COUNT and code[0].rt == 2


def r_get_int_mask(code):
    return (len(cop0(code, "mfc0", COP0_STATUS)) == 1 and not cop0(code, "mtc0", COP0_STATUS)
            and loads_mi_mask(code) and not stores_to_mi_mask(code) and not calls(code)
            and not reads(code, 4) and returns(code) and not caches(code))


def r_set_int_mask(code):
    return (len(cop0(code, "mfc0", COP0_STATUS)) == 1 and len(cop0(code, "mtc0", COP0_STATUS)) == 1
            and loads_mi_mask(code) and stores_to_mi_mask(code) and reads(code, 4)
            and not calls(code) and returns(code))


def r_disable_int(code):
    """old = Status; Status = old & ~IE; return old & IE."""
    m = _m(code)
    return (len(code) <= 8 and m[0] == "mfc0" and code[0].rd == COP0_STATUS and "mtc0" in m
            and cop0(code, "mtc0", COP0_STATUS) and any(i.mnemonic() == "andi" and i.imm == 1 and i.rt == 2
                                                       for i in code)
            and not reads(code, 4) and returns(code))


def r_restore_int(code):
    """Status |= a0."""
    m = _m(code)
    return (len(code) <= 8 and m[0] == "mfc0" and code[0].rd == COP0_STATUS and cop0(code, "mtc0", COP0_STATUS)
            and any(i.mnemonic() == "or" and 4 in (i.rs, i.rt) for i in code) and reads(code, 4)
            and returns(code) and not calls(code))


def r_inval_dcache(code):
    c = caches(code)
    return (c == {CACHE["HIT_WB_INVALIDATE_D"], CACHE["HIT_INVALIDATE_D"], CACHE["INDEX_WB_INVALIDATE_D"]}
            and reads(code, 4) and reads(code, 5) and not calls(code))


def r_inval_icache(code):
    c = caches(code)
    return c == {CACHE["HIT_INVALIDATE_I"], CACHE["INDEX_INVALIDATE_I"]} and reads(code, 4) and reads(code, 5) \
        and not calls(code)


def r_writeback_dcache(code):
    c = caches(code)
    return c == {CACHE["HIT_WB_D"], CACHE["INDEX_WB_INVALIDATE_D"]} and reads(code, 4) and reads(code, 5) \
        and not calls(code)


def r_writeback_dcache_all(code):
    return caches(code) == {CACHE["INDEX_WB_INVALIDATE_D"]} and not reads(code, 4) and not reads(code, 5) \
        and not calls(code) and len(code) <= 12


def r_sprintf(code):
    """sprintf(s, fmt, ...): spill a1-a3 into the caller's argument area, call one
    formatter with a0 = an output routine, then store a terminating zero at s + n."""
    spills = {i.rt for i in code[:4] if i.mnemonic() == "sw" and i.rs == 29 and i.simm in (4, 8, 12)}
    terminator = any(i.mnemonic() == "sb" and i.rt == 0 for i in code)
    return spills == {5, 6, 7} and len(calls(code)) == 1 and terminator and returns(code)


def r_sign_wrapped_divide(code):
    """Signed 64-bit division by sign-folding: masks bit 31 of both high words (a0, a2),
    negates operands as 64-bit pairs (xor with -1, add 1, carry with sltiu), calls an
    unsigned routine and negates the result when the signs differ."""
    signs = {i.rt for i in code if i.mnemonic() == "lui" and i.imm == 0x8000}
    tested = {r for i in code if i.mnemonic() == "and" and (i.rs in signs or i.rt in signs)
              for r in (i.rs, i.rt) if r not in signs}
    carries = sum(1 for i in code if i.op == 11 and i.imm == 1)
    return {4, 6} <= tested and carries >= 3 and calls(code) and returns(code)


def r_unsigned_divide_dispatch(code):
    """Unsigned 64-bit division front end: branch on the divisor's high word (a2) and
    tail-call one of two unsigned routines."""
    first = code[0]
    targets = {i.target() for i in code if i.mnemonic() in ("j", "jal")}
    return first.mnemonic() == "bne" and first.rs == 6 and len(targets) == 2


RULES = {
    "osGetCount": r_get_count, "osGetIntMask": r_get_int_mask, "osSetIntMask": r_set_int_mask,
    "__osDisableInt": r_disable_int, "__osRestoreInt": r_restore_int, "osInvalDCache": r_inval_dcache,
    "osInvalICache": r_inval_icache, "osWritebackDCache": r_writeback_dcache,
    "osWritebackDCacheAll": r_writeback_dcache_all, "sprintf": r_sprintf,
    "signed-divide-64": r_sign_wrapped_divide, "unsigned-divide-64": r_unsigned_divide_dispatch,
}


def rows(path):
    with open(path, newline="") as f:
        return list(csv.DictReader(f, delimiter="\t"))


def load(path=TABLE):
    """The identity table: {(scope, address int): row}."""
    out = {}
    if not Path(path).is_file():
        return out
    for r in rows(path):
        if r["class"] not in CLASSES or r["rule"] not in RULES:
            raise ValueError(f"{path}: bad class or rule in {r}")
        key = (r["scope"], int(r["address"], 16))
        if key in out:
            raise ValueError(f"{path}: duplicate {r['address']}")
        out[key] = dict(r, size=int(r["size"]))
    return out


def rom_words(rom, address, size, scope="global"):
    sys.path.insert(0, str(ROOT / "tools"))
    import layout
    regions = {x.name: x for x in layout.layout()[0]}
    region = regions[scope]
    off = region.start + address - region.vma
    return list(struct.unpack_from(f">{size // 4}I", rom, off))


def verify(rom, table):
    results = []
    for (scope, addr), r in sorted(table.items()):
        code = decode(rom_words(rom, addr, r["size"], scope), addr)
        ok = RULES[r["rule"]](code)
        # A rule must also reject every other identified routine (no rule is vacuous).
        others = [n for n, rule in RULES.items() if n != r["rule"] and rule(code)]
        results.append(dict(address=f"{addr:08X}", name=r["name"], rule=r["rule"], ok=ok, also=others))
    return results


def scan(rom):
    """Every unrecovered routine of the frontier list, tested against every rule."""
    hits = []
    for r in rows(FRONTIER):
        if r["scope"] != "global":
            continue
        addr, size = int(r["entry"], 16), int(r["bytes"])
        code = decode(rom_words(rom, addr, size), addr)
        names = [n for n, rule in RULES.items() if rule(code)]
        if names:
            hits.append(dict(address=f"{addr:08X}", size=size, rules=names))
    return hits


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--rom", help="the user's own ROM; nothing from it is written")
    ap.add_argument("--table", default=str(TABLE))
    ap.add_argument("--scan", action="store_true", help="test every unrecovered routine against every rule")
    args = ap.parse_args(argv)
    os_chdir = ROOT
    import os
    os.chdir(os_chdir)
    table = load(args.table)
    if not args.rom:
        for (scope, addr), r in sorted(table.items()):
            print(f"{scope:8s} {addr:08X} {r['size']:5d} {r['class']:9s} {r['name']:22s} rule {r['rule']}")
        print(f"{len(table)} identities; pass --rom to verify them")
        return 0
    sys.path.insert(0, str(ROOT / "tools"))
    import layout
    rom = layout.read_rom(args.rom)
    bad = 0
    for v in verify(rom, table):
        status = "ok" if v["ok"] and not v["also"] else "FAIL"
        bad += status != "ok"
        print(f"{status:4s} {v['address']} {v['name']:22s} rule {v['rule']}" +
              (f" (also matches {', '.join(v['also'])})" if v["also"] else ""))
    if args.scan:
        known = {f"{a:08X}" for _, a in table}
        for h in scan(rom):
            mark = "listed" if h["address"] in known else "NEW"
            print(f"scan {mark:6s} {h['address']} {h['size']:5d} {', '.join(h['rules'])}")
    print(f"{len(table) - bad} of {len(table)} identities verified")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
