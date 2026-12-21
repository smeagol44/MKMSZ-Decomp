"""Matching work packages: export on a ROM host, match and integrate elsewhere.

ROM host      export     bounded target assembly, words, hashes, context, compiler profiles
              accept-tail  exact extent plus the dead epilogue the ROM holds after a final infinite loop
              receipt    fresh `make verify` bound to a clean, named commit
Anywhere      verify     archive safety, checksums, regenerated assembly text and re-assembled words
              select     rank unmatched, unassigned candidates into families (no ROM)
              claim      take or release ownership of a packaged function
              try        compile candidate C at the stock address and score it in words
              status     write campaign progress from persisted state
              integrate  apply exact matches on the newest compatible commit and run the tests
              check-receipt  accept a receipt only for the integrated commit and tree
              selftest   ROM-free round trip of all of the above

Packages, target assembly and generated drafts stay outside git. Campaign state is plain
files: STATE/<key>/{owner.json,attempts.jsonl,best.c,best.json,match.c,match.json}, STATE/progress.tsv,
STATE/integrations.jsonl. An accepted dead-epilogue tail writes tail.json instead of match.json, so a
tool without tail support never integrates the shorter package extent for a longer unit.
"""
import argparse
import csv
import gzip
import hashlib
import io
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tarfile
import tempfile
import time
from importlib.metadata import version
from pathlib import Path

import rabbitizer as rz

import draft
import native
from benchmark import POINTERS, SIGNATURES, recover
from frontier import shape
from layout import BASE, OUT, SHA, SIZE, digest, layout, read_rom, require, rows
from source_tree import create_unit, has_unit, source as unit_source
from tune import distance, frame_size
from verify_growth import check_digests, protect_input, validate_rows

FORMAT = 2
GCC_DEBUG = "gcc2 -g"
MAINTAINED = {"gcc2": "gcc", GCC_DEBUG: "gcc", "ido2": "ido"}
LIBRARY = (0x8007CBD0, BASE)  # scale.py: IDO first inside the resident library area
LARGE = 512                   # larger functions are assigned elsewhere (Task 6/7 large-function work)
EXCLUSIONS = Path("experiments/workpkg_exclusions.tsv")
ROM_SNAPSHOT_TESTS = ("matching.test_census.ManifestTests.test_scope_partition",)
CENSUS_ONLY = {"config/census.json"}  # the one file a local census-refresh commit may change
STALE_CLAIM = 6 * 3600
REQUIRED_OUTPUTS = ("asm.z64", "mixed.z64")  # every receipt: both `make verify` builds
OPTIONAL_OUTPUTS = ("external.z64",)          # `make verify-sdk` build, when receipt ran with --ultra        # seconds without an attempt before another owner may take over


def now():
    return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())


def git(*args, cwd=None):
    try:
        return subprocess.run(["git", *args], check=True, capture_output=True, text=True, cwd=cwd).stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        return None


def clean_tree(cwd=None):
    return git("status", "--porcelain", "--untracked-files=no", cwd=cwd) == ""


# ---------------------------------------------------------------- shared context

def symbol_table(root=Path(".")):
    """Linker labels by scope. Global labels apply everywhere."""
    table = {}
    config = Path(root) / "config"
    for path in [config / "symbols.ld", *sorted(config.glob("overlay_*.ld"))]:
        scope = "global" if path.name == "symbols.ld" else path.stem
        for name, addr in re.findall(r"^\s*(\w+)\s*=\s*0x([0-9A-Fa-f]+)\s*;", path.read_text(), re.M):
            table.setdefault(scope, {}).setdefault(addr.upper().zfill(8), name)
    return table


def lookup(table, scope, addr):
    return table.get(scope, {}).get(addr) or table.get("global", {}).get(addr)


def export_asm(rom, scope, pc, size, label):
    # Other tools disassemble with numeric registers or without pseudos.
    # Use the package format during both export and verification, regardless
    # of import order, then restore the caller's Rabbitizer configuration.
    names, pseudos = rz.config.regNames_namedRegisters, rz.config.pseudos_enablePseudos
    try:
        rz.config.regNames_namedRegisters = True
        rz.config.pseudos_enablePseudos = True
        return draft.export(rom, scope, pc, size, label)
    finally:
        rz.config.regNames_namedRegisters = names
        rz.config.pseudos_enablePseudos = pseudos


def declarations():
    """Prototypes of maintained exact functions, with their scope, as written in src/."""
    found = {}
    for r in native.records():
        if r["status"] != "match":
            continue
        text = unit_source(r["unit"]).read_text()
        m = re.search(r"^([\w *]+\b" + re.escape(r["name"]) + r"\([^()]*\))\s*\{", text, re.M)
        if m:
            found[r["scope"], r["start"]] = (r["name"], " ".join(m[1].split()) + ";")
    return found


def compiler_for(scope, pc, *, tables=()):
    ido = scope == "global" and LIBRARY[0] <= pc < LIBRARY[1]
    gcc = dict(name="gcc2", tool="GCC 2.7.2 cc1 + binutils 2.6 as",
               flags=[*native.FLAGS, "-O2"], unit_flags=native.UNIT_FLAGS,
               alternates=["gcc3", "gcc2 -fno-schedule-insns", "gcc2 -fno-expensive-optimizations",
                           "gcc2 -fno-cse-skip-blocks", "gcc2 -fno-schedule-insns2"])
    gcc["alternates"].append(GCC_DEBUG)
    irix = dict(name="ido2", tool="IDO 5.3 recomp cc",
                flags=["-c", "-G", "0", "-non_shared", "-mips1", "-O2", "-nostdinc"], alternates=[])
    return (irix, gcc) if ido else (gcc, irix)


def accesses(sym_asm):
    """Load and store widths per recovered data label."""
    found = {}
    for op, label in re.findall(r"^\s*(l[bhw]u?|s[bhw]|lwc1|swc1|addiu)\s+[^\n]*%lo\((D_[0-9A-F]{8})\)", sym_asm, re.M):
        found.setdefault(label, set()).add(op)
    return {k: sorted(v) for k, v in found.items()}


_PARSED = {}


def parses(decl):
    """True when the maintained cc1 accepts the declaration after actors.h."""
    if decl not in _PARSED:
        with tempfile.TemporaryDirectory() as tmp:
            src, pp = Path(tmp, "t.c"), Path(tmp, "t.i")
            src.write_text('#include "actors.h"\n' + decl + "\n")
            args = [native.GCC / "cc1", "-quiet", "-fsyntax-only", pp]
            try:
                subprocess.run(["cpp", "-P", "-undef", "-nostdinc", "-Isrc/n64/include", "-Isrc", src, "-o", pp],
                               check=True, capture_output=True)
                try:
                    ok = subprocess.run(args, capture_output=True).returncode == 0
                except OSError:
                    ok = subprocess.run(["qemu-i386", *args], capture_output=True).returncode == 0
            except subprocess.CalledProcessError:
                ok = False
        _PARSED[decl] = ok
    return _PARSED[decl]


def tool_versions():
    return dict(rabbitizer=version("rabbitizer"),
                draft_py=digest(Path("tools/draft.py").read_bytes()),
                benchmark_py=digest(Path("tools/benchmark.py").read_bytes()))


# ---------------------------------------------------------------- assignments and selection

def exclusions():
    """Explicit assignments to other workstreams, plus rule-based ones applied in assigned()."""
    if not EXCLUSIONS.is_file():
        return {}
    return {(r["scope"], r["entry"].upper()): r for r in rows(EXCLUSIONS)}


def assigned(scope, entry, size, explicit, frozen_exact, live_exact, nonmatch_ranges):
    """Return the owner and reason when another workstream holds this function, else None."""
    key = (scope, entry)
    if key in explicit:
        return explicit[key]["owner"], explicit[key]["reason"]
    pc = int(entry, 16)
    if any(s == scope and a < pc + size and pc < b for s, a, b in nonmatch_ranges):
        return "Opus", "maintained nonmatch"
    if size >= LARGE:
        return "Opus", f"large function of {LARGE} bytes or more"
    if key in frozen_exact:
        return "Astra", "existing exact draft (frozen sweeps)"
    if key in live_exact:
        return "Astra", "existing exact draft (build/scale/live-all.tsv)"
    return None


def frozen_exact_drafts():
    keys = {(r["scope"], r["entry"]) for r in rows("experiments/task6_review.tsv")}
    keys |= {(r["scope"], r["entry"]) for r in rows("experiments/task6_baseline.tsv") if r["best"] == "0"}
    keys |= {(r["scope"], r["entry"]) for r in rows("experiments/task5_first.tsv") if r["best"] == "0"}
    return keys


def frozen_large():
    return {(r["scope"], r["entry"]) for r in rows("experiments/task6_large.tsv")}


