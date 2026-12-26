#!/usr/bin/env python3
"""Derive absolute-zero/lift/layouts.tsv from the owner's image.

    derive.py IMAGE WORK --build BUILD [--jobs N] [--seed N] [--stale | --only NAME...]
    derive.py IMAGE WORK --build BUILD --check SEED
    derive.py IMAGE WORK --build BUILD --results SEED

BUILD is a configured and built CMake tree of absolute-zero/, for its generated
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
   differs is learned again with those runs. What differs after several rounds
   gets no row and stays interpreted wherever a guest thread could tell the
   difference.

--refine FIRST-LAST does step 4 for every row on several seeds. WORK keeps the
runs that refuted a row (found.json), and every later row of that function has
to explain them too. It needs the plays of step 3 for every function that it
learns again, so use it with the WORK of a full derivation.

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

TABLE, HELD = ROOT / "absolute-zero/lift/layouts.tsv", HERE.parent / "held.tsv"
COLUMNS = "scope start source frame slots saves calls rules loose".split()
OVERLAYS = ["bridge", "earth", "fire", "fortress", "prison", "temple", "water", "wind"]
BANK = {"global": 0, **{f"overlay_{name}": 0x9B + i for i, name in enumerate(OVERLAYS)}}
STAGES = {0: 6, 1: 10, 2: 7, 3: 9, 4: 11, 5: 6, 8: 11, 9: 10}  # starting points of each
KIND = {"void": 0, "f32": 3, "f64": 4, "s64": 5, "u64": 5, "s16": 6, "u16": 7, "s8": 8, "u8": 9}
SOURCES = ["byward/execution/regions.c", "byward/execution/machine.c", "byward/execution/lift.c", "byward/execution/context.c", "byward/execution/fiber.c",
           *(f"byward/audio/{name}.c" for name in ("bank", "vadpcm", "sequencer", "synth", "numerics", "sound")),
           *(f"absolute-zero/game/{name}.c" for name in ("stage", "pulse", "sound", "bridge", "cartridge")), "absolute-zero/practice/temple.c"]
FLAGS = "-O2 -g -w -std=gnu11 -ffp-contract=off -fwrapv".split()
PART = 50  # functions compiled together
# Stage, retry point, seed, steps and first step of plays that get to what the others miss. A paired run found each.
ROUTES = [(4, 10, 204, 3500, 0), (9, 2, 109, 1000, 0), (2, 5, 102, 500, 0), (2, 1, 902, 650, 0), (3, 6, 103, 480, 0), (0, 0, 0, 26000, 0),
          (8, -1, 11, 4500, 0), (1, -2, 21, 900, 0), (4, -2, 21, 900, 0), (8, -2, 21, 900, 0),
          (11, -1, 0, 12000, 0), (11, -1, 11, 15600, 0), (11, -2, 21, 1500, 0)]
LOG_WORDS = 1200000  # of play kept for one function
CHECK_RUNS = 250
MOST_TURNS = 8  # with one seed before a function that still differs loses its row
RUNS, KEEP = 1500, 60  # for one function and seed: runs, and how many of them are logged


def run(command, **options):
    return subprocess.run([str(x) for x in command], check=True, **options)


class Derivation:
    def __init__(self, options):
        self.image, self.work = options.image.resolve(), options.work.resolve()
        self.jobs, self.cc = options.jobs, options.cc
        self.rows = {}  # the table that WORK/kept was built with
        if self.work.is_relative_to(ROOT):
            sys.exit("WORK would hold data from the image: put it outside the repository")
        self.work.mkdir(parents=True, exist_ok=True)
        folders = {p.parent for p in options.build.resolve().rglob("*.inc")}
        if not folders:
            sys.exit(f"{options.build} has no generated headers. Build absolute-zero/ there first.")
        self.include = [f"-I{ROOT / p}" for p in [*sorted(folders), "byward/include", "absolute-zero/game",
                                                  "absolute-zero/practice", "absolute-zero/tests", "src/n64/include"]]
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
        quiet = collections.defaultdict(list)
        for f in functions:
            words, base = self.words(f), int(f["start"], 16)
            jumps = [((op & 0x3FFFFFF) << 2 | 0x80000000) - base for op in words if op >> 26 == 2]
            if not all(0 <= at < 4 * len(words) for at in jumps):
                continue
            if infer.is_quiet(words):
                quiet[f["scope"]].append(base)
            f["idle"] = infer.writes_nothing(words)
        for f in functions:
            f["quiet"] = quiet["global"] + (quiet[f["scope"]] if f["scope"] != "global" else [])
        self.list_functions(folder, functions)
        return functions

    def lift(self, folder, *options):
        source, target = folder / "lifted.c", folder / "lifted.o"
        before = source.read_bytes() if target.exists() else None
        run([sys.executable, ROOT / "byward/lift/lift.py", ROOT, HERE.parent, folder, "--cache", self.work / "parsed", *options])
        if source.read_bytes() != before:
            target.unlink(missing_ok=True)
            self.compile_parts(source.read_text(encoding="utf-8"), target)

    def compile_parts(self, text, target):
        """Compile the lifted code in parts at once, and only those that changed."""
        head, _, rest = text.partition("\n\n")
        protos, _, rest = rest.partition("\n\n")
        code, _, table = rest.partition("\nstatic const LiftEntry lift_table[]")
        starts = [m.start() for m in re.finditer(r"^(?:/\* \w+ [0-9A-F]{8} |static .*\)$)", code, re.M)]
        # Parts begin where a function's own comment, wrapper or stub does, not at an inlined helper.
        starts = [at for at in starts if not re.match(r"static [\w ]+ (?:h|b_n|n)_", code[at:at + 200])]
        cuts = [0, *starts[PART::PART], len(code)]
        public = "\n".join([head, protos, *(line + ";" for line in re.findall(r"^static void e_.*\)$", code, re.M))])
        public = re.sub(r"^static ", "", public, flags=re.M) + "\n"
        parts = [re.sub(r"^static ", "", code[a:b], flags=re.M) for a, b in zip(cuts, cuts[1:])]
        parts.append("static const LiftEntry lift_table[]" + table)
        folder, objects = self.work / "objects", []
        folder.mkdir(exist_ok=True)
        flags = "\0".join([self.cc, *FLAGS, *self.include])
        runtime = "".join((ROOT / "byward/include/byward" / h).read_text(encoding="utf-8") for h in ("lift.h", "machine.h"))

        def one(part):
            words = {w: None for w in re.findall(r"\b(?:[cnbeh]|b_n)_\w+", part)}
            used = "\n".join(line for line in public.splitlines() if not line.endswith(";") or
                             re.search(r"(\w+)\(Machine", line)[1] in words)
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
                int(f["waits"]), int(int(f["start"], 16) in f["quiet"]) + 2 * f.get("idle", False), f["start"], f["end"], f"{BANK[f['scope']]:x}", result, frame, f["size"], len(kinds),
                *(x for pair in zip(kinds, f["pointees"]) for x in pair), len(points), *(x for p in points for x in p)])))
        (folder / "functions.txt").write_text("\n".join(lines) + "\n")

    def program(self, name, folder, lifted=None):
        """generate or play, around the lifted code in the folder."""
        watch = ["-DBYWARD_WATCH"] if name == "play" else []
        objects = [folder / f"{name}-{Path(s).parent.name}-{Path(s).stem}.o" for s in SOURCES]
        with concurrent.futures.ThreadPoolExecutor(self.jobs) as pool:
            list(pool.map(lambda pair: self.compile(ROOT / pair[0], pair[1], *watch), zip(SOURCES, objects)))
        target = folder / name
        run([self.cc, *FLAGS, *self.include, *watch, HERE / f"{name}.c", *objects, lifted or folder / "lifted.o", "-lm",
             "-o", target])
        return target

    # Logs

    def snapshots(self, play):
        folder = self.work / "snapshots"
        folder.mkdir(exist_ok=True)
        if not list(folder.iterdir()):
            play = play or self.program("play", self.work / "plain")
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
        plays += [[f"more{stage}-{seed}", stage, retry, seed, steps, first, 3, 14000] for stage, retry, seed, steps, first in ROUTES]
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
        for index in only:
            (folder / f"{index}.npz").unlink(missing_ok=True)
        for index, runs in found.items():
            runs = [one for *_, one in sorted(runs, key=lambda r: r[:3])]
            # First the shortest that together get to every place, then more of them.
            chosen, passed, size, kept = [], set(), 0, []
            for one in sorted(runs, key=lambda one: len(one.native)):
                points = set(np.unique(one.native[one.native >> 24 == 1]).tolist())
                if points - passed:
                    passed |= points
                    chosen.append(one)
            for n, one in enumerate(chosen + [one for one in runs if not any(one is other for other in chosen)]):
                more = len(one.original) + len(one.native)
                if n >= len(chosen) and size + more > LOG_WORDS:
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
        program, images = self.program("generate", self.work / "plain"), self.snapshots(None)
        again = self.program("generate", self.work / "kept") if self.rows else None
        folder = self.work / "generated"
        folder.mkdir(exist_ok=True)
        found, out = self.found(), {}
        with concurrent.futures.ProcessPoolExecutor(self.jobs) as pool:
            jobs = {pool.submit(learn_one, functions[i], i, self.words(functions[i]), program, images, folder, seeds,
                                self.work / "played" / f"{i}.npz" if play else None, found.get(key(functions[i]), {}),
                                (again, self.rows[i]) if i in self.rows and functions[i]["slots"] else None): i
                    for i in sorted(only, key=lambda i: int(functions[i]["start"], 16) - int(functions[i]["end"], 16))}
            for job in concurrent.futures.as_completed(jobs):
                out[jobs[job]] = job.result()
        return out

    def keep(self, functions):
        """Trace with the table. A local that nothing sets then holds what it
        holds in the original, and runs that depend on it stay together."""
        self.trace("kept", True)
        self.rows = {i: row for i, (row, _) in self.present(functions).items()}

    def found(self):
        """{function: {seed: runs}} that a check found and that a row must explain from then on."""
        path = self.work / "found.json"
        return json.loads(path.read_text()) if path.exists() else {}

    def disputed(self, functions, table, chosen):
        """Functions whose row some logged call of the play contradicts."""
        wrong = set()
        with concurrent.futures.ProcessPoolExecutor(self.jobs) as pool:
            jobs = {pool.submit(contradicted, functions[i], self.words(functions[i]), table[i][0], self.work / "played" / f"{i}.npz"): i
                    for i in chosen if table.get(i, (None,))[0] and not table[i][1]}
            for job in concurrent.futures.as_completed(jobs):
                if job.result():
                    f = functions[jobs[job]]
                    print(f"{f['start']} {f['name']}: {job.result()}")
                    wrong.add(jobs[job])
        print(f"play contradicts {len(wrong)} rows", flush=True)
        return wrong

    def refine(self, functions, table, chosen, seeds, checks):
        """Check rows on the play and on new seeds. Learn what differs again, with those runs."""
        disputed = self.disputed(functions, table, chosen)
        if disputed:
            table.update(self.learn(functions, disputed, seeds, True))
            self.write(functions, table)
        for seed in checks:
            suspects = {i for i in chosen if table.get(i, (None,))[0] and not table[i][1]}
            for turn in range(MOST_TURNS):
                wrong = self.check(functions, seed, suspects)
                if not wrong:
                    break
                found, again = self.found(), set()
                for i, runs in wrong.items():
                    known = found.setdefault(key(functions[i]), {}).setdefault(str(seed), [])
                    fresh = sorted(set(runs) - set(known))
                    known += fresh
                    # A row that the last trace with layouts lacked may learn more from the same runs.
                    if (fresh or i not in self.rows) and turn < MOST_TURNS - 1:
                        again.add(i)
                    else:  # the logs can't tell what is wrong
                        table[i] = None, ["differs on new state"]
                if again:
                    (self.work / "found.json").write_text(json.dumps(found, indent=1))
                    self.keep(functions)
                    table.update(self.learn(functions, again, seeds, True))
                self.write(functions, table)
                suspects = {i for i in again if table[i][0] and not table[i][1]}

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

    def check(self, functions, seed, only):
        """{function index: numbers of the runs} where a build with the table differs from the original."""
        folder = self.work / "check"
        folder.mkdir(exist_ok=True)
        self.lift(folder)
        text = self.compare(self.program("generate", folder), "check", seed, CHECK_RUNS, only)
        lines, wrong = text.splitlines(), {}
        index = {(f["start"].lower(), f["name"]): i for i, f in enumerate(functions)}
        for line in lines:
            start, name = line.split()[:2]
            if name.endswith(":"):
                print(line)
            elif "DIFFERS" in line:
                wrong[index[start.zfill(8), name]] = [int(n) for n in line.split(", runs ")[1].split()]
        print(f"seed {seed}: {len(lines)} lines, {len(wrong)} functions differ", flush=True)
        return wrong

    def compare(self, program, how, seed, runs, only):
        folder = self.work / "check"
        folder.mkdir(exist_ok=True)
        listing = self.work / "plain/functions.txt"
        chosen = folder / "only.txt"
        chosen.write_text("\n".join(map(str, sorted(only))))
        images, parts = self.snapshots(None), 16 * self.jobs

        def one(part):
            return run([program, listing, f"--{how}={chosen}", runs, 0, part, parts, *images],
                       env={**os.environ, "SEED": str(seed)}, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                       text=True).stdout

        with concurrent.futures.ThreadPoolExecutor(self.jobs) as pool:
            text = "".join(pool.map(one, range(parts)))
        (folder / f"{how}{seed}.txt").write_text(text)
        return text


def key(function):
    return f"{function['scope']} {function['start']} {function['source']}"


def play_of(function, path):
    if not path.exists():
        return []
    with np.load(path) as logs:
        pairs = [logs[name] for name in logs.files]
    # Recorded with a table: the slots already lie where its rows say.
    runs = (infer.Run(-1, a, b, False, True) for a, b in zip(pairs[::2], pairs[1::2]))
    return [one for one in runs if infer.paired(function, one)]


def contradicted(function, words, row, path):
    play = play_of(function, path)
    found = infer.refute(function, words, row, play)
    if found:
        return found[0][0]
    unproven = {rule.split()[0] for rule in row[COLUMNS.index("rules")].split("; ") if rule.endswith(" ? ?")}
    passed = unproven & infer.reached(function, infer.Code(words, int(function["start"], 16)), play) if unproven else ()
    return f"gets to {', '.join(sorted(passed))}, which no rule covers" if passed else None


def generated(index, program, images, folder, seeds, found, placed=False):
    """Runs on generated state, one list for each seed."""
    # A run is the same for the same seed and number of runs.
    asked = [(seed, RUNS, {}) for seed in seeds]
    asked += [(seed, CHECK_RUNS, {"WANT": " ".join(map(str, sorted(set(runs))))}) for seed, runs in found.items()]
    for seed, runs, want in asked:
        log, only = folder / f"{index}-{seed}.log", folder / f"{index}-{seed}.txt"
        only.write_text(str(index))
        run([program, program.parent / "functions.txt", log, runs, KEEP, 0, 1, *images],
            env={**os.environ, "SEED": str(seed), "ONLY": str(only), **want}, stderr=subprocess.DEVNULL)
        yield [one._replace(placed=placed) for _, logged in infer.read_log(log) for one in logged]
        log.unlink()
        only.unlink()


def learn_one(function, index, words, program, images, folder, seeds, played, found, again):
    if not infer.Code(words, 0).frame:
        return None, []
    parts = list(generated(index, program, images, folder, seeds, found))
    if played:
        parts.append(play_of(function, played))
    # Some functions wait for a state that one seed never makes.
    first = next((i for i, part in enumerate(parts) if part), 0)
    parts[0], parts[first] = parts[first], parts[0]
    row, problems, _, runs = infer.learn(function, words, parts[0], parts[1:])
    slots = COLUMNS.index("slots")
    if again and row and not problems and row[slots] == again[1][slots]:
        parts += generated(index, again[0], images, folder, seeds, found, True)
        row, problems, _, _ = infer.learn(function, words, runs, parts)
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
    parser.add_argument("--refine", metavar="FIRST-LAST", help="check every row on these seeds and learn what differs again")
    parser.add_argument("--played", action="store_true", help="keep the first table and the plays that WORK already has")
    parser.add_argument("--only", nargs="+", metavar="NAME", help="derive only these functions")
    parser.add_argument("--stale", action="store_true", help="derive only functions whose code has changed, or whose row is missing or incomplete")
    options = parser.parse_args()
    d = Derivation(options)
    functions = d.trace("plain", False)
    kept = d.present(functions)
    seeds = [options.seed + k for k in range(5)]
    if options.results:
        found = d.results(functions, options.results, CHECK_RUNS)
        for (start, name), (apart, overlapping) in sorted(found.items()):
            print(f"{start} {name}: {apart} runs differ, {overlapping} more after objects overlapped")
        return 0
    if options.check:
        return bool(d.check(functions, options.check, kept))
    if options.refine:
        first, last = map(int, options.refine.split("-"))
        d.refine(functions, kept, set(kept), seeds, range(first, last + 1))
        return 0
    if options.only:
        chosen = {i for i, f in enumerate(functions) if f["name"] in options.only}
        kept = {i: row for i, row in kept.items() if i not in chosen}
    elif options.stale:
        kept = {i: row for i, row in kept.items() if "? ?" not in row[0][COLUMNS.index("rules")]}
        chosen = set(range(len(functions))) - kept.keys()
    else:
        kept, chosen = {}, set(range(len(functions)))
    d.snapshots(d.program("play", d.work / "plain"))
    if not options.played:
        for old in (d.work / "played").glob("*.npz"):
            old.unlink()
        d.write(functions, kept | d.learn(functions, chosen, seeds, False))
        d.keep(functions)
        d.play(d.program("play", d.work / "kept"), chosen)
    else:
        d.keep(functions)
    table = kept | d.learn(functions, chosen, seeds, True)
    d.write(functions, table)
    d.refine(functions, table, chosen, seeds, [options.seed + 100])


if __name__ == "__main__":
    sys.exit(main())
