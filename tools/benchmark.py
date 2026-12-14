"""Measure additional m2c trials. No generated body enters the ROM build."""

import argparse
import re
import struct
import subprocess
import sys
import time
from pathlib import Path
from multiprocessing import Pool

import native
from batch import ROOT, PROFILES, expand, symbolize, bucket
from layout import digest, layout, OUT, read_rom, require, rows
from tune import distance
from draft import export


# A single opcode-shape family never spans development and validation.
def split(body):
    shape = bytes(w >> 26 or (64 + (w & 63)) for w, in struct.iter_unpack(">I", body))
    return "validation" if int(digest(shape)[:8], 16) % 3 == 0 else "dev"


# Context used only at call sites. Omit a prototype when targeting its definition.
SIGNATURES = {
    "80028510": "Controller *func_80028510(u16, u16);",
    "80028794": "void func_80028794(int);",
    "80031070": "void func_80031070(u16);",
    "8002FE54": "byte *func_8002FE54(u16,short);",
    "8001BDA0": "void func_8001BDA0(Actor *,u32 *);",
    "800281A0": "Actor *func_800281A0(u32 *, int, byte *, int);",
    "8002830C": "Controller *func_8002830C(int,Process);",
    "80028408": "void func_80028408(Controller *);",
    "80028488": "void func_80028488(u16,u16);",
    "80075448": "int func_80075448(int);",
}
POINTERS = {
    "802ECE20": "Controller",
    "802C1AC0": "Controller",
    "802E73DC": "Actor",
    "802D0E34": "Actor",
}


def recover(asm):
    """Propose symbolic hi/lo pairs only on local, first uses of LUI definitions."""
    lines = asm.splitlines()
    labels = {}
    for i, line in enumerate(lines):
        hi = re.fullmatch(r"\s*lui\s+(\$\w+), (0x[0-9A-Fa-f]+)", line)
        if not hi:
            continue
        reg, imm = hi.groups()
        for j in range(i + 1, min(i + 6, len(lines))):
            op = lines[j].strip().split()[0]
            # Permit a store in the delay slot of a return.
            if op.endswith(":") or op in ("jal", "jalr", "j") or op.startswith("b"):
                break
            if not re.search(re.escape(reg) + r"\b", lines[j]):
                continue
            lo = re.fullmatch(
                r"\s*(?:l[bhw]u?|s[bhw]|lwc1|swc1)\s+\$\w+, (-?(?:0x[0-9A-Fa-f]+|0))\("
                + re.escape(reg)
                + r"\)",
                lines[j],
            )
            if not lo:
                lo = re.fullmatch(
                    r"\s*addiu\s+\$\w+, "
                    + re.escape(reg)
                    + r", (-?(?:0x[0-9A-Fa-f]+|0))",
                    lines[j],
                )
            if lo:
                address = (int(imm, 16) << 16) + int(lo[1], 0)
                if 0x80000000 <= address < 0x80400000:
                    key = f"{address:08X}"
                    symbol = labels.setdefault(key, "D_" + key)
                    lines[i] = line.replace(imm, "%hi(" + symbol + ")")
                    lines[j] = (
                        lines[j][: lo.start(1)]
                        + "%lo("
                        + symbol
                        + ")"
                        + lines[j][lo.end(1) :]
                    )
            break
    return "\n".join(lines) + "\n", labels


def context(asm, labels, header="experiments/task4_actors.h"):
    deps = set(re.findall(r"\bjal\s+func_([0-9A-F]{8})", asm))
    types = [decl for key, decl in SIGNATURES.items() if key in deps]
    types.extend(
        f"extern {POINTERS[k]} *{sym};" for k, sym in labels.items() if k in POINTERS
    )
    if not types:
        return ""
    return (
        Path(header).read_text().split("typedef char check_actor")[0]
        + "\n"
        + "\n".join(types)
        + "\n"
    )


