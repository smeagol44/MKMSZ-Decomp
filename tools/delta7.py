"""Build and check the Delta VII fixtures across host configurations.

Delta VII widens Delta VI's host tests. It reuses Delta VI's configurations,
output layer and level ladder (syntax, object, link, execute, behavior) and
adds:

* three production probes that compile unmodified src/ units and compare them
  with independent oracles (tools/delta7_oracles.py): the inventory and XP
  tier units, the inventory selection unit (a "layout-only" unit whose 64-bit
  rejection is recorded with its cause), and the fixed-point transform helpers;
* a responsiveness fixture (scheduling) and a lifetime fixture (overlay-scoped
  code references and a reference-counted cache);
* a Windows x64 configuration built with MinGW-w64 (LLP64). It is executed
  only where a Windows loader works on this host; otherwise its execute and
  behavior levels are recorded as unavailable, never as passed;
* oracle mutants: plausible misreadings of each production contract must
  disagree with the unmodified production output.

Lines starting with "hazard" are recorded and never compared. Lines starting
with "fp" depend on IEEE binary32 evaluation; they are compared strictly only
under configurations that evaluate binary32 without x87 excess precision or
contraction, and are reported separately elsewhere.

No ROM, image or media is read. src/ is compiled as it is and never modified.
"""

import argparse
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
import delta6 as d6  # noqa: E402
import delta7_oracles as oracles  # noqa: E402

ROOT = d6.ROOT
FIXTURES = ROOT / "experiments/delta7"
EMIT = ROOT / "experiments/delta6"
INCLUDE = ROOT / "src/n64/include"
OUT = ROOT / "build/delta7.json"
EXIT_OK, EXIT_FAILED, EXIT_NO_CONFIG = 0, 1, 2

MINGW = "x86_64-w64-mingw32-gcc"
CONFIGS = dict(d6.CONFIGS)
# GCC's -fsanitize=undefined leaves out float-cast-overflow; Delta VII adds it.
_cc, _fl, _ln, _note = CONFIGS["gcc-m64-asan-ubsan"]
CONFIGS["gcc-m64-asan-ubsan"] = (_cc, [*_fl, "-fsanitize=float-cast-overflow"], _ln,
                                 _note + ", plus float-cast-overflow")
CONFIGS["mingw-w64-O2"] = (MINGW, ["-std=c11", "-O2"], ["-static"],
                           "Windows x64 (LLP64), MinGW-w64; runs only where a Windows loader works")
# Configurations whose binary32 arithmetic is not plain IEEE per operation.
FP_RELAXED = {"gcc-m32-free-x87": "x87 excess precision", "clang-m32-free": "x87 excess precision",
              "clang-m64-v3": "FMA contraction", "gcc-m64-v3-gnu": "contraction allowed (GNU mode)"}

PROD_WARN = ["-Wall", "-Wextra", f"-I{INCLUDE}"]
# name: (sources, oracle, strict, extra flags, expected 64-bit rejection marker)
FIXTURE_SET = {
    "production_inventory": (["experiments/delta7/production_inventory.c",
                              *oracles.PRODUCTION["production_inventory"]["units"]],
                             oracles.production_inventory, True, PROD_WARN, None),
    "production_selection": (["experiments/delta7/production_selection.c",
                              *oracles.PRODUCTION["production_selection"]["units"]],
                             oracles.production_selection, True, PROD_WARN, "check_actor"),
    "production_transform": (["experiments/delta7/production_transform.c",
                              *oracles.PRODUCTION["production_transform"]["units"]],
                             oracles.production_transform, True, PROD_WARN, None),
    "responsiveness": (["experiments/delta7/responsiveness.c"], oracles.responsiveness, True, d6.WARN, None),
    "lifetime": (["experiments/delta7/lifetime.c"], oracles.lifetime, True, d6.WARN, None),
}
MUTANTS = [
    ("responsiveness", "DELTA7_MUTANT_LATE_LATCH", "an input on a tick boundary latched by the earlier tick"),
    ("lifetime", "DELTA7_MUTANT_NOGEN_LOAD", "code references that ignore the load generation"),
    ("lifetime", "DELTA7_MUTANT_NOREF", "a release that frees without counting references"),
    ("lifetime", "DELTA7_MUTANT_BULK_ALL", "a bulk release that also frees 512-entry palettes"),
]


def wine():
    for cand in ("wine64", "wine", "/usr/lib/wine/wine64"):
        path = shutil.which(cand) or (cand if os.path.exists(cand) else None)
        if path:
            return path
    return None


