#!/usr/bin/env python3
"""Run lockstep over many routes at once and name the functions behind a difference.

    paired.py LOCKSTEP IMAGE OUT [--jobs N] [--seeds FIRST-LAST]
    paired.py LOCKSTEP IMAGE OUT --culprits

The first form runs the campaign, the Temple tape, every stage and checkpoint
start, the Fire route of seed 71, 24 generated routes and 19 through the story
pages, the ending and the credits, 116 runs in all, and writes one text file
for each to OUT. With --seeds it runs only generated
routes, eight for each number. The first three numbers are the 24 above.

The second form reads those files. For each run that differs it replays the
step under gdb, and prints the word, the original's instruction that wrote it
and the function that most likely owns it. LOCKSTEP then needs debug
information (CMAKE_BUILD_TYPE=RelWithDebInfo). It is a lead: check the
function's rows, or hold it (held.tsv) and run again.

The logs hold words of guest memory. Keep OUT outside the repository."""
import argparse
import collections
import concurrent.futures
import csv
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
LAST = {0: 5, 1: 9, 2: 6, 3: 8, 4: 10, 5: 5, 8: 10, 9: 9}  # retry points of each stage
OVERLAYS = ["bridge", "earth", "fire", "fortress", "prison", "temple", "water", "wind"]
BANK = {"global": None, **{f"overlay_{name}": 0x9B + i for i, name in enumerate(OVERLAYS)}}
SAVED = {2: 30, **{4 + i: 16 + i for i in range(8)}}  # words of a thread's record
DIFFERS = re.compile(r"^step (\d+): \d+ words.*\n  thread (\d+) (?:saved word (\d+)|(\S+)) original (\w+) native (\w+)", re.M)

REPLAY = """
import gdb
number = lambda text: int(gdb.parse_and_eval(text))
gdb.execute('delete'); gdb.execute('break stage_step'); gdb.execute('continue', to_string=True)
for who in ('original', 'native'):
    gdb.execute('delete')
    s, ram, back = number('s'), number('((Machine *)s)->ram'), gdb.newest_frame().older().pc()
    of = '((Machine *)%d)->' % s
    for a in ADDRESSES:
        gdb.execute('watch *(unsigned *)%d' % (ram + (a & 0xffffff)))
    gdb.execute('break *%d' % back)
    for _ in range(300):
        gdb.execute('continue', to_string=True)
        frame, names = gdb.newest_frame(), []
        if frame.pc() == back:
            break
        while frame and len(names) < 40:
            names.append(frame.name() or '')
            frame = frame.older()
        print('@', who, '%x' % number(of + 'pc'), '%x' % number(of + 'cpu.r[31]'),
              *[n[4:] for n in names if n.startswith('b_n_')])
    gdb.execute('delete')
    if who == 'original':
        memory = gdb.selected_inferior()
        word = lambda a: int.from_bytes(bytes(memory.read_memory(ram + (a & 0xffffff), 4)), 'big')
        sp, chain = word(RECORD + 12), [word(RECORD + 8)]
        for a in range(sp, RECORD + 0x628, 4) if RECORD <= sp < RECORD + 0x628 else ():
            w = word(a)
            if 0x80000400 < w < 0x80300000 and not w & 3 and (word(w - 8) >> 26 == 3 or word(w - 8) & 0xfc00003f == 9):
                chain.append(w)
        print('@ stack', number(of + 'bank'), *['%x' % w for w in chain])
        gdb.execute('break stage_step'); gdb.execute('continue', to_string=True)
"""


def routes(seeds):
    out = {}
    if not seeds:
        out = {"campaign": [], "temple": ["--temple"], "fire71": ["--stage=5", "--seed=71", "--steps=2500"]}
        for stage, last in LAST.items():
            for retry in range(last + 1):
                out[f"start_{stage}_{retry}"] = [f"--stage={stage}", f"--retry={retry}", "--steps=2500"]
            # Live play that comes from the stage before: pages that turn by themselves, and at once.
            story = ["--entered" if stage else "--shared", f"--stage={stage}"]
            out[f"story_{stage}"] = [*story, "--seed=11", "--steps=4500"]
            out[f"pages_{stage}"] = [*story, "--turn", "--seed=21", "--steps=900"]
        for name, *rest in (("tape", "--steps=12000"), ("seed", "--seed=11", "--steps=15600"), ("pages", "--turn", "--seed=21", "--steps=1500")):
            out[f"ending_{name}"] = ["--shared", "--stage=11", *rest]
    for k in seeds or (1, 2, 3):
        for stage, last in LAST.items():
            seed = 100 * k + stage
            out[f"seed_{stage}_{seed}"] = [f"--stage={stage}", f"--retry={(3 * k + stage) % (last + 1)}", f"--seed={seed}",
                                           "--steps=4000"]
    return out


