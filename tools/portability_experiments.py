"""Run the Delta IV synthetic portability fixture against an independent oracle.

The fixture (experiments/portability) reads a synthetic big-endian image
written here. This script decodes the same image in Python, under the target
rules stated in docs/campaigns/delta/delta4.md, and compares every reported line. Hazard
variants are built with UBSan and must fail in the documented way. No game
code, ROM or private media is involved.
"""

import argparse
import json
from pathlib import Path
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
FIXTURE = ROOT / "experiments/portability/fixture.c"
BASE, SIZE, RECORD, STREAM = 0x80100000, 0x400, 0x18, 0x301
HANDLERS = {0x8002B574: lambda a, b: a + b, 0x8002B5A0: lambda a, b: a ^ b}
SANITIZE = ["-fsanitize=undefined,alignment", "-fno-sanitize-recover=all"]
STRICT = ["-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-Wcast-align=strict"]


def s32(v):
    return v - (1 << 32) if v & 0x80000000 else v


def image():
    """Five records out of address order, one partner outside the segment."""
    data = bytearray(SIZE)
    slots = [0x40, 0x100, 0x70, 0x1C0, 0xA0]   # list order
    def addr(off):
        return BASE + off
    specs = [  # kind, wait, partner slot (index, None or 'outside'), handler, value, flags
        (3, 12, 2, 0x8002B574, 1000, 0x5ABC1234),
        (7, -4, None, 0x8002B5A0, -77, 0x10000001),
        (1, 0, 0, 0x8002B574, 0x7FFF0000, 0xF0010002),
        (9, 300, "outside", 0x8002B5A0, 5, 0x00000000),
        (2, -1, 3, 0x80001234, 42, 0xFFFFFFFF),
    ]
    struct.pack_into(">I", data, 0, addr(slots[0]))
    for i, (kind, wait, partner, handler, value, flags) in enumerate(specs):
        nxt = addr(slots[i + 1]) if i + 1 < len(slots) else 0
        p = 0 if partner is None else 0x80000010 if partner == "outside" else addr(slots[partner])
        struct.pack_into(">IHhIIiI", data, slots[i], nxt, kind, wait, p, handler, value, flags)
    data[STREAM:STREAM + 16] = bytes.fromhex("0A0B0C0D 11223344 80000001 7FFFFFFE".replace(" ", ""))
    return bytes(data)


def oracle(data, pointer_bits):
    """Expected fixture output from the target rules alone."""
    def word(a, fmt=">I"):
        off = a - BASE
        if a < BASE or off + struct.calcsize(fmt) > SIZE:
            return None
        return struct.unpack_from(fmt, data, off)[0]
    out, records, faults, last = [], [], 0, 0
    a = word(BASE)
    while a:
        nxt, kind, wait, partner, handler, value, flags = struct.unpack_from(">IHhIIiI", data, a - BASE)
        pv = 0
        if partner:
            pv = word(partner + 16, ">i")
            if pv is None:
                faults, last, pv = faults + 1, partner + 16, 0
        records.append((a, kind, wait, value, pv, handler, flags))
        a = nxt
    lines = [f"host_pointer_bits {pointer_bits}"]
    def show(tag, r):
        a, kind, wait, value, pv, handler, _ = r
        run = HANDLERS.get(handler)
        result = s32(run(value, pv) & 0xFFFFFFFF) if run else 0
        return f"{tag} {a:08X} {kind} {wait} {value} {pv} {'mapped' if run else 'unmapped'} {result}"
    lines += [show("explicit", r) for r in records]
    lines += [f"explicit_records {len(records)}", f"explicit_faults {faults}", f"explicit_last_fault {last:08X}"]
    native = 32 if pointer_bits == 64 else RECORD   # an 8-byte next shifts args to 12, pads to 32
    lines += [f"overlay_size {native}", f"overlay_args_offset {12 if pointer_bits == 64 else 8}",
              "overlay_kind_matches 0"]
    lines += [show("decoded", r) for r in records]
    known = {r[0] for r in records}
    lines.append(f"decoded_unresolved {sum(1 for r in records if _partner(data, r[0]) not in known | {0})}")
    mutated = bytearray(data)
    for a, kind, wait, *_ in records:
        struct.pack_into(">h", mutated, a - BASE + 6, wait - 1)
    h = 2166136261
    for b in mutated:
        h = ((h ^ b) * 16777619) & 0xFFFFFFFF
    lines.append(f"encoded_fnv {h:08X}")
    for i in range(4):
        lines.append(f"stream {i} {struct.unpack_from('>I', data, STREAM + 4 * i)[0]:08X} 1")
    lines += ["lane_target 1", "lane_host 0"]
    flags = records[0][6]
    lines += [f"flags {flags >> 28} {flags >> 16 & 0xFFF} {flags & 0xFFFF}", "bitfield_overlay_matches 0"]
    for n in (0, 5, 31, 32, 33, 37):
        k = n & 31
        lines.append(f"shift {n} {(0x12345679 << k) & 0xFFFFFFFF:08X} {-0x12345 >> k}")
    return lines


def _partner(data, a):
    return struct.unpack_from(">I", data, a - BASE + 8)[0]


def compile_fixture(cc, out, bits, *defines, sanitize=True, run=True):
    cmd = [cc, f"-m{bits}", *STRICT, *(SANITIZE if sanitize else []), *defines,
           f"-I{FIXTURE.parent}", str(FIXTURE), "-o", str(out)]
    if not run:
        cmd = [c for c in cmd if not c.startswith("-fsanitize") and c != "-fno-sanitize-recover=all"]
        cmd[cmd.index("-o"):] = ["-fsyntax-only"]
    return subprocess.run(cmd, capture_output=True, text=True)


