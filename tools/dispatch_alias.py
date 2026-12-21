"""Whole-ROM scan of recognized store forms that reach the 80028F3C selector,
beyond the textual census of tools/dispatch_contract.py.

    python3 tools/dispatch_alias.py --rom ROM [--json]

The direct census matches `->request = K` in C and `sh` at +0x6DC in the
assembly listings. This tool disassembles every code word of the stock ROM
(the ranges of config/functions.tsv plus every instruction in the build/*.s
listings, so matched C and remaining assembly are treated alike) and reports:

* overlap: every store of any width (sb, sh, sw, sd, swl, swr, sdl, sdr,
  swc1, sdc1, sc, scd) whose bytes can reach +0x6DC..+0x6DD of its base;
* address: every addiu/addi/daddiu/ori that adds 0x6D0..0x6DD to a register,
  or loads that value as a constant, i.e. a pointer into the record tail;
* pool: every absolute address formed by a lui pair that lands inside the
  controller pool, and every immediate equal to the record stride 0x720;
* entry: every reference to 80028F3C (jal, j, or a lui/addiu pair) with the
  function that holds it and whether that function also stores the selector;
* C text: `&...request` and literal 0x6DC offsets in src/*.c.

It fails closed (status 2) when a listing is missing or unparsed, or when a
code range can't be read from the ROM. Status 1 means a check failed: an
overlapping store that is not one of the census's direct `sh` stores, a
pointer formed into the record tail, or a pool address at the selector.

Scope: a pass is positive evidence about the recognized instruction forms
(immediate offsets, in listing order), not a complete set of writers and
not a stale-state invariant. This is still static. A pointer formed elsewhere and offset at run
time (for example a record address plus a computed index), block copies with
a runtime length and DMA into the pool are not visible to it. The geometry
section says how far a controller stack must overflow to reach the previous
record's selector; no stack depth bound is claimed.
"""
import argparse
import json
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))

import rabbitizer as rz  # noqa: E402

rz.config.pseudos_enablePseudos = False

from dispatch_contract import CensusError, asm_census, asm_lines, c_census, c_sources, cpu_units  # noqa: E402

FIELD = (0x6DC, 0x6DE)               # selector halfword within a Controller
TAIL = (0x6D0, 0x6DE)                # address formation of interest
POOL, STRIDE, RECORDS = 0x800EED80, 0x720, 65
STACK_TOP = 0x628                    # controller_clone_alloc: sp = record + 0x628
ENTRY = 0x80028F3C
WIDTH = {"sb": (0, 1), "sh": (0, 2), "sw": (0, 4), "sd": (0, 8), "sc": (0, 4), "scd": (0, 8),
         "swc1": (0, 4), "sdc1": (0, 8), "swl": (-3, 4), "swr": (-3, 4), "sdl": (-7, 8), "sdr": (-7, 8)}
ADDERS = ("addiu", "addi", "daddiu", "daddi", "ori")


def regions():
    from layout import layout
    return {r.name: r for r in layout()[0] if r.role == "cpu"}


def code_words(rom, root=ROOT, units=None):
    """(unit, pc, word, function) for every code word; fails closed."""
    units = list(units if units is not None else cpu_units())
    regs = regions()
    funcs = {}
    with open(root / "config" / "functions.tsv", encoding="utf-8") as f:
        head = f.readline().rstrip("\n").split("\t")
        for line in f:
            row = dict(zip(head, line.rstrip("\n").split("\t")))
            if row["scope"] in units:
                funcs.setdefault(row["scope"], []).append(
                    (int(row["start"], 16), int(row["end"], 16), row["name"]))
    pcs = {u: set() for u in units}
    for unit, start, end, _ in ((u, s, e, n) for u, rows in funcs.items() for s, e, n in rows):
        pcs[unit].update(range(start, end, 4))
    for name, pc, _, _ in asm_lines(root, units):
        pcs[name[:-2]].add(pc)
    out = []
    for unit in units:
        r = regs.get(unit)
        if r is None:
            raise CensusError(f"no CPU region {unit} in the layout")
        size = r.end - r.start
        names = sorted(funcs.get(unit, []))
        for pc in sorted(pcs[unit]):
            off = pc - r.vma
            if not 0 <= off <= size - 4:
                raise CensusError(f"{unit} {pc:08X} lies outside its ROM region")
            word, = struct.unpack(">I", rom[r.start + off:r.start + off + 4])
            out.append((unit, pc, word, owner(names, pc)))
    return out