def select(max_bytes=256, min_bytes=16, per_family=2, families=5, skip=(), tiers=("bounded",)):
    """Rank unmatched, unassigned candidates by automated near-match score, then group
    them by neighbouring maintained unit into independent families. No ROM needed;
    the exporter rechecks each pick against the live census on the ROM host."""
    records = native.records()
    covered = [(r["scope"], int(r["start"], 16), int(r["end"], 16)) for r in records]
    nonmatch = [(r["scope"], int(r["start"], 16), int(r["end"], 16)) for r in records if r["status"] != "match"]
    sdk = [("global", int(r["start"], 16), int(r["start"], 16) + int(r["size"]))
           for p in ("config/sdk.tsv", "config/sdk_external.tsv", "config/sdk_verified.tsv") for r in rows(p)]
    explicit, frozen, large = exclusions(), frozen_exact_drafts(), frozen_large()
    ordered = sorted(records, key=lambda r: (r["scope"], r["start"]))
    picks = []
    for r in rows("experiments/task6_baseline.tsv"):
        scope, entry, size = r["scope"], r["entry"], int(r["bytes"])
        pc = int(entry, 16)
        if (scope, entry) in skip or r["tier"] not in tiers or not (min_bytes <= size <= max_bytes):
            continue
        if r["best"] in ("", "0") or (scope, entry) in large:
            continue
        if any(s == scope and a < pc + size and pc < b for s, a, b in covered + sdk):
            continue
        if scope == "global" and LIBRARY[0] <= pc < LIBRARY[1]:
            continue
        if assigned(scope, entry, size, explicit, frozen, set(), nonmatch):
            continue
        before = [x for x in ordered if x["scope"] == scope and int(x["end"], 16) <= pc]
        neighbour = before[-1]["unit"] if before else scope
        # Near-match score: automated word edits per instruction, lower is closer.
        score = int(r["best"]) / (size // 4)
        picks.append(dict(scope=scope, entry=entry, bytes=size, best=int(r["best"]),
                          score=round(score, 4), neighbour=neighbour))
    picks.sort(key=lambda p: (p["score"], p["bytes"], p["scope"], p["entry"]))
    groups = {}
    for p in picks:
        groups.setdefault((p["scope"], p["neighbour"]), []).append(p)
    plan = []
    for (scope, unit), members in sorted(groups.items(), key=lambda kv: kv[1][0]["score"]):
        if len({x["family"] for x in plan}) >= families:
            break
        family = f"{scope}:{unit}"
        chosen = members[:per_family]
        for p in chosen:
            plan.append(dict(p, family=family, role="primary"))
        for p in members[per_family:per_family + 1]:
            plan.append(dict(p, family=family, role="spare"))
    return plan


# ---------------------------------------------------------------- export (ROM host)

def plan_rows(path):
    plan = rows(path)
    require(plan and {"scope", "entry", "bytes", "family"} <= set(plan[0]), "plan needs scope entry bytes family")
    keys = [(r["scope"], r["entry"].upper()) for r in plan]
    require(len(keys) == len(set(keys)), "duplicate plan entries")
    for r in plan:
        r["entry"] = r["entry"].upper()
        r["role"] = r.get("role") or "primary"
        require(r["role"] in ("primary", "spare"), f"bad role {r['role']}")
    return plan


def live_tables(census):
    if census is None:
        return None
    for name in ("entries.tsv", "flow.tsv"):
        require((census / name).is_file(), f"run `make census ROM=...` first: {census / name} is missing")
    return dict(entries={(r["scope"], r["entry"]): r for r in rows(census / "entries.tsv")},
                flow=rows(census / "flow.tsv"),
                processes=rows(census / "process_entries.tsv") if (census / "process_entries.tsv").is_file() else [])


class Context:
    def __init__(self, census, live_drafts, allow_prior_match):
        self.regions = {r.name: r for r in layout()[0] if r.role == "cpu"}
        records = native.records()
        self.covered = [(r["scope"], int(r["start"], 16), int(r["end"], 16)) for r in records if r["status"] == "match"]
        self.nonmatch = [(r["scope"], int(r["start"], 16), int(r["end"], 16)) for r in records if r["status"] != "match"]
        self.decls = declarations()
        self.names = symbol_table()
        self.live = live_tables(census)
        self.prior = {(r["scope"], r["entry"]): r for r in rows("experiments/task6_baseline.tsv")}
        self.explicit = exclusions()
        self.frozen = frozen_exact_drafts()
        self.live_exact = set()
        self.live_drafts = None
        if live_drafts is not None:
            self.live_exact = {(r["scope"], r["entry"]) for r in rows(live_drafts) if r["best"] == "0"}
            self.live_drafts = dict(path=str(live_drafts), sha256=digest(Path(live_drafts).read_bytes()))
        self.allow_prior_match = allow_prior_match


def build_package(rom, plan, batch, census=OUT, live_drafts=OUT / "scale" / "live-all.tsv",
                  allow_prior_match=False, keep_going=False):
    """Return (files, manifest). files maps archive-relative paths to bytes.

    Primaries are exported in plan order. A spare is used only when a primary of the same
    family is rejected, and then in plan order. Unused spares are not exported."""
    if live_drafts is not None:
        require(Path(live_drafts).is_file(),
                f"{live_drafts} is missing: run `make scale-live ROM=... M2C=../m2c` so existing exact drafts "
                "are screened out, or pass --skip-draft-screen")
    ctx = Context(census, live_drafts, allow_prior_match)
    files, functions, rejected, replacements = {}, [], [], []
    spares = {}
    for p in plan:
        if p["role"] == "spare":
            spares.setdefault(p["family"], []).append(p)
    for p in [p for p in plan if p["role"] == "primary"]:
        item, reason = attempt_one(rom, p, ctx, files)
        if item:
            functions.append(item)
            continue
        require(keep_going, reason)
        rejected.append(dict(scope=p["scope"], entry=p["entry"], family=p["family"], reason=reason))
        print("rejected:", reason)
        while spares.get(p["family"]):
            s = spares[p["family"]].pop(0)
            item, why = attempt_one(rom, dict(s, role="spare"), ctx, files)
            if item:
                functions.append(item)
                replacements.append(dict(family=p["family"], rejected=p["entry"], replacement=s["entry"]))
                print(f"replaced {p['scope']} {p['entry']} with spare {s['scope']} {s['entry']}")
                break
            rejected.append(dict(scope=s["scope"], entry=s["entry"], family=s["family"], reason=why))
            print("rejected spare:", why)
    unused = [dict(scope=s["scope"], entry=s["entry"], family=f) for f, left in spares.items() for s in left]
    return finish(files, functions, rejected, replacements, unused, batch, ctx)


def attempt_one(rom, p, ctx, files):
    staged = {}
    try:
        info = package_one(rom, p, ctx, staged)
    except ValueError as e:
        return None, str(e)
    files.update(staged)
    return info, None


def package_one(rom, p, ctx, files):
    scope, entry, size = p["scope"], p["entry"].upper(), int(p["bytes"])
    pc = int(entry, 16)
    region = ctx.regions.get(scope)
    require(region is not None, f"{scope} {entry}: unknown scope")
    off = region.start + pc - region.vma
    require(size > 0 and pc % 4 == size % 4 == 0 and region.start <= off < off + size <= region.end,
            f"{scope} {entry}: outside {scope} text")
    clash = [c for c in ctx.covered if c[0] == scope and c[1] < pc + size and pc < c[2]]
    require(ctx.allow_prior_match or not clash, f"{scope} {entry}: overlaps maintained exact C")
    if not ctx.allow_prior_match:
        owner = assigned(scope, entry, size, ctx.explicit, ctx.frozen, ctx.live_exact, ctx.nonmatch)
        require(owner is None, f"{scope} {entry}: assigned to {owner[0] if owner else ''} ({owner[1] if owner else ''})")
    evidence = {}
    if ctx.live is not None:
        e = ctx.live["entries"].get((scope, entry))
        require(e is not None, f"{scope} {entry}: not a census entry in this checkout")
        require(int(e["bytes"]) == size and e["ranges"] == f"{pc:08X}-{pc + size:08X}",
                f"{scope} {entry}: census extent is {e['bytes']} bytes {e['ranges']}, plan says {size}")
        require(int(e["shared_bytes"]) == 0, f"{scope} {entry}: shared bytes")
        evidence = dict(census_class=e["class"], census_name=e["name"], evidence=e["evidence"],
                        open_edges=int(e["open_edges"]))
    body = rom[off:off + size]
    words = [w for w, in struct.iter_unpack(">I", body)]
    for i, w in enumerate(words):
        require(rz.Instruction(w, pc + 4 * i).isValid(), f"{scope} {entry}: invalid word at +{4 * i:X}")
    label = "func_" + entry
    asm = export_asm(rom, scope, pc, size, label)
    sym_asm, labels = recover(asm)
    try:
        again = assemble(asm, pc, label)
    except subprocess.CalledProcessError as e:
        raise ValueError(f"{scope} {entry}: exported assembly does not assemble: {e.stderr.decode()[-200:]}")
    require(again == words, f"{scope} {entry}: exported assembly does not reassemble to the ROM words")
    callees = []
    for addr in sorted(set(re.findall(r"\b(?:jal|j)\s+func_([0-9A-F]{8})", asm)) - {entry}):
        match = next(((s, a) for s, a in ((scope, addr), ("global", addr)) if (s, a) in ctx.decls), None)
        name, decl = ctx.decls[match] if match else (lookup(ctx.names, scope, addr), None)
        source = "maintained_exact_c" if decl else None
        if not decl and addr in SIGNATURES:
            decl, source = SIGNATURES[addr], "reviewed_benchmark_context"
        callees.append(dict(address=addr, name=name or "func_" + addr, declaration=decl,
                            declaration_source=source, verified=bool(decl and parses(decl))))
    data = []
    width = accesses(sym_asm)
    for addr, sym in sorted(labels.items()):
        data.append(dict(address=addr, label=sym,
                         name=label if addr == entry else lookup(ctx.names, scope, addr),
                         pointer_type=POINTERS.get(addr), uses=width.get(sym, [])))
    callers, launches = [], []
    if ctx.live is not None:
        found = sorted({(f["scope"], f["entry"], f["site"]) for f in ctx.live["flow"]
                        if f["kind"] == "call" and f["target"] == entry and f["scope"] in (scope, "global")})
        callers = [dict(scope=s, owner=o, site=x, owner_name=lookup(ctx.names, s, o)) for s, o, x in found]
        launches = [dict(r) for r in ctx.live["processes"] if r.get("entry") == entry]
    from switch_data import for_row
    old = ctx.prior.get((scope, entry), {})
    key = f"{scope}_{entry}"
    info = dict(
        key=key, scope=scope, start=entry, end=f"{pc + size:08X}", bytes=size, label=label,
        rom_start=f"{off:06X}", rom_end=f"{off + size:06X}", region_vma=f"{region.vma:08X}",
        family=p["family"], role=p["role"], sha256=digest(body), shape=shape(body), frame=frame_size(body),
        callees=callees, data=data,
        callers=callers, process_launches=launches, census=evidence,
        automation=dict(source="experiments/task6_baseline.tsv", raw=old.get("raw"),
                        best=old.get("best"), profile=old.get("profile")) if old else None,
        context="context.h")
    info["compiler"], info["fallback_compiler"] = compiler_for(scope, pc, tables=for_row(info))
    base = f"functions/{key}/"
    files[base + "target.s"] = asm.encode()
    files[base + "target.sym.s"] = sym_asm.encode()
    files[base + "target.hex"] = "".join(f"{w:08X}\n" for w in words).encode()
    files[base + "context.h"] = context_header(info).encode()
    files[base + "info.json"] = (json.dumps(info, indent=1, sort_keys=True) + "\n").encode()
    return info


def finish(files, functions, rejected, replacements, unused, batch, ctx):
    require(functions, "nothing to export")
    families = {}
    for f in functions:
        families.setdefault(f["family"], []).append(f["key"])
    cross = [(f["key"], c["address"]) for f in functions for c in f["callees"]
             for g in functions if g["start"] == c["address"] and g["family"] != f["family"]]
    manifest = dict(
        format=FORMAT, batch=batch, rom_sha256=SHA,
        repository=dict(commit=git("rev-parse", "HEAD"), dirty=not clean_tree()),
        toolchain={k: digest(Path(v).read_bytes()) for k, v in
                   (("cc1", native.GCC / "cc1"), ("as", native.GCC / "as")) if Path(v).is_file()},
        tools=tool_versions(), census_checked=ctx.live is not None, draft_screen=ctx.live_drafts,
        families=families, rejected=rejected, replacements=replacements, unused_spares=unused,
        cross_family_calls=cross,
        functions=[dict(key=f["key"], scope=f["scope"], start=f["start"], bytes=f["bytes"],
                        sha256=f["sha256"], family=f["family"], role=f["role"]) for f in functions],
        total_bytes=sum(f["bytes"] for f in functions))
    files["manifest.json"] = (json.dumps(manifest, indent=1, sort_keys=True) + "\n").encode()
    files["SHA256SUMS"] = "".join(f"{digest(files[k])}  {k}\n" for k in sorted(files)).encode()
    return files, manifest


def context_header(info):
    lines = [f"/* Context for {info['scope']} {info['start']} ({info['bytes']} bytes). Generated; review before use.",
             " * Declarations marked verified come from maintained exact C or reviewed benchmark context",
             " * and parse with the maintained cc1. Everything else is a lead, not a type. */",
             '#include "actors.h"', ""]
    for c in info["callees"]:
        if c["verified"]:
            lines.append(f"{c['declaration']} /* verified: {c['declaration_source']} at {c['address']} */")
        else:
            lines.append(f"/* {c['address']} {c['name']}: {c['declaration'] or 'no verified prototype'} */")
    for d in info["data"]:
        name = d["name"] or d["label"]
        if d["pointer_type"]:
            lines.append(f"extern {d['pointer_type']} *{name}; /* {d['address']}, benchmark pointer context */")
        else:
            lines.append(f"/* data {d['address']} {name}: {', '.join(d['uses']) or 'address only'} */")
    return "\n".join(lines) + "\n"


def write_archive(files, path):
    """Deterministic tar.gz: sorted names, fixed owner and times."""
    raw = io.BytesIO()
    with tarfile.open(fileobj=raw, mode="w", format=tarfile.PAX_FORMAT) as tar:
        top = Path(path).name.removesuffix(".tar.gz")
        for name in sorted(files):
            data = files[name]
            ti = tarfile.TarInfo(f"{top}/{name}")
            ti.size, ti.mtime, ti.mode, ti.uid, ti.gid, ti.uname, ti.gname = len(data), 0, 0o644, 0, 0, "", ""
            tar.addfile(ti, io.BytesIO(data))
    with open(path, "wb") as f, gzip.GzipFile(fileobj=f, mode="wb", mtime=0, filename="") as gz:
        gz.write(raw.getvalue())


def write_zip(files, path):
    """Deterministic zip twin of the tar.gz, for apps that will not attach .tar.gz."""
    import zipfile
    top = Path(path).name.removesuffix(".zip")
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        for name in sorted(files):
            info = zipfile.ZipInfo(f"{top}/{name}", date_time=(1980, 1, 1, 0, 0, 0))
            info.external_attr = 0o644 << 16
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, files[name])