def variants(folder, asm, header="experiments/task4_actors.h"):
    from m2c.main import decompile_for_browser

    raw = (folder / "draft.c").read_text()
    fixed = raw.replace("*(void *)", "*(void **)")
    text, links = symbolize(fixed)
    yield "repair", text, links, ""
    symbolic, labels = recover(asm)
    links = "".join(f"{sym} = 0x{k};\n" for k, sym in labels.items())
    ctx = context(symbolic, labels, header)
    for mode, types, flags in [
        ("reloc", "", []),
        ("typed", ctx, []),
        ("ido", "", ["--no-unk-inference"]),
    ]:
        if mode == "typed" and not ctx:
            continue
        if mode == "reloc" and not labels:
            continue
        target = "ido" if mode == "ido" else "gcc"
        d = decompile_for_browser(
            symbolic,
            types,
            ["-t", f"mips-{target}-c", "--valid-syntax", "--knr", *flags],
        )
        if d.returncode:
            continue
        fixed = d.output.replace("*(void *)", "*(void **)")
        yield mode, fixed, links, types
        # m2c sometimes represents an already byte-scaled index as
        # pointer arithmetic on a word pointer. Try a byte base.
        scaled = re.sub(r"([+] )&(D_[A-F0-9]{8})", r"\1(s8 *)&\2", fixed)
        scaled = re.sub(r"(&D_[A-F0-9]{8})( \+ )", r"(s8 *)\1\2", scaled)
        if scaled != fixed:
            # Preserve the width of an indirect word load from a pointer table.
            scaled = re.sub(
                r"(?<![\w ])\*\(\(([^;\n]*?\* 4\) \+ \(s8 \*\)&D_[A-F0-9]{8})\)",
                r"*(u32 *)((\1)",
                scaled,
            )
            yield mode + "_byte", scaled, links, types
        # Only try volatile storage when an immediately overwritten global
        # store appears in the draft. No volatility is inferred as fact.
        repeats = set(
            re.findall(r"^    (D_[0-9A-F]+) = [^;]+;\n    \1 = ", fixed, re.M)
        )
        if repeats:
            alt = fixed
            for label in repeats:
                alt = re.sub(
                    r"(extern void \*)" + label + r";",
                    r"\1volatile " + label + ";",
                    alt,
                )
            if alt != fixed:
                yield mode + "_stores", alt, links, types
        if "slt " in asm and "sltu " not in asm:
            signed = re.sub(
                r"(< |>= )(\(.*(?:0xFF000000|0x80000000).*\))\);",
                r"\1(s32) \2);",
                scaled,
            )
            if signed != scaled:
                yield mode + "_signed", signed, links, types


def attempt(job):
    folder, body, base = job
    addr = folder.name.split("_")[-1]
    name = "func_" + addr
    dest = OUT / "bench" / folder.name
    dest.mkdir(parents=True, exist_ok=True)
    for old in ("best.c", "best.ld", "best.bin"):
        (dest / old).unlink(missing_ok=True)
    native.OUT = dest
    asm = (folder / "input.s").read_text()
    externs = "".join(
        f"func_{a} = 0x{a};\n"
        for a in sorted(set(re.findall(r"\bfunc_([0-9A-F]{8})", asm)) - {addr})
    )
    path = dest / "trial.c"
    attempts = 0
    wins = []
    best = base
    seen = set()
    with (dest / "log").open("w") as log:

        def quiet(*args):
            subprocess.run(args, check=True, stdout=log, stderr=log, timeout=15)

        native.run = quiet
        for mode, draft, links, types in variants(folder, asm):
            code = expand(draft)
            if not code:
                continue
            if types:
                code = code.replace("typedef unsigned short u16;\n", "").replace(
                    "typedef unsigned int u32;\n", ""
                )
            code = "#define NULL 0\n" + types + code
            if code in seen:
                continue
            seen.add(code)
            path.write_text(code)
            for cc in (["ido", "gcc"] if mode == "ido" else ["gcc", "ido"]):
                attempts += 1
                try:
                    obj = (
                        path
                        if cc == "ido"
                        else dict(native.compile_unit("trial", "-O2", path))[name]
                    )
                    trial = native.link(
                        name, obj, int(addr, 16), externs + links, "-O2"
                    )
                except (ValueError, subprocess.SubprocessError, KeyError) as error:
                    print(error, file=log)
                    continue
                cost = distance(body, trial)
                if best is None or cost < best:
                    best = cost
                    wins.append(mode + "_" + cc)
                    (dest / "best.c").write_text(code)
                    (dest / "best.ld").write_text(externs + links)
                    (dest / "best.bin").write_bytes(trial)
                if cost == 0:
                    return attempts, best, wins[-1]
    return attempts, best, wins[-1] if wins else "-"


