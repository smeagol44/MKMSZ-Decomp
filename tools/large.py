"""Diagnostic trials on the frozen Task 6 large-function backlog, never admissions."""

import argparse, json, re, subprocess, sys, struct
from multiprocessing import Pool
from pathlib import Path
import native
from layout import OUT, layout, read_rom, require, rows
from frontier import slice_at, write
from scale import dependencies
from batch import expand
from benchmark import recover, context
from tune import distance, frame_size


def annotate(asm, pc, tables):
    # Preserve table order and repeated cases. Only label an actual indexed
    # load whose signed displacement and high word agree with the census.
    lines = asm.splitlines()
    index = {
        pc + 4 * i: j
        for i, j in enumerate(j for j, l in enumerate(lines) if l.startswith("    "))
    }
    labels = set()
    data = []
    for site, base, targets in tables:
        if site not in index or not all(a in index for a in targets):
            continue
        j = index[site]
        lo = (base & 65535) - ((base & 32768) << 1)
        hi = (base - lo) >> 16
        symbol = f"jtbl_{base:X}"
        for k in range(j - 1, max(0, j - 6), -1):
            load = re.fullmatch(r"\s*lw\s+\$\w+, (-?0x\w+)\((\$\w+)\)", lines[k])
            if not load or int(load[1], 0) != lo:
                continue
            for n in range(k - 1, max(0, k - 10), -1):
                upper = re.fullmatch(r"\s*lui\s+(\$\w+), (0x\w+)", lines[n])
                if upper and upper[1] == load[2] and int(upper[2], 0) == hi:
                    lines[n] = lines[n].replace(upper[2], "%hi(" + symbol + ")")
                    lines[k] = lines[k].replace(load[1], "%lo(" + symbol + ")")
                    labels.update(targets)
                    data.extend(
                        ["glabel " + symbol] + [f"    .word .L{a:X}" for a in targets]
                    )
                    break
            break
    if not data:
        return asm
    for a in labels:
        key = f".L{a:X}:"
        if key not in lines:
            lines[index[a]] = key + "\n" + lines[index[a]]
    return "\n".join(lines + [".section .rodata"] + data) + "\n"


def split_joined_call(code):
    """Try restoring a call in both arms of a merged argument setup.

    Match only the m2c shape with two literal arguments, a zero and a shared
    signed byte result. No intervening effects or later uses of the locals.
    """
    literal = r"(?:0x[0-9A-Fa-f]+|[0-9]+)"
    pattern = re.compile(
        r"^(?P<indent> +)(?P<value>var_\w+) = (?P<get>func_[0-9A-F]{8}\(\));\n"
        rf"(?P=indent)(?P<x>var_\w+) = (?P<a>{literal});\n"
        rf"(?P=indent)(?P<y>var_\w+) = (?P<b>{literal});\n"
        r"(?P<outer> *)\} else \{\n"
        r"(?P=indent)(?P=value) = (?P=get);\n"
        rf"(?P=indent)(?P=x) = (?P<c>{literal});\n"
        rf"(?P=indent)(?P=y) = (?P<d>{literal});\n"
        r"(?P=outer)\}\n"
        r"(?P=outer)(?P<call>func_[0-9A-F]{8})\((?P=x), (?P=y), 0, (?P=value)\);$",
        re.M,
    )
    for m in pattern.finditer(code):
        names = [m[k] for k in ("x", "y", "value")]
        if len(set(names)) != 3 or any(
            len(re.findall(rf"\b{name}\b", code)) != 4 for name in names
        ):
            continue
        if not re.search(rf"^ +s8 {m['value']};$", code, re.M):
            continue
        if not re.search(rf"^s8 {re.escape(m['get'])};", code, re.M):
            continue
        if not all(re.search(rf"^ +s32 {n};$", code, re.M) for n in names[:2]):
            continue

        def arm(x, y):
            return f"{m['indent']}{m['call']}({m[x]}, {m[y]}, 0, {m['get']});"

        replacement = arm("a", "b") + "\n" + m["outer"] + "} else {\n"
        replacement += arm("c", "d") + "\n" + m["outer"] + "}"
        yield code[: m.start()] + replacement + code[m.end() :]