def launcher(cfg):
    return [wine()] if cfg.startswith("mingw") and wine() else []


def available(name, tmp):
    """(buildable, runnable, reason). A configuration that cannot run still records syntax to link."""
    cc, flags, link, _ = CONFIGS[name]
    if not shutil.which(cc):
        return False, False, f"{cc} not found"
    probe = tmp / "probe.c"
    probe.write_text('#include "emit.h"\nstatic int d6_main(void) { out_s("ok\\n"); return 0; }\n')
    exe = tmp / f"probe-{name}"
    code, _, err = d6.run([cc, *flags, f"-I{EMIT}", str(probe), "-o", str(exe), *link])
    if code != 0:
        return False, False, (err.strip().splitlines() or ["build failed"])[-1][:200]
    if name.startswith("mingw") and not wine():
        return True, False, "no Windows loader on this host"
    env = dict(os.environ, WINEDEBUG="-all")
    try:
        p = subprocess.run([*launcher(name), str(exe)], capture_output=True, text=True, timeout=120, env=env)
        code, out = p.returncode, p.stdout
    except (OSError, subprocess.TimeoutExpired) as exc:
        return True, False, f"probe did not run ({type(exc).__name__})"
    if code != 0 or out.replace("\r", "") != "ok\n":
        return True, False, f"probe did not run (status {code})"
    return True, True, None


def split_fp(expected, got):
    ex = [line for line in expected if line.startswith("fp ")]
    gt = [line for line in got if line.startswith("fp ")]
    return (([l for l in expected if not l.startswith("fp ")], [l for l in got if not l.startswith("fp ")]), (ex, gt))


def build_and_run(fixture, cfg, tmp, runnable, defines=()):
    sources, oracle, strict, extra, reject64 = FIXTURE_SET[fixture]
    cc, flags, link, _ = CONFIGS[cfg]
    probe_ub = [] if "san" in cfg else ["-DDELTA7_OUT_OF_RANGE"]
    base = [cc, *flags, f"-I{EMIT}", *extra, *probe_ub, *[f"-D{d}" for d in defines]]
    tag = "-".join([fixture, cfg, *defines])
    rec = {"syntax": False, "object": False, "link": False, "execute": None, "behavior": None}
    objects, warnings = [], 0
    for level in ("syntax", "object"):
        for i, src in enumerate(sources):
            path = ROOT / src
            if level == "syntax":
                code, _, err = d6.run([*base, "-fsyntax-only", str(path)])
                warnings += err.count("warning:")
            else:
                obj = tmp / f"{tag}-{i}.o"
                code, _, err = d6.run([*base, "-c", str(path), "-o", str(obj)])
                objects.append(str(obj))
            if code != 0:
                rec["error"] = f"{src}: " + err.strip()[:400]
                if reject64 and reject64 in err:
                    rec["expected_rejection"] = "layout assertion in actors.h (32-bit target sizes)"
                return rec, []
        rec[level] = True
    rec["warnings"] = warnings
    exe = tmp / tag
    code, _, err = d6.run([*base, *objects, "-o", str(exe), *link])
    rec["link"] = code == 0
    if not rec["link"]:
        rec["error"] = err.strip()[:400]
        return rec, []
    if not runnable:
        rec["execute_unavailable"] = "no loader for this target on the host"
        return rec, []
    env = dict(os.environ, WINEDEBUG="-all")
    try:
        p = subprocess.run([*launcher(cfg), str(exe)], capture_output=True, text=True, timeout=300, env=env)
        code, out, err = p.returncode, p.stdout.replace("\r", ""), p.stderr
    except (OSError, subprocess.TimeoutExpired) as exc:
        code, out, err = None, "", type(exc).__name__
    rec["execute"] = code == 0
    rec["status"] = code
    if not rec["execute"]:
        rec["error"] = err.strip()[:400]
        return rec, []
    lines = out.splitlines()
    bits = int(lines[0].split()[1]) if lines and lines[0].startswith("pointer_bits") else None
    rec["pointer_bits"] = bits
    expected = oracle(bits)
    got = [line for line in lines if not line.startswith("hazard")]
    (ex_main, got_main), (ex_fp, got_fp) = split_fp(expected, got)
    relaxed = cfg in FP_RELAXED
    if relaxed:
        result = d6.compare(ex_main, got_main)
        fp = d6.compare(ex_fp, got_fp)
        rec["fp"] = {"relaxed": FP_RELAXED[cfg], "compared": fp["compared"], "mismatched": fp["mismatched"]}
    else:
        result = d6.compare(expected, got)
    rec.update(result)
    rec["behavior"] = result["mismatched"] == 0
    hazards = [line for line in lines if line.startswith("hazard")]
    if hazards:
        rec["hazards"] = hazards[:20]
    return rec, lines