def experiments(cc="gcc"):
    data = image()
    result = dict(compiler=subprocess.check_output([cc, "--version"], text=True).splitlines()[0],
                  flags=STRICT + SANITIZE, scenarios={}, hazards={}, profiles={})
    with tempfile.TemporaryDirectory() as temp:
        img = Path(temp) / "image.bin"
        img.write_bytes(data)
        for bits in (64, 32):
            exe = Path(temp) / f"fixture{bits}"
            headers = subprocess.run([cc, f"-m{bits}", "-fsyntax-only", "-x", "c", "-"],
                                     input="#include <stdint.h>\n#include <stdio.h>\n", capture_output=True, text=True)
            if headers.returncode:
                result["profiles"][str(bits)] = dict(compiled=None, ran=False,
                                                     reason="host has no C library headers for this width")
                continue
            built = compile_fixture(cc, exe, bits)
            if built.returncode:
                syntax = compile_fixture(cc, exe, bits, run=False)
                result["profiles"][str(bits)] = dict(
                    compiled=syntax.returncode == 0, ran=False,
                    reason="host cannot link this width" if syntax.returncode == 0 else syntax.stderr[-600:])
                continue
            p = subprocess.run([str(exe), str(img)], capture_output=True, text=True)
            got = p.stdout.strip().split("\n")
            want = oracle(data, bits)
            diffs = [dict(line=i, got=g, want=w) for i, (g, w) in enumerate(zip(got, want)) if g != w]
            if len(got) != len(want):
                diffs.append(dict(line=min(len(got), len(want)), got=len(got), want=len(want)))
            result["profiles"][str(bits)] = dict(compiled=True, ran=True, exit=p.returncode,
                                                 sanitizer=p.stderr.strip()[:600], lines=len(got),
                                                 mismatches=diffs)
            if bits == 64:
                result["scenarios"] = summarize(got)
                # Negative control: break the byte-order rule once. Matching output
                # would mean the comparison, not the model, supplied the answer.
                ctl = Path(temp) / "control"
                b = compile_fixture(cc, ctl, bits, "-DDELTA4_MUTATE_ORDER")
                r = subprocess.run([str(ctl), str(img)], capture_output=True, text=True) if not b.returncode \
                    else None
                result["control"] = dict(compiled=not b.returncode, detected=bool(
                    r and r.stdout.strip().split("\n") != want))
                for name, define, needle in (("misaligned stream word", "-DNAIVE_STREAM", "misaligned address"),
                                             ("shift by 32 or more", "-DNAIVE_SHIFT", "shift exponent")):
                    hz = Path(temp) / ("hazard" + define)
                    b = compile_fixture(cc, hz, bits, define)
                    r = subprocess.run([str(hz), str(img)], capture_output=True, text=True) if not b.returncode \
                        else None
                    result["hazards"][name] = dict(
                        compiled=not b.returncode,
                        reproduced=bool(r and r.returncode != 0 and needle in r.stderr))
    return result


def summarize(lines):
    kv = {}
    for line in lines:
        key, _, value = line.partition(" ")
        kv.setdefault(key, []).append(value)
    one = {k: v[0] for k, v in kv.items() if len(v) == 1}
    return {
        "explicit model and decoded host records agree": kv["explicit"] == kv["decoded"],
        "records traversed": int(one["explicit_records"]),
        "out-of-segment accesses reported": int(one["explicit_faults"]),
        "unmapped function words": sum(x.split()[5] == "unmapped" for x in kv["explicit"]),
        "native overlay size": int(one["overlay_size"]),
        "native overlay byte order matches": one["overlay_kind_matches"] == "1",
        "host bit-field overlay matches target": one["bitfield_overlay_matches"] == "1",
        "host halfword lane matches target": one["lane_host"] == "1",
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--cc", default="gcc")
    parser.add_argument("-o", "--output", default="build/portability-experiments.json")
    args = parser.parse_args()
    result = experiments(args.cc)
    out = ROOT / args.output
    out.parent.mkdir(exist_ok=True)
    out.write_text(json.dumps(result, indent=1, sort_keys=True) + "\n")
    failed = False
    for bits, p in result["profiles"].items():
        if p["ran"]:
            ok = not p["mismatches"] and p["exit"] == 0 and not p["sanitizer"]
            failed |= not ok
            print(f"-m{bits}: {p['lines']} lines, {len(p['mismatches'])} mismatches, exit {p['exit']}"
                  + ("" if not p["sanitizer"] else " (sanitizer output)"))
        else:
            failed |= p["compiled"] is False
            print(f"-m{bits}: compiled {p['compiled']}, not run ({p['reason'][:80]})")
    control = result.get("control", {})
    if "64" in result["profiles"] and result["profiles"]["64"]["ran"]:
        failed |= not control.get("detected")
        print("negative control (host byte order):", "detected" if control.get("detected") else "NOT detected")
    for name, h in result["hazards"].items():
        failed |= not h["reproduced"]
        print(f"hazard {name}: {'reproduced' if h['reproduced'] else 'NOT reproduced'}")
    for k, v in result["scenarios"].items():
        print(f"  {k}: {v}")
    print(out)
    raise SystemExit(1 if failed else 0)


if __name__ == "__main__":
    main()
