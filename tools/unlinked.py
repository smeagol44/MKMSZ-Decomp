"""Diagnostic only. Replay Task 6 unlinked extents without changing admissions."""

import argparse
import re
import struct
import subprocess
import sys
from collections import Counter, defaultdict
from multiprocessing import Pool
from pathlib import Path

import native
from batch import expand
from benchmark import recover
from draft import export
from frontier import slice_at, write
from large import annotate
from layout import OUT, layout, read_rom, rows
from scale import dependencies
from tune import distance, frame_size

ROOT = OUT / "unlinked"
SLOT = re.compile(r"\b(?:unk)?sp([0-9A-F]+)\b")
LOCAL = re.compile(r"^    ((?:s8|u8|s16|u16|s32|u32|M2C_UNK|void) \**)(sp[0-9A-F]+);\n", re.M)
ACCESS = re.compile(r"^ +([ls])([bhw])(u?) +\$\w+, (0x[\dA-F]+|0)\(\$sp\)$", re.M)


def stack_view(code, asm, *, issues=None):
    """Back overlapping scalar names by one aligned frame, with original offsets.

    Only direct, naturally aligned stack operands count. Reject unknown widths
    and conflicting reads. No recovery of missing register values. Optionally
    record all rejected slots in offset order before discarding the whole view.
    """
    frames = re.findall(r"^ +addiu +\$sp, \$sp, -(0x[0-9A-F]+)$", asm, re.M)
    if len(frames) != 1:
        return code, 0
    size = int(frames[0], 0)
    if not size or size % 8:
        return code, 0
    widths = defaultdict(set)
    loads = defaultdict(set)
    accesses = defaultdict(set)
    for op, width, unsigned, raw in ACCESS.findall(asm):
        offset = int(raw, 0)
        bits = {"b": 8, "h": 16, "w": 32}[width]
        widths[offset].add(bits)
        accesses[offset].add(op + width + unsigned)
        if op == "l":
            loads[offset].add(("u" if unsigned else "s") + str(bits))
    declared = {name: t.strip() for t, name in LOCAL.findall(code)}
    slots = {(int(m[1], 16), m[0]) for m in SLOT.finditer(code)}
    missing = {name for _, name in slots if name not in declared}
    if "\n{\n" not in code or not missing or re.search(r"^    [\w *]+\bsp[0-9A-F]+\[", code, re.M):
        return code, 0
    views = {}
    for off, name in sorted(slots):
        if not widths[off]:
            reason = "missing-width"
        elif len(widths[off]) > 1:
            reason = "mixed-widths"
        elif len(loads[off]) > 1:
            reason = "mixed-signedness"
        else:
            bits, = widths[off]
            kind = declared.get(name)
            if not kind or kind == "M2C_UNK":
                kind = next(iter(loads[off]), "u" + str(bits))
            if off % (bits // 8):
                reason = "misaligned"
            elif off + bits // 8 > size:
                reason = "out-of-frame"
            elif kind == "void" or (32 if "*" in kind else int(kind[1:])) != bits:
                reason = "declaration-width"
            else:
                views[name] = f"(*({kind} *)((u8 *)frame + 0x{off:X}))"
                continue
        if issues is not None:
            issues.append((name, f"0x{off:X}", reason, declared.get(name, "-"),
                           ",".join(map(str, sorted(widths[off]))) or "-",
                           ",".join(sorted(accesses[off])) or "-"))
    if len(views) != len(slots):
        return code, 0
    code = SLOT.sub(lambda m: views[m[0]], LOCAL.sub("", code))
    return code.replace("\n{\n", f"\n{{\n    u64 frame[{size // 8}];\n", 1), len(missing)


def switch_view(code, tables):
    """Recover the scaled selector of a single gotos-only table dispatch."""
    bad = re.search(r"switch \(\*\(&jtbl_([0-9A-F]+) \+ (\w+)\)\); +/\* unable to parse jump table \*/", code)
    if not bad or not code.rstrip().endswith("}") or code.count("switch (") != 1 or "gotos-only mode" not in code:
        return code, False
    targets = [t for _, base, t in tables if base == int(bad[1], 16)]
    cases = sorted(map(int, re.findall(r"^case (\d+):", code, re.M)))
    if len(targets) != 1 or cases != list(range(len(targets[0]))) or "default:" in code:
        return code, False
    prefix = code[:bad.start()]
    index = re.findall(r"^    " + bad[2] + r" = (\w+) \* 4;$", prefix, re.M)
    if len(index) != 1 or len(re.findall(r"\b" + bad[2] + r" = ", prefix)) != 1:
        return code, False
    # Keep the evaluated temporary. Only in-range table indices are modeled.
    return prefix + f"switch ((u32){bad[2]} >> 2) {{" + code[bad.end():].rstrip()[:-1] + "}\n}\n", True


def saved_table(asm, pc, tables):
    """Expose loop-invariant saved table bases to m2c on a diagnostic copy."""
    lines = asm.splitlines()
    index = {pc + i * 4: j for i, j in enumerate(
        j for j, line in enumerate(lines) if line.startswith("    "))}
    for site, base, targets in tables:
        if site not in index or not all(t in index for t in targets):
            continue
        j = index[site]
        if j < 3:
            continue
        seq = " ".join(" ".join(lines[j-3:j+1]).split())
        m = re.fullmatch(r"sll (\$\w+), \$\w+, 2 addu \1, \1, (\$s[0-7]) lw \1, 0x0\(\1\) jr \1", seq)
        if not m:
            continue
        reg, saved = m.groups()
        refs = [line.split() for line in lines[:j-2] if saved in line and not line.strip().startswith("sw ")]
        low = (base + 32768) % 65536 - 32768
        if (len(refs) != 2 or refs[0][:2] != ["lui", saved + ","]
                or refs[1][:3] != ["addiu", saved + ",", saved + ","]
                or int(refs[0][2], 0) << 16 != base - low or int(refs[1][3], 0) != low):
            continue
        # Normalize just the table expression, with no change to the stock
        # instruction stream or targets used by the comparison.
        label = f"jtbl_{base:X}"
        lines[j-2] = f"    lui $at, %hi({label})\n    addu {reg}, {reg}, $at"
        lines[j-1] = f"    lw {reg}, %lo({label})({reg})"
        for t in set(targets):
            if f".L{t:X}:" not in lines:
                lines[index[t]] = f".L{t:X}:\n" + lines[index[t]]
        lines.extend([".section .rodata", "glabel " + label] + [f"    .word .L{t:X}" for t in targets])
    return "\n".join(lines) + "\n"


def indexed_words(text, asm):
    """Diagnostic word view for a computed integer used as an address.

    Match the shift and subsequent zero-offset load on the same register.
    Never assume an arbitrary dereference, pointer scale or a byte load.
    """
    for shift in set(re.findall(r"\bsp[0-9A-F]+ << (\d+)\)", text)):
        if not re.search(r"sll +(\$\w+), \$\w+, " + shift +
                         r"\n +addu +\1, \1, \$\w+\n(?: +lw +\$\w+, [^\n]+\n)? +lw +\$\w+, 0x0\(\1\)", asm):
            continue
        text = re.sub(r"\*\(\((sp[0-9A-F]+ << " + shift +
                      r")\) \+ (M2C_FIELD\(\w+, s32 \*, (?:0x)?[0-9A-F]+\))\)",
                      r"*(s32 *)((\1) + \2)", text)
    return text


def attempt(job):
    from m2c.main import decompile_for_browser
    scope, a, goal, asm, tables = job
    name = "func_" + a
    pc = int(a, 16)
    dest = ROOT / (scope + "_" + a)
    dest.mkdir(parents=True, exist_ok=True)
    native.OUT = dest
    annotated = annotate(asm, pc, tables)
    fallback = saved_table(asm, pc, tables) if annotated == asm and tables else annotated
    symbolic, labels = recover(fallback)
    ld = "".join(f"func_{k} = 0x{k};\n" for k in dependencies(asm) if k != a)
    ld += "".join(f"{sym} = 0x{k};\n" for k, sym in labels.items())
    result = decompile_for_browser(symbolic, "", ["-t", "mips-gcc-c", "--valid-syntax",
                                   "--knr", "--no-stack-spill", "--no-unk-inference"])
    text, repaired = switch_view(result.output, tables)
    repaired |= fallback != annotated
    # Address subtraction in the o32 Stream view is in bytes. Both operands
    # must be words before the explicit right shift.
    text = re.sub(r"(M2C_FIELD\(\w+, s32 \*, 0x67C\) - )(?=M2C_FIELD|temp_)", r"\1(s32) ", text)
    issues = []
    text, count = stack_view(indexed_words(text, asm), asm, issues=issues)
    write(dest / "stack.tsv", "slot offset reason declared widths_bits accesses", issues)
    (dest / "draft.c").write_text(text)
    parsed = int(bool(tables) and "switch (" in text and "unable to parse" not in text)
    prefix = [scope, a, len(goal), count, int(bool(tables)), parsed, int(repaired)]
    # Same declaration relaxation as Task 6. No invented saved registers.
    text = re.sub(r"^(\w+[ *]+func_[0-9A-F]{8})\(.*?\);[ \t]*/\* extern \*/",
                  r"\1();", text, flags=re.M)
    text = text.replace("*(void *)", "*(u32 *)")
    text = re.sub(r", void \*, ([-0-9xA-F]+)\)", r", u32 *, \1)", text)
    code = expand(text)
    if result.returncode or not code or "unable to parse" in text:
        return prefix + ["unsupported", "-", "-"]
    path = dest / "trial.c"
    path.write_text("#define NULL 0\n" + code)
    with (dest / "log").open("w") as log:
        native.run = lambda *args: subprocess.run(args, check=True, stdout=log, stderr=log, timeout=45)
        try:
            try:
                body = dict(native.compile_unit("trial", "-O2", path))[name]
                mode = "text"
            except ValueError:
                # Isolated, single-function diagnostic only. Keep compiler
                # tables separate from .text and never transplant any data.
                body = (dest / "trial.s").read_text()
                if (not re.search(r"^\s*\.section\s+\.rodata\s*$", body, re.M)
                        or re.search(r"^\s*\.(?:data|sdata|comm)\b", body, re.M)
                        or re.findall(r"^\s*\.globl\s+(\w+)", body, re.M) != [name]):
                    raise
                mode = "local-rodata"
            linked = native.link(name, body, pc, ld, "-O2")
        except (KeyError, ValueError, subprocess.CalledProcessError, subprocess.TimeoutExpired) as err:
            print(err, file=log)
            return prefix + ["unlinked", "-", "-"]
    return prefix + [mode, distance(goal, linked), int(frame_size(goal) == frame_size(linked))]


def main():
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    p.add_argument("m2c", type=Path)
    p.add_argument("-j", type=int, default=4)
    args = p.parse_args()
    sys.path.insert(0, str(args.m2c.resolve()))
    rom = read_rom(args.rom)
    regs = {r.name: r for r in layout()[0]}
    tables = defaultdict(list)
    for r in rows(OUT / "switches.tsv"):
        reg = regs[r["scope"]]
        base = int(r["table"], 16)
        targets = struct.unpack_from(">" + r["count"] + "I", rom, reg.start + base - reg.vma)
        tables[r["scope"]].append((int(r["site"], 16), base, targets))
    jobs = []
    for r in rows("experiments/task6_large.tsv"):
        if r["method"] != "unlinked":
            continue
        scope, a = r["scope"], r["entry"]
        pc = int(a, 16)
        goal = slice_at(rom, regs, r)
        asm = export(rom, scope, pc, len(goal), "func_" + a)
        jobs.append((scope, a, goal, asm, [t for t in tables[scope] if pc <= t[0] < pc + len(goal)]))
    with Pool(args.j) as pool:
        result = pool.map(attempt, jobs, chunksize=1)
    write(OUT / "unlinked.tsv", "scope entry bytes slots tables parsed repaired result edits same_frame", result)
    print(len(result), Counter(r[7] for r in result), "slots", sum(r[3] for r in result),
          "tables", sum(r[4] for r in result), "parsed", sum(r[5] for r in result))


if __name__ == "__main__":
    main()