def owner(rows, pc):
    for start, end, name in rows:
        if start <= pc < end:
            return name
    return None


def symbol_owner(words, root=ROOT):
    """Name assembly words after the nearest preceding code symbol of their scope."""
    code = {}
    for unit, pc, _, _ in words:
        code.setdefault(unit, set()).add(pc)
    names = {}
    for unit in code:
        path = root / "config" / ("symbols.ld" if unit == "global" else f"{unit}.ld")
        if not path.is_file():
            raise CensusError(f"missing symbol file {path}")
        for m in re.finditer(r"^(\w+)\s*=\s*0x([0-9A-Fa-f]{8});", path.read_text(), re.M):
            addr = int(m.group(2), 16)
            if addr in code[unit]:
                names.setdefault(unit, {}).setdefault(addr, m.group(1))
    out = {}
    for unit, pcs in code.items():
        table = names.get(unit, {})
        cur = None
        for pc in sorted(pcs):
            cur = table.get(pc, cur)
            out[(unit, pc)] = cur
    return out


def scan(words, labels=None):
    labels = labels or {}
    overlap, address, pool, stride, entry = [], [], [], [], []
    hi = {}                                            # register -> lui value (per unit, linear)
    last_unit = None
    for unit, pc, word, func in words:
        if unit != last_unit:
            hi, last_unit = {}, unit
        func = func or labels.get((unit, pc))
        ins = rz.Instruction(word, vram=pc)
        op = ins.getOpcodeName()
        imm = ins.getProcessedImmediate() if ins.isIType() and not ins.isBranch() else None
        where = dict(unit=unit, pc=pc, function=func, text=" ".join(ins.disassemble().split()))
        if op in WIDTH and imm is not None:
            lo, n = WIDTH[op]
            if imm + lo < FIELD[1] and imm + n > FIELD[0]:
                overlap.append(where)
        if op in ADDERS and imm is not None and TAIL[0] <= (imm & 0xFFFF) < TAIL[1]:
            address.append(where)
        if imm is not None and (imm & 0xFFFF) == STRIDE and op not in WIDTH and not ins.doesLoad():
            stride.append(where)
        if op == "lui":
            hi[ins.rt.value] = (imm & 0xFFFF) << 16
            continue
        if imm is not None and ins.rs.value in hi:
            full = (hi[ins.rs.value] + (imm if op != "ori" else imm & 0xFFFF)) & 0xFFFFFFFF
            if POOL <= full < POOL + STRIDE * RECORDS:
                rec, field = divmod(full - POOL, STRIDE)
                pool.append(dict(where, address=full, record=rec, offset=field))
            if full == ENTRY:
                entry.append(dict(where, kind="pair"))
        if (ins.isJumpWithAddress() or ins.isFunctionCall()) and ins.isJType() \
                and ins.getInstrIndexAsVram() == ENTRY:
            entry.append(dict(where, kind=op))
        dest = ins.getDestinationGpr() if hasattr(ins, "getDestinationGpr") else None
        if dest is not None and op != "lui":
            hi.pop(dest.value, None)
    index = {(u, p): i for i, (u, p, _, _) in enumerate(words)}
    for a in address:
        a["base"] = used_as_base(words, index[(a["unit"], a["pc"])])
    return dict(overlap=overlap, address=address, pool=pool, stride=stride, entry=entry)


