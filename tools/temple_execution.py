"""Private paired Temple replay. Only aggregate counts leave the temporary build.

temple-v2 adds the lifted recovered C (native/lift). The hybrid run binds the
hand bridge and every lifted function, the control run neither, and a third
run compares each lifted call with the original instructions."""
import argparse
import csv
import json
import os
import re
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory


def patch(path, before, after):
    text = Path(path).read_text()
    if text.count(before) != 1:
        raise ValueError(f"Review instrumentation for {path}: {before}")
    return text.replace(before, after)


def measure(rom, detail=None):
    root = Path.cwd()
    subprocess.run(["git", "diff", "--quiet", "HEAD", "--", "native", "src/n64", "config",
                    "docs/campaigns/sigma/sigma5/temple-tape.tsv"], check=True)
    with TemporaryDirectory() as work:
        tmp = Path(work)
        subprocess.run([sys.executable, "native/player/project.py", work], check=True)
        subprocess.run([sys.executable, root / "native/temple/index.py", root], cwd=work, check=True)
        subprocess.run([sys.executable, root / "native/lift/lift.py", root, work, "--report",
                        tmp / "lift.tsv"], check=True)
        # Observe only actual instruction fetches, after return sentinels and service hooks.
        machine = patch("native/temple/machine.c", "Word op = big32(s->ram + off)",
                        'if (pc >= 0x802ece30 && s->overlay != 0xa0) fail(s, "unexpected overlay", pc); '
                        "hits[off / 4]++; Word op = big32(s->ram + off)")
        (tmp / "machine.c").write_text("unsigned long long hits[0x800000 / 4];\n" + machine)
        stage = patch("native/temple/stage.c", "bind_projections(s);",
                      'if (!getenv("PROFILE_NO_BRIDGE")) bind_projections(s);')
        (tmp / "stage.c").write_text(stage)
        driver = patch("native/tests/stage.c", "stage_close(s);", """
    fprintf(stderr, "bridge %u %u\\n", s->state.projected, s->state.entries);
    StageLift lifted = stage_lift(s);
    fprintf(stderr, "lift %u %u %llu %llu %llu\\n", lifted.functions, lifted.live, lifted.calls,
            lifted.compared, lifted.mismatches);
    StageLiftFunction fn;
    for (unsigned k = 0; stage_lift_function(s, k, &fn); ++k)
        if (fn.calls) fprintf(stderr, "native %08x %llu\\n", fn.start, fn.calls);
    for (unsigned i = 0; i < RAM_SIZE / 4; ++i)
        if (hits[i]) fprintf(stderr, "%08x %llu\\n", 0x80000000u + 4*i, hits[i]);
    stage_close(s);""")
        if driver.count("Stage *s = stage_open(rom, ROM_SIZE, retry);") != 1:
            raise ValueError("Review sound capture setup")
        driver = driver.replace("Stage *s = stage_open(rom, ROM_SIZE, retry);",
                                "Stage *s = stage_open(rom, ROM_SIZE, retry);\n"
                                "    if (*stage_error(s)) return 1;\n"
                                "    stage_listen(s, discard, NULL);")
        (tmp / "driver.c").write_text("""#include "machine.h"
extern unsigned long long hits[];
static void discard(void *ctx, const Sound *event) {}
""" + driver)
        exe = tmp / "measure"
        subprocess.run(["cc", "-O2", "-std=c11", "-ffp-contract=off", "-fwrapv", "-I", work,
                        "-Inative/temple", "-Inative/player", "-Inative/audio", "-Isrc/n64/include",
                        tmp / "machine.c", tmp / "stage.c", tmp / "driver.c",
                        "native/temple/sound.c", "native/temple/bridge.c", "native/temple/lift.c",
                        tmp / "lifted.c",
                        "native/player/media.c", "native/player/temple.c", "-lm", "-o", exe], check=True)

        def run(enabled, compare=False):
            env = {k: v for k, v in os.environ.items() if not k.startswith(("PROFILE_", "AURORA_LIFT"))}
            if not enabled:
                env["PROFILE_NO_BRIDGE"] = "1"
            if compare:
                env["AURORA_LIFT_VERIFY"] = "1"
            result = subprocess.run([exe, rom], capture_output=True, text=True, env=env)
            if result.returncode:
                raise ValueError(result.stderr[:300])
            head, lift, *rows = result.stderr.splitlines()
            _, calls, mask = head.split()
            lifted = dict(zip(("available", "live", "calls", "compared", "mismatches"), map(int, lift.split()[1:])))
            native = {int(r.split()[1], 16): int(r.split()[2]) for r in rows if r.startswith("native ")}
            counts = {int(k, 16): int(v) for k, v in map(str.split, (r for r in rows if not r.startswith("native ")))}
            return result.stdout, int(calls), int(mask), counts, lifted, native

        trace, calls, mask, counts, lifted, native_calls = run(True)
        control, off_calls, off_mask, baseline, off_lift, _ = run(False)
        compared, _, _, _, check, _ = run(True, compare=True)
        if trace != control or compared != control or len(trace.splitlines()) != 4461 or off_calls or off_mask \
                or off_lift["live"] or off_lift["calls"]:
            raise ValueError("Paired Temple traces disagree or control still uses native code")
        if check["mismatches"] or not check["compared"]:
            raise ValueError("Lifted calls differ from the original instructions")
        bindings = [int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]+)u", (tmp / "stage_ids.inc").read_text())]
        bridge = {addr for i, addr in enumerate(bindings) if mask & (1 << i)}
        native = set(bridge)
        with open("config/functions.tsv") as manifest:
            functions = {int(row["start"], 16): row for row in csv.DictReader(manifest, delimiter="\t")
                         if row["scope"] in ("global", "overlay_temple") and row["status"] == "match"}
        if mask.bit_length() > len(bindings) or not native <= functions.keys() \
                or not native_calls.keys() <= functions.keys():
            raise ValueError("Unexpected bridge manifest")
        native |= native_calls.keys()
        interpreted = counts.keys() & functions.keys()
        extents = [(addr, int(row["end"], 16)) for addr, row in sorted(functions.items())]
        if any(end > start for (_, end), (start, _) in zip(extents, extents[1:])):
            raise ValueError("Ambiguous code extents")
        costs = {addr: sum(counts.get(pc, 0) for pc in range(addr, end, 4)) for addr, end in extents}
        if detail:
            reasons = {(r["scope"], r["start"]): r["result"]
                       for r in csv.DictReader((tmp / "lift.tsv").open(), delimiter="\t")}
            with open(detail, "w") as out:
                out.write("scope\tstart\tname\tfetches\tnative_calls\tlift\n")
                for a in sorted(costs, key=lambda a: (-costs[a], a)):
                    if costs[a] or a in native_calls:
                        row = functions[a]
                        out.write(f"{row['scope']}\t{row['start']}\t{row['name']}\t{costs[a]}\t"
                                  f"{native_calls.get(a, 0)}\t{reasons.get((row['scope'], row['start']), '')}\n")
        top = [dict(scope=functions[a]["scope"], start=functions[a]["start"],
                    name=functions[a]["name"], fetches=costs[a])
               for a in sorted(costs, key=costs.get, reverse=True)[:5]]
        return dict(revision=subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip(),
                    steps=len(trace.splitlines()), bridge_calls=calls, bridge_functions=len(bridge),
                    interpreted_entries=sum(counts[addr] for addr in interpreted),
                    interpreted_functions=len(interpreted), mixed_functions=len(native & interpreted),
                    method="temple-v2", top=top,
                    lifted_available=lifted["available"], lifted_live=lifted["live"],
                    lifted_functions=len(native_calls), lifted_calls=lifted["calls"],
                    lifted_compared=check["compared"], lifted_mismatches=check["mismatches"], matched_fetches=sum(costs.values()), interpreted=sum(counts.values()), baseline=sum(baseline.values()))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("--detail", help="write every executed matched function, its remaining "
                        "interpreter fetches, native calls and lift result (counts only)")
    args = parser.parse_args()
    print(json.dumps(measure(args.rom, args.detail), indent=2))
