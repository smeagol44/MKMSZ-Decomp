"""Incremental, ROM-local search. Never writes to the maintained build inputs."""

import argparse
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import time
from importlib.metadata import version
from multiprocessing import Pool
from pathlib import Path

from source_tree import source as unit_source

import native
from batch import expand, generate
from benchmark import variants, recover, SIGNATURES
from divergence import shape, compare
from draft import export
from frontier import identity, slice_at, write
from layout import OUT, layout, digest, read_rom, require, rows, BASE
from tune import distance, frame_size

ROOT = OUT / "scale"


def signatures():
    """Only transfer definitions expressible with the common vocabulary."""
    result = {}
    for r in native.records():
        if r["status"] != "match" or r["scope"] != "global":
            continue
        text = unit_source(r["unit"]).read_text()
        name = r["name"]
        decl = re.search(r"^([\w *]+\b" + name + r"\([^()]*\))\s*\{", text, re.M)
        if not decl:
            continue
        header = decl[1].replace(name, "func_" + r["start"])
        if not re.search(
            r"\b[A-Z]\w*\b",
            re.sub(r"\b(Controller|Actor|Bounds|Process)\b", "", header),
        ):
            result[r["start"]] = header + ";"
    return result


def fingerprint(paths):
    return digest(
        "".join(str(p) + digest(Path(p).read_bytes()) for p in paths).encode()
    )


def dependencies(asm):
    return sorted(set(re.findall(r"\bjal\s+func_([0-9A-F]{8})", asm)))


def options(code, asm):
    # A materialized address followed by a zero-offset load is distinct
    # from a load with an immediate displacement. Test an access qualifier
    # only for that pattern. This trial doesn't prove hardware volatility.
    symbolic, _ = recover(asm)
    for key in sorted(
        set(
            re.findall(
                r"addiu\s+(\$\w+), \$\w+, %lo\((D_[A-F0-9]{8})\)\n\s*l[whb]u?\s+\$\w+, (?:0x)?0\(\1\)",
                symbolic,
            )
        )
    ):
        name = key[1]
        decl = re.search(r"^extern ([us](?:8|16|32)) " + name + r";", code, re.M)
        if decl:
            yield "materialize", code.replace(
                decl[0], "extern volatile " + decl[1] + " " + name + ";"
            )

            # GCC distinguishes a qualified access from a volatile declaration.
            # Limit the substitution to a single read in an if condition.
            pattern = r"^( +if \(\s*)" + name + r"(?= & )"
            access = re.sub(
                pattern,
                r"\1*(volatile " + decl[1] + " *)&" + name,
                code,
                count=1,
                flags=re.M,
            )
            if access != code:
                yield "qualified_read", access

    # Try a second evaluation of a short-lived pointer after intervening calls.
    for var, source in re.findall(r"^    (\w+) = (D_[A-F0-9]{8});$", code, re.M):
        tail = code.split("    " + var + " = " + source + ";", 1)[1]
        if re.search(
            r"func_\w+\(.*?\);.*?\b" + var + r"\b", tail, re.S
        ) and not re.search(r"\b" + var + r"\s*=[^=]", tail):
            yield "reload", code[: -len(tail)] + re.sub(
                r"\b" + var + r"\b", source, tail
            )
    # Reverse only independent, same-type temporary declarations.
    pattern = r"^(    [us]32 )(\w+);\n\1(\w+);"
    swapped = re.sub(pattern, r"\1\3;\n\1\2;", code, flags=re.M)
    if swapped != code:
        yield "locals", swapped


def words(body):
    return [shape(w) for w, in struct.iter_unpack(">I", body)]


def initialize(m2c, declarations):
    sys.path.insert(0, m2c)
    SIGNATURES.update(declarations)