def used_as_base(words, i, reach=16):
    """True if the register an adder writes is used as a load/store base
    before it is overwritten, following listing order for `reach` words."""
    unit = words[i][0]
    dest = rz.Instruction(words[i][2], vram=words[i][1]).getDestinationGpr()
    if dest is None:
        return False
    for u, pc, word, _ in words[i + 1:i + 1 + reach]:
        if u != unit:
            break
        ins = rz.Instruction(word, vram=pc)
        if (ins.doesLoad() or ins.doesStore()) and ins.rs.value == dest.value:
            return True
        d = ins.getDestinationGpr()
        if d is not None and d.value == dest.value:
            return False
    return True             # unknown use beyond the window counts as a base


C_ADDR = re.compile(r"&\s*[\w\[\]\.>-]*?(?:->|\.)request\b")
C_OFF = re.compile(r"0x6[dD][cCdD]\b")


def c_text(root=ROOT):
    hits = []
    for name, n, line in c_sources(root):
        if C_ADDR.search(line) or C_OFF.search(line):
            hits.append(dict(where=f"{name}:{n}", text=line.strip()))
    return hits


def geometry():
    """Distances that a downward stack overflow would have to cover."""
    prev_field = STRIDE - FIELD[0]          # bytes below a record's base to the previous selector
    return dict(stride=STRIDE, stack_top=STACK_TOP, own_base_depth=STACK_TOP,
                previous_selector_depth=STACK_TOP + prev_field,
                note="the stack grows down from +0x628; the record's own selector is above it")


def build(rom_path, root=ROOT, units=None):
    from layout import read_rom
    rom = read_rom(rom_path)
    words = code_words(rom, root, units)
    report = scan(words, symbol_owner(words, root))
    report["words"] = len(words)
    report["c_text"] = c_text(root)
    report["geometry"] = geometry()
    report["reconcile"] = reconcile(report, root, units)
    store_funcs = {s["function"] for s in report["overlap"] if s["text"].startswith("sh ")}
    for e in report["entry"]:
        e["stores_selector"] = e["function"] in store_funcs
    return report


def reconcile(report, root=ROOT, units=None):
    """Match every ROM store at the selector to a site of the direct census.

    C stores are counted per source unit (src/<unit>.c); a unit may compile
    two census sites into one store, but it may not hold more stores than
    the census has sites. Stores outside matched C must be the census's
    assembly stores, by address."""
    rows = {}
    with open(root / "config" / "functions.tsv", encoding="utf-8") as f:
        head = f.readline().rstrip("\n").split("\t")
        for line in f:
            row = dict(zip(head, line.rstrip("\n").split("\t")))
            rows.setdefault(row["scope"], []).append((int(row["start"], 16), int(row["end"], 16), row["unit"]))
    sites = {}
    for s in c_census(root)[0]:
        name = s["where"].split(":")[0].rsplit("/", 1)[-1][:-2]
        sites[name] = sites.get(name, 0) + 1
    asm_pcs = {(st["unit"][:-2], st["pc"]) for st in asm_census(root, units)[0]}
    # Each store is classified exactly once: matched C first (a full `make asm`
    # listing also holds C functions), then assembly, then unmatched.
    stores, asm, unmatched = {}, 0, []
    for s in report["overlap"]:
        unit = owner(rows.get(s["unit"], []), s["pc"])
        if unit is not None:
            stores[unit] = stores.get(unit, 0) + 1
        elif (s["unit"], s["pc"]) in asm_pcs:
            asm += 1
        else:
            unmatched.append(f"{s['unit']} {s['pc']:08X}")
    extra = {u: (n, sites.get(u, 0)) for u, n in stores.items() if n > sites.get(u, 0)}
    merged = {u: (n, sites[u]) for u, n in stores.items() if n < sites.get(u, 0)}
    missing = sorted(u for u in sites if u not in stores)
    return dict(c_units=len(stores), c_stores=sum(stores.values()), census_sites=sum(sites.values()),
                asm_stores=asm, total=len(report["overlap"]),
                extra=extra, merged=merged, missing=missing, unmatched=unmatched)


