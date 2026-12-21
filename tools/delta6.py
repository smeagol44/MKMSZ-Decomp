"""Build and check the Delta VI synthetic fixtures across host configurations.

For every fixture in experiments/delta6 and every configuration that the host
can build, the runner records five levels separately:

  syntax    the compiler accepts the translation unit (-fsyntax-only)
  object    it emits an object file
  link      it links an executable
  execute   the executable runs and exits with status 0
  behavior  every compared line equals the independent oracle

A configuration that cannot be built on this host is recorded as unavailable,
never as a failure or a pass. Lines starting with "hazard" depend on host
placement or evaluation mode; they are recorded, not compared. Mutants
(deliberately broken rules) must fail the behavior level, and the address
misuse cases must fail to compile. Results go to build/delta6.json.

No ROM, game code or media is read. src/ is never included or modified.
"""

import argparse
import json
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
import delta6_oracles as oracles  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
FIXTURES = ROOT / "experiments/delta6"
OUT = ROOT / "build/delta6.json"
# Exit statuses: every check ran and passed; a check failed or a control was
# not established; no configuration could build on this host (the report is
# still written, with every level recorded as unavailable or not run).
EXIT_OK, EXIT_FAILED, EXIT_NO_CONFIG = 0, 1, 2
WARN = ["-Wall", "-Wextra", "-Werror", "-Wconversion", "-Wno-sign-conversion", "-Wno-float-conversion"]
FREE = ["-m32", "-DDELTA6_FREESTANDING", "-ffreestanding", "-nostdlib", "-static", "-fno-pie"]

# name: (compiler, compile flags, link-only flags, note)
CONFIGS = {
    "gcc-m64-O2": ("gcc", ["-std=c11", "-O2"], [], "x86-64 hosted, glibc"),
    "gcc-m64-O0": ("gcc", ["-std=c11", "-O0"], [], "x86-64 hosted, no optimization"),
    "gcc-m64-nopie": ("gcc", ["-std=c11", "-O2", "-fno-pie"], ["-no-pie"], "x86-64, objects below 4 GiB"),
    "gcc-m64-asan-ubsan": ("gcc", ["-std=c11", "-O1", "-fsanitize=address,undefined",
                                   "-fno-sanitize-recover=all", "-fno-omit-frame-pointer"], [],
                           "x86-64 with AddressSanitizer and UBSan"),
    "gcc-m64-v3-gnu": ("gcc", ["-std=gnu11", "-O2", "-march=x86-64-v3"], [],
                       "x86-64-v3 (FMA), GNU mode: contraction allowed"),
    "clang-m64-O2": ("clang", ["-std=c11", "-O2"], [], "x86-64 hosted, glibc"),
    "clang-m64-ubsan-trap": ("clang", ["-std=c11", "-O1", "-fsanitize=undefined",
                                       "-fsanitize-trap=undefined"], [],
                             "x86-64 with UBSan in trap mode (no runtime library needed)"),
    "clang-m64-v3": ("clang", ["-std=c11", "-O2", "-march=x86-64-v3"], [],
                     "x86-64-v3 (FMA), clang's default contraction"),
    "gcc-m32-free-x87": ("gcc", ["-std=c11", "-O2", *FREE], ["-no-pie"],
                         "i386 freestanding, x87 floating point"),
    "gcc-m32-free-sse": ("gcc", ["-std=c11", "-O2", "-msse2", "-mfpmath=sse", *FREE], ["-no-pie"],
                         "i386 freestanding, SSE2 floating point"),
    "clang-m32-free": ("clang", ["-std=c11", "-O2", *FREE], [], "i386 freestanding"),
}

# name: (sources, oracle, strict, extra flags). Paths are relative to the
# repository root. production_probe compiles unmodified src/ units, so it
# keeps the warnings visible instead of failing on them.
FIXTURE_SET = {
    "components": (["experiments/delta6/components.c"], oracles.components, True, WARN),
    "addr_model": (["experiments/delta6/addr_model.c"], oracles.addr_model, True, WARN),
    "timing": (["experiments/delta6/timing.c"], oracles.timing, True, WARN),
    "seedplace": (["experiments/delta6/seedplace.c"], oracles.seedplace, True, WARN),
    "float_probe": (["experiments/delta6/float_probe.c"], oracles.float_probe, False, [*WARN, "-fno-math-errno"]),
    "production_probe": (["experiments/delta6/production_probe.c", *oracles.PRODUCTION_UNITS],
                         oracles.production_probe, True, ["-Wall", "-Wextra", f"-I{ROOT / 'src/n64/include'}"]),
}

