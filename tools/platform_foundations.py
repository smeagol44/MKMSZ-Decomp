"""Operation Delta X: run the host compatibility layer and production code on several host ABIs. Media-free.

Executes, on every ABI this host can run:

1. experiments/delta10/check_compat.c: the compatibility layer
   (experiments/delta10/compat/) against independent oracles. The division
   helpers against tools/target_arith.py's contract (13,187 inputs), sprintf
   against the host C library on the same cases, and the queue, timer, retrace,
   controller, DMA, address and interrupt models against expected values stated
   here.
2. Delta VI's production probe (experiments/delta6/production_probe.c, five
   unmodified units of src/) linked with the layer's division helper in place of
   the probe's own, against Delta VI's Python oracles.

ABIs: GCC -m64 (hosted), -m32 and -m32 -malign-double (freestanding i386),
Clang -m32, Clang wasm32 run under Node.js, and GCC -mx32, which is built and run
only where the kernel supports x32. Every runnable ABI must print the same
lines, apart from the pointer width and the boundary-record size check.

    python3 tools/platform_foundations.py            # build/platform-foundations.json
    python3 tools/platform_foundations.py --config clang-wasm32
"""

import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import json
import os
import re
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import delta6_oracles  # noqa: E402
import target_arith  # noqa: E402

SCHEMA = 1
METHOD = "delta10-v1"
OUT = Path("build/platform-foundations.json")
HISTORY = ROOT / "tracker/records/platform-foundations.tsv"
# Platform services the layer leaves out, grouped by what a host would build next.
GROUPS = {
    "context switch": lambda k: k.startswith("context:"),
    "threads and managers": lambda k: k in ("sdk:osCreateThread", "sdk:osStartThread", "sdk:osCreatePiManager",
                                            "sdk:osCreateViManager", "sdk:osInitialize"),
    "Controller Pak": lambda k: k.startswith("sdk:osPfs") or k.startswith("sdk:__osPfs") or k in (
        "sdk:__osCheckId", "sdk:__osCheckPackId", "sdk:__osContAddressCrc", "sdk:__osContRamRead",
        "sdk:__osContRamWrite", "sdk:__osIdCheckSum", "sdk:__osRepairPackId"),
}
EXP = ROOT / "experiments/delta10"
SERVICES = EXP / "compat/services.tsv"
FREE = ["-ffreestanding", "-nostdlib", "-static", "-fno-pie", "-fno-stack-protector", "-fno-builtin"]


CONFIGS = {
    "gcc-m64": dict(cc="gcc", flags=["-m64", "-DDELTA10_HOSTED", "-fno-builtin"], link=["-m64"], run="native",
                    note="hosted x86-64"),
    "gcc-m32": dict(cc="gcc", flags=["-m32", "-DDELTA10_I386", *FREE], link=["-m32", *FREE, "-no-pie"],
                    free=True, run="native", note="freestanding i386, System V record alignment"),
    "gcc-m32-align-double": dict(cc="gcc", flags=["-m32", "-malign-double", "-DDELTA10_I386", *FREE],
                                 link=["-m32", *FREE, "-no-pie"], free=True, run="native",
                                 note="freestanding i386 with o32 record alignment"),
    "clang-m32": dict(cc="clang", flags=["-m32", "-DDELTA10_I386", *FREE], link=["-m32", *FREE, "-no-pie", "-fuse-ld=lld"],
                      free=True, run="native", note="freestanding i386, Clang"),
    "clang-wasm32": dict(cc="clang", flags=["--target=wasm32-unknown-unknown", "-DDELTA10_WASM", "-nostdlib",
                                            "-fno-builtin", "-fno-common"],
                         link=["--target=wasm32-unknown-unknown", "-nostdlib", "-Wl,--no-entry",
                               "-Wl,--export=delta10_start", "-Wl,-z,stack-size=1048576"],
                         free=True, run="node",
                         note="WebAssembly under Node.js; -fno-common, since Clang 18's back end crashes on common symbols"),
    "gcc-x32": dict(cc="gcc", flags=["-mx32", "-DDELTA10_X32", *FREE], link=["-mx32", *FREE, "-no-pie"],
                    free=True, run="native", optional_run=True,
                    note="freestanding x32; runs only where the kernel enables x32"),
}
# The whole-matrix certification: every configuration here must build and run both
# checks, and an optional_run configuration must at least build both. A run of fewer
# configurations (--config) still reports agreement, labelled partial.
CERTIFIED = [n for n, c in CONFIGS.items() if not c.get("optional_run")]

