#!/usr/bin/env python3
"""Derive native/lift/layouts.tsv from the owner's image.

    derive.py IMAGE WORK --build BUILD [--jobs N] [--seed N] [--stale | --only NAME...]
    derive.py IMAGE WORK --build BUILD --check SEED
    derive.py IMAGE WORK --build BUILD --results SEED

BUILD is a configured and built CMake tree of native/, for its generated
headers. WORK collects builds, memory snapshots and logs; all of it comes
from the image and stays outside the repository.

1. Trace every lifted function without layouts and run it on generated state
   beside the original's instructions (generate.c), with five seeds.
2. Learn a row from one seed's runs. Replay the row on the runs of the others,
   add the runs that refute it, and learn again until none is left. A
   function that stays refuted gets no row.
3. With that table, play the game in both forms at once (play.c), and learn
   again with the play as one more source of refutations.
4. Build with the table and run each function on state from a new seed. What
   differs is learned again with that seed. What differs after three rounds
   gets no row and stays interpreted wherever a guest thread could tell the
   difference.

--stale keeps the rows that are complete and describe their function's
present code. --only takes functions by name.

--check does only the first round of step 4 and changes nothing.

--results needs no rows. It compares what each function does: which calls it
makes, with which arguments, memory at each of them, and its result. It
separates a fault in the native code from one in a layout. Not every line is
a fault. Generated state can put two objects in one place, or a pointer into
a jump table. The native code divides 64-bit numbers in place and has other
stack addresses. ../README.md says which lines have been explained.

held.tsv names functions that failed a comparison elsewhere. They get no row.
Its `kind` says where the fault lies. With `layout` the function still runs
natively wherever nothing is left for a thread. With anything else it stays
interpreted everywhere (lift.py). Take a row out only together with a change
that explains it.

infer.py finds the rules and ../README.md explains the table. All steps
together take about half an hour on four cores and up to 4 GB for each job."""
import argparse
import collections
import concurrent.futures
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path[:0] = [str(HERE), str(ROOT / "tools")]
import infer  # noqa: E402
from layout import layout as banks  # noqa: E402

TABLE, HELD = ROOT / "native/lift/layouts.tsv", HERE / "held.tsv"
COLUMNS = "scope start source frame slots saves calls rules loose".split()
OVERLAYS = ["bridge", "earth", "fire", "fortress", "prison", "temple", "water", "wind"]
BANK = {"global": 0, **{f"overlay_{name}": 0x9B + i for i, name in enumerate(OVERLAYS)}}
STAGES = {0: 6, 1: 10, 2: 7, 3: 9, 4: 11, 5: 6, 8: 11, 9: 10}  # starting points of each
KIND = {"void": 0, "f32": 3, "f64": 4, "s64": 5, "u64": 5, "s16": 6, "u16": 7, "s8": 8, "u8": 9}
RUNTIME = ["temple/lift.c", "temple/context.c", "core/fiber.c"]
STAGE = ["temple/stage.c", "temple/sound.c", "temple/bridge.c", "player/media.c", "player/temple.c"]
FLAGS = "-O2 -g -w -std=gnu11 -ffp-contract=off -fwrapv".split()
PART = 50  # functions compiled together
LOG_WORDS = 700000  # of play kept for one function
RUNS, KEEP = 1500, 60  # for one function and seed: runs, and how many of them are logged


def run(command, **options):
    return subprocess.run([str(x) for x in command], check=True, **options)


