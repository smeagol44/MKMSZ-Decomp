"""Private paired Temple or continuous campaign replay. Only aggregate counts leave the temporary build.

The native run binds the hand bridge, every lifted function (native/lift) and
the guest threads on host stacks. The control run has none of them. A third run
compares each lifted call with the original instructions. Methods temple-v3 and
campaign-v2 add the host stacks, the C equivalents of hand-written assembly and
the original code that is neither recovered nor replaced. They measure the
default mode and report AURORA_LIFT=fast, which takes values recorded in
native/lift/leftovers.tsv, apart from it under "fast"."""
import argparse
import csv
import hashlib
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


# Use distinct counter ranges for different owners of the same overlay PC.
# The counter address is internal. Always report the original address and scope.
SCOPES = ["global", *("overlay_" + name for name in
                      ("bridge", "earth", "fire", "fortress", "prison", "temple", "water", "wind"))]


def identity(scope, pc):
    return (SCOPES.index(scope) << 32) | int(pc, 16)


def blocks(addresses, gap=0x400):
    """Half-open runs of executed addresses. Untaken branches leave holes."""
    runs = []
    for pc in sorted(addresses):
        if runs and pc - runs[-1][1] < gap:
            runs[-1][1] = pc + 4
        else:
            runs.append([pc, pc + 4])
    return runs