NODE_RUNNER = r"""
const fs = require('fs');
const bytes = fs.readFileSync(process.argv[2]);
let memory; const out = [];
WebAssembly.instantiate(bytes, {env: {delta10_write: (p, n) => {
  out.push(Buffer.from(memory.buffer, p, n).toString('latin1')); }}}).then(({instance}) => {
  memory = instance.exports.memory;
  const r = instance.exports.delta10_start();
  process.stdout.write(out.join(''));
  process.exit(r);
}).catch(e => { console.error(String(e)); process.exit(3); });
"""


def write_vectors(dest):
    """experiments/delta10/check_compat.c reads tools/target_arith.py's inputs from the build tree."""
    pairs = target_arith.vectors()
    dest.mkdir(parents=True, exist_ok=True)
    rows = ",\n".join(f"{{0x{a:016X}ull, 0x{b:016X}ull}}" for a, b in pairs)
    (dest / "arith_vectors.h").write_text(
        "/* generated by tools/platform_foundations.py from tools/target_arith.py */\n"
        f"#define ARITH_COUNT {len(pairs)}u\nstatic const uint64_t arith_vectors[{len(pairs)}][2] = {{\n{rows}\n}};\n")
    return pairs


def build(name, cfg, sources, work, extra=()):
    """Compile each (path, per-file flags) and link. Returns (binary or None, error)."""
    cc = cfg["cc"]
    if not shutil.which(cc):
        return None, f"{cc} not found"

    # Delta XI: the objects are independent, so they compile in parallel. The first
    # failure in source order is reported, as the serial loop reported it.
    def compile_one(item):
        i, (src, flags) = item
        obj = work / f"{name}-{i}.o"
        cmd = [cc, "-O2", "-std=gnu99", "-fcommon", "-w", *cfg["flags"], *extra, *flags, "-c", str(src), "-o", str(obj)]
        p = subprocess.run(cmd, capture_output=True, text=True)
        if p.returncode:
            return None, f"compile {Path(src).name}: " + (p.stderr.strip().splitlines() or ["failed"])[-1]
        return str(obj), None
    with ThreadPoolExecutor(min(len(sources), os.cpu_count() or 2) or 1) as pool:
        done = list(pool.map(compile_one, enumerate(sources)))
    objs = []
    for obj, err in done:
        if err:
            return None, err
        objs.append(obj)
    out = work / (name + (".wasm" if cfg["run"] == "node" else ""))
    p = subprocess.run([cc, *cfg["link"], *objs, "-o", str(out)], capture_output=True, text=True)
    if p.returncode:
        return None, "link: " + (p.stderr.strip().splitlines() or ["failed"])[-1]
    return out, None


def execute(cfg, binary, work):
    if cfg["run"] == "node":
        node = shutil.which("node")
        if not node:
            return None, "node not found"
        js = work / "run.js"
        js.write_text(NODE_RUNNER)
        cmd = [node, str(js), str(binary)]
    else:
        cmd = [str(binary)]
    try:
        p = subprocess.run(cmd, capture_output=True, text=True, timeout=120)
    except OSError as e:
        return None, f"not executable on this host: {e.strerror}"
    if p.returncode:
        return None, f"exit {p.returncode}: {p.stderr.strip()[:200]}"
    return p.stdout.splitlines(), None


# ---------------------------------------------------------------------------
# Oracles


def f32(x):
    return struct.unpack("<f", struct.pack("<f", x))[0]


def ai_frequency(freq):
    """libultra's osAiSetFrequency with the NTSC VI clock, in single precision as the target computes it."""
    clock = 48681812
    dac = int(f32(f32(f32(float(clock)) / f32(float(freq))) + 0.5))
    return -1 if dac < 132 else clock // dac


FIELD = 46875000 // 60      # counts per NTSC field