MUTANTS = [
    ("components", "DELTA6_MUTANT_SRAV", "arithmetic shift performed as a logical shift"),
    ("components", "DELTA6_MUTANT_RNG_FLOOR", "random_seed with floor instead of truncating division"),
    ("components", "DELTA6_MUTANT_WAIT_NOWRAP", "dispatcher waits without s16 wrap"),
    ("components", "DELTA6_MUTANT_ROOT_FLOOR", "vector root with floor instead of truncating division"),
    ("addr_model", "DELTA6_MUTANT_NOGEN", "handles that ignore generations"),
    ("timing", "DELTA6_MUTANT_SMEAR", "interpolation across a teleport"),
    ("timing", "DELTA6_MUTANT_FRAME_INPUT", "inputs latched per presentation frame"),
    ("seedplace", "DELTA6_MUTANT_LE", "hash words read little-endian"),
]
MISUSE_CASES = {1: "host pointer as a guest address", 2: "address arithmetic without the resolver",
                3: "guest address used as a handle", 4: "guest address read as an integer",
                5: "comparison without a stated rule"}


NOT_LAUNCHED = "not launched: "


def run(cmd, timeout=120):
    """Run a command. A timeout or an executable that cannot start returns status None."""
    try:
        p = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
        return p.returncode, p.stdout, p.stderr
    except subprocess.TimeoutExpired:
        return None, "", "timeout"
    except OSError as exc:              # missing, not executable or otherwise unlaunchable
        return None, "", NOT_LAUNCHED + type(exc).__name__


def version(cc):
    """The compiler's first --version line, or None when it is absent or cannot run."""
    if not shutil.which(cc):
        return None
    code, out, _ = run([cc, "--version"])
    return out.splitlines()[0] if code == 0 and out else None


def available(name, tmp):
    """A configuration is available when a trivial fixture links and runs."""
    cc, flags, link, _ = CONFIGS[name]
    if not shutil.which(cc):
        return False, f"{cc} not found"
    probe = tmp / "probe.c"
    probe.write_text('#include "emit.h"\nstatic int d6_main(void) { out_s("ok\\n"); return 0; }\n')
    exe = tmp / f"probe-{name}"
    code, _, err = run([cc, *flags, f"-I{FIXTURES}", str(probe), "-o", str(exe), *link])
    if code != 0:
        return False, (err.strip().splitlines() or ["build failed"])[-1][:200]
    code, out, err = run([str(exe)])
    if code != 0 or out != "ok\n":
        return False, f"probe did not run (status {code})"
    return True, None


def compare(expected, got):
    got_cmp = [line for line in got if not line.startswith("hazard")]
    mismatches = [(i, e, g) for i, (e, g) in enumerate(zip(expected, got_cmp)) if e != g]
    if len(expected) != len(got_cmp):
        mismatches.append((min(len(expected), len(got_cmp)), f"{len(expected)} lines", f"{len(got_cmp)} lines"))
    first = None
    if mismatches:
        i, e, g = mismatches[0]
        first = {"line": i, "expected": e[:160], "got": g[:160]}
    return {"compared": len(expected), "mismatched": len(mismatches), "first": first}


def build_and_run(fixture, cfg, tmp, defines=()):
    sources, oracle, strict, extra = FIXTURE_SET[fixture]
    cc, flags, link, _ = CONFIGS[cfg]
    base = [cc, *flags, f"-I{FIXTURES}", *extra, *[f"-D{d}" for d in defines]]
    tag = "-".join([fixture, cfg, *defines])
    rec = {"syntax": False, "object": False, "link": False, "execute": False, "behavior": None}
    objects, warnings = [], 0
    for level in ("syntax", "object"):
        for i, src in enumerate(sources):
            path = ROOT / src
            if level == "syntax":
                code, _, err = run([*base, "-fsyntax-only", str(path)])
                warnings += err.count("warning:")
            else:
                obj = tmp / f"{tag}-{i}.o"
                code, _, err = run([*base, "-c", str(path), "-o", str(obj)])
                objects.append(str(obj))
            if code != 0:
                rec["error"] = f"{src}: " + err.strip()[:400]
                return rec, []
        rec[level] = True
    rec["warnings"] = warnings
    exe = tmp / tag
    code, _, err = run([*base, *objects, "-o", str(exe), *link])
    rec["link"] = code == 0
    if not rec["link"]:
        rec["error"] = err.strip()[:400]
        return rec, []
    code, out, err = run([str(exe)])
    rec["execute"] = code == 0
    rec["status"] = code
    if not rec["execute"]:
        rec["error"] = err.strip()[:400]
        return rec, []
    lines = out.splitlines()
    bits = int(lines[0].split()[1]) if lines and lines[0].startswith("pointer_bits") else None
    rec["pointer_bits"] = bits
    result = compare(oracle(bits), lines)
    rec.update(result)
    rec["behavior"] = result["mismatched"] == 0
    hazards = [line for line in lines if line.startswith("hazard")]
    if hazards:
        rec["hazards"] = hazards
    return rec, lines


