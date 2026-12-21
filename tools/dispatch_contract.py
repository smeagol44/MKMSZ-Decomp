"""Static census of the 80028F3C player-dispatch selector (Controller +0x6DC).

    python3 tools/dispatch_contract.py [--rom ROM] [--json]

It reads src/*.c and the generated assembly listings in build/*.s (run
`make` first). With --rom it also reads the six resident input maps and the
25-slot label vector. Nothing is written.

It reports every producer of the selector:

* C stores `->request = VALUE` (literal or expression);
* assembly half/word/byte stores at offset 0x6DC/0x6DD, with the value
  register traced back to an immediate where one is set in the same block;
* constant ids passed to the input-history dispatcher 800155C0, which stores
  `map[id]` when that value is nonzero;
* the map pointers passed to actor_set_input_map (8002B05C).

The contract check (exit status 1 on failure) requires every constant
producer and every map entry reachable by a constant id to be below 25.
"""
import argparse
import json
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))

COUNT = 25                  # label vector slots at 8009FA18
VECTOR = 0x8009FA18
MAPS = (0x8009F988, 0x8009F9A0, 0x8009F9B8, 0x8009F9D0, 0x8009F9E8, 0x8009FA00)
MAP_LEN = 12                # halfwords; ids index map[id]
SET_MAP = 0x8002B05C        # actor_set_input_map(actor, map)
INSTALL = 0x80032CD4        # install_action(controller, entry)
HISTORY = "func_800155C0"
ENTRY, END = 0x80028F3C, 0x8002B05C
WINDOW = 100              # listing lines searched back for an immediate

C_STORE = re.compile(r"(?:->|\.)request\s*=(?!=)\s*([^;]+);")
C_HISTORY = re.compile(HISTORY + r"\(\s*([^,\s]+)\s*,")
C_MAP = re.compile(r"actor_set_input_map\(([^;]*?),\s*\(int\)\s*&?\s*(\w+)\s*\)")
ASM = re.compile(r"^\s+(\w+(?:\.\w+)?)\s+(.*?)\s+#\s+([0-9A-F]{8})\s*$")


def literal(text):
    try:
        return int(text.strip(), 0)
    except ValueError:
        return None


def c_sources(root=ROOT):
    for path in sorted((root / "src").glob("*.c")):
        for n, line in enumerate(path.read_text(errors="replace").splitlines(), 1):
            yield path.relative_to(root).as_posix(), n, line


def c_census(root=ROOT):
    stores, ids, maps = [], [], []
    for name, n, line in c_sources(root):
        for m in C_STORE.finditer(line):
            stores.append(dict(where=f"{name}:{n}", text=m.group(1).strip(), value=literal(m.group(1))))
        for m in C_HISTORY.finditer(line):
            if "void " + HISTORY not in line:
                ids.append(dict(where=f"{name}:{n}", value=literal(m.group(1))))
        for m in C_MAP.finditer(line):
            sym = m.group(2)
            addr = re.search(r"([0-9A-F]{8})$", sym)
            maps.append(dict(where=f"{name}:{n}", map=sym, address=int(addr.group(1), 16) if addr else None))
    return stores, ids, maps


def asm_lines(root=ROOT):
    for path in sorted((root / "build").glob("*.s")):
        for line in path.read_text(errors="replace").splitlines():
            m = ASM.match(line)
            if m:
                ops = [o.strip() for o in m.group(2).split(",")]
                yield path.name, int(m.group(3), 16), m.group(1), ops


def target(op):
    m = re.search(r"([0-9A-Fa-f]{8})$", op)
    return int(m.group(1), 16) if m else None


def trace_immediate(block, reg):
    """Last immediate written to reg in the listing block, searching backwards.

    A heuristic over listing order: it does not follow branches, so callers
    report it as a candidate that the report confirms by inspection.
    """
    hi = None
    for _, mnem, ops in reversed(block):
        if not ops or ops[0] != reg:
            continue
        if mnem in ("addiu", "ori") and ops[1] == "$0":
            return literal(ops[2])
        if mnem == "addiu" and ops[1] == reg:
            hi = literal(ops[2])
            continue
        if mnem == "lui" and hi is not None:
            return ((literal(ops[1]) << 16) + hi) & 0xFFFFFFFF
        return None
    return None


def asm_census(root=ROOT):
    """Selector stores and actor_set_input_map arguments in the listings."""
    lines = list(asm_lines(root))
    stores, maps, calls = [], [], []
    for i, (unit, pc, mnem, ops) in enumerate(lines):
        if mnem in ("sb", "sh", "sw") and len(ops) == 2 and re.match(r"0x6D[CD]\(", ops[1]):
            block = [(p, m, o) for u, p, m, o in lines[max(0, i - WINDOW):i] if u == unit]
            value = 0 if ops[0] == "$0" else trace_immediate(block, ops[0])
            # The store may sit in the delay slot of the call it feeds.
            j = i - 1 if lines[i - 1][2] == "jal" else next(
                (k for k in range(i + 1, i + 8) if lines[k][0] == unit and lines[k][2] == "jal"), None)
            follow = target(lines[j][3][0]) if j is not None else None
            a1 = trace_immediate([(p, m, o) for u, p, m, o in lines[max(0, j - 12):j + 2]
                                  if u == unit and p != pc], "$5") if j is not None else None
            stores.append(dict(unit=unit, pc=pc, width=mnem, register=ops[0], value=value,
                               call=follow, entry=a1, consumer=ENTRY <= pc < END))
        if mnem == "jal" and target(ops[0]) == SET_MAP:
            block = [(p, m, o) for u, p, m, o in lines[max(0, i - 12):i + 2] if u == unit]
            maps.append(dict(unit=unit, pc=pc, address=trace_immediate(block, "$5")))
        if mnem == "jal" and target(ops[0]) == 0x800155C0:
            block = [(p, m, o) for u, p, m, o in lines[max(0, i - 12):i + 2] if u == unit]
            calls.append(dict(unit=unit, pc=pc, value=trace_immediate(block, "$4")))
    return stores, maps, calls