def read_archive(archive):
    """Members of a package .tar.gz or .zip as {path: bytes}, refusing links and unsafe paths."""
    import zipfile
    out = {}
    if str(archive).endswith(".zip"):
        with zipfile.ZipFile(archive) as z:
            for i in z.infolist():
                if i.is_dir():
                    continue
                p = Path(i.filename)
                require((i.external_attr >> 16) & 0o170000 != 0o120000, f"link in archive: {i.filename}")
                require(not p.is_absolute() and ".." not in p.parts and len(p.parts) > 1,
                        f"unsafe archive member {i.filename}")
                out[i.filename] = z.read(i)
    else:
        with tarfile.open(archive, "r:gz") as tar:
            for m in tar.getmembers():
                p = Path(m.name)
                require(m.isfile() and not p.is_absolute() and ".." not in p.parts and len(p.parts) > 1,
                        f"unsafe archive member {m.name}")
                out[m.name] = tar.extractfile(m).read()
    return out


# ---------------------------------------------------------------- verify (no ROM)

def regenerate(info, words):
    """Rebuild target.s and target.sym.s from the words with the same exporter."""
    region = {r.name: r for r in layout()[0] if r.role == "cpu"}[info["scope"]]
    pc = int(info["start"], 16)
    off = region.start + pc - region.vma
    require(f"{off:06X}" == info["rom_start"] and f"{region.vma:08X}" == info["region_vma"],
            f"{info['key']}: ROM offset or region VMA disagrees with the layout")
    image = bytearray(off + 4 * len(words))
    image[off:] = struct.pack(f">{len(words)}I", *words)
    asm = export_asm(bytes(image), info["scope"], pc, 4 * len(words), info["label"])
    return asm, recover(asm)[0]


COP0 = ["Index", "Random", "EntryLo0", "EntryLo1", "Context", "PageMask", "Wired", "Reserved07", "BadVaddr",
        "Count", "EntryHi", "Compare", "Status", "Cause", "EPC", "PRevID", "Config", "LLAddr", "WatchLo",
        "WatchHi", "XContext", "Reserved21", "Reserved22", "Reserved23", "Reserved24", "Reserved25", "PErr",
        "CacheErr", "TagLo", "TagHi", "ErrorEPC", "Reserved31"]


def gas_text(asm):
    """Rabbitizer's control-register names in the numeric form GNU as reads. Scratch copy only."""
    asm = asm.replace("$FpcCsr", "$31")
    return re.sub(r"\$(" + "|".join(COP0) + r")\b", lambda m: f"${COP0.index(m[1])}", asm)