def ub_check(tmp):
    """Build the transform probe with its out-of-range block under UBSan.

    The block converts floats of 2^15 and above to int through
    matrix_pack_fixed. That is undefined behavior in C; the sanitizer must
    report it in the production unit. On the target the conversion has a
    defined hardware result, so a host port cannot rely on C semantics here.
    """
    if not shutil.which("gcc"):
        return {"status": "unavailable", "reason": "gcc not found"}
    sources, _, _, extra, _ = FIXTURE_SET["production_transform"]
    exe = tmp / "ub-check"
    code, _, err = d6.run(["gcc", "-std=c11", "-O1", "-fsanitize=float-cast-overflow", "-fno-sanitize-recover=all",
                           f"-I{EMIT}", *extra, "-DDELTA7_OUT_OF_RANGE", *[str(ROOT / s) for s in sources],
                           "-o", str(exe)])
    if code != 0:
        return {"status": "unavailable", "reason": (err.strip().splitlines() or ["build failed"])[-1][:200]}
    code, _, err = d6.run([str(exe)])
    hit = "math_80089FA0.c" in err and "outside the range" in err
    return {"status": "reported" if hit and code != 0 else "missed", "exit": code,
            "diagnostic": (err.strip().splitlines() or [""])[0][:200]}


def production_ladder(report):
    """Units and functions executed and behavior-verified, Delta VI plus Delta VII."""
    d6_units, d6_funcs = len(d6.oracles.PRODUCTION_UNITS), len(d6.oracles.PRODUCTION_FUNCTIONS)
    rows = {}
    for bits, cfgs in (("32", ("gcc-m32-free-x87", "gcc-m32-free-sse", "clang-m32-free")),
                       ("64", ("gcc-m64-O2", "clang-m64-O2"))):
        units, funcs = 0, 0
        for fixture, spec in oracles.PRODUCTION.items():
            res = report["fixtures"].get(fixture, {}).get("results", {})
            ran = [res[c] for c in cfgs if c in res and not res[c].get("unavailable")]
            if ran and all(r.get("behavior") for r in ran):
                units += len(spec["units"])
                funcs += len(spec["functions"])
        rows[f"m{bits}"] = {"delta6_units": d6_units, "delta6_functions": d6_funcs,
                            "delta7_units": units, "delta7_functions": funcs,
                            "behavior_verified_units": d6_units + units,
                            "behavior_verified_functions": d6_funcs + funcs}
    rows["note"] = ("Delta VI counts are carried from its own report and rerun by make delta6-experiments. "
                    "Counts are units and functions at a level, not progress toward a port.")
    return rows


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--config", action="append", choices=sorted(CONFIGS), help="limit to these configurations")
    ap.add_argument("--prototypes", action="store_true", help="also build the Aurora dependency prototypes")
    ap.add_argument("--out", default=str(OUT), help="report path (default build/delta7.json)")
    args = ap.parse_args(argv)

    report = {"method": "delta7-v1",
              "host": {"machine": platform.machine(), "system": platform.system(), "release": platform.release(),
                       "python": platform.python_version(), "gcc": d6.version("gcc"), "clang": d6.version("clang"),
                       "mingw": d6.version(MINGW), "windows_loader": wine()},
              "configs": {}, "fixtures": {}, "mutants": [], "oracle_mutants": [], "prototypes": None}
    failures = []
    with tempfile.TemporaryDirectory() as td:
        tmp = Path(td)
        names = args.config or list(CONFIGS)
        runnable = {}
        for name in names:
            ok, run_ok, why = available(name, tmp)
            runnable[name] = run_ok
            report["configs"][name] = {"command": " ".join([CONFIGS[name][0], *CONFIGS[name][1]]),
                                       "note": CONFIGS[name][3], "available": ok, "runnable": run_ok,
                                       "reason": why}
        outputs = {}
        for fixture, (_, _, strict, _, reject64) in FIXTURE_SET.items():
            report["fixtures"][fixture] = {"strict": strict, "results": {}}
            for name in names:
                if not report["configs"][name]["available"]:
                    report["fixtures"][fixture]["results"][name] = {"unavailable": True}
                    continue
                rec, lines = build_and_run(fixture, name, tmp, runnable[name])
                report["fixtures"][fixture]["results"][name] = rec
                if lines:
                    outputs.setdefault(fixture, {})[name] = lines
                if rec.get("expected_rejection"):
                    continue
                if not runnable[name]:
                    if not rec["link"]:
                        failures.append(f"{fixture} does not link under {name}")
                    continue
                if strict and rec["behavior"] is not True:
                    failures.append(f"{fixture} under {name}")
        reference = next((n for n in ("gcc-m64-O2", *names) if runnable.get(n)), None)
        for fixture, define, what in MUTANTS:
            row = {"fixture": fixture, "define": define, "what": what, "config": reference,
                   "caught": None, "mismatched": None}
            if reference is not None:
                rec, _ = build_and_run(fixture, reference, tmp, True, (define,))
                row["caught"] = rec["behavior"] is False
                row["mismatched"] = rec.get("mismatched")
                if not row["caught"]:
                    failures.append(f"mutant {define} not caught")
            report["mutants"].append(row)
        for fixture, name, what, fn in oracles.oracle_mutants():
            row = {"fixture": fixture, "name": name, "what": what, "config": reference, "caught": None}
            lines = outputs.get(fixture, {}).get(reference)
            if lines:
                got = [line for line in lines if not line.startswith("hazard")]
                bits = int(got[0].split()[1])
                result = d6.compare(fn(bits), got)
                row["caught"], row["mismatched"] = result["mismatched"] > 0, result["mismatched"]
                if not row["caught"]:
                    failures.append(f"oracle mutant {name} not caught")
            report["oracle_mutants"].append(row)
        report["ub_check"] = ub_check(tmp)
        if report["ub_check"]["status"] == "missed":
            failures.append("float-cast-overflow not reported")
    report["responsiveness"] = oracles.responsiveness_summary()
    report["ladder"] = production_ladder(report)
    if args.prototypes:
        import aurora_proto
        report["prototypes"] = aurora_proto.run_all()
        failures += [f"prototype {k}" for k, v in report["prototypes"].items()
                     if isinstance(v, dict) and v.get("status") == "failed"]
    report["failures"] = failures
    runnable_any = any(c["runnable"] for c in report["configs"].values())
    report["exit_status"] = EXIT_FAILED if failures else EXIT_OK if runnable_any else EXIT_NO_CONFIG
    out = Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, indent=1) + "\n")
    print(summary(report))
    print(out)
    return report["exit_status"]