def rom_tables(rom_path):
    from label_dispatch import rom_bytes
    from layout import read_rom
    rom = read_rom(rom_path)
    maps = {a: list(struct.unpack(f">{MAP_LEN}H", rom_bytes(rom, a, 2 * MAP_LEN))) for a in MAPS}
    vector = list(struct.unpack(f">{COUNT}I", rom_bytes(rom, VECTOR, 4 * COUNT)))
    return maps, vector


def check(report):
    """Return a list of contract violations (empty when the census holds)."""
    bad = []
    for s in report["c_stores"]:
        if s["value"] is None and s["text"] != "request":
            bad.append(f"non-constant C store {s['where']}: {s['text']}")
        elif s["value"] is not None and not 0 <= s["value"] < COUNT:
            bad.append(f"C store out of range {s['where']}: {s['value']}")
    for s in report["asm_stores"]:
        if s["width"] != "sh" or s["value"] is None or not 0 <= s["value"] < COUNT \
                or not (s["consumer"] or (s["call"] == INSTALL and s["entry"] == ENTRY)):
            bad.append(f"asm store {s['pc']:08X}: {s['width']} {s['register']} value {s['value']}")
    for i in report["history_ids"] + report["asm_history_ids"]:
        if i["value"] is None or not 0 <= i["value"] < MAP_LEN:
            bad.append(f"input-history id {i.get('where') or format(i['pc'], '08X')}: {i['value']}")
    for m in report["c_maps"] + report["asm_maps"]:
        if m["address"] not in MAPS:
            bad.append(f"input map {m.get('where') or format(m['pc'], '08X')}: {m['address']}")
    for addr, values in (report.get("rom_maps") or {}).items():
        if any(v >= COUNT for v in values):
            bad.append(f"map {addr} holds {values}")
    return bad


def build(rom=None, root=ROOT):
    c_stores, ids, c_maps = c_census(root)
    a_stores, a_maps, a_ids = asm_census(root)
    report = dict(c_stores=c_stores, history_ids=ids, c_maps=c_maps,
                  asm_stores=a_stores, asm_maps=a_maps, asm_history_ids=a_ids)
    if rom:
        maps, vector = rom_tables(rom)
        report["rom_maps"] = {f"{a:08X}": v for a, v in maps.items()}
        report["vector"] = [f"{w:08X}" for w in vector]
    return report


def summary(report):
    out = []
    consts = sorted({s["value"] for s in report["c_stores"] if s["value"] is not None})
    out.append(f"C stores: {len(report['c_stores'])}; constants {consts}; "
               f"other {[s['text'] for s in report['c_stores'] if s['value'] is None]}")
    for s in report["asm_stores"]:
        entry = f"{s['entry']:08X}" if s["entry"] is not None else "?"
        call = f"{s['call']:08X}" if s["call"] is not None else "?"
        role = "dispatcher clears selector" if s["consumer"] else f"call {call}(c, {entry})"
        out.append(f"asm {s['unit']} {s['pc']:08X}: {s['width']} {s['register']} = {s['value']}; {role}")
    ids = sorted({i["value"] for i in report["history_ids"] + report["asm_history_ids"]},
                 key=lambda v: (v is None, v))
    out.append(f"input-history calls: {len(report['history_ids'])} C, "
               f"{len(report['asm_history_ids'])} asm; ids {ids}")
    used = {}
    for m in report["c_maps"] + report["asm_maps"]:
        key = f"{m['address']:08X}" if m["address"] is not None else m.get("map")
        used[key] = used.get(key, 0) + 1
    out.append(f"input maps installed: {dict(sorted(used.items()))}")
    inside = [f"{m['pc']:08X}->{m['address']:08X}" for m in report["asm_maps"]
              if ENTRY <= m["pc"] < END and m["address"] is not None]
    out.append(f"installed by the dispatcher itself: {' '.join(inside)}")
    if "rom_maps" in report:
        for a, v in report["rom_maps"].items():
            out.append(f"map {a}: {v}")
        out.append("vector: " + " ".join(report["vector"]))
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("--rom")
    p.add_argument("--json", action="store_true")
    args = p.parse_args()
    report = build(args.rom)
    if args.json:
        print(json.dumps(report, indent=1))
    else:
        print("\n".join(summary(report)))
    bad = check(report)
    for b in bad:
        print("VIOLATION", b, file=sys.stderr)
    print("contract: " + ("holds" if not bad else f"{len(bad)} violations"),
          file=sys.stderr if args.json else sys.stdout)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