def search(job):
    scope, addr, goal, asm, key = job
    folder = ROOT / (scope + "_" + addr)
    folder.mkdir(parents=True, exist_ok=True)
    name = "func_" + addr
    pc = int(addr, 16)
    result = folder / "result.json"
    if result.exists():
        data = json.loads(result.read_text())
        if data["key"] == key and all(
            (folder / x).is_file() and digest((folder / x).read_bytes()) == h
            for x, h in data["files"].items()
        ):
            return data, True
    native.OUT = folder
    path = folder / "trial.c"
    best = None
    trials = []
    seen = set()
    deps = [a for a in dependencies(asm) if a != addr]
    links = "".join(f"func_{a} = 0x{a};\n" for a in deps if a != addr)
    data = dict(
        key=key,
        dependencies=deps,
        globals=sorted(recover(asm)[1]),
        attempts=trials,
        files={},
        baseline=None,
        score=None,
        profile="-",
    )
    for f in ("best.c", "best.ld", "best.bin", "diff.json", "draft.c"):
        (folder / f).unlink(missing_ok=True)
    (folder / "input.s").write_text(asm)

    def test(mode, code, extra, profile):
        nonlocal best
        if (code, extra, profile) in seen:
            return
        seen.add((code, extra, profile))
        opt = "-O" + profile[3]
        path.write_text(code)
        tag = mode + "_" + profile
        try:
            flags = native.FLAGS + profile.split()[1:]
            obj = (
                path
                if profile.startswith("ido")
                else dict(native.compile_unit("trial", opt, path, flags))[name]
            )
            trial = native.link(name, obj, pc, links + extra, opt)
        except (ValueError, subprocess.CalledProcessError, KeyError) as e:
            trials.append([tag, None])
            print(e, file=log)
            return
        score = distance(goal, trial)
        trials.append([tag, score])
        if best is None or score < best[0]:
            best = (score, trial, code, extra, tag)

    with (folder / "log").open("w") as log:

        def quiet(*args):
            subprocess.run(args, check=True, stdout=log, stderr=log, timeout=30)

        native.run = quiet
        rc = generate((folder, name, asm))
        raw = (folder / "draft.c").read_text()

        def seeds():
            if not rc:
                yield "raw", raw, "", ""
            for v in variants(folder, asm, "src/n64/include/actors.h"):
                if v[0] != "repair" or not rc:
                    yield v

        for mode, draft, extra, types in seeds():
            code = expand(draft)
            if not code:
                continue
            if types:
                code = code.replace("typedef unsigned short u16;\n", "").replace(
                    "typedef unsigned int u32;\n", ""
                )
            code = "#define NULL 0\n" + types + code
            profile = (
                "ido2" if pc >= 0x8007CBD0 and pc < BASE or mode == "ido" else "gcc2"
            )
            test(mode, code, extra, profile)
            if mode == "raw" and best:
                data["baseline"] = best[0]
            if best and not best[0]:
                break
            if mode in ("raw", "ido") or (best and best[0] <= 8):
                test(mode, code, extra, "ido2" if profile == "gcc2" else "gcc2")
            if best and not best[0]:
                break
        if best and 0 < best[0] <= max(8, len(goal) // 16):
            score, trial, code, extra, tag = best
            choices = ["gcc3"]
            if frame_size(goal) != frame_size(trial):
                choices += ["gcc2 -fno-schedule-insns"]
            elif words(goal) != words(trial):
                choices += [
                    "gcc2 -fno-expensive-optimizations",
                    "gcc2 -fno-cse-skip-blocks",
                ]
            else:
                choices += ["gcc2 -fno-schedule-insns2"]
            for profile in choices:
                test("guided", code, extra, profile)
                if not best[0]:
                    break
            for mode, c in options(code, asm):
                if not best[0] or len(trials) > 16:
                    break
                test(mode, c, extra, "gcc2")
    if best:
        score, trial, code, extra, tag = best
        data.update(score=score, profile=tag)
        (folder / "best.c").write_text(code)
        (folder / "best.ld").write_text(links + extra)
        (folder / "best.bin").write_bytes(trial)
        if score:
            report = compare(goal, trial, pc)
            (folder / "diff.json").write_text(json.dumps(report))
            data["first"] = report["changes"][0]
    for x in ("input.s", "draft.c", "best.c", "best.bin", "best.ld", "diff.json"):
        if (folder / x).exists():
            data["files"][x] = digest((folder / x).read_bytes())
    tmp = result.with_suffix(".tmp")
    tmp.write_text(json.dumps(data, indent=2))
    tmp.replace(result)
    return data, False


def main():
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    p.add_argument("m2c", type=Path)
    p.add_argument("-j", type=int, default=4)
    p.add_argument(
        "--live",
        action="store_true",
        help="use current census instead of Task 5 snapshot",
    )
    p.add_argument(
        "--split",
        choices=["dev", "prior", "fresh", "exploratory", "all"],
        default="all",
    )
    args = p.parse_args()
    start = time.monotonic()
    rom = read_rom(args.rom)
    sys.path.insert(0, str(args.m2c.resolve()))
    regions = {r.name: r for r in layout()[0]}
    declarations = signatures()
    SIGNATURES.update(declarations)
    paths = [
        Path("tools", x + ".py")
        for x in (
            "scale",
            "frontier",
            "layout",
            "draft",
            "batch",
            "benchmark",
            "native",
            "tune",
            "divergence",
            "census",
        )
    ]
    paths.extend(
        [
            Path("src/n64/include/actors.h"),
            Path("config/symbols.ld"),
            native.GCC / "cc1",
            native.GCC / "as",
            Path(shutil.which(native.CROSS + "ld")),
            Path(shutil.which("cpp")),
        ]
    )
    for folder in (args.m2c / "m2c", args.m2c / "m2c_pycparser"):
        paths.extend(sorted(folder.rglob("*.py")))
    ido = Path(os.getenv("IDO", ".toolchain/ido/cc")).resolve()
    paths.extend(sorted(x for x in ido.parent.rglob("*") if x.is_file()))
    stamp = fingerprint(paths) + repr(
        [version(p) for p in ("rabbitizer", "pyelftools", "rapidfuzz", "graphviz")]
    )
    ROOT.mkdir(parents=True, exist_ok=True)
    todo = rows(OUT / "frontier.tsv" if args.live else "config/frontier_task5.tsv")
    require(len(todo) == len(set(map(identity, todo))), "duplicate candidates")
    jobs = []
    tagged = {}
    for r in todo:
        if r["split"] == "-" or args.split not in ("all", r["split"]):
            continue
        scope, addr = identity(r)
        body = slice_at(rom, regions, r)
        asm = export(rom, scope, int(addr, 16), len(body), "func_" + addr)
        ctx = [SIGNATURES.get(x) for x in dependencies(asm)]
        key = digest((stamp + scope + asm + repr(ctx) + digest(body)).encode())
        jobs.append((scope, addr, body, asm, key))
        tagged[scope, addr] = r
    jobs.sort(key=lambda j: -len(j[2]))
    scores = []
    cached = attempts = 0
    with Pool(
        args.j, initializer=initialize, initargs=(str(args.m2c.resolve()), declarations)
    ) as pool:
        for j, (res, hit) in zip(jobs, pool.imap(search, jobs)):
            cached += hit
            attempts += 0 if hit else len(res["attempts"])
            r = tagged[j[:2]]
            scores.append(
                [
                    *j[:2],
                    len(j[2]),
                    r["tier"],
                    r["split"],
                    res["baseline"],
                    res["score"],
                    res["profile"],
                    len(res["attempts"]),
                    len(res["dependencies"]),
                ]
            )
    scores.sort(
        key=lambda r: (
            r[6] != 0,
            (r[6] if r[6] is not None else 1e6) / r[2],
            -r[9],
            r[:2],
        )
    )
    target = ROOT / (("live-" if args.live else "") + args.split + ".tsv")
    if target.exists():
        previous = {identity(r): r["best"] for r in rows(target)}
        gained = [
            r[:2]
            for r in scores
            if r[6] == 0 and previous.get(tuple(r[:2])) not in (None, "0")
        ]
        lost = [
            r[:2] for r in scores if r[6] != 0 and previous.get(tuple(r[:2])) == "0"
        ]
        print(len(gained), "gained,", len(lost), "lost")
        write(
            target.with_suffix(".changes.tsv"),
            "scope entry change",
            [(*r, "gain") for r in gained] + [(*r, "loss") for r in lost],
        )
    write(
        target,
        "scope entry bytes tier split raw best profile attempts dependencies",
        scores,
    )
    print(
        len(scores),
        "candidates",
        cached,
        "cached",
        attempts,
        "new trials",
        round(time.monotonic() - start, 2),
        "s",
    )
    for fold in ("dev", "fresh", "prior", "exploratory", "all"):
        for lo, hi in [
            (0, 64),
            (64, 128),
            (128, 256),
            (256, 512),
            (512, 1024),
            (1024, 1 << 24),
            (0, 1 << 24),
        ]:
            g = [r for r in scores if lo < r[2] <= hi and fold in ("all", r[4])]
            if g:
                print(
                    fold,
                    lo,
                    hi,
                    len(g),
                    sum(r[6] is not None for r in g),
                    sum(r[5] == 0 for r in g),
                    sum(r[6] == 0 for r in g),
                    sum(r[2] for r in g if r[6] == 0),
                )


if __name__ == "__main__":
    main()