def assemble(asm, pc, label):
    """Assemble scratch assembly with GNU as, link at the stock address, return the words."""
    cross = native.CROSS
    head = (".set noreorder\n.set noat\n.set nomacro\n.macro glabel name\n.globl \\name\n\\name:\n.endm\n.text\n")
    syms = sorted(set(re.findall(r"\bfunc_[0-9A-F]{8}\b", asm)) - {label})
    with tempfile.TemporaryDirectory() as tmp:
        s, o, e, b = (Path(tmp, x) for x in ("t.s", "t.o", "t.elf", "t.bin"))
        s.write_text(head + gas_text(asm))
        subprocess.run([cross + "as", "-march=vr4300", "-mabi=32", "-EB", "-no-pad-sections", "-o", o, s], check=True, capture_output=True)
        # GNU as gives .text 16-byte alignment; functions start on any word.
        subprocess.run([cross + "objcopy", "--set-section-alignment", ".text=4", o], check=True, capture_output=True)
        script = Path(tmp, "t.ld")
        script.write_text(f"SECTIONS {{ .text 0x{pc:X} : {{ *(.text) }} /DISCARD/ : {{ *(*) }} }}\n"
                          + "".join(f"{x} = 0x{x[5:]};\n" for x in syms))
        subprocess.run([cross + "ld", "-m", "elf32btsmip", "-T", script, "-e", label, "-o", e, o],
                       check=True, capture_output=True)
        subprocess.run([cross + "objcopy", "-O", "binary", "--only-section=.text", e, b], check=True,
                       capture_output=True)
        data = b.read_bytes()
    return [w for w, in struct.iter_unpack(">I", data[: len(data) // 4 * 4])]


def check_function(files, f):
    """Full check of one packaged function. Raises ValueError with the first problem."""
    base = f"functions/{f['key']}/"
    for name in ("target.s", "target.sym.s", "target.hex", "context.h", "info.json"):
        require(base + name in files, f"{f['key']}: {name} missing")
    words = [int(x, 16) for x in files[base + "target.hex"].decode().split()]
    body = struct.pack(f">{len(words)}I", *words)
    require(len(body) == f["bytes"] and digest(body) == f["sha256"], f"{f['key']}: target digest")
    info = json.loads(files[base + "info.json"])
    require(all(info[k] == f[k] for k in ("key", "scope", "start", "bytes", "sha256", "family", "role")),
            f"{f['key']}: info.json disagrees with the manifest")
    require(info["shape"] == shape(body), f"{f['key']}: opcode shape digest")
    pc = int(info["start"], 16)
    for i, w in enumerate(words):
        require(rz.Instruction(w, pc + 4 * i).isValid(), f"{f['key']}: invalid word {i}")
    asm, sym = regenerate(info, words)
    for name, expect in (("target.s", asm), ("target.sym.s", sym)):
        got = files[base + name].decode()
        if got != expect:
            line = next(i for i, (x, y) in enumerate(zip(got.splitlines() + [""], expect.splitlines() + [""]))
                        if x != y)
            raise ValueError(f"{f['key']}: {name} line {line + 1} differs from the words "
                             f"({got.splitlines()[line] if line < len(got.splitlines()) else 'end'!r} vs "
                             f"{expect.splitlines()[line] if line < len(expect.splitlines()) else 'end'!r})")
    try:
        assembled = assemble(files[base + "target.s"].decode(), pc, info["label"])
    except subprocess.CalledProcessError as e:
        raise ValueError(f"{f['key']}: target.s does not assemble: {e.stderr.decode()[-300:]}")
    require(len(assembled) == len(words), f"{f['key']}: assembled {len(assembled)} words, expected {len(words)}")
    for i, (x, y) in enumerate(zip(assembled, words)):
        require(x == y, f"{f['key']}: word {i} assembles to {x:08X}, target {y:08X}")


def verify(archive, into):
    into = Path(into)
    members = read_archive(archive)
    tops = {Path(n).parts[0] for n in members}
    require(len(tops) == 1, "archive must have one top directory")
    files = {str(Path(*Path(n).parts[1:])): data for n, data in members.items()}
    top = tops.pop()
    require("SHA256SUMS" in files and "manifest.json" in files, "SHA256SUMS or manifest.json missing")
    sums = dict(reversed(line.split("  ", 1)) for line in files.pop("SHA256SUMS").decode().splitlines())
    require(set(sums) == set(files), "SHA256SUMS does not list exactly the archive files")
    for name, data in files.items():
        require(digest(data) == sums[name], f"checksum mismatch: {name}")
    manifest = json.loads(files["manifest.json"])
    # Format 1 packages carry the same per-function files; they only package spares up front.
    require(manifest["format"] in (1, FORMAT), f"package format {manifest['format']}, this tool reads 1 and {FORMAT}")
    require(manifest["rom_sha256"] == SHA, "package was not made from the clean USA Rev. 0 ROM")
    mine = tool_versions()
    for k, v in manifest.get("tools", {}).items():
        require(mine.get(k) == v, f"{k} differs from the exporter's ({v[:12]}): use the package's commit")
    listed = {f"functions/{f['key']}/" for f in manifest["functions"]}
    stray = [n for n in files if n.startswith("functions/") and n[: n.index("/", 10) + 1] not in listed]
    require(not stray, f"files for unlisted functions: {stray[:3]}")
    for f in manifest["functions"]:
        check_function(files, f)
    head = git("rev-parse", "HEAD")
    if manifest["repository"]["commit"] and head and head != manifest["repository"]["commit"]:
        print(f"note: package made at {manifest['repository']['commit'][:10]}, checkout is {head[:10]}")
    dest = into / top
    for name, data in files.items():
        out = dest / name
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_bytes(data)
    (dest / "SHA256SUMS").write_text("".join(f"{v}  {k}\n" for k, v in sorted(sums.items())))
    print(f"{top}: {len(manifest['functions'])} functions, {manifest['total_bytes']} bytes verified "
          f"(digests, regenerated text and re-assembled words) -> {dest}")
    return dest, manifest


# ---------------------------------------------------------------- ownership (no ROM)

def owner_of(state, key):
    path = Path(state) / key / "owner.json"
    return json.loads(path.read_text()) if path.is_file() else None


def last_activity(state, key):
    log = Path(state) / key / "attempts.jsonl"
    path = Path(state) / key / "owner.json"
    times = [p.stat().st_mtime for p in (log, path) if p.is_file()]
    return max(times) if times else 0


def claim(state, key, owner, force=False):
    """Create STATE/key/owner.json exclusively. A stale claim can be taken over with force."""
    folder = Path(state) / key
    folder.mkdir(parents=True, exist_ok=True)
    path = folder / "owner.json"
    record = dict(key=key, owner=owner, claimed=now(), pid=os.getpid())
    current = owner_of(state, key)
    if current and current["owner"] == owner:
        return current
    if current:
        idle = time.time() - last_activity(state, key)
        require(force and idle > STALE_CLAIM,
                f"{key} is owned by {current['owner']} since {current['claimed']} "
                f"(idle {int(idle)} s; --force works after {STALE_CLAIM} s)")
        record["took_over_from"] = current["owner"]
        path.unlink()
    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o644)
    with os.fdopen(fd, "w") as out:
        out.write(json.dumps(record, sort_keys=True) + "\n")
    again = owner_of(state, key)
    require(again and again["owner"] == owner, f"{key}: lost the claim to {again and again['owner']}")
    log_event(state, dict(event="claim", **record))
    return record


def release(state, key, owner):
    current = owner_of(state, key)
    require(current and current["owner"] == owner, f"{key} is not owned by {owner}")
    (Path(state) / key / "owner.json").unlink()
    log_event(state, dict(event="release", key=key, owner=owner, time=now()))


def log_event(state, record):
    Path(state).mkdir(parents=True, exist_ok=True)
    with (Path(state) / "events.jsonl").open("a") as f:
        f.write(json.dumps(record, sort_keys=True) + "\n")


# ---------------------------------------------------------------- try (no ROM)

def target_of(package, key):
    base = Path(package) / "functions" / key
    info = json.loads((base / "info.json").read_text())
    words = [int(x, 16) for x in (base / "target.hex").read_text().split()]
    body = struct.pack(f">{len(words)}I", *words)
    require(digest(body) == info["sha256"], f"{key}: target digest")
    return info, body


def defined_symbols(root, scope):
    root = Path(root)
    text = (root / "config/symbols.ld").read_text()
    local = root / "config" / (scope + ".ld")
    if local.exists():
        text += local.read_text()
    names = set(re.findall(r"^\s*(\w+)\s*=", text, re.M))
    names |= {r["name"] for r in rows(root / "config/functions.tsv") if r["scope"] in ("global", scope)}
    return names


def extra_labels(info, name, source_text, known):
    """Label lines for package addresses that the candidate names but the repo does not define."""
    extra = {}
    for item in [*info["callees"], *info["data"]]:
        for sym in {item.get("name"), item.get("label"), "func_" + item["address"], "D_" + item["address"]} - {None, name}:
            if sym not in known and re.search(r"\b" + re.escape(sym) + r"\b", source_text):
                extra[sym] = item["address"]
    # Data reached through %hi/%lo plus an index register is not in the package's data list. A
    # symbol whose name carries its own address (D_8009F86C, field_8009F86C) can be defined safely.
    for sym, addr in re.findall(r"\bextern\b[^;]*?\b((?:D|field)_([0-9A-F]{8}))\b", source_text):
        if sym not in known and sym != name:
            extra.setdefault(sym, addr)
    return extra


def link_script(info, name, source_text=""):
    rows_ = native.records()
    text = "".join(f"{x['name']} = 0x{x['start']};\n" for x in rows_
                   if x["name"] != name and x["scope"] in ("global", info["scope"]))
    local = Path("config") / (info["scope"] + ".ld")
    if local.exists():
        text += f"INCLUDE {local}\n"
    known = defined_symbols(".", info["scope"])
    # Without the source text, define every package address under every package name.
    for sym, addr in extra_labels(info, name, source_text or "\n".join(
            f"{i.get('name')} {i.get('label')} func_{i['address']} D_{i['address']}"
            for i in [*info["callees"], *info["data"]]), known).items():
        text += f"{sym} = 0x{addr};\n"
    return text


def compile_candidate(info, source, name, profile, work):
    native.OUT = Path(work)
    native.OUT.mkdir(parents=True, exist_ok=True)
    from gcc_data import for_row, verify as verify_tables
    # Unbounded probes (e.g. sizing a detached epilogue) are text-only.
    vectors = for_row(info) if "end" in info else ()
    opt = "-O" + profile[3]
    pc = int(info["start"], 16)
    text = Path(source).read_text()
    if profile.startswith("ido"):
        obj = Path(source)
    else:
        flags = native.FLAGS + profile.split()[1:]
        # A temporary basename must never select a maintained unit's flags.
        bodies = dict(native.compile_unit("wp_" + info["key"], opt, Path(source), flags,
                                          tables=vectors, unit_flags=()))
        require(name in bodies, f"{name} not emitted; found {sorted(bodies)}")
        obj = bodies[name]
    code = native.link(name, obj, pc, link_script(info, name, text), opt, tables=vectors)
    if vectors and digest(code) == info["sha256"]:
        verify_tables(native.OUT / name, pc, code, vectors)
    return code


def word_diff(goal, trial, pc):
    a = [w for w, in struct.iter_unpack(">I", goal)]
    b = [w for w, in struct.iter_unpack(">I", trial)]
    out = []
    for i in range(max(len(a), len(b))):
        x = rz.Instruction(a[i], pc + 4 * i).disassemble() if i < len(a) else "-"
        y = rz.Instruction(b[i], pc + 4 * i).disassemble() if i < len(b) else "-"
        same = i < len(a) and i < len(b) and a[i] == b[i]
        out.append(f"{'  ' if same else '!!'} {pc + 4 * i:08X} {x:<40} {y}")
    return out


def default_unit(scope, start):
    """A new source unit per function, named so the repository's subsystem ledger groups it."""
    prefix = "segment" if scope == "global" else scope.removeprefix("overlay_")
    return f"{prefix}_wp_{start.lower()}"


def build_trial(info, source, name, profile):
    """Compile and link SOURCE at the stock address in a scratch directory: (bytes, None) or (None, error)."""
    old_out = native.OUT
    with tempfile.TemporaryDirectory() as work:
        try:
            return compile_candidate(info, source, name, profile, work), None
        except (ValueError, subprocess.CalledProcessError, KeyError) as e:
            return None, str(e)
        finally:
            native.OUT = old_out


def attempt(package, key, source, name=None, profile=None, state=None, owner=None, unit=None,
            quiet=False, note=""):
    info, goal = target_of(package, key)
    if state:
        require(owner, "--owner is required with --state")
        current = owner_of(state, key)
        require(current is None or current["owner"] == owner,
                f"{key} is owned by {current and current['owner']}; claim it first")
        if current is None:
            claim(state, key, owner)
    name = name or info["label"]
    profile = profile or info["compiler"]["name"]
    start = time.monotonic()
    trial, error = build_trial(info, source, name, profile)
    score = None if trial is None else distance(goal, trial)
    exact = trial == goal
    if not quiet:
        if trial is not None:
            print("\n".join(word_diff(goal, trial, int(info["start"], 16))))
        print(f"{key} {profile}: "
              f"{'compile/link failed: ' + error if error else f'{len(trial)}/{len(goal)} bytes, {score} word edits'}"
              f"{'  MATCH' if exact else ''}")
    record = dict(time=now(), key=key, name=name, profile=profile, owner=owner,
                  source_sha256=digest(Path(source).read_bytes()), score=score, exact=exact,
                  seconds=round(time.monotonic() - start, 2), error=error, note=note,
                  package_sha256=info["sha256"])
    if state:
        folder = Path(state) / key
        with (folder / "attempts.jsonl").open("a") as f:
            f.write(json.dumps(record, sort_keys=True) + "\n")
        best = folder / "best.json"
        old = json.loads(best.read_text()) if best.exists() else None
        if score is not None and (old is None or old["score"] is None or score < old["score"] or exact):
            (folder / "best.c").write_bytes(Path(source).read_bytes())
            best.write_text(json.dumps(record, indent=1, sort_keys=True) + "\n")
        if exact:
            require(profile in MAINTAINED,
                    f"{key}: exact only under {profile}; unsupported maintained profile")
            (folder / "match.c").write_bytes(Path(source).read_bytes())
            meta = dict(record, unit=unit or default_unit(info["scope"], info["start"]), scope=info["scope"],
                        start=info["start"], end=info["end"], compiler=MAINTAINED[profile],
                        bytes=info["bytes"])
            if profile == GCC_DEBUG:
                meta["debug_tables"] = debug_tables(Path("."), info)
            (folder / "match.json").write_text(json.dumps(meta, indent=1, sort_keys=True) + "\n")
        write_progress(state, package)
    return record


# ---------------------------------------------------------------- accept-tail (ROM host)

MAX_TAIL = 16              # words of dead epilogue accepted after an infinite-loop extent
SAVED = {16, 17, 18, 19, 20, 21, 22, 23, 30, 31}  # s0-s7, s8/fp, ra


def epilogue_word(word):
    """True for the words GCC emits in a dead epilogue: lw/ld of ra or an s-register from sp,
    addiu sp,sp,+N, jr ra and nop."""
    op, rs, rt, imm = word >> 26, (word >> 21) & 31, (word >> 16) & 31, word & 0xFFFF
    if word in (0, 0x03E00008):                      # nop, jr ra
        return True
    if op == 0x09 and rs == rt == 29:                # addiu sp, sp, imm (frame release)
        return 0 < imm < 0x8000
    return op in (0x23, 0x37) and rs == 29 and rt in SAVED   # lw/ld saved register, N(sp)


BRANCH_OPS = {0x04, 0x05, 0x06, 0x07, 0x14, 0x15, 0x16, 0x17}     # beq bne blez bgtz and the likely forms
REGIMM_BRANCHES = {0x00, 0x01, 0x02, 0x03, 0x10, 0x11, 0x12, 0x13}  # bltz bgez (likely, al)


def transfer_target(word, at):
    """Target of a direct j/jal or branch at address AT, else None (jr/jalr have no static target)."""
    op = word >> 26
    if op in (0x02, 0x03):
        return ((at + 4) & 0xF0000000) | ((word & 0x03FFFFFF) << 2)
    off = ((word & 0xFFFF) ^ 0x8000) - 0x8000
    if op in BRANCH_OPS or (op == 0x01 and (word >> 16) & 31 in REGIMM_BRANCHES) \
            or (op == 0x11 and (word >> 21) & 31 == 0x08):                      # bc1f/bc1t
        return (at + 4 + (off << 2)) & 0xFFFFFFFF
    return None


def loop_jump_target(word, at):
    """Target of an unconditional j or `b` (beq $0,$0) at AT, else None."""
    if word >> 26 == 0x02 or (word >> 16) == 0x1000:
        return transfer_target(word, at)
    return None


def closing_jump_target(goal, pc, key=""):
    """Target of the extent's closing jump: the word before the extent's last word must be an
    unconditional jump whose target lies inside the extent and strictly before that jump's own delay
    slot (the extent's last word). A jump to its delay slot would run the slot and then fall through
    into the appended tail."""
    n = len(goal)
    last = struct.unpack(">I", goal[n - 8:n - 4])[0] if n >= 8 else 0
    back = loop_jump_target(last, pc + n - 8)
    require(back is not None and pc <= back < pc + n - 4,
            f"{key}: the extent does not end with an unconditional jump back into itself before its "
            f"delay slot ({rz.Instruction(last, pc + n - 8).disassemble()}), so the code after it may run")
    return back


def visible_regions(scope):
    """Regions whose code or data can name an address in SCOPE: the scope itself, resident code and
    data, and, for an overlay, the data file that the layout places right after it. A global tail is
    reachable from every overlay as well."""
    regions = layout()[0]
    names = {"global", "startup", scope} | {r.name for r in regions if r.name.startswith("resident_data")
                                             or r.name == "file_table"}
    for i, r in enumerate(regions):
        if r.name == scope and i + 1 < len(regions) and regions[i + 1].name.endswith("_data"):
            names.add(regions[i + 1].name)
        if scope == "global" and (r.role == "cpu" or r.name.endswith("_data")):
            names.add(r.name)
    return [r for r in regions if r.name in names]


def tail_references(rom, scope, lo, hi, skip=()):
    """Every static reference in ROM to an address in [LO, HI) that SCOPE's code could follow: direct
    jumps and calls, branches inside SCOPE, %hi/%lo address pairs and absolute words (jump tables,
    function pointers). SKIP holds ROM offsets to ignore (the tail itself). Fails closed: data that
    merely looks like a reference also counts. Overlays share one VMA, so a resident reference to an
    overlay address is ambiguous: the code cannot show which bank is loaded when it runs. It counts
    as a reference too, even when another overlay has a function at that address."""
    found = []

    def note(where, kind, value):
        found.append(f"{where}: {kind} {value:08X}")
    for r in visible_regions(scope):
        code = r.role in ("cpu", "asm")
        lui = {}
        for off in range(r.start, r.end - 3, 4):
            if off in skip:
                continue
            word = int.from_bytes(rom[off:off + 4], "big")
            at = r.vma + off - r.start
            where = f"{r.name} {at:08X} (ROM {off:06X})"
            if lo <= word < hi:
                note(where, "word", word)
            if not code:
                continue
            op, rs, rt = word >> 26, (word >> 21) & 31, (word >> 16) & 31
            target = transfer_target(word, at)
            if target is not None and lo <= target < hi and (op in (0x02, 0x03) or r.name == scope):
                note(where, "transfer to", target)
            if op == 0x0F:
                lui[rt] = (at, (word & 0xFFFF) << 16)
            elif op in (0x09, 0x0D) and rs in lui and at - lui[rs][0] <= 64:
                imm = word & 0xFFFF
                value = (lui[rs][1] + (((imm ^ 0x8000) - 0x8000) if op == 0x09 else imm)) & 0xFFFFFFFF
                if lo <= value < hi:
                    note(where, f"address built from {lui[rs][0]:08X} is", value)
    return found


def occupied(repo, census, scope, entry):
    """(start, end, label) of every other known function in SCOPE: maintained C, SDK ranges,
    census entries and frontier rows. ENTRY's own census and frontier rows are left out."""
    repo = Path(repo)
    found = [(int(r["start"], 16), int(r["end"], 16), f"config/functions.tsv {r['name']}")
             for r in rows(repo / "config/functions.tsv") if r["scope"] == scope]
    if scope == "global":
        for path in sorted((repo / "config").glob("sdk*.tsv")):
            for r in rows(path):
                a = int(r["start"], 16)
                found.append((a, a + int(r["size"]), f"{path.relative_to(repo)} {r['name']}"))
    for r in rows(Path(census) / "entries.tsv"):
        if r["scope"] != scope or r["entry"] == entry:
            continue
        for part in r["ranges"].split(","):
            a, b = (int(x, 16) for x in part.split("-"))
            found.append((a, b, f"census entry {r['entry']}"))
    frontier = repo / "config/frontier_task5.tsv"
    if frontier.is_file():
        for r in rows(frontier):
            if r["scope"] == scope and r["entry"] != entry:
                a = int(r["entry"], 16)
                found.append((a, a + int(r["bytes"]), f"frontier entry {r['entry']}"))
    return found


def accept_tail(package, state, key, source, rom, repo=".", census=OUT, name=None, profile=None, unit=None,
                owner=None, note="", quiet=False):
    """Accept SOURCE whose code equals the package extent word for word and then emits K <= MAX_TAIL
    dead epilogue words (after a final infinite loop) that the ROM holds right after the extent.

    ROM host only: the tail words come from ROM, mapped like export does. Writes STATE/KEY/match.c and
    a tail.json whose end covers the tail, so integrate maintains the epilogue bytes too. It is not
    match.json, which an older integrate would apply with the package extent's hash."""
    info, goal = target_of(package, key)
    scope, pc, n = info["scope"], int(info["start"], 16), len(goal)
    region = {r.name: r for r in layout()[0] if r.role == "cpu"}.get(scope)
    require(region is not None, f"{key}: unknown scope {scope}")
    off = region.start + pc - region.vma
    require(f"{off:06X}" == info["rom_start"] and f"{region.vma:08X}" == info["region_vma"],
            f"{key}: ROM offset or region VMA disagrees with the package")
    require(rom[off:off + n] == goal, f"{key}: ROM bytes at {off:06X} differ from the package target")
    name = name or info["label"]
    profile = profile or info["compiler"]["name"]
    require(profile in ("gcc2", "ido2"), f"{key}: {profile} is not a maintained O2 profile")
    started = time.monotonic()
    trial, error = build_trial(info, source, name, profile)
    require(trial is not None, f"{key} {profile}: compile/link failed: {error}")
    score = distance(goal, trial)
    head = trial[:n]
    if head != goal:
        bad = next((i for i in range(0, n, 4) if head[i:i + 4] != goal[i:i + 4]), n)
        raise ValueError(f"{key}: in-extent word at {pc + bad:08X} differs "
                         f"({distance(goal, head)} word edits inside the extent, {score} overall)")
    extra = trial[n:]
    k = len(extra) // 4
    require(len(extra) % 4 == 0, f"{key}: emitted {len(trial)} bytes, not whole words")
    require(k >= 1, f"{key}: no words after the extent; this is an ordinary match, use try")
    require(k <= MAX_TAIL, f"{key}: {k} words after the extent, at most {MAX_TAIL} accepted")
    end = pc + n + 4 * k
    require(off + n + 4 * k <= region.end, f"{key}: tail runs past the end of {scope}")
    words = [w for w, in struct.iter_unpack(">I", extra)]
    for i, w in enumerate(words):
        require(epilogue_word(w), f"{key}: tail word {i} at {pc + n + 4 * i:08X} "
                f"({rz.Instruction(w, pc + n + 4 * i).disassemble()}) is not an epilogue instruction")
    jumps = [i for i, w in enumerate(words) if w == 0x03E00008]
    require(jumps == [k - 2], f"{key}: the tail must end with one jr ra and its delay slot")
    tail = rom[off + n:off + n + 4 * k]
    if extra != tail:
        bad = next(i for i in range(0, len(extra), 4) if extra[i:i + 4] != tail[i:i + 4])
        raise ValueError(f"{key}: tail word at {pc + n + bad:08X} differs from the ROM")
    require(distance(goal + tail, trial) == 0, f"{key}: extended target does not score 0")
    # The tail must be unreachable: the extent's last transfer is an unconditional jump back into
    # the extent, before its own delay slot (the extent's last word), and nothing else names the delay
    # word or a tail address, since entering at the delay word also falls through into the tail.
    back = closing_jump_target(goal, pc, key)
    refs = tail_references(rom, scope, pc + n - 4, end, skip=set(range(off + n, off + n + 4 * k, 4)))
    require(not refs, f"{key}: the delay word and tail {pc + n - 4:08X}-{end:08X} are referenced: "
            + "; ".join(refs[:4])
            + (f" and {len(refs) - 4} more" if len(refs) > 4 else ""))
    own = next((r for r in rows(Path(census) / "entries.tsv")
                if r["scope"] == scope and r["entry"] == info["start"]), None)
    require(own is not None and own["ranges"] == f"{pc:08X}-{pc + n:08X}",
            f"{key}: census extent is {own and own['ranges']}, package says {pc:08X}-{pc + n:08X}")
    others = occupied(repo, census, scope, info["start"])
    clash = [(a, b, why) for a, b, why in others if a < end and pc < b]
    require(not clash, f"{key}: extended range {pc:08X}-{end:08X} overlaps "
            + ", ".join(f"{why} ({a:08X}-{b:08X})" for a, b, why in clash[:3]))
    following = min((a for a, _, _ in others if a >= pc + n), default=None)
    require(following is None or following >= end,
            f"{key}: next function at {following or 0:08X} starts before {end:08X}")
    if not quiet:
        print("\n".join(word_diff(goal + tail, trial, pc)))
        after = f"next function at {following:08X}" if following is not None else "no later function"
        print(f"{key} {profile}: extent exact, {k} tail words equal ROM {off + n:06X}-{off + n + 4 * k:06X}; {after}")
    current = owner_of(state, key)
    record = dict(time=now(), key=key, name=name, profile=profile, owner=owner or (current and current["owner"]),
                  source_sha256=digest(Path(source).read_bytes()), score=score, exact=False, accepted=True,
                  tail=k, extended_score=0, seconds=round(time.monotonic() - started, 2), error=None,
                  note=note or f"accept-tail: extent exact, {k} dead epilogue words equal the ROM",
                  package_sha256=info["sha256"], match_sha256=digest(trial), end=f"{end:08X}",
                  extent_end=info["end"], loop_target=f"{back:08X}")
    folder = Path(state) / key
    folder.mkdir(parents=True, exist_ok=True)
    with (folder / "attempts.jsonl").open("a") as f:
        f.write(json.dumps(record, sort_keys=True) + "\n")
    (folder / "match.c").write_bytes(Path(source).read_bytes())
    meta = dict(record, unit=unit or default_unit(scope, info["start"]), scope=scope, start=info["start"],
                end=f"{end:08X}", compiler="ido" if profile.startswith("ido") else "gcc", bytes=len(trial),
                extent_bytes=n, tail_rom=f"{off + n:06X}-{off + n + 4 * k:06X}")
    (folder / "tail.json").write_text(json.dumps(meta, indent=1, sort_keys=True) + "\n")
    write_progress(state, package)
    return record


def match_meta(folder):
    """An exact match's metadata: match.json, else an accepted tail's tail.json, else None."""
    for name in ("match.json", "tail.json"):
        if (Path(folder) / name).is_file():
            return json.loads((Path(folder) / name).read_text())
    return None


# ---------------------------------------------------------------- progress (no ROM)

def progress_rows(state, package=None):
    state = Path(state)
    keys = sorted(p.name for p in state.iterdir() if p.is_dir()) if state.is_dir() else []
    meta = {}
    if package:
        manifest = json.loads((Path(package) / "manifest.json").read_text())
        meta = {f["key"]: f for f in manifest["functions"]}
        keys = sorted(set(keys) | set(meta))
    integrated = {}
    log = state / "integrations.jsonl"
    if log.is_file():
        for line in log.read_text().splitlines():
            rec = json.loads(line)
            for k in rec["keys"]:
                integrated[k] = rec
    out = []
    for key in keys:
        folder = state / key
        tries = [json.loads(l) for l in (folder / "attempts.jsonl").read_text().splitlines()] \
            if (folder / "attempts.jsonl").is_file() else []
        scores = [t["score"] for t in tries if t["score"] is not None]
        owner = owner_of(state, key)
        match = match_meta(folder)
        rec = integrated.get(key)
        status = ("integrated" if rec else "matched" if match else "working" if owner and tries
                  else "claimed" if owner else "open")
        out.append(dict(key=key, family=meta.get(key, {}).get("family", "-"),
                        bytes=meta.get(key, {}).get("bytes", match and match["bytes"] or "-"),
                        owner=owner["owner"] if owner else "-", status=status, attempts=len(tries),
                        best=min(scores) if scores else "-",
                        seconds=round(sum(t["seconds"] for t in tries), 1),
                        first=tries[0]["time"] if tries else "-", last=tries[-1]["time"] if tries else "-",
                        commit=rec["commit"][:12] if rec else "-"))
    return out


def write_progress(state, package=None):
    data = progress_rows(state, package)
    fields = "key family bytes owner status attempts best seconds first last commit".split()
    text = "\t".join(fields) + "\n" + "".join("\t".join(str(r[k]) for k in fields) + "\n" for r in data)
    tmp = Path(state) / f"progress.tsv.{os.getpid()}.{time.monotonic_ns()}.tmp"
    tmp.write_text(text)
    tmp.replace(Path(state) / "progress.tsv")
    return text


# ---------------------------------------------------------------- integrate (no ROM)

def integrate(package, state, repo, base="origin/main", branch=None, out=None, run_tests=True,
              fetch=True, author="Claude <noreply@anthropic.com>"):
    """Apply every exact match in STATE onto the newest compatible commit and test it.

    A base is compatible when it contains the package's commit and, for each function,
    still leaves its range unmatched and its unit and label names free. Incompatible
    functions are skipped and reported; the rest are committed on a new branch."""
    repo, package, state = Path(repo).resolve(), Path(package).resolve(), Path(state).resolve()
    manifest = json.loads((package / "manifest.json").read_text())
    if fetch:
        git("fetch", "-q", "origin", cwd=repo)
    head = git("rev-parse", base, cwd=repo)
    require(head, f"cannot resolve {base} in {repo}")
    made = manifest["repository"]["commit"]
    require(made is None or subprocess.run(["git", "merge-base", "--is-ancestor", made, head], cwd=repo).returncode == 0,
            f"{base} ({head[:10]}) does not contain the package commit {made[:10]}; re-export from a newer checkout")
    branch = branch or f"wp/{manifest['batch']}-{head[:8]}"
    work = Path(tempfile.mkdtemp(prefix="wp-integrate-"))
    tree = work / "repo"
    subprocess.run(["git", "worktree", "add", "-q", "--detach", str(tree), head], cwd=repo, check=True)
    try:
        for link in (".toolchain", ".venv"):
            if (repo / link).exists() and not (tree / link).exists():
                os.symlink(repo / link, tree / link)
        applied, skipped = [], []
        functions = rows(tree / "config/functions.tsv")
        for f in manifest["functions"]:
            folder = state / f["key"]
            meta = match_meta(folder)
            if meta is None:
                continue
            source = (folder / "match.c").read_text()
            reason = compatible(tree, functions, meta, f)
            if reason:
                skipped.append(dict(key=f["key"], reason=reason))
                continue
            info = json.loads((package / "functions" / f["key"] / "info.json").read_text())
            add_function(tree, info, meta, source)
            functions = rows(tree / "config/functions.tsv")
            applied.append(f["key"])
        require(applied, f"nothing to integrate; skipped: {skipped}")
        census_refresh = False
        if run_tests:
            env = dict(os.environ, PYTHONPATH="tools")
            test = subprocess.run([sys.executable, "-m", "unittest", "discover", "-s", "tests"],
                                  cwd=tree, env=env, capture_output=True, text=True)
            failed = set(re.findall(r"^(?:FAIL|ERROR): \w+ \(([\w.]+)\)", test.stderr, re.M))
            # config/census.json is measured from the ROM, so only the ROM host can refresh it.
            census_refresh = test.returncode != 0 and failed == set(ROM_SNAPSHOT_TESTS)
            require(test.returncode == 0 or census_refresh,
                    f"tests failed on the integrated tree:\n{test.stderr[-2000:]}")
        subprocess.run(["git", "add", "-A", "src", "config"], cwd=tree, check=True)
        message = (f"Match {len(applied)} functions from work package {manifest['batch']}\n\n"
                   + "".join(f"- {k}\n" for k in applied)
                   + f"\nBase {head}. Hashes equal the ROM-derived package digests; "
                     "full-ROM verification pending.\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n")
        name, email = author.rsplit(" <", 1)
        env = dict(os.environ, GIT_AUTHOR_NAME=name, GIT_AUTHOR_EMAIL=email.rstrip(">"),
                   GIT_COMMITTER_NAME=name, GIT_COMMITTER_EMAIL=email.rstrip(">"))
        subprocess.run(["git", "commit", "-q", "-m", message], cwd=tree, check=True, env=env)
        commit = git("rev-parse", "HEAD", cwd=tree)
        tree_id = git("rev-parse", "HEAD^{tree}", cwd=tree)
        subprocess.run(["git", "branch", "-f", branch, commit], cwd=repo, check=True)
        patch = None
        if out:
            Path(out).mkdir(parents=True, exist_ok=True)
            patch = Path(out) / f"{branch.replace('/', '_')}.patch"
            patch.write_text(git("format-patch", "--stdout", f"{head}..{commit}", cwd=tree) + "\n")
            # The bundle carries the exact commit, so a receipt made from it names the same hash.
            bundle = Path(out).resolve() / f"{branch.replace('/', '_')}.bundle"
            subprocess.run(["git", "bundle", "create", "-q", str(bundle), f"{head}..{branch}"], cwd=repo,
                           check=True, capture_output=True)
        record = dict(time=now(), batch=manifest["batch"], base=head, commit=commit, tree=tree_id, branch=branch,
                      keys=applied, skipped=skipped, patch=str(patch) if patch else None,
                      patch_sha256=digest(patch.read_bytes()) if patch else None,
                      bundle=str(bundle) if patch else None,
                      bundle_sha256=digest(bundle.read_bytes()) if patch else None, tests=run_tests,
                      census_refresh_required=census_refresh)
        with (state / "integrations.jsonl").open("a") as fh:
            fh.write(json.dumps(record, sort_keys=True) + "\n")
        write_progress(state, package)
        print(json.dumps(record, indent=1, sort_keys=True))
        return record
    finally:
        subprocess.run(["git", "worktree", "remove", "--force", str(tree)], cwd=repo, capture_output=True)
        shutil.rmtree(work, ignore_errors=True)


def debug_tables(tree, info):
    path = tree / "config/switches.tsv"
    start, end = int(info["start"], 16), int(info["end"], 16)
    return [r for r in rows(path) if r["scope"] == info["scope"]
            and start <= int(r["site"], 16) < end] if path.is_file() else []


def compatible(tree, functions, meta, f):
    pc, end = int(meta["start"], 16), int(meta["end"], 16)
    if meta.get("profile") not in MAINTAINED or MAINTAINED[meta["profile"]] != meta["compiler"]:
        return "unsupported or inconsistent compiler profile"
    if meta["profile"] == GCC_DEBUG:
        if not (tree / native.DEBUG_UNITS).is_file():
            return "integration base lacks GCC debug profile support"
        if not re.fullmatch(r"\w+", meta["unit"]):
            return "invalid GCC debug unit"
        expected = meta.get("debug_tables", [])
        if expected != debug_tables(tree, meta):
            return "debug switch tables differ from the verified trial"
        if expected and not (tree / "tools/native.py").is_file():
            return "integration base lacks debug switch support"
        if expected and "DEBUG_SWITCHES = True" not in (tree / "tools/native.py").read_text():
            return "integration base lacks debug switch support"
    for r in functions:
        if r["scope"] == meta["scope"] and int(r["start"], 16) < end and pc < int(r["end"], 16):
            return f"range now maintained as {r['name']} ({r['status']})"
        if r["name"] == meta["name"]:
            return f"name {meta['name']} already used at {r['scope']} {r['start']}"
    if has_unit(meta["unit"], tree):
        return f"unit {meta['unit']} already exists"
    if meta.get("package_sha256") != f["sha256"]:
        return "match was scored against a different package target"
    return None


def add_function(tree, info, meta, source):
    scope = meta["scope"]
    if meta["profile"] == GCC_DEBUG:
        with (tree / native.DEBUG_UNITS).open("a") as fh:
            fh.write(meta["unit"] + "\n")
    create_unit(meta["unit"], {scope}, source if source.endswith("\n") else source + "\n", tree)
    with (tree / "config/functions.tsv").open("a") as fh:
        fh.write("\t".join([meta["start"], meta["end"], meta["unit"], meta["name"], "match",
                            meta["compiler"], scope]) + "\n")
    with (tree / "config/matches.sha256").open("a") as fh:
        # An accepted tail extends the unit past the package extent, so its bytes hash differently.
        fh.write(f"{meta.get('match_sha256', meta['package_sha256'])} {scope}/{meta['name']}\n")
    known = defined_symbols(tree, scope)
    labels = extra_labels(info, meta["name"], source, known)
    if labels:
        target = tree / "config" / ("symbols.ld" if scope == "global" else scope + ".ld")
        text = target.read_text()
        text += "".join(f"{sym} = 0x{addr};\n" for sym, addr in sorted(labels.items()))
        target.write_text(text)


# ---------------------------------------------------------------- receipts

def receipt(rom_path, expect_commit, expect_keys=(), make=("make",), ultra=None, *, out=None):
    """Fresh `make verify` (and `make verify-sdk` with ultra) on a clean checkout at the expected commit, as JSON."""
    protect_input(rom_path)
    read_rom(rom_path)
    if out is not None and Path(out).exists():
        require(not Path(out).samefile(rom_path), "receipt output aliases original ROM")
    head = git("rev-parse", "HEAD")
    require(head and head.startswith(expect_commit) and len(expect_commit) >= 7,
            f"checkout is at {head}, receipt requested for {expect_commit}")
    require(clean_tree(), "tracked files differ from the commit: commit or stash them first")
    for name in (*REQUIRED_OUTPUTS, *OPTIONAL_OUTPUTS, "functions-O2.json"):
        (OUT / name).unlink(missing_ok=True)
    started = time.time()
    run = subprocess.run([*make, "verify", f"ROM={rom_path}", f"PYTHON={sys.executable}"],
                         capture_output=True, text=True)
    require(run.returncode == 0, f"make verify failed:\n{run.stdout[-1500:]}\n{run.stderr[-1500:]}")
    report_path = OUT / "functions-O2.json"
    require(report_path.is_file(), "mixed report was not rebuilt by this run")
    mixed = report_path.read_bytes()
    report = json.loads(mixed)
    validate_rows(report)
    check_digests(Path("config/matches.sha256").read_text().splitlines(), report)
    builds = list(REQUIRED_OUTPUTS)
    if ultra:
        report_path.unlink()  # require an independent report from the external build
        sdk = subprocess.run([*make, "verify-sdk", f"ROM={rom_path}", f"ULTRA={ultra}", f"PYTHON={sys.executable}"],
                             capture_output=True, text=True)
        require(sdk.returncode == 0, f"make verify-sdk failed:\n{sdk.stdout[-1500:]}\n{sdk.stderr[-1500:]}")
        require(report_path.is_file() and report_path.read_bytes() == mixed,
                "external report missing or differs from mixed")
        builds.append("external.z64")
    outputs = {}
    for name in builds:
        p = OUT / name
        require(p.is_file() and p.stat().st_mtime >= started, f"{p} was not rebuilt by this run")
        outputs[name] = digest(p.read_bytes())
        require(outputs[name] == SHA, f"{name} differs from the clean ROM")
    require(git("rev-parse", "HEAD") == head and clean_tree(), "checkout changed during the build")
    (OUT / "census.json").unlink(missing_ok=True)
    census = subprocess.run([*make, "census", f"ROM={rom_path}", f"PYTHON={sys.executable}"],
                            capture_output=True, text=True)
    require(census.returncode == 0, f"make census failed:\n{census.stdout[-1500:]}\n{census.stderr[-1500:]}")
    snapshot = subprocess.run([sys.executable, "tools/progress.py", "--census"], capture_output=True, text=True,
                              env=dict(os.environ, PYTHONPATH="tools"))
    require(snapshot.returncode == 0,
            "config/census.json differs from the fresh census: run `make census`, review, copy "
            f"build/census.json to config/census.json and commit\n{snapshot.stderr[-800:]}")
    require(git("rev-parse", "HEAD") == head and clean_tree(), "checkout changed during the census")
    require(report_path.read_bytes() == mixed, "report changed during census")
    exact = {f"{r['scope']}_{r['start']}" for r in report if r["exact"]}
    missing = [k for k in expect_keys if k not in exact]
    require(not missing, f"expected exact functions are not exact: {missing}")
    matched = [r for r in report if r["exact"]]
    data = dict(kind="mkmsz-workpkg-receipt", version=1, commit=head, tree=git("rev-parse", "HEAD^{tree}"),
                clean=True, rom_sha256=SHA, outputs=outputs, started=time.strftime("%Y-%m-%dT%H:%M:%SZ",
                time.gmtime(started)), finished=now(), seconds=round(time.time() - started, 1),
                exact_functions=len(matched), total_functions=len(report),
                exact_bytes=sum(r["emitted"] for r in matched), expected=sorted(expect_keys),
                functions_tsv_sha256=digest(Path("config/functions.tsv").read_bytes()),
                matches_sha256=digest(Path("config/matches.sha256").read_bytes()),
                census_checked=True, census_sha256=digest(Path("config/census.json").read_bytes()),
                parent=git("rev-parse", "HEAD^"),
                changed_from_parent=sorted(filter(None, (git("diff", "--name-only", "HEAD^", "HEAD") or "").split("\n"))))
    return data


def check_receipt(receipt_path, state, commit=None):
    data = json.loads(Path(receipt_path).read_text())
    require(isinstance(data, dict) and data.get("kind") == "mkmsz-workpkg-receipt", "not a work-package receipt")
    for field in ("commit", "tree", "outputs", "expected", "exact_functions", "exact_bytes"):
        require(field in data, f"receipt has no {field}")
    outputs = data["outputs"]
    require(isinstance(outputs, dict), "receipt outputs must map build names to hashes")
    missing = [n for n in REQUIRED_OUTPUTS if n not in outputs]
    require(not missing, f"receipt lacks fresh build hashes for {missing}: both asm.z64 and mixed.z64 are required")
    unknown = sorted(set(outputs) - set(REQUIRED_OUTPUTS) - set(OPTIONAL_OUTPUTS))
    require(not unknown, f"receipt has unknown outputs {unknown}")
    log = Path(state) / "integrations.jsonl"
    records = [json.loads(l) for l in log.read_text().splitlines()] if log.is_file() else []
    if commit:
        records = [r for r in records if r["commit"].startswith(commit)]
    rec = next((r for r in reversed(records) if r["commit"] == data["commit"]), None)
    if rec is not None:
        require(data["tree"] == rec["tree"], "receipt tree differs from the integrated tree")
    else:
        rec = next((r for r in reversed(records) if r["commit"] == data.get("parent")), None)
        require(rec is not None, f"receipt commit {data['commit'][:12]} is not an integrated commit in {log}, "
                                 "nor a census refresh directly on top of one")
        require(set(data.get("changed_from_parent", [])) <= CENSUS_ONLY and data.get("census_checked"),
                f"the commit on top of {rec['commit'][:12]} changes more than the census snapshot: "
                f"{data.get('changed_from_parent')}")
    require(data.get("clean") is True and data.get("rom_sha256") == SHA, "receipt is not for a clean tree and the clean ROM")
    wrong = sorted(n for n, v in outputs.items() if v != SHA)
    require(not wrong, f"receipt builds differ from the clean ROM: {wrong}")
    keys = {k for k in rec["keys"]}
    require(keys <= set(data["expected"]), f"receipt does not cover integrated functions: {sorted(keys - set(data['expected']))}")
    with (Path(state) / "receipts.jsonl").open("a") as fh:
        fh.write(json.dumps(dict(time=now(), commit=data["commit"], tree=data["tree"], keys=sorted(keys),
                                 integrated=rec["commit"],
                                 exact_functions=data["exact_functions"], exact_bytes=data["exact_bytes"]),
                            sort_keys=True) + "\n")
    print(f"receipt accepted for {data['commit'][:12]}: {data['exact_functions']} exact, {data['exact_bytes']} bytes")
    return data


# ---------------------------------------------------------------- selftest (no ROM)

def blank_image(picks):
    built = {r["name"]: (r, data) for r, data in native.compile_all(only=picks)}
    expected = dict(reversed(l.split()) for l in Path("config/matches.sha256").read_text().splitlines())
    regions = {r.name: r for r in layout()[0] if r.role == "cpu"}
    image = bytearray(SIZE)
    plan = []
    for n in picks:
        r, data = built[n]
        require(digest(data) == expected[r["scope"] + "/" + n], f"{n}: maintained hash")
        region = regions[r["scope"]]
        off = region.start + int(r["start"], 16) - region.vma
        image[off:off + len(data)] = data
        plan.append(dict(scope=r["scope"], entry=r["start"], bytes=str(len(data)), family=f"self_{n}",
                         role="primary"))
    return bytes(image), plan, built


def fake_census(folder, plan):
    folder.mkdir(parents=True, exist_ok=True)
    entries = ["scope\tentry\tclass\tname\tevidence\tbytes\tshared_bytes\tranges\topen_edges"]
    for q in plan:
        a, n = int(q["entry"], 16), int(q["bytes"])
        entries.append(f"{q['scope']}\t{q['entry']}\tconfirmed\t-\tselftest\t{n}\t0\t{a:08X}-{a + n:08X}\t0")
    (folder / "entries.tsv").write_text("\n".join(entries) + "\n")
    (folder / "flow.tsv").write_text("scope\tentry\tsite\tkind\ttarget\tdelay\n"
                                     f"global\t80000450\t80000460\tcall\t{plan[0]['entry']}\t-\n")
    return folder


def selftest():
    """Place three maintained matches in a blank image and round-trip them."""
    picks = ["controller_remove", "audio_delay_samples", "bridge_icon_award"]
    image, plan, built = blank_image(picks)
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        census = fake_census(tmp / "census", plan)
        files, manifest = build_package(image, plan, "selftest", census=census, live_drafts=None,
                                        allow_prior_match=True)
        again, _ = build_package(image, plan, "selftest", census=census, live_drafts=None,
                                 allow_prior_match=True)
        require(files == again, "export is not deterministic")
        a, b = tmp / "wp-selftest.tar.gz", tmp / "copy" / "wp-selftest.tar.gz"
        b.parent.mkdir()
        write_archive(files, a)
        write_archive(again, b)
        require(a.read_bytes() == b.read_bytes(), "archive is not deterministic")
        require(not any(name.endswith((".z64", ".n64", ".v64")) for name in files), "ROM in package")
        info = json.loads(files[f"functions/{plan[0]['scope']}_{plan[0]['entry']}/info.json"])
        require(info["callers"] and info["callers"][0]["site"] == "80000460", "callers")
        package, _ = verify(a, tmp / "unpacked")
        write_zip(files, tmp / "wp-selftest.zip")
        verify(tmp / "wp-selftest.zip", tmp / "unpacked-zip")
        state = tmp / "state"
        for n in picks:
            r, _ = built[n]
            key = f"{r['scope']}_{r['start']}"
            rec = attempt(package, key, unit_source(r["unit"]), name=n,
                          profile="ido2" if r["compiler"] == "ido" else "gcc2", state=state, owner="selftest",
                          quiet=True)
            require(rec["exact"], f"{n}: maintained C did not match its package target: {rec}")
            require((state / key / "match.c").is_file() and owner_of(state, key)["owner"] == "selftest",
                    "state not recorded")
            print(f"selftest {key} ({n}): exact through export, verify and try")
        require("matched" in (state / "progress.tsv").read_text(), "progress not written")
    print("selftest OK")


# ---------------------------------------------------------------- command line

def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="cmd", required=True)
    e = sub.add_parser("export")
    e.add_argument("rom")
    e.add_argument("plan", type=Path)
    e.add_argument("--batch", required=True)
    e.add_argument("--out", type=Path, default=Path("..") / "mkmsz-packages")
    e.add_argument("--keep-going", action="store_true", help="reject failing primaries and use family spares")
    e.add_argument("--skip-draft-screen", action="store_true", help="do not require build/scale/live-all.tsv")
    v = sub.add_parser("verify")
    v.add_argument("archive", type=Path)
    v.add_argument("--into", type=Path, default=OUT / "workpkg")
    s = sub.add_parser("select")
    s.add_argument("--max-bytes", type=int, default=256)
    s.add_argument("--min-bytes", type=int, default=16)
    s.add_argument("--families", type=int, default=5)
    s.add_argument("--per-family", type=int, default=2)
    s.add_argument("--skip-state", type=Path, help="leave out keys already in this campaign state")
    s.add_argument("--tiers", default="bounded")
    c = sub.add_parser("claim")
    c.add_argument("state", type=Path)
    c.add_argument("key")
    c.add_argument("--owner", required=True)
    c.add_argument("--force", action="store_true")
    c.add_argument("--release", action="store_true")
    t = sub.add_parser("try")
    t.add_argument("package", type=Path)
    t.add_argument("key")
    t.add_argument("source", type=Path)
    t.add_argument("--name")
    t.add_argument("--profile", help="override the package default, e.g. 'gcc2 -g' for one GCC function")
    t.add_argument("--state", type=Path)
    t.add_argument("--owner")
    t.add_argument("--unit", help="source unit name used at integration (default segment_wp_<address>)")
    t.add_argument("--note", default="")
    a = sub.add_parser("accept-tail", help="ROM host: accept dead epilogue words after an infinite-loop extent")
    a.add_argument("package", type=Path)
    a.add_argument("state", type=Path)
    a.add_argument("key")
    a.add_argument("source", type=Path)
    a.add_argument("--rom", required=True)
    a.add_argument("--repo", type=Path, default=Path("."),
                   help="checkout whose config/ lists maintained, SDK and frontier ranges (compile like try, from .)")
    a.add_argument("--census", type=Path, default=OUT, help="directory with the live census entries.tsv")
    a.add_argument("--name")
    a.add_argument("--profile")
    a.add_argument("--owner")
    a.add_argument("--unit", help="source unit name used at integration (default segment_wp_<address>)")
    a.add_argument("--note", default="")
    st = sub.add_parser("status")
    st.add_argument("state", type=Path)
    st.add_argument("--package", type=Path)
    i = sub.add_parser("integrate")
    i.add_argument("package", type=Path)
    i.add_argument("state", type=Path)
    i.add_argument("--repo", type=Path, default=Path("."))
    i.add_argument("--base", default="origin/main")
    i.add_argument("--branch")
    i.add_argument("--out", type=Path)
    i.add_argument("--no-fetch", action="store_true")
    r = sub.add_parser("receipt")
    r.add_argument("rom")
    r.add_argument("--commit", required=True, help="the integrated commit you checked out")
    r.add_argument("--expect", nargs="*", default=[], help="package keys that must be exact")
    r.add_argument("--out", type=Path)
    r.add_argument("--ultra", type=Path, help="ultralib checkout: also run make verify-sdk and record external.z64")
    cr = sub.add_parser("check-receipt")
    cr.add_argument("receipt", type=Path)
    cr.add_argument("state", type=Path)
    sub.add_parser("selftest")
    args = p.parse_args()
    if args.cmd == "export":
        rom = read_rom(args.rom)
        files, manifest = build_package(rom, plan_rows(args.plan), args.batch, keep_going=args.keep_going,
                                        live_drafts=None if args.skip_draft_screen else OUT / "scale" / "live-all.tsv")
        args.out.mkdir(parents=True, exist_ok=True)
        path = args.out / f"mkmsz-wp-{args.batch}.tar.gz"
        write_archive(files, path)
        if manifest["cross_family_calls"]:
            print("warning: calls between families:", manifest["cross_family_calls"])
        zipped = path.with_name(path.name.removesuffix(".tar.gz") + ".zip")
        write_zip(files, zipped)
        print(f"{zipped}: sha256 {digest(zipped.read_bytes())} (same files; attach this one if .tar.gz is refused)")
        print(f"{path}: {len(manifest['functions'])} functions, {manifest['total_bytes']} bytes, "
              f"{len(manifest['rejected'])} rejected, {len(manifest['replacements'])} spares used, "
              f"sha256 {digest(path.read_bytes())}")
    elif args.cmd == "verify":
        verify(args.archive, args.into)
    elif args.cmd == "select":
        skip = set()
        if args.skip_state and args.skip_state.is_dir():
            skip = {tuple(k.name.split("_", 1)) if not k.name.startswith("overlay_")
                    else tuple(k.name.rsplit("_", 1)) for k in args.skip_state.iterdir() if k.is_dir()}
        plan = select(args.max_bytes, args.min_bytes, args.per_family, args.families, skip,
                      tuple(args.tiers.split(",")))
        fields = "scope entry bytes family role best score neighbour".split()
        w = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
        w.writerow(fields)
        for row in plan:
            w.writerow([row[k] for k in fields])
    elif args.cmd == "claim":
        if args.release:
            release(args.state, args.key, args.owner)
        else:
            print(json.dumps(claim(args.state, args.key, args.owner, args.force)))
    elif args.cmd == "try":
        rec = attempt(args.package, args.key, args.source, args.name, args.profile, args.state, args.owner,
                      args.unit, note=args.note)
        sys.exit(0 if rec["exact"] else 1)
    elif args.cmd == "accept-tail":
        require((args.census / "entries.tsv").is_file(),
                f"run `make census ROM=...` first: {args.census / 'entries.tsv'} is missing")
        rom = read_rom(args.rom)
        rec = accept_tail(args.package, args.state, args.key, args.source, rom, args.repo, args.census,
                          args.name, args.profile, args.unit, args.owner, args.note)
        print(json.dumps(rec, sort_keys=True))
    elif args.cmd == "status":
        print(write_progress(args.state, args.package), end="")
    elif args.cmd == "integrate":
        integrate(args.package, args.state, args.repo, args.base, args.branch, args.out, fetch=not args.no_fetch)
    elif args.cmd == "receipt":
        data = receipt(args.rom, args.commit, args.expect, ultra=args.ultra, out=args.out)
        text = json.dumps(data, indent=1, sort_keys=True) + "\n"
        if args.out:
            args.out.parent.mkdir(parents=True, exist_ok=True)
            args.out.write_text(text)
        print(text, end="")
    elif args.cmd == "check-receipt":
        check_receipt(args.receipt, args.state)
    else:
        selftest()


if __name__ == "__main__":
    main()