def summary(report):
    lines = []
    avail = [n for n, c in report["configs"].items() if c["available"]]
    lines.append(f"configurations: {len(avail)} of {len(report['configs'])} buildable, "
                 f"{sum(c['runnable'] for c in report['configs'].values())} runnable")
    for n, c in report["configs"].items():
        if c["reason"]:
            lines.append(f"  {n}: {c['reason']}")
    for fixture, data in report["fixtures"].items():
        cells = []
        for n in avail:
            r = data["results"][n]
            if r.get("expected_rejection"):
                cells.append(f"{n}=rejected(layout)")
            elif r.get("behavior"):
                fp = r.get("fp")
                cells.append(f"{n}=ok" + (f"(fp {fp['mismatched']}/{fp['compared']} differ)" if fp and fp["mismatched"] else ""))
            elif r.get("behavior") is False:
                cells.append(f"{n}={r['mismatched']}/{r['compared']} differ")
            elif r.get("link"):
                cells.append(f"{n}=linked")
            else:
                cells.append(f"{n}=failed")
        lines.append(f"{fixture:21s} " + ", ".join(cells))
    ran = [m for m in report["mutants"] if m["caught"] is not None]
    lines.append(f"fixture mutants caught: {sum(m['caught'] for m in ran)} of {len(ran)}")
    ran = [m for m in report["oracle_mutants"] if m["caught"] is not None]
    lines.append(f"oracle mutants caught: {sum(m['caught'] for m in ran)} of {len(ran)}")
    lad = report["ladder"]
    lines.append(f"production behavior verified: {lad['m64']['behavior_verified_units']} units / "
                 f"{lad['m64']['behavior_verified_functions']} functions at 64 bits, "
                 f"{lad['m32']['behavior_verified_units']} / {lad['m32']['behavior_verified_functions']} at 32 bits")
    if report["prototypes"]:
        for k, v in report["prototypes"].items():
            lines.append(f"prototype {k}: {v.get('status')}" + (f" ({v.get('reason')})" if v.get("reason") else ""))
    lines.append("failures: " + (", ".join(report["failures"]) or "none"))
    return "\n".join(lines)


if __name__ == "__main__":
    sys.exit(main())