class Derivation:
    def __init__(self, options):
        self.image, self.work = options.image.resolve(), options.work.resolve()
        self.jobs, self.cc = options.jobs, options.cc
        if self.work.is_relative_to(ROOT):
            sys.exit("WORK would hold data from the image: put it outside the repository")
        self.work.mkdir(parents=True, exist_ok=True)
        folders = {p.parent for p in options.build.resolve().rglob("*.inc")}
        if not folders:
            sys.exit(f"{options.build} has no generated headers. Build native/ there first.")
        native = ROOT / "native"
        self.include = [f"-I{p}" for p in [*sorted(folders), native / "temple", native / "core", native / "player",
                                           native / "audio", ROOT / "src/n64/include"]]
        rom = self.image.read_bytes()
        os.chdir(ROOT)  # layout.py reads config/ from there
        self.banks = {r.name: (rom[r.start:r.end], r.vma) for r in banks()[0]}

    def words(self, function):
        data, base = self.banks[function["scope"]]
        start, end = int(function["start"], 16) - base, int(function["end"], 16) - base
        return struct.unpack_from(f">{(end - start) // 4}I", data, start)

    # Builds

    def compile(self, source, target, *flags):
        run([self.cc, *FLAGS, *self.include, *flags, "-c", source, "-o", target])
        return target

    def trace(self, name, layouts):
        """Lift with every point reported, and list the functions for the C side."""
        folder = self.work / name
        folder.mkdir(exist_ok=True)
        self.lift(folder, "--trace", folder / "points.json", *(["--keep"] if layouts else []))
        functions = sorted(json.loads((folder / "points.json").read_text()), key=lambda f: int(f["start"], 16))
        self.list_functions(folder, functions)
        return functions

    def lift(self, folder, *options):
        source, target = folder / "lifted.c", folder / "lifted.o"
        before = source.read_bytes() if target.exists() else None
        run([sys.executable, ROOT / "native/lift/lift.py", ROOT, folder, "--cache", self.work / "parsed", *options])
        if source.read_bytes() != before:
            target.unlink(missing_ok=True)
            self.compile_parts(source.read_text(encoding="utf-8"), target)

    def compile_parts(self, text, target):
        """Compile the lifted code in parts at once, and only those that changed."""
        head, _, rest = text.partition("\n\n")
        protos, _, rest = rest.partition("\n\n")
        code, _, table = rest.partition("\nconst LiftEntry lift_table[]")
        starts = [m.start() for m in re.finditer(r"^(?:/\* \w+ [0-9A-F]{8} |static .*\)$)", code, re.M)]
        # Parts begin where a function's own comment, wrapper or stub does, not at an inlined helper.
        starts = [at for at in starts if not re.match(r"static [\w ]+ (?:h|b_n|n)_", code[at:at + 200])]
        cuts = [0, *starts[PART::PART], len(code)]
        public = "\n".join([head, protos, *(line + ";" for line in re.findall(r"^static void e_.*\)$", code, re.M))])
        public = re.sub(r"^static ", "", public, flags=re.M) + "\n"
        parts = [re.sub(r"^static ", "", code[a:b], flags=re.M) for a, b in zip(cuts, cuts[1:])]
        parts.append("const LiftEntry lift_table[]" + table)
        folder, objects = self.work / "objects", []
        folder.mkdir(exist_ok=True)
        flags = "\0".join([self.cc, *FLAGS, *self.include])
        runtime = "".join((ROOT / "native/temple" / h).read_text(encoding="utf-8") for h in ("lift_runtime.h", "machine.h"))

        def one(part):
            words = {w: None for w in re.findall(r"\b(?:[cnbeh]|b_n)_\w+", part)}
            used = "\n".join(line for line in public.splitlines() if not line.endswith(";") or
                             re.search(r"(\w+)\(Stage", line)[1] in words)
            name = hashlib.sha256("\0".join([flags, runtime, used, part]).encode()).hexdigest()[:24]
            made = folder / f"{name}.o"
            if not made.exists():
                piece = folder / f"{name}.c"
                piece.write_text(used + "\n" + part, encoding="utf-8")
                self.compile(piece, folder / f"{name}.tmp", "-O1", "-g0")
                (folder / f"{name}.tmp").rename(made)
                piece.unlink()
            made.touch()
            return made

        with concurrent.futures.ThreadPoolExecutor(self.jobs) as pool:
            objects = list(pool.map(one, parts))
        for old in sorted(folder.glob("*.o"), key=lambda p: -p.stat().st_mtime)[6 * len(parts):]:
            old.unlink()
        run([self.cc, "-r", "-nostdlib", *objects, "-o", target])

    def list_functions(self, folder, functions):
        lines = []
        for f in functions:
            points = [(i, f["targets"].get(name, "0")) for i, (name, _, _) in enumerate(f["points"], 1)
                      if infer.kind_of(name) == "b" and name not in f["inlined"]]
            kinds = [2 if p[0] == "*" else KIND.get(p, 1) for p in f["params"]]
            result = 2 if f["returns"][0] == "*" else KIND.get(f["returns"], 1)
            frame = infer.Code(self.words(f), int(f["start"], 16)).frame
            lines.append(" ".join(map(str, [
                int(f["waits"]), f["start"], f["end"], f"{BANK[f['scope']]:x}", result, frame, f["size"], len(kinds),
                *(x for pair in zip(kinds, f["pointees"]) for x in pair), len(points), *(x for p in points for x in p)])))
        (folder / "functions.txt").write_text("\n".join(lines) + "\n")

    def program(self, name, folder, lifted=None):
        """generate or play, around the lifted code in the folder."""
        sources = [*RUNTIME, "temple/machine.c", *(STAGE if name == "play" else [])]
        watch = ["-DAURORA_WATCH"] if name == "play" else []
        objects = [folder / f"{name}-{Path(s).stem}.o" for s in sources]
        with concurrent.futures.ThreadPoolExecutor(self.jobs) as pool:
            list(pool.map(lambda pair: self.compile(ROOT / "native" / pair[0], pair[1], *watch), zip(sources, objects)))
        target = folder / name
        run([self.cc, *FLAGS, *self.include, *watch, HERE / f"{name}.c", *objects, lifted or folder / "lifted.o", "-lm",
             "-o", target])
        return target

    # Logs

    def snapshots(self, play):
        folder = self.work / "snapshots"
        folder.mkdir(exist_ok=True)
        if not list(folder.iterdir()):
            self.together([[play, f"--snapshot={folder}/{stage}-{retry}-{steps}", self.image, stage, retry, steps]
                           for stage in STAGES for retry in (0, 2) for steps in (400, 1500)])
        return sorted(folder.iterdir())

    def together(self, commands, **options):
        with concurrent.futures.ThreadPoolExecutor(self.jobs) as pool:
            list(pool.map(lambda c: run(c, **options), commands))

    def play(self, program, only):
        """Logs from the game itself, one file for each function."""
        folder, listing = self.work / "played", program.parent / "functions.txt"
        folder.mkdir(exist_ok=True)
        plays = [["campaign0", 0, 0, 0, 12000, 0, 16, 800], ["campaign1", 0, 0, 0, 22000, 12000, 5, 800],
                 ["campaign2", 0, 0, 0, 30000, 21900, 5, 800], ["campaign3", 0, 0, 0, 37376, 29900, 5, 800],
                 ["temple", -1, 0, 0, 6000, 0, 6, 800]]
        for stage, count in STAGES.items():
            for retry in range(count):
                plays.append([f"tape{stage}-{retry}", stage, retry, 0, 900, 0, 3, 800])
                plays.append([f"seed{stage}-{retry}", stage, retry, 100 * stage + retry + 1, 2000, 0, 3, 800])
        chosen = folder / "only.txt"
        chosen.write_text("\n".join(map(str, only)))
        self.together([[program, listing, folder / f"{name}.log", self.image, *rest] for name, *rest in plays],
                      env={**os.environ, "ONLY": str(chosen)})
        found = collections.defaultdict(list)
        for i, (name, *rest) in enumerate(plays):
            for index, runs in infer.read_log(folder / f"{name}.log"):
                for k, one in enumerate(runs):
                    # those that were kept because they reach something new come first
                    found[index].append((one.number < rest[5], k, i, one))
        for old in folder.glob("*.npz"):
            old.unlink()
        for index, runs in found.items():
            size, kept = 0, []
            for *_, one in sorted(runs, key=lambda r: r[:3]):
                more = len(one.original) + len(one.native)
                if kept and size + more > LOG_WORDS:
                    continue
                size += more
                kept += [one.original, one.native]
            np.savez(folder / f"{index}.npz", *kept)
        for name, *_ in plays:
            (folder / f"{name}.log").unlink()

    # Rows

    def learn(self, functions, only, seeds, play):
        """{function index: (row, problems)} from logs of generated state, one
        for each seed, and of the play. The first seed's runs decide. Those of
        the others decide only after they refuted a row (infer.learn)."""
        program, images = self.work / "plain/generate", self.snapshots(None)
        folder = self.work / "generated"
        folder.mkdir(exist_ok=True)
        out = {}
        with concurrent.futures.ProcessPoolExecutor(self.jobs) as pool:
            jobs = {pool.submit(learn_one, functions[i], i, self.words(functions[i]), program, images, folder, seeds,
                                self.work / "played" / f"{i}.npz" if play else None): i
                    for i in sorted(only, key=lambda i: int(functions[i]["start"], 16) - int(functions[i]["end"], 16))}
            for job in concurrent.futures.as_completed(jobs):
                out[jobs[job]] = job.result()
        return out

    def present(self, functions):
        """Rows of the table that still describe their function."""
        if not TABLE.exists():
            return {}
        rows = {tuple(line.split("\t")[:3]): line.split("\t") for line in TABLE.read_text(encoding="utf-8").splitlines()}
        found = {i: rows.get((f["scope"], f["start"], f["source"])) for i, f in enumerate(functions)}
        return {i: (row, []) for i, row in found.items() if row}

    def write(self, functions, table):
        held = {tuple(line.split("\t")[:2]) for line in HELD.read_text(encoding="utf-8").splitlines()}
        kept = sorted(((row for row, problems in table.values() if row and not problems and tuple(row[:2]) not in held)),
                      key=lambda r: (r[1], r[0]))
        TABLE.write_text("\n".join("\t".join(r) for r in [COLUMNS, *kept]) + "\n", encoding="utf-8")
        without = [(functions[i], problems) for i, (_, problems) in sorted(table.items()) if problems]
        (self.work / "problems.txt").write_text("".join(
            f"{f['scope']} {f['start']} {f['name']}: {'; '.join(problems[:4])}\n" for f, problems in without))
        print(f"{len(kept)} functions have a layout, {len(without)} do not (problems.txt)", flush=True)

    def results(self, functions, seed, runs):
        """Functions whose native code does something else than the original:
        {index: line}. Layouts play no part in that."""
        program = self.program("generate", self.work / "plain")
        text = self.compare(program, "results", seed, runs, range(len(functions)))
        found = {}
        for line in text.splitlines():
            match = re.match(r"(\w+) (\w+) \w+: .*, (\d+) apart, (\d+) apart after an overlap", line)
            if match and (int(match[3]) or int(match[4])):
                found[match[1].zfill(8).upper(), match[2]] = int(match[3]), int(match[4])
        return found

    def check(self, functions, seed, runs, only):
        """Functions that a build with the table runs differently from the original."""
        folder = self.work / "check"
        folder.mkdir(exist_ok=True)
        self.lift(folder)
        text = self.compare(self.program("generate", folder), "check", seed, runs, only)
        lines, wrong = text.splitlines(), set()
        index = {(f["start"].lower(), f["name"]): i for i, f in enumerate(functions)}
        for line in lines:
            start, name = line.split()[:2]
            if name.endswith(":"):
                print(line)
            elif "DIFFERS" in line:
                wrong.add(index[start.zfill(8), name])
        print(f"seed {seed}: {len(lines)} lines, {len(wrong)} functions differ", flush=True)
        return wrong

    def compare(self, program, how, seed, runs, only):
        folder = self.work / "check"
        folder.mkdir(exist_ok=True)
        listing = self.work / "plain/functions.txt"
        chosen = folder / "only.txt"
        chosen.write_text("\n".join(map(str, sorted(only))))
        images, parts = self.snapshots(None), 4 * self.jobs

        def one(part):
            return run([program, listing, f"--{how}={chosen}", runs, 0, part, parts, *images],
                       env={**os.environ, "SEED": str(seed)}, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                       text=True).stdout

        with concurrent.futures.ThreadPoolExecutor(self.jobs) as pool:
            text = "".join(pool.map(one, range(parts)))
        (folder / f"{how}{seed}.txt").write_text(text)
        return text