def measure(rom, detail=None, campaign=False):
    root = Path.cwd()
    subprocess.run(["git", "diff", "--quiet", "HEAD", "--", "native", "src/n64", "config",
                    "docs/campaigns/sigma/sigma5/temple-tape.tsv", "docs/campaigns/sigma/sigma6",
                    "tools/temple_execution.py"], check=True)
    with TemporaryDirectory() as work:
        tmp = Path(work)
        subprocess.run([sys.executable, "native/player/project.py", work], check=True)
        subprocess.run([sys.executable, root / "native/temple/index.py", root], cwd=work, check=True)
        subprocess.run([sys.executable, root / "native/lift/lift.py", root, work, "--report",
                        tmp / "lift.tsv"], check=True)
        # Observe only actual instruction fetches, after return sentinels and service hooks.
        machine = patch("native/temple/machine.c", "Word op = big32(s->ram + off)",
                        'unsigned bank = pc < 0x802ece30 ? 0 : s->overlay - 0x9a; '
                        'if (bank > 8) fail(s, "unexpected overlay", pc); '
                        "hits[bank][off / 4]++; Word op = big32(s->ram + off)")
        (tmp / "machine.c").write_text("unsigned long long hits[9][0x800000 / 4];\n" + machine)
        stage = patch("native/temple/stage.c", "bind_projections(s);",
                      'if (!getenv("PROFILE_NO_BRIDGE")) bind_projections(s);')
        (tmp / "stage.c").write_text(stage)
        driver = patch("native/tests/campaign.c" if campaign else "native/tests/stage.c", "stage_close(s);", """
    fprintf(stderr, "bridge %u %u\\n", s->state.projected, s->state.entries);
    StageLift lifted = stage_lift(s);
    fprintf(stderr, "lift %u %u %llu %llu %llu %llu %llu\\n", lifted.functions, lifted.live, lifted.calls,
            lifted.compared, lifted.mismatches, lifted.switched, lifted.leftovers);
    StageLiftFunction fn;
    for (unsigned k = 0; stage_lift_function(s, k, &fn); ++k)
        if (fn.calls) fprintf(stderr, "native %x%08x %llu\\n", lift_table[k].overlay ?
                             lift_table[k].overlay - 0x9a : 0, fn.start, fn.calls);
    for (unsigned b = 0; b < 9; ++b)
        for (unsigned i = 0; i < RAM_SIZE / 4; ++i)
            if (hits[b][i]) fprintf(stderr, "%x%08x %llu\\n", b, 0x80000000u + 4*i, hits[b][i]);
    stage_close(s);""")
        opening = ("Stage *s = campaign_start(rom, ROM_SIZE, 0, 0, 2, shared ? CAMPAIGN_LIVE : CAMPAIGN_REFERENCE);"
                   if campaign else "Stage *s = stage_open(rom, ROM_SIZE, retry);")
        if driver.count(opening) != 1:
            raise ValueError("Review sound capture setup")
        driver = driver.replace(opening, opening + "\n"
                                "    if (*stage_error(s)) return 1;\n"
                                "    stage_listen(s, discard, NULL);")
        (tmp / "driver.c").write_text("""#include "lift_runtime.h"
extern unsigned long long hits[9][RAM_SIZE / 4];
static void discard(void *ctx, const Sound *event) {}
""" + driver)
        exe = tmp / "measure"
        subprocess.run(["cc", "-O2", "-std=c11", "-ffp-contract=off", "-fwrapv", "-I", work,
                        "-Inative/temple", "-Inative/core", "-Inative/player", "-Inative/audio", "-Isrc/n64/include",
                        tmp / "machine.c", tmp / "stage.c", tmp / "driver.c",
                        "native/temple/sound.c", "native/temple/bridge.c", "native/temple/lift.c",
                        "native/temple/context.c", "native/core/fiber.c",
                        tmp / "lifted.c",
                        "native/player/media.c", "native/player/temple.c", "-lm", "-o", exe], check=True)

        def run(enabled, compare=False, fast=False):
            env = {k: v for k, v in os.environ.items() if not k.startswith(("PROFILE_", "AURORA_"))}
            if not enabled:
                env["PROFILE_NO_BRIDGE"] = "1"
                env["AURORA_THREADS"] = "off"
            if fast:
                env["AURORA_LIFT"] = "fast"
            if compare:
                env["AURORA_LIFT_VERIFY"] = "1"
            result = subprocess.run([exe, rom], capture_output=True, text=True, env=env)
            if result.returncode:
                raise ValueError(result.stderr[:300])
            head, lift, *rows = result.stderr.splitlines()
            _, calls, mask = head.split()
            lifted = dict(zip(("available", "live", "calls", "compared", "mismatches",
                               "switched", "leftovers"), map(int, lift.split()[1:])))
            native = {int(r.split()[1], 16): int(r.split()[2]) for r in rows if r.startswith("native ")}
            counts = {int(k, 16): int(v) for k, v in map(str.split, (r for r in rows if not r.startswith("native ")))}
            return result.stdout, int(calls), int(mask), counts, lifted, native

        trace, calls, mask, counts, lifted, native_calls = run(True)
        control, off_calls, off_mask, baseline, off_lift, _ = run(False)
        compared, _, _, _, check, _ = run(True, compare=True)
        fast_trace, _, _, fast_counts, fast, fast_native = run(True, fast=True)
        fast_compared, _, _, _, fast_check, _ = run(True, compare=True, fast=True)
        if not trace == control == compared == fast_trace == fast_compared or len(trace.splitlines()) != (37376 if campaign else 4461) or off_calls or off_mask \
                or off_lift["live"] or off_lift["calls"]:
            raise ValueError("Paired traces disagree or control still uses native code")
        if campaign and hashlib.sha256(trace.encode()).hexdigest() != (
                "24c4b8c0bc901b3f3e9eafca87a7a80b9e64ae64b0797b655aa2db728b999f57"):
            raise ValueError("The measurement differs from Sigma VI")
        if check["mismatches"] or not check["compared"] or lifted["leftovers"] \
                or fast_check["mismatches"] or not fast_check["compared"] or fast["leftovers"]:
            raise ValueError("Lifted calls differ from the original instructions")
        bindings = [int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]+)u", (tmp / "stage_ids.inc").read_text())]
        bridge = {addr if addr < 0x802ece30 else (6 << 32) | addr for i, addr in enumerate(bindings) if mask & (1 << i)}
        native = set(bridge)
        with open("config/functions.tsv") as manifest:
            functions = {identity(row["scope"], row["start"]): row for row in csv.DictReader(manifest, delimiter="\t")
                         if (campaign or row["scope"] in ("global", "overlay_temple")) and row["status"] == "match"}
        with open("native/lift/assembly.tsv") as manifest:
            assembly = {identity(row["scope"], row["start"]) for row in csv.DictReader(manifest, delimiter="\t")}
        if mask.bit_length() > len(bindings) or not native <= functions.keys() \
                or not native_calls.keys() | fast_native.keys() <= functions.keys() | assembly:
            raise ValueError("Unexpected bridge manifest")
        fast_assembly = {a: fast_native.pop(a) for a in assembly & fast_native.keys()}
        assembly_calls = {a: native_calls.pop(a) for a in assembly & native_calls.keys()}
        native |= native_calls.keys()
        interpreted = counts.keys() & functions.keys()
        extents = [(addr, identity(row["scope"], row["end"])) for addr, row in sorted(functions.items())]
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
        matched = {pc for addr, end in extents for pc in range(addr, end, 4)}
        fast_record = dict(interpreted=sum(fast_counts.values()),
                           matched_fetches=sum(n for pc, n in fast_counts.items() if pc in matched),
                           interpreted_functions=len(fast_counts.keys() & functions.keys()),
                           lifted_functions=len(fast_native), lifted_calls=fast["calls"] - sum(fast_assembly.values()),
                           lifted_compared=fast_check["compared"], lifted_mismatches=fast_check["mismatches"],
                           lifted_switched=fast_check["switched"])
        rest = blocks(pc for pc in counts if pc not in matched)
        other = [dict(scope=SCOPES[a >> 32], start=f"{a & 0xffffffff:08X}", end=f"{b & 0xffffffff:08X}",
                      fetches=sum(counts.get(pc, 0) for pc in range(a, b, 4))) for a, b in rest]
        top = [dict(scope=functions[a]["scope"], start=functions[a]["start"],
                    name=functions[a]["name"], fetches=costs[a])
               for a in sorted(costs, key=costs.get, reverse=True)[:5] if costs[a]]
        return dict(revision=subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip(),
                    steps=len(trace.splitlines()), bridge_calls=calls, bridge_functions=len(bridge),
                    interpreted_entries=sum(counts[addr] for addr in interpreted),
                    interpreted_functions=len(interpreted), mixed_functions=len(native & interpreted),
                    method="campaign-v2" if campaign else "temple-v3", top=top,
                    unrecovered=sorted(other, key=lambda r: -r["fetches"])[:5],
                    assembly_functions=len(assembly_calls), assembly_calls=sum(assembly_calls.values()),
                    lifted_switched=check["switched"], fast=fast_record,
                    lifted_available=lifted["available"] - len(assembly), lifted_live=lifted["live"] - len(assembly),
                    lifted_functions=len(native_calls), lifted_calls=lifted["calls"] - sum(assembly_calls.values()),
                    lifted_compared=check["compared"], lifted_mismatches=check["mismatches"], matched_fetches=sum(costs.values()), interpreted=sum(counts.values()), baseline=sum(baseline.values()))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("--campaign", action="store_true", help="profile Sigma VI through Prison entry")
    parser.add_argument("--detail", help="write every executed matched function, its remaining "
                        "interpreter fetches, native calls and lift result (counts only)")
    args = parser.parse_args()
    print(json.dumps(measure(args.rom, args.detail, args.campaign), indent=2))