def review(items):
    """Keep results for historical extents separate from work still open."""
    todo = {(r["scope"], r["entry"], r["bytes"]): r for r in rows(OUT / "queue.tsv")}
    work = []
    sdk = {r["start"]: r["name"] for r in rows("config/sdk.tsv")}
    for scope, pc, size, fold, base, attempts, score, profile in items:
        r = todo.get((scope, pc, size))
        if r is None or score is None:
            continue
        priority = (
            score != 0,
            not r["adjacent_units"],
            score / int(size),
            -int(r["calls"]),
            scope,
            pc,
        )
        work.append(
            (
                priority,
                [
                    scope,
                    pc,
                    size,
                    score,
                    profile,
                    r["calls"],
                    r["adjacent_units"] or "-",
                    sdk.get(pc, "-") if scope == "global" else "-",
                ],
            )
        )
    output = [
        "scope\tentry\tbytes\tword_edits\tprofile\tcalls\tadjacent_units\tsdk_probe"
    ]
    output.extend("\t".join(map(str, data)) for _, data in sorted(work))
    (OUT / "bench" / "review.tsv").write_text("\n".join(output) + "\n")
    print(sum(data[3] == 0 for _, data in work), "exact drafts still in queue")


def run(args):
    sys.path.insert(0, str(args.m2c.resolve()))
    rom = read_rom(args.rom)
    regions = {r.name: r for r in layout()[0]}
    manifest = rows("config/queue_task2.tsv")
    scores = rows(ROOT / "scores.tsv")
    require(
        digest((ROOT / "scores.tsv").read_bytes())
        == "ba4d69272c4ad19e3b4256cff6cdee20905878b9535f6575f93ecda3ac569e7c",
        "baseline drift: review compiler and m2c versions",
    )
    require(len(scores) == len(manifest) == 879, "run make batch")
    items = []
    jobs = []
    for row, score in zip(manifest, scores):
        scope, addr, size = (row[k] for k in ("scope", "entry", "bytes"))
        require(
            [scope, addr, size] == [score[k] for k in ("scope", "entry", "bytes")],
            "queue drift",
        )
        region = regions[scope]
        start = int(addr, 16) - region.vma + region.start
        body = rom[start : start + int(size)]
        fold = split(body)
        if args.split not in ("all", fold):
            continue
        base = min((int(score[p]) for p in PROFILES if score[p] != "-"), default=None)
        entry = [scope, addr, size, fold, base]
        items.append(entry)
        folder = ROOT / (scope + "_" + addr)
        require(
            (folder / "input.s").read_text()
            == export(rom, scope, int(addr, 16), int(size), "func_" + addr),
            "stale draft assembly",
        )
        if base == 0:
            entry.extend((0, 0, "baseline"))
        else:
            jobs.append((folder, body, base))
    before = time.monotonic()
    with Pool(args.j) as pool:
        results = iter(pool.map(attempt, jobs, chunksize=3))
    for entry in items:
        if len(entry) == 5:
            entry.extend(next(results))
    table = OUT / "bench" / (args.split + ".tsv")
    table.write_text(
        "scope\tentry\tbytes\tsplit\tbaseline\tattempts\tbest\tprofile\n"
        + "".join(
            "\t".join("-" if v is None else str(v) for v in r) + "\n" for r in items
        )
    )
    if args.split == "all":
        print("score digest", digest(table.read_bytes()))
        review(items)
    print(
        len(items),
        sum(r[5] for r in items),
        "compilation attempts",
        round(time.monotonic() - before, 2),
        "wall seconds",
    )
    for fold in ("dev", "validation"):
        for band in ["16-64", "68-128", "132-256", "260-512", "all"]:
            group = [
                r for r in items if r[3] == fold and band in ("all", bucket(int(r[2])))
            ]
            if group:
                print(
                    fold,
                    band,
                    len(group),
                    [
                        (
                            sum(r[k] is not None for r in group),
                            sum(r[k] == 0 for r in group),
                            sum(int(r[2]) for r in group if r[k] == 0),
                        )
                        for k in (4, 6)
                    ],
                )


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    p.add_argument("m2c", type=Path)
    p.add_argument("--split", choices=["dev", "validation", "all"], default="all")
    p.add_argument("-j", type=int, default=4)
    run(p.parse_args())