def learn_one(function, index, words, program, images, folder, seeds, played):
    if not infer.Code(words, 0).frame:
        return None, []
    parts = []
    for seed in seeds:
        log, only = folder / f"{index}-{seed}.log", folder / f"{index}-{seed}.txt"
        only.write_text(str(index))
        run([program, program.parent / "functions.txt", log, RUNS, KEEP, 0, 1, *images],
            env={**os.environ, "SEED": str(seed), "ONLY": str(only)}, stderr=subprocess.DEVNULL)
        parts.append([one for _, runs in infer.read_log(log) for one in runs])
        log.unlink()
        only.unlink()
    if played and played.exists():
        with np.load(played) as logs:
            pairs = [logs[name] for name in logs.files]
        runs = (infer.Run(-1, a, b, False) for a, b in zip(pairs[::2], pairs[1::2]))
        parts.append([one for one in runs if infer.paired(function, one)])
    # Some functions wait for a state that one seed never makes.
    first = next((i for i, part in enumerate(parts) if part), 0)
    row, problems, _, _ = infer.learn(function, words, parts[first], parts[:first] + parts[first + 1:])
    return row, problems


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("image", type=Path)
    parser.add_argument("work", type=Path)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--cc", default="gcc")
    parser.add_argument("--jobs", type=int, default=os.cpu_count())
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--check", type=int, metavar="SEED")
    parser.add_argument("--results", type=int, metavar="SEED", help="list functions whose native code does something else")
    parser.add_argument("--played", action="store_true", help="keep the first table and the plays that WORK already has")
    parser.add_argument("--only", nargs="+", metavar="NAME", help="derive only these functions")
    parser.add_argument("--stale", action="store_true", help="derive only functions whose code has changed, or whose row is missing or incomplete")
    options = parser.parse_args()
    d = Derivation(options)
    functions = d.trace("plain", False)
    kept = d.present(functions)
    if options.results:
        found = d.results(functions, options.results, 250)
        for (start, name), (apart, overlapping) in sorted(found.items()):
            print(f"{start} {name}: {apart} runs differ, {overlapping} more after objects overlapped")
        return 0
    if options.check:
        return bool(d.check(functions, options.check, 250, kept))
    if options.only:
        chosen = {i for i, f in enumerate(functions) if f["name"] in options.only}
        kept = {i: row for i, row in kept.items() if i not in chosen}
    elif options.stale:
        kept = {i: row for i, row in kept.items() if "? ?" not in row[0][COLUMNS.index("rules")]}
        chosen = set(range(len(functions))) - kept.keys()
    else:
        kept, chosen = {}, set(range(len(functions)))
    d.program("generate", d.work / "plain")
    d.snapshots(d.program("play", d.work / "plain"))
    seeds = [options.seed + k for k in range(5)]
    if not options.played:
        for old in (d.work / "played").glob("*.npz"):
            old.unlink()
        d.write(functions, kept | d.learn(functions, chosen, seeds, False))
        d.trace("kept", True)
        d.play(d.program("play", d.work / "kept"), chosen)
    table = kept | d.learn(functions, chosen, seeds, True)
    d.write(functions, table)
    for turn in range(1, 4):
        seed = options.seed + 100 * turn
        wrong = d.check(functions, seed, 250, {i for i in chosen if table[i][0] and not table[i][1]})
        if not wrong:
            break
        if turn == 3:
            table.update((k, (None, ["differs on new state"])) for k in wrong)
        else:
            seeds += [seed, seed + 1]
            table.update(d.learn(functions, wrong, seeds, True))
        d.write(functions, table)


if __name__ == "__main__":
    sys.exit(main())