def event_receipts(timers, retrace_every, total):
    """The messages, fields and count after advancing `total` counts from zero.

    Written independently of compat/services.c: every event time up to and including
    `total` is listed, then sorted by time; at one time, timers come first in the
    order they were set, then the field. `timers` holds (first, interval, message).
    """
    events = []
    for order, (first, interval, msg) in enumerate(timers):
        t = first
        while t <= total:
            events.append((t, 0, order, msg))
            if not interval:
                break
            t += interval
    events += [(k * FIELD, 1, 0, None) for k in range(1, total // FIELD + 1)]
    msgs, frames, left = [], 0, retrace_every
    for t, kind, order, msg in sorted(events):
        if kind == 0:
            msgs.append(msg)
        else:
            frames += 1
            left -= 1
            if left == 0:
                left = retrace_every
                msgs.append(100)
    return msgs, frames, total


def compat_oracle(pointer_bits):
    pairs = target_arith.vectors()
    traps = sum(isinstance(target_arith.outcome(target_arith.model_signed, *p), str) for p in pairs)
    image = [(i * 7 + 3) & 0xFF for i in range(256)]
    return [
        f"pointer_bits {pointer_bits}",
        f"arith inputs {len(pairs)}",
        f"arith traps {traps}",
        f"arith signed {target_arith.digest(target_arith.model_signed, pairs):016x}",
        f"arith unsigned {target_arith.digest(target_arith.model_unsigned, pairs):016x}",
        f"arith int64_min_by_minus_one {target_arith.model_signed(1 << 63, (1 << 64) - 1):016x}",
        f"arith wide_exact_multiple {target_arith.model_unsigned(1 << 63, 1 << 32):016x}",
        "mesg order 9 1 2",
        "mesg results 0 0 0 -1 -1 -1",
        "mesg would_block 1",
        # Fields every 781,250 counts, a retrace message every second field; the timer at
        # 1,000,000 and every 500,000 after it, until 3,200,000.
        "time order 200 200 100 200 200 200 100",
        "time count 3200000",
        "time frames 4",
        f"time ai_frequency_32000 {ai_frequency(32000)}",
        f"time ai_frequency_22050 {ai_frequency(22050)}",
        *coincident_oracle(),
        "pi dma 0",
        f"pi sum {sum(image[16:32])}",
        "pi message 1",
        "pi out_of_range -1",
        "cont pads 8000/12/-34 0010/-80/80 ffff/0/0 ffff/0/0",
        "addr mapped 0000000000200004",
        "addr unmapped 00000000ffffffff",
        "int nested 1",
        "int restored 1",
        "int mask 00000000003fff01",
        "int mask_now 0000000000000401",
        f"layout boundary_records_wrong {0 if pointer_bits == 32 else 'nonzero'}",
    ]


def coincident_oracle():
    timers = [(FIELD, 0, 201), (FIELD, 0, 202), (FIELD, FIELD, 203)]

    def text(key, receipt):
        msgs, frames, count = receipt
        return f"{key} {' '.join(map(str, msgs))} | {frames} | {count}"
    first = event_receipts(timers, 1, FIELD)
    return [f"coincident queued_at_boundary {len(first[0])}", text("coincident first_boundary", first),
            "coincident queued_after_one_more 0", text("coincident combined", event_receipts(timers, 1, 3 * FIELD + 5)),
            "coincident split_equal 1", "coincident due_now 1"]


def compare(lines, oracle):
    """(agree, differences) between output lines and oracle lines, in order."""
    diffs = []
    for i in range(max(len(lines), len(oracle))):
        got = lines[i] if i < len(lines) else None
        want = oracle[i] if i < len(oracle) else None
        if want and want.endswith(" nonzero") and got and got.startswith(want[:-len("nonzero")]) \
                and got.split()[-1] != "0":
            continue
        if got != want:
            diffs.append(dict(line=i + 1, got=got, want=want))
    return len(oracle) - len(diffs), diffs


# ---------------------------------------------------------------------------


def source_of(root, rel):
    """A production unit by its stem in this tree (units move between folders across revisions)."""
    if (root / rel).is_file():
        return rel
    hits = sorted(p for p in (root / "src").rglob(Path(rel).name))
    if len(hits) != 1:
        raise FileNotFoundError(rel)
    return hits[0].relative_to(root)


def services():
    with open(SERVICES) as f:
        rows = [l.rstrip("\n").split("\t") for l in f][1:]
    return {k: dict(symbol=s, model=m) for k, s, m in rows}


def measure(configs=None, keep=None, root=ROOT):
    root = Path(root).resolve()
    chosen = configs or list(CONFIGS)
    result = dict(schema=SCHEMA, method=METHOD, configs={}, services=len(services()))
    with tempfile.TemporaryDirectory() as temp:
        work = Path(keep or temp)
        work.mkdir(parents=True, exist_ok=True)
        gen = work / "gen"
        pairs = write_vectors(gen)
        result["arith_inputs"] = len(pairs)
        inc = [f"-I{EXP}", f"-I{gen}"]
        compat_src = [(EXP / "check_compat.c", inc), (EXP / "compat/services.c", inc), (EXP / "compat/runtime64.c", inc)]
        prod_src = [(ROOT / "experiments/delta6/production_probe.c",
                     ["-include", str(EXP / "emit_shim.h"), f"-I{EXP}", "-Dfunc_800980A0=delta6_truncating_divide",
                      f"-I{root / 'src/n64/include'}"])]
        prod_src += [(root / source_of(root, u), [f"-I{root / 'src/n64/include'}"]) for u in delta6_oracles.PRODUCTION_UNITS]
        prod_src += [(EXP / "compat/runtime64.c", inc)]

        # The libc reference for sprintf.
        ref, err = build("reference", dict(cc="gcc", flags=["-m64", "-DDELTA10_HOSTED", "-DDELTA10_REFERENCE"],
                                           link=["-m64"], run="native"),
                         [(EXP / "check_compat.c", inc)], work)
        reference = execute(dict(run="native"), ref, work)[0] if ref else None
        result["reference"] = dict(available=bool(reference), error=err,
                                   cases=len([l for l in reference or [] if l.startswith("fmt ")]))
        fmt_ref = [l for l in reference or [] if l.startswith("fmt ")]

        outputs = {}
        for name in chosen:
            cfg = CONFIGS[name]
            entry = dict(note=cfg["note"], command=" ".join([cfg["cc"], *cfg["flags"]]))
            result["configs"][name] = entry
            free = [(EXP / "freestanding.c", [])] if cfg.get("free") else []
            for check, sources in (("compat", compat_src + free), ("production", prod_src + free)):
                binary, err = build(f"{name}-{check}", cfg, sources, work)
                if not binary:
                    entry[check] = dict(built=False, ran=False, reason=err)
                    continue
                lines, err = execute(cfg, binary, work)
                if lines is None:
                    entry[check] = dict(built=True, ran=False, reason=err)
                    continue
                bits = int(lines[0].split()[-1]) if lines and lines[0].startswith("pointer_bits") else None
                if check == "compat":
                    fmt = [l for l in lines if l.startswith("fmt ")]
                    core = [l for l in lines if not l.startswith("fmt ")]
                    agree, diffs = compare(core, compat_oracle(bits))
                    fmt_lib = [l for l in fmt if "failclosed" not in l and "errors_" not in l]
                    fagree, fdiffs = compare(fmt_lib, fmt_ref) if fmt_ref else (0, [])
                    closed = [l for l in fmt if "failclosed" in l or "errors_" in l]
                    entry[check] = dict(built=True, ran=True, pointer_bits=bits, lines=len(lines),
                                        oracle_agree=agree, oracle_lines=len(compat_oracle(bits)), oracle_diffs=diffs[:6],
                                        format_agree=fagree, format_cases=len(fmt_ref), format_diffs=fdiffs[:6],
                                        fail_closed=closed == ["fmt errors_before 0", "fmt failclosed x?y",
                                                               "fmt errors_after 1"])
                else:
                    oracle = delta6_oracles.production_probe(bits)
                    agree, diffs = compare(lines, oracle)
                    entry[check] = dict(built=True, ran=True, pointer_bits=bits, lines=len(lines),
                                        oracle_agree=agree, oracle_lines=len(oracle), oracle_diffs=diffs[:6])
                outputs.setdefault(check, {})[name] = [l for l in lines if not l.startswith(("pointer_bits", "layout "))]
        # Every ABI that ran prints the same lines.
        result["cross_abi"] = {}
        for check, per in outputs.items():
            names = sorted(per)
            first = per[names[0]] if names else []
            result["cross_abi"][check] = dict(configs=names, identical=all(per[n] == first for n in names))
    ran = [(n, c) for n, e in result["configs"].items() for c in ("compat", "production") if e.get(c, {}).get("ran")]
    result["missing"] = completeness(result, chosen)
    result["complete"] = not result["missing"]
    result["passed"] = bool(ran) and result["reference"]["available"] and all(
        result["configs"][n][c]["oracle_agree"] == result["configs"][n][c]["oracle_lines"]
        and (c != "compat" or (result["configs"][n][c]["format_agree"] == result["configs"][n][c]["format_cases"]
                               and result["configs"][n][c]["fail_closed"]))
        for n, c in ran) and all(v["identical"] for v in result["cross_abi"].values())
    return result


def completeness(result, chosen):
    """What a whole-matrix certification still lacks; empty when nothing is missing."""
    missing = []
    if not result["reference"]["available"] or result["reference"]["cases"] == 0:
        missing.append("the C library reference for sprintf did not run")
    for name in CONFIGS:
        if name not in chosen:
            missing.append(f"{name}: not measured")
            continue
        e = result["configs"][name]
        for check in ("compat", "production"):
            c = e.get(check, {})
            need = "built" if CONFIGS[name].get("optional_run") else "ran"
            if not c.get(need):
                missing.append(f"{name} {check}: {'not built' if not c.get('built') else 'not run'}")
            elif c.get("ran") and not c.get("oracle_lines"):
                missing.append(f"{name} {check}: no oracle lines")
    cross = result.get("cross_abi", {})
    for check in ("compat", "production"):
        seen = set(cross.get(check, {}).get("configs", []))
        if not set(CERTIFIED) <= seen:
            missing.append(f"{check} output not compared across {', '.join(sorted(set(CERTIFIED) - seen))}")
    return missing


def report(result):
    lines = [f"compatibility layer: {result['services']} platform keys bound; division helpers on "
             f"{result['arith_inputs']} inputs; sprintf against the host C library on {result['reference']['cases']} cases"]
    for name, e in result["configs"].items():
        parts = []
        for check in ("compat", "production"):
            c = e.get(check, {})
            if not c.get("built"):
                parts.append(f"{check}: not built ({c.get('reason')})")
            elif not c.get("ran"):
                parts.append(f"{check}: built, not run ({c.get('reason')})")
            else:
                extra = f", sprintf {c['format_agree']}/{c['format_cases']}" if check == "compat" else ""
                parts.append(f"{check}: {c['oracle_agree']}/{c['oracle_lines']} oracle lines{extra}")
        lines.append(f"  {name:22s} " + "; ".join(parts))
    for check, v in result["cross_abi"].items():
        lines.append(f"  {check} identical across {', '.join(v['configs'])}: {v['identical']}")
    if not result["passed"]:
        lines.append("FAIL")
    elif result.get("complete"):
        lines.append("PASS")
    else:
        lines.append("PASS on what ran; PARTIAL, not the whole-matrix certification: " + "; ".join(result["missing"]))
    return lines


# ---------------------------------------------------------------------------
# The whole campaign measurement, its ledger row and merged-tree history


# The three independent shares of the campaign measurement. CI measures them on separate
# runners and joins them with --combine (Delta XI); foundations() measures them in turn.
PARTS = ("abi", "declarations", "services")


def part(name, root=ROOT, cc="gcc", jobs=None):
    """One share of foundations(): host ABIs; host declarations; or records, execution and services."""
    import dependency_core as dc
    import host_abi
    import host_declarations
    import target_records
    root = Path(root).resolve()
    out = dict(schema=SCHEMA, method=METHOD, part=name)
    if name == "abi":
        out["host_abi"] = host_abi.measure(root, cc, jobs)
    elif name == "declarations":
        out["declarations"] = host_declarations.measure(root, cc, jobs)
    elif name == "services":
        keys = host_abi.compat_services()
        out["records"] = target_records.measure(None, root)
        out["execution"] = measure(None, None, root)
        # The groups are drawn from the platform keys the layer leaves; one measurement
        # yields both (Delta XI; it used to measure the tree twice).
        graph = dc.measure(root, cc, jobs, layouts=False, link=False, compat_keys=set(keys),
                           compat_groups=lambda left: {g: [k for k in left if test(k)] for g, test in GROUPS.items()})
        left = graph["widths"]["64"]["compat"]["platform_left"]
        groups = {g: [k for k in left if test(k)] for g, test in GROUPS.items()}
        w = {b: graph["widths"][b] for b in ("32", "64")}

        def scenario(width, prefix):
            return next(x for x in width["scenarios"] if x["scenario"].startswith(prefix))
        out["services"] = dict(keys=len(keys), platform_groups_left={g: len(v) for g, v in groups.items()},
                               closed=dict(nothing=scenario(w["64"], "nothing"), layer=w["64"]["compat"],
                                           ceiling=scenario(w["64"], "platform layer and")),
                               closed_32=w["32"]["compat"]["functions"])
        pairs = target_arith.vectors()
        out["arith"] = dict(inputs=len(pairs),
                            digest_signed=f"{target_arith.digest(target_arith.model_signed, pairs):016x}",
                            digest_unsigned=f"{target_arith.digest(target_arith.model_unsigned, pairs):016x}",
                            inexact_unsigned=sum(target_arith.outcome(target_arith.exact_unsigned, *p) !=
                                                 target_arith.outcome(target_arith.model_unsigned, *p) for p in pairs))
    else:
        raise ValueError(f"unknown part {name}")
    return out


def assemble(parts):
    """The campaign measurement from its three shares, each present once, of this schema and method."""
    if sorted(parts) != sorted(PARTS):
        raise ValueError(f"need exactly the parts {', '.join(PARTS)}; got {', '.join(sorted(parts)) or 'none'}")
    for name, p in parts.items():
        if p.get("part") != name or p.get("schema") != SCHEMA or p.get("method") != METHOD:
            raise ValueError(f"part {name}: wrong part, schema or method")
    abi = parts["abi"]["host_abi"]
    s = parts["services"]
    return dict(schema=SCHEMA, method=METHOD, units=abi["units"], exact_functions=abi["exact_functions"],
                compiler=abi["compiler"], clang=abi["clang"], host_abi=abi, declarations=parts["declarations"]["declarations"],
                records=s["records"], execution=s["execution"], services=s["services"], arith=s["arith"])


def foundations(root=ROOT, cc="gcc", jobs=None):
    """Every Delta X measurement of one tree: ABIs, declarations, records, services, execution."""
    return assemble({name: part(name, root, cc, jobs) for name in PARTS})


COUNTS = ["units", "exact_functions", "abis", "abis_target_layout", "abis_strict_layout", "compile_assert_32", "compile_assert_64",
          "links_32", "records_moved_64", "compat_keys", "compat_symbols_linked", "platform_placeholders_left",
          "closed_none_64", "closed_compat_64", "closed_compat_bytes_64", "closed_ceiling_64",
          "decl_rewritten", "decl_hazard_v2_32", "decl_hazard_v3_32", "decl_hazard_v2_64", "decl_hazard_v3_64",
          "wasm_mismatch_v2", "wasm_mismatch_v3", "lto_v2_32", "lto_v3_32", "record_types", "record_members",
          "record_native_reads", "exec_configs", "exec_production_lines", "arith_inputs", "arith_inexact"]
FIELDS = ["milestone", "pr", "revision", "method", "compiler", "clang", *COUNTS]


# Full-tree links the ledger row stands on: every 32-bit ABI with o32 member offsets,
# the 32-bit Windows ABIs and WebAssembly.
REQUIRED_LINKS = ["gcc-m32", "gcc-m32-align-double", "gcc-x32", "linux-armv7", "windows-i686-mingw",
                  "windows-i686-msvc", "wasm32"]


def row_problems(r):
    """Every reason a measurement cannot be a ledger row; empty for a complete one.

    Fails closed: a measurement that is missing, failed, or present only as an empty
    default counts as a problem, never as zero.
    """
    problems = []
    units = r.get("units") or 0
    if not units:
        problems.append("no units measured")
    abis = r["host_abi"]["abis"]
    problems += [f"{n}: ABI not available" for n, a in abis.items() if not a.get("available")]
    for name in REQUIRED_LINKS:
        link = abis.get(name, {}).get("link") or {}
        if not link.get("ok") or link.get("objects") != units:
            problems.append(f"{name}: full-tree link missing, failed or partial")
        elif link.get("duplicate_definitions"):
            problems.append(f"{name}: duplicate definitions in the full-tree link")
    compat_link = abis.get("gcc-m32-align-double", {}).get("link_compat") or {}
    if not compat_link.get("ok") or compat_link.get("duplicate_definitions"):
        problems.append("link against the compatibility layer missing, failed or duplicated")

    d = r["declarations"]
    if d.get("ast_failed") is None or d["ast_failed"]:
        problems.append(f"declaration intake: AST missing for {len(d.get('ast_failed') or []) or 'unknown'} units")
    if d.get("units") != units:
        problems.append("declaration intake did not cover every unit")
    for tag in ("v2", "v3"):
        ev = d.get("evidence", {}).get(tag)
        if not ev:
            problems.append(f"profile {tag}: not measured")
            continue
        if ev.get("ast_failed") != 0:
            problems.append(f"profile {tag}: AST failed or missing")
        w = ev.get("wasm") or {}
        if not w.get("ok") or w.get("objects") != units or "c_signature_mismatches" not in w:
            problems.append(f"profile {tag}: WebAssembly link failed or covered {w.get('objects', 0)} of {units} objects")
        if ev.get("lto_32") is None or not ev.get("lto_32_linked") or ev.get("lto_32_objects") != units:
            problems.append(f"profile {tag}: LTO missing, failed or partial "
                            f"({ev.get('lto_32_objects', 0)} of {units} objects)")

    rec = r["records"]
    if not rec.get("passed") or not rec.get("native", {}).get("gcc-m32-align-double", {}).get("members"):
        problems.append("record accessors did not pass natively")

    run = r["execution"]
    if not run.get("passed"):
        problems.append("execution checks disagree with their oracles")
    if not run.get("complete"):
        problems += [f"execution: {m}" for m in run.get("missing") or ["completeness not established"]]
    for name in CERTIFIED:
        e = run["configs"].get(name, {})
        if not (e.get("compat", {}).get("ran") and e.get("production", {}).get("ran")):
            problems.append(f"execution: {name} did not run both the layer and the production probe")
    return problems


def history_row(r):
    """The ledger row of a complete measurement. Refuses a partial one."""
    problems = row_problems(r)
    if problems:
        raise ValueError("no ledger row: " + "; ".join(problems))
    abis = r["host_abi"]["abis"]
    lay = r["host_abi"]["layouts"]["abis"]
    ev = r["declarations"]["evidence"]
    run = r["execution"]
    ran = {n: run["configs"][n] for n in CERTIFIED}
    compat_link = abis["gcc-m32-align-double"]["link_compat"]
    # Same size and member offsets as o32; strict also requires the same alignment.
    thirty_two = [n for n in abis if lay[n]["moved"] == 0]
    strict = [n for n in thirty_two if lay[n]["alignment_only"] == 0]
    closed = r["services"]["closed"]
    return dict(
        units=r["units"], exact_functions=r["exact_functions"], abis=len(abis), abis_target_layout=len(thirty_two),
        abis_strict_layout=len(strict),
        compile_assert_32=min(abis[n]["compiled"] for n in thirty_two),
        compile_assert_64=abis["gcc-m64"]["compiled"],
        links_32=sum(bool(abis[n].get("link", {}).get("ok")) for n in thirty_two),
        records_moved_64=lay["gcc-m64"]["moved"],
        compat_keys=r["services"]["keys"], compat_symbols_linked=compat_link["implemented_symbols"],
        platform_placeholders_left=compat_link["placeholders_by_class"].get("platform", 0),
        closed_none_64=closed["nothing"]["functions"], closed_compat_64=closed["layer"]["functions"],
        closed_compat_bytes_64=closed["layer"]["bytes"], closed_ceiling_64=closed["ceiling"]["functions"],
        decl_rewritten=r["declarations"]["rewritten"],
        decl_hazard_v2_32=ev["v2"]["hazards"]["32"], decl_hazard_v3_32=ev["v3"]["hazards"]["32"],
        decl_hazard_v2_64=ev["v2"]["hazards"]["64"], decl_hazard_v3_64=ev["v3"]["hazards"]["64"],
        wasm_mismatch_v2=len(ev["v2"]["wasm"]["c_signature_mismatches"]),
        wasm_mismatch_v3=len(ev["v3"]["wasm"]["c_signature_mismatches"]),
        lto_v2_32=ev["v2"]["lto_32"], lto_v3_32=ev["v3"]["lto_32"],
        record_types=r["records"]["records"], record_members=r["records"]["members"],
        record_native_reads=r["records"]["native"]["gcc-m32-align-double"]["members"],
        exec_configs=len(ran), exec_production_lines=min(e["production"]["oracle_agree"] for e in ran.values()),
        arith_inputs=r["arith"]["inputs"], arith_inexact=r["arith"]["inexact_unsigned"])


def read_history():
    if not HISTORY.is_file():
        return []
    with HISTORY.open(newline="") as f:
        return list(csv.DictReader(f, delimiter="\t"))


def record(specs, cc, jobs):
    """Measure merged trees in temporary worktrees and update the ledger. Nothing in them changes.

    The compatibility layer, the checks and the oracles come from this checkout.
    """
    rows = {(r["revision"], r["method"]): r for r in read_history()}
    for spec in specs:
        label, pr, sha = spec.rsplit(":", 2)
        if not (pr.isdigit() and re.fullmatch("[0-9a-f]{40}", sha) and label):
            raise SystemExit(f"{spec}: expected LABEL:PR:FULL_SHA of a merged pull request")
        subprocess.run(["git", "cat-file", "-e", sha + "^{commit}"], cwd=ROOT, check=True)
        with tempfile.TemporaryDirectory() as temp:
            tree = Path(temp) / "tree"
            subprocess.run(["git", "worktree", "add", "--detach", "-q", str(tree), sha], cwd=ROOT, check=True)
            try:
                result = foundations(tree, cc, jobs)
            finally:
                subprocess.run(["git", "worktree", "remove", "--force", str(tree)], cwd=ROOT, check=True)
        row = dict(milestone=label, pr=pr, revision=sha, method=METHOD, compiler=result["compiler"],
                   clang=result["clang"], **history_row(result))
        rows[(sha, METHOD)] = row
        print(label, {k: row[k] for k in COUNTS})
    with HISTORY.open("w", newline="") as f:
        w = csv.DictWriter(f, FIELDS, delimiter="\t", lineterminator="\n")
        w.writeheader()
        w.writerows(sorted(rows.values(), key=lambda r: (int(r["pr"]), r["method"])))
    print(HISTORY)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--config", action="append", choices=sorted(CONFIGS))
    ap.add_argument("--out", type=Path, default=OUT)
    ap.add_argument("--keep", type=Path, help="keep the build products in this directory")
    ap.add_argument("--all", action="store_true",
                    help="every Delta X measurement: ABIs, declarations, records, services and execution (about 6 minutes on four cores)")
    ap.add_argument("--row", action="store_true", help="with --all or --combine, print the ledger row as JSON")
    ap.add_argument("--at", action="append", metavar="LABEL:PR:SHA",
                    help="measure a merged tree in a temporary worktree and write its ledger row")
    ap.add_argument("--part", choices=PARTS,
                    help="measure one share of --all and write it to --out (Delta XI: CI runs the shares in parallel)")
    ap.add_argument("--combine", nargs="+", type=Path, metavar="PART_JSON",
                    help="join the three --part files into the --all result; --row as with --all")
    ap.add_argument("--cc", default="gcc")
    ap.add_argument("--jobs", type=int)
    args = ap.parse_args(argv)
    if args.at:
        record(args.at, args.cc, args.jobs)
        return 0
    if args.part:
        result = part(args.part, ROOT, args.cc, args.jobs)
        out = args.out if args.out != OUT else Path(f"build/platform-foundations-{args.part}.json")
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(json.dumps(result, indent=1, sort_keys=True) + "\n")
        print(f"part {args.part} -> {out}")
        return 0
    if args.row and not (args.all or args.combine):
        ap.error("--row needs --all or --combine")
    if args.all or args.combine:
        if args.combine:
            loaded = [json.loads(p.read_text()) for p in args.combine]
            names = [p.get("part") for p in loaded]
            if len(set(names)) != len(names):
                ap.error(f"a part appears twice: {names}")
            try:
                result = assemble({p.get("part"): p for p in loaded})
            except ValueError as e:
                ap.error(str(e))
        else:
            result = foundations(ROOT, args.cc, args.jobs)
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(json.dumps(result, indent=1, sort_keys=True) + "\n")
        print("\n".join(summary(result)))
        if args.row:
            try:
                print(json.dumps(history_row(result), sort_keys=True))
            except ValueError as e:
                print(f"no ledger row: {e}", file=sys.stderr)
                return 1
        return 0 if result["execution"]["passed"] and result["execution"]["complete"] and result["records"]["passed"] else 1
    result = measure(args.config, args.keep)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(result, indent=1, sort_keys=True) + "\n")
    print("\n".join(report(result)))
    return 0 if result["passed"] else 1


def summary(r):
    import host_abi
    out = ["Host ABIs:", *("  " + l for l in host_abi.summary_lines(r["host_abi"]))]
    d = r["declarations"]
    out.append(f"Host profile v3: {d['rewritten']} declarations rewritten; hazards -m32 "
               f"{d['evidence']['v2']['hazards']['32']} -> {d['evidence']['v3']['hazards']['32']}, -m64 "
               f"{d['evidence']['v2']['hazards']['64']} -> {d['evidence']['v3']['hazards']['64']}; WebAssembly call "
               f"mismatches {len(d['evidence']['v2']['wasm']['c_signature_mismatches'])} -> "
               f"{len(d['evidence']['v3']['wasm']['c_signature_mismatches'])}")
    s = r["services"]["closed"]
    out.append(f"Services: {r['services']['keys']} keys; link-closed {s['nothing']['functions']} with none, "
               f"{s['layer']['functions']} with the layer, ceiling {s['ceiling']['functions']}; next: " +
               ", ".join(f"{g} +{v['functions'] - s['layer']['functions']}" for g, v in s["layer"]["groups"].items()))
    rec = r["records"]
    out.append(f"Records: {rec['records']} shared records, {rec['members']} members; passed {rec['passed']}")
    out += report(r["execution"])
    return out


if __name__ == "__main__":
    sys.exit(main())