def misuse(tmp):
    """Each case must be rejected with struct types while its plain-typedef control compiles.

    A row is "rejected" only when the control builds and the struct build stops
    with a compiler diagnostic. A failing control, a timeout or a compiler that
    could not run leaves the case unestablished, never counted as a rejection.
    """
    results = {}
    for cc in ("gcc", "clang"):
        if not shutil.which(cc):
            continue
        for case, what in MISUSE_CASES.items():
            row = {"what": what}
            for plain in (False, True):
                cmd = [cc, "-std=c11", "-c", f"-DDELTA6_CASE={case}", str(FIXTURES / "addr_misuse.c"),
                       "-o", str(tmp / "misuse.o")]
                if plain:
                    cmd.insert(2, "-DDELTA6_PLAIN")
                code, _, err = run(cmd)
                key = "plain" if plain else "struct"
                row[f"{key}_compiles"] = code == 0
                row[f"{key}_outcome"] = ("not-launched" if code is None and err.startswith(NOT_LAUNCHED)
                                         else "timeout" if code is None else "compiled" if code == 0
                                         else "diagnostic" if "error" in err else "compiler-failure")
            if row["struct_outcome"] == "compiled":
                row["status"] = "accepted"
            elif row["plain_outcome"] != "compiled":
                row["status"] = "invalid-control"
            elif row["struct_outcome"] != "diagnostic":
                row["status"] = "inconclusive"
            else:
                row["status"] = "rejected"
            results[f"{cc}:{case}"] = row
    return results