def culprit(options, name, arguments, text):
    step, thread, saved, what, original, native = DIFFERS.search(text).groups()
    record = 0x800EED80 + int(thread) * 0x720
    if saved:
        register, addresses = SAVED.get(int(saved)), [record + 8 + 4 * int(saved)]
    else:
        place = next(r["place"] for r in read("absolute-zero/lift/leftovers.tsv") if f"{r['function']}.{r['variable']}" == what)
        below = int(re.search(r"-(\d+)", place)[1])
        register, addresses = None, [record + 0x628 - below + 4 * i for i in range(3)] + [record + 0x620 - below]
    with tempfile.NamedTemporaryFile("w", suffix=".gdb") as script:
        script.write(f"set pagination off\nbreak lockstep.c:{options.line} if i=={int(step) - 1}\n"
                     f"run {options.image} {' '.join(arguments)} > /dev/null\npython\n"
                     f"ADDRESSES, RECORD = {addresses}, {record}\n{REPLAY}end\n")
        script.flush()
        lines = subprocess.run(["gdb", "-q", "-batch", "-x", script.name, options.lockstep], capture_output=True, text=True,
                               timeout=900).stdout.splitlines()
    lines = [line.split() for line in lines if line.startswith("@")]
    functions = [(r["scope"], int(r["start"], 16), int(r["end"], 16), r["name"]) for r in read("config/functions.tsv")]
    rows = {(r["scope"], int(r["start"], 16)): r for r in read("absolute-zero/lift/layouts.tsv")}
    known = {f"{scope}_{function}": (scope, start) for scope, start, _, function in functions}
    stack = next((line for line in lines if line[1] == "stack"), None)
    chain = [f"{scope}_{function}" for a in (stack or [])[3:] for scope, start, end, function in functions
             if start <= int(a, 16) < end and BANK[scope] in (None, int(stack[2]))]
    writes = {who: [line for line in lines if line[1] == who][-1:] for who in ("original", "native")}
    frames = (writes["native"][0][4:] if writes["native"] else []) or chain
    owners = [f for f in frames if known.get(f) in rows and
              (register is None or f"{register}@" in " " + rows[known[f]]["saves"])]
    at = writes["original"][0][2] if writes["original"] else "?"
    if stack and writes["original"]:
        at += "".join(f" ({function})" for scope, start, end, function in functions
                      if start <= int(at, 16) < end and BANK[scope] in (None, int(stack[2])))
    return (f"{name}: step {step}, {f'${register}' if register else what or f'word {saved}'} original {original} native {native}, "
            f"written at {at}: {' < '.join(owners[:3]) or 'no owner found in ' + ' < '.join(frames[:6])}")


def read(path):
    with (ROOT / path).open(encoding="utf-8", newline="") as source:
        return list(csv.DictReader(source, delimiter="\t"))


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("lockstep", type=Path)
    parser.add_argument("image", type=Path)
    parser.add_argument("out", type=Path)
    parser.add_argument("--jobs", type=int, default=os.cpu_count())
    parser.add_argument("--seeds", metavar="FIRST-LAST")
    parser.add_argument("--culprits", action="store_true")
    options = parser.parse_args()
    options.lockstep, options.image, options.out = (p.resolve() for p in (options.lockstep, options.image, options.out))
    if options.out.is_relative_to(ROOT):
        sys.exit("OUT would hold data from the image: put it outside the repository")
    options.out.mkdir(parents=True, exist_ok=True)
    first, _, last = (options.seeds or "0").partition("-")
    seeds = range(int(first), int(last or first) + 1) if options.seeds else ()
    with concurrent.futures.ThreadPoolExecutor(options.jobs) as pool:
        if options.culprits:
            source = (ROOT / "absolute-zero/tests/lockstep.c").read_text(encoding="utf-8").splitlines()
            options.line = 1 + next(i for i, line in enumerate(source) if "stage_step(first, pad)" in line)
            every = {**routes(()), **routes(range(1, 100))}
            failed = {p.stem: p.read_text(errors="replace") for p in sorted(options.out.glob("*.txt"))}
            jobs = [pool.submit(culprit, options, name, every[name], text) for name, text in failed.items() if DIFFERS.search(text)]
            for job in jobs:
                print(job.result(), flush=True)
            return 0

        def one(item):
            name, arguments = item
            with (options.out / f"{name}.txt").open("w") as log:
                code = subprocess.run([options.lockstep, options.image, *arguments], stdout=log, stderr=subprocess.STDOUT).returncode
            return name, code
        results = list(pool.map(one, routes(seeds).items()))
    steps = 0
    for name, code in results:
        text = (options.out / f"{name}.txt").read_text(errors="replace")
        steps += sum(int(n) for n in re.findall(r"\bsteps (\d+) differing", text))
        if code:
            print(f"{name}: {(DIFFERS.search(text) or [text.strip().splitlines()[-1] if text.strip() else f'exit {code}'])[0]}")
    kept = collections.Counter()
    for name, _ in results:
        kept.update(re.findall(r"^  interpreted (\w+):", (options.out / f"{name}.txt").read_text(errors="replace"), re.M))
    print("functions that the interpreter had to run: " + (", ".join(f"{f} ({n} runs)" for f, n in kept.most_common()) or "none"))
    good = sum(not code for _, code in results)
    print(f"{good} of {len(results)} runs match, {steps} steps")
    return int(good != len(results))


if __name__ == "__main__":
    sys.exit(main())