def refinements(code, diagnostic):
    # Near matches only. A range test on the original wide value can coexist
    # with low-half equality checks. Widen the temporary, not the field load.
    if diagnostic["word_edits"] > 24:
        return
    if (
        len(diagnostic["changes"]) == 1
        and diagnostic["changes"][0].get("opcode_edits") == 0
    ):
        for variant in split_joined_call(code):
            yield "split_joined_call", variant
    for var in re.findall(r"^    u16 (\w+);$", code, re.M):
        if var + " & 0xFFFF" in code and var + " - 0x" in code:
            yield "range", code.replace("    u16 " + var + ";", "    u32 " + var + ";")
    # Channel a word-load disagreement back to the pointer type at the test.
    if "->stream != 0" in code:
        yield "word_test", re.sub(r"\*(\w+->stream) != 0", r"*(u32 *)\1 != 0", code)
    # Restrict store motion trials to a single base, three distinct members
    # and no calls. Aliasing is still an open question until source review.
    if len(diagnostic["changes"]) <= 3:
        lines = code.splitlines(True)
        for i in range(2, len(lines)):
            group = lines[i - 2 : i + 1]
            m = [re.fullmatch(r"    (\w+)->(\w+) = (.*);\n", l) for l in group]
            if not all(m) or len({x[1] for x in m}) != 1 or len({x[2] for x in m}) != 3:
                continue
            if not any("M2C_FIELD" in l for l in group):
                continue
            if any("func_" in l or "++" in l or "--" in l for l in group):
                continue
            if any("->" + x[2] in y[3] for x in m for y in m):
                continue
            yield "indexed_load_first", "".join(
                lines[: i - 2] + [group[2], *group[:2]] + lines[i + 1 :]
            )