def ladder(report):
    """Levels for production source: Delta IV receipts plus this probe."""
    probe, audit = ROOT / "build/portability.json", ROOT / "build/portability-audit.json"
    out = {"note": "Production units only. Synthetic fixtures are not counted here.",
           "units": None, "m32": {}, "m64": {}}
    if probe.exists() and audit.exists():
        p, a = json.loads(probe.read_text()), json.loads(audit.read_text())
        out["units"] = p["64"]["units"]
        for bits in ("32", "64"):
            out[f"m{bits}"] = {"syntax_accepted": p[bits]["units"] - len(p[bits]["rejected"]),
                               "object_accepted": a["objects"][bits]["units"] - a["objects"][bits]["rejected"]}
    pp = report["fixtures"].get("production_probe", {}).get("results", {})
    for bits, cfgs in (("32", ("gcc-m32-free-x87", "gcc-m32-free-sse", "clang-m32-free")),
                       ("64", ("gcc-m64-O2", "clang-m64-O2"))):
        ran = [pp[c] for c in cfgs if c in pp and not pp[c].get("unavailable")]
        n = len(oracles.PRODUCTION_UNITS)
        out[f"m{bits}"]["executed_units"] = n if ran and all(r["execute"] for r in ran) else 0
        out[f"m{bits}"]["behavior_verified_units"] = n if ran and all(r["behavior"] for r in ran) else 0
        out[f"m{bits}"]["behavior_verified_functions"] = len(oracles.PRODUCTION_FUNCTIONS) if out[f"m{bits}"]["behavior_verified_units"] else 0
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--randomizer", help="MKMSZ-Randomizer checkout for the candidate-generator comparison")
    ap.add_argument("--config", action="append", choices=sorted(CONFIGS), help="limit to these configurations")
    ap.add_argument("--out", default=str(OUT), help="report path (default build/delta6.json)")
    args = ap.parse_args(argv)

    report = {"method": "delta6-v1", "host": {"machine": platform.machine(), "system": platform.system(),
                                              "release": platform.release(), "python": platform.python_version(),
                                              "gcc": version("gcc"), "clang": version("clang")},
              "configs": {}, "fixtures": {}, "mutants": [], "misuse": {}, "compat": None}
    failures = []
    with tempfile.TemporaryDirectory() as td:
        tmp = Path(td)
        names = args.config or list(CONFIGS)
        for name in names:
            ok, why = available(name, tmp)
            report["configs"][name] = {"command": " ".join([CONFIGS[name][0], *CONFIGS[name][1]]),
                                       "note": CONFIGS[name][3], "available": ok, "reason": why}
        for fixture, (_, _, strict, _) in FIXTURE_SET.items():
            report["fixtures"][fixture] = {"strict": strict, "results": {}}
            for name in names:
                if not report["configs"][name]["available"]:
                    report["fixtures"][fixture]["results"][name] = {"unavailable": True}
                    continue
                rec, _ = build_and_run(fixture, name, tmp)
                report["fixtures"][fixture]["results"][name] = rec
                if strict and rec["behavior"] is not True:
                    failures.append(f"{fixture} under {name}")
        reference = next((n for n in ("gcc-m64-O2", *names) if report["configs"].get(n, {}).get("available")), None)
        for fixture, define, what in MUTANTS:
            if reference is None:
                # Nothing can build here: record the control as not run, not as caught or missed.
                report["mutants"].append({"fixture": fixture, "define": define, "what": what, "config": None,
                                          "caught": None, "mismatched": None})
                continue
            rec, _ = build_and_run(fixture, reference, tmp, (define,))
            caught = rec["behavior"] is False
            report["mutants"].append({"fixture": fixture, "define": define, "what": what, "config": reference,
                                      "caught": caught, "mismatched": rec.get("mismatched")})
            if not caught:
                failures.append(f"mutant {define} not caught")
        report["misuse"] = misuse(tmp) if reference is not None else {}
        for key, row in report["misuse"].items():
            if row["status"] != "rejected":
                failures.append(f"misuse {key} {row['status']}")
    timing_ref = {line.split()[2]: line for line in oracles.timing_hazards()}
    for name, rec in report["fixtures"]["timing"]["results"].items():
        for line in rec.get("hazards", []):
            parts = line.split()
            if parts[1] == "float_ticks":
                rec.setdefault("float_ticks_match_ieee", {})[parts[2]] = line == timing_ref[parts[2]]
    if args.randomizer:
        compared, equal = oracles.mkmszr_compat(args.randomizer)
        rev = run(["git", "-C", args.randomizer, "rev-parse", "HEAD"])[1].strip() or None
        report["compat"] = {"compared": compared, "equal": equal, "revision": rev,
                            "note": "oracle candidate() against mkmszr.global_generation.candidate_permutation; "
                                    "the C compat lines equal the oracle under every strict configuration"}
        if compared == 0 or equal != compared:
            failures.append("randomizer candidate comparison")
    report["ladder"] = ladder(report)
    report["failures"] = failures
    runnable = any(c["available"] for c in report["configs"].values())
    report["exit_status"] = EXIT_FAILED if failures else EXIT_OK if runnable else EXIT_NO_CONFIG
    out = Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, indent=1) + "\n")
    print(summary(report))
    print(out)
    return report["exit_status"]


def summary(report):
    lines = []
    avail = [n for n, c in report["configs"].items() if c["available"]]
    lines.append(f"configurations: {len(avail)} of {len(report['configs'])} available")
    for n, c in report["configs"].items():
        if not c["available"]:
            lines.append(f"  unavailable {n}: {c['reason']}")
    for fixture, data in report["fixtures"].items():
        row = []
        for n in avail:
            r = data["results"][n]
            if r["behavior"]:
                row.append("ok")
            elif r["behavior"] is False:
                row.append(f"{r['mismatched']}/{r['compared']} differ")
            else:
                row.append("not run")
        lines.append(f"{fixture:12s} " + ", ".join(f"{n}={v}" for n, v in zip(avail, row)))
    ran = [m for m in report["mutants"] if m["caught"] is not None]
    if ran:
        lines.append(f"mutants caught: {sum(m['caught'] for m in ran)} of {len(ran)}")
    else:
        lines.append(f"mutants: not run ({len(report['mutants'])} defined, no runnable configuration)")
    if report["misuse"]:
        statuses = [r["status"] for r in report["misuse"].values()]
        lines.append(f"address misuse: {statuses.count('rejected')} of {len(statuses)} rejected with a working "
                     "plain-typedef control" + "".join(f", {statuses.count(k)} {k}" for k in
                                                         ("accepted", "invalid-control", "inconclusive")
                                                         if k in statuses))
    else:
        lines.append("address misuse: not run")
    if report["compat"]:
        c = report["compat"]
        lines.append(f"MKMSZR candidate generator: {c['equal']} of {c['compared']} permutations equal")
    lines.append("failures: " + (", ".join(report["failures"]) or "none"))
    if not avail:
        lines.append("no configuration could build on this host: nothing was verified")
    return "\n".join(lines)


if __name__ == "__main__":
    sys.exit(main())