def check(report):
    bad = []
    if not report.get("words"):
        bad.append("no code words scanned")
    for s in report["overlap"]:
        if not re.match(r"(sh|lhu?) ", s["text"]) or "0x6DC(" not in s["text"]:
            bad.append(f"store reaching the selector {s['unit']} {s['pc']:08X}: {s['text']}")
    for a in (a for a in report["address"] if a["base"]):
        bad.append(f"pointer into the record tail {a['unit']} {a['pc']:08X}: {a['text']}")
    for p in report["pool"]:
        if FIELD[0] <= p["offset"] < FIELD[1]:
            bad.append(f"absolute pool address at a selector {p['unit']} {p['pc']:08X}")
    rec = report.get("reconcile")
    if rec is None:
        bad.append("census reconciliation missing")
    else:
        for u, (n, k) in rec["extra"].items():
            bad.append(f"{u}: {n} ROM stores at the selector but {k} census sites")
        for w in rec["unmatched"]:
            bad.append(f"assembly store {w} is not in the direct census")
        for u in rec["missing"]:
            bad.append(f"census site in {u} has no ROM store")
        parts = rec.get("c_stores", 0) + rec.get("asm_stores", 0) + len(rec["unmatched"])
        if parts != rec.get("total", len(report["overlap"])) or rec.get("total", 0) != len(report["overlap"]):
            bad.append(f"store categories don't add up: {rec.get('c_stores')} C + {rec.get('asm_stores')} "
                       f"assembly + {len(rec['unmatched'])} unmatched != {len(report['overlap'])}")
    for h in report["c_text"]:
        bad.append(f"C text {h['where']}: {h['text']}")
    return bad


def summary(report):
    out = [f"code words scanned: {report['words']}"]
    out.append(f"stores reaching +0x6DC..+0x6DD: {len(report['overlap'])}")
    for s in report["overlap"]:
        out.append(f"  {s['unit']} {s['pc']:08X} {s['function']}: {s['text']}")
    rec = report["reconcile"]
    out.append(f"  reconciled with the direct census: {rec['c_stores']} stores in {rec['c_units']} C units "
               f"for {rec['census_sites']} C sites, {rec['asm_stores']} assembly stores; "
               f"merged {rec['merged']}; extra {rec['extra']}; unmatched {rec['unmatched']}")
    out.append(f"pointers formed into +0x6D0..+0x6DD: {len(report['address'])}")
    for a in report["address"]:
        use = "used as a memory base" if a["base"] else "arithmetic only, not a base"
        out.append(f"  {a['unit']} {a['pc']:08X} {a['function']}: {a['text']} ({use})")
    fields = sorted({(p["offset"]) for p in report["pool"]})
    out.append(f"absolute pool references: {len(report['pool'])} at offsets "
               f"{[format(f, '#x') for f in fields]}")
    for p in report["pool"]:
        out.append(f"  {p['unit']} {p['pc']:08X} {p['function']}: record {p['record']} +{p['offset']:#x}")
    out.append(f"immediates equal to the stride 0x720: {len(report['stride'])}")
    for s in report["stride"]:
        out.append(f"  {s['unit']} {s['pc']:08X} {s['function']}: {s['text']}")
    out.append(f"references to 80028F3C: {len(report['entry'])}")
    for e in report["entry"]:
        flag = "stores selector" if e["stores_selector"] else "inherits selector"
        out.append(f"  {e['unit']} {e['pc']:08X} {e['function']}: {e['kind']}; {flag}")
    out.append(f"C text hits: {len(report['c_text'])}")
    g = report["geometry"]
    out.append(f"stack: top +{g['stack_top']:#x}, previous record's selector "
               f"{g['previous_selector_depth']:#x} bytes below the stack top")
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("--rom", required=True)
    p.add_argument("--json", action="store_true")
    args = p.parse_args()
    try:
        report = build(args.rom)
    except (CensusError, OSError) as e:
        print(f"dispatch_alias: {e}", file=sys.stderr)
        return 2
    print(json.dumps(report, indent=1) if args.json else "\n".join(summary(report)))
    bad = check(report)
    for b in bad:
        print("FAIL", b, file=sys.stderr)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