def attempt(job):
    r, goal, folder, tables, root = job
    a = r["entry"]
    pc = int(a, 16)
    name = "func_" + a
    dest = root / folder.name
    dest.mkdir(parents=True, exist_ok=True)
    native.OUT = dest
    asm = (folder / "input.s").read_text()
    before = int(r["best"]) if r["best"] else None
    best = before
    mode = "baseline" if before is not None else "unlinked"
    count = 0

    def trial(label, code, ld):
        nonlocal best, mode, count
        path = dest / "test.c"
        path.write_text(code)
        count += 1
        try:
            body = dict(
                native.compile_unit("trial", "-O2", path, native.FLAGS + ["-da"])
            )[name]
            result = native.link(name, body, pc, ld, "-O2")
        except (
            KeyError,
            ValueError,
            subprocess.CalledProcessError,
            subprocess.TimeoutExpired,
        ):
            return
        score = distance(goal, result)
        if best is None or score < best:
            mode, best = label, score
            (dest / "candidate.c").write_text(code)
            (dest / "candidate.bin").write_bytes(result)
            (dest / "candidate.ld").write_text(ld)

    log = (dest / "log").open("w")
    native.run = lambda *args: subprocess.run(
        args, check=True, timeout=30, stdout=log, stderr=log
    )
    table_asm = annotate(asm, pc, tables)
    recovered = False
    if before is not None:
        body = (folder / "best.bin").read_bytes()
        require(distance(goal, body) == before, folder)
        info = json.loads((folder / "diff.json").read_text())
        for tag, s in refinements((folder / "best.c").read_text(), info):
            trial(tag, s, (folder / "best.ld").read_text())
            if best == 0:
                break
    else:
        from m2c.main import decompile_for_browser

        symbolic, labels = recover(table_asm)
        ld = "".join(f"func_{k} = 0x{k};\n" for k in dependencies(asm) if k != a)
        ld += "".join(f"{sym} = 0x{k};\n" for k, sym in labels.items())
        for label, ctx, flags in [
            ("spill", "", ["--no-stack-spill", "--no-unk-inference"]),
            (
                "fields",
                context(symbolic, labels, "src/n64/include/actors.h"),
                ["--no-stack-spill", "--no-switches"],
            ),
        ]:
            d = decompile_for_browser(
                symbolic, ctx, ["-t", "mips-gcc-c", "--valid-syntax", "--knr", *flags]
            )
            (dest / (label + ".draft")).write_text(d.output)
            if d.returncode:
                continue
            recovered |= (
                "unable to parse jump table" not in d.output and "switch (" in d.output
            )
            # A dereferenced unknown pointer cannot have void value type.
            # Use a word in this diagnostic only. Never fabricate missing
            # stack locals, saved registers, call arguments or instructions.
            # m2c's guessed extern argument lists can disagree between
            # call sites. Drop only the inferred prototype in this pass.
            # Keep the return type, arguments at every call, and context.
            text = re.sub(
                r"^(\w+[ *]+func_[0-9A-F]{8})\(.*?\);[ \t]*/\* extern \*/",
                r"\1();",
                d.output,
                flags=re.M,
            )
            text = text.replace("*(void *)", "*(u32 *)")
            text = re.sub(r", void \*, ([-0-9xA-F]+)\)", r", u32 *, \1)", text)
            code = expand(text)
            if not code:
                continue
            if ctx:
                code = code.replace("typedef unsigned short u16;\n", "").replace(
                    "typedef unsigned int u32;\n", ""
                )
            trial(label, "#define NULL 0\n" + ctx + code, ld)
            if best == 0:
                break
    log.close()
    if best is not None:
        if best != before:
            body = (dest / "candidate.bin").read_bytes()
        frame = frame_size(body)
    else:
        frame = None
    return (
        r["scope"],
        a,
        len(goal),
        r["split"],
        before,
        best,
        mode,
        count,
        frame_size(goal),
        frame,
        int(asm != table_asm),
        int(asm != table_asm and recovered),
    )


def main():
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    p.add_argument("m2c", type=Path)
    p.add_argument("--baseline", type=Path, default=OUT / "scale")
    p.add_argument(
        "--live", action="store_true", help="use the latest local live sweep"
    )
    p.add_argument("-j", type=int, default=4)
    args = p.parse_args()
    sys.path.insert(0, str(args.m2c.resolve()))
    rom = read_rom(args.rom)
    regs = {r.name: r for r in layout()[0]}
    tables = {}
    for r in rows(OUT / "switches.tsv"):
        reg = regs[r["scope"]]
        base = int(r["table"], 16)
        targets = struct.unpack_from(
            ">" + r["count"] + "I", rom, reg.start + base - reg.vma
        )
        tables.setdefault(r["scope"], []).append((int(r["site"], 16), base, targets))
    plan = args.baseline / "live-all.tsv"
    if not args.live:
        require(
            plan.read_bytes() == Path("experiments/task6_baseline.tsv").read_bytes(),
            "use frozen Task 5 sweep",
        )
    root = OUT / ("large_live_trials" if args.live else "large_trials")
    jobs = [
        (
            r,
            slice_at(rom, regs, r),
            args.baseline / (r["scope"] + "_" + r["entry"]),
            tables.get(r["scope"], []),
            root,
        )
        for r in rows(plan)
        if int(r["bytes"]) > 512
    ]
    with Pool(args.j) as pool:
        result = pool.map(attempt, jobs, chunksize=1)
    write(
        OUT / ("large_live.tsv" if args.live else "large.tsv"),
        "scope entry bytes split before after method trials frame trial_frame annotated switch_draft",
        result,
    )
    print(
        len(result),
        "large",
        sum(r[4] is not None for r in result),
        "originally linked",
        sum(r[5] is not None for r in result),
        "linked",
        sum(r[5] == 0 for r in result),
        "exact",
    )


if __name__ == "__main__":
    main()
