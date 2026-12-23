"""Build an offline, metadata-only Absolute Zero snapshot from the Git checkout."""
import argparse
import ast
from collections import Counter
from datetime import datetime, timezone
import json
from http.client import HTTPException
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import urllib.request

from source_tree import validate as validate_sources

import progress_dashboard as dashboard
import progress_treemap as treemap
import semantics
from layout import SIZE, layout, require, rows

REPO = "smeagol44/MKMSZ-Decomp"
SITE = Path("tracker")
OUTPUT = Path("build/tracker")
ASSETS = ("index.html", "style.css", "app.js", "semantics.js", "code.js", "evidence.js")
STATES = ("match", "nonmatch", "sdk", "context", "gap")
C = ("match", "nonmatch")
IDENT = r"[a-zA-Z_]\w*"
MAP = (0, 0, 1200, 560)


def git(*args):
    return subprocess.check_output(["git", *args], text=True).strip()


def utc(seconds=None):
    stamp = datetime.now(timezone.utc) if seconds is None else datetime.fromtimestamp(int(seconds), timezone.utc)
    return stamp.isoformat(timespec="seconds").replace("+00:00", "Z")


def optional(name, reader):
    """Fail closed for an absent, malformed or stale auxiliary data set."""
    try:
        return reader()
    except (OSError, HTTPException, ValueError, KeyError, IndexError, TypeError, SyntaxError, AttributeError) as exc:
        print(f"{name} unavailable ({type(exc).__name__})", file=sys.stderr)
        return None


def history(records, current):
    result = []
    names = set()
    for row in records:
        name = row["milestone"]
        n, size, total = dashboard.metrics(row)
        pr = int(row["pr"]) if row["pr"] else None
        require(name not in names and re.fullmatch(r"[\w .,+()–—-]{1,96}", name), "invalid milestone")
        require(n >= 0 and 0 <= size <= total and total > 0 and (pr is None or pr > 0), name)
        names.add(name)
        result.append(dict(name=name, count=n, size=size, total=total, pr=pr))
    require(result and dashboard.metrics(records[-1]) == current, "history differs from current manifest")
    return result


def storage(regions):
    """Layout ownership, not build producers. Keep overlay data tails distinct from text."""
    sizes = Counter()
    for r in regions:
        category = r.role
        if r.role in ("cpu", "asm"):
            category = "cpu"
        elif r.role == "table" or r.name.startswith("resident_data_") or r.name.endswith("_data"):
            category = "data"
        elif r.role == "binary":
            category = "boot" if r.name in ("header", "ipl3") or r.name.startswith("rsp_") else "resources"
        require(category in {"cpu", "data", "resources", "boot", "fill", "unknown"}, "unknown storage role")
        sizes[category] += r.end - r.start
    require(sum(sizes.values()) == SIZE, "ROM storage partition")
    return dict(sizes)


def rounded(rect):
    return [round(v, 7) for v in rect]


def make_map(groups, manifest):
    index = {(r["scope"], int(r["start"], 16)): r for r in manifest}
    require(len(index) == len(manifest), "duplicate maintained entry")
    scopes = []
    for (key, blocks), rect in treemap.tiles(list(groups.items()), MAP, treemap.group_size):
        boxes = dict(treemap.tiles(blocks, rect, lambda b: b.size))
        zoom = dict(treemap.tiles(blocks, MAP, lambda b: b.size))
        tiles = []
        for b in blocks:
            compiler = None
            if b.status in C:
                r = index.pop((key, b.start))
                compiler = r["compiler"] or "unknown"
                require(re.fullmatch(r"[\w.+-]+", compiler) and re.fullmatch(IDENT, b.unit), "bad unit/profile")
            require(b.status in STATES and (b.status == "gap" or re.fullmatch(IDENT, b.name)), "bad block")
            tiles.append(dict(start=b.start, end=b.end, name=b.name, status=b.status,
                              unit=b.unit or None, compiler=compiler, box=rounded(boxes[b]), zoom=rounded(zoom[b])))
        scopes.append(dict(id=key, title=treemap.label(key), box=rounded(rect), tiles=tiles,
                           size=sum(b.size for b in blocks), count=sum(b.status == "match" for b in blocks),
                           maintained=sum(b.status in C for b in blocks),
                           matched=sum(b.size for b in blocks if b.status == "match")))
    require(not index, "missing maintained tiles")
    return scopes


def validate(scopes, snapshot, regions):
    """Independently walk the exported intervals and reconcile all nine scope totals."""
    bounds = {}
    for r in regions:
        if r.role in ("asm", "cpu"):
            key = "global" if r.role == "asm" else r.name
            bounds[key] = (bounds.get(key, (r.vma,))[0], r.vma + r.end - r.start)
    require(set(bounds) == {"global", *(r["scope"] for r in rows("config/overlays.tsv"))}, "scope mismatch")
    composition = dict.fromkeys(STATES, 0)
    for scope in scopes:
        require(scope["id"] in bounds, "duplicate or invalid scope")
        cursor, limit = bounds.pop(scope["id"])
        count = matched = attempted = 0
        require(scope["size"] == limit - cursor, "scope size")
        for t in scope["tiles"]:
            a, b = t["start"], t["end"]
            require(cursor == a < b <= limit and a % 4 == b % 4 == 0, "invalid map partition")
            cursor = b
            composition[t["status"]] += b - a
            attempted += t["status"] in C
            if t["status"] == "match":
                count += 1
                matched += b - a
        require(cursor == limit and (count, matched, attempted) ==
                (scope["count"], scope["matched"], scope["maintained"]), "scope totals")
    require(not bounds and (sum(s["count"] for s in scopes), composition["match"],
                            sum(composition.values())) == snapshot, "dashboard and map differ")
    return composition


def check_evidence(manifest, scopes, total):
    keys = {r["scope"] + "/" + r["name"] for r in manifest if r["status"] == "match"}
    for line in Path("config/matches.sha256").read_text().splitlines():
        digest, key = line.split()
        require(re.fullmatch("[0-9a-f]{64}", digest) and key in keys, "unexpected digest key")
        keys.remove(key)
    require(not keys, "missing digest keys")
    # Permit only the project's local queue alias, as in tools/gap_audit.py.
    local = {r["start"] for r in manifest if r["scope"] == "global"}
    sdk = {}
    aliases = 0
    for path in ("config/sdk.tsv", "config/sdk_external.tsv"):
        for r in rows(path):
            start = r["start"]
            item = (r["name"], int(r["size"]))
            if start in local:
                require(start == "8008ECA0" and item[1] == 36, "unreviewed SDK alias")
            require(sdk.get(start, item) == item, "conflicting SDK alias")
            aliases += start in sdk
            sdk[start] = item
    census = json.loads(Path("config/census.json").read_text())
    required = ("strong", "direct", "linked_roots", "linked_bytes", "flow_bytes",
                "reviewed_functions", "reviewed_bytes", "matching_outside_flow")
    c = {key: census["total"][key] for key in (*required, "bytes", "entries")}
    require(all(type(c[key]) is int and c[key] >= 0 for key in required), "census measurement")
    require(set(c["entries"]) <= {"confirmed", "direct_or_documented", "address", "after_return"},
            "review new census evidence classes")
    for field in ("entries", "bytes"):
        require(all(re.fullmatch(IDENT, k) and type(v) is int and v >= 0 for k, v in c[field].items()),
                "census categories")
    for s in scopes:
        require(sum(census[s["id"]]["bytes"].values()) == s["size"], "census scope drift")
    for field in ("entries", "bytes"):
        require(sum((Counter(census[s["id"]][field]) for s in scopes), Counter()) == c[field],
                "census totals drift")
    # The census counts catalogued routines. Startup has a section of its own instead.
    reviewed = [t for s in scopes for t in s["tiles"] if t["status"] in ("match", "sdk", "context")
                and t["name"] != "startup"]
    require(len(reviewed) == c["reviewed_functions"] and sum(t["end"]-t["start"] for t in reviewed)
            == c["reviewed_bytes"] and sum(c["bytes"].values()) == total, "census ownership drift")
    require(0 <= c["strong"] <= c["direct"] <= c["flow_bytes"] <= total, "census flows")
    return c, dict(duplicate_sdk=aliases, local_sdk=len(local.intersection(sdk)))


def constraints(index):
    # Read the structured table validated by tools/register_constraints.py, never the historical intro.
    reasons = Counter()
    size = 0
    seen = set()
    for line in Path("docs/register-constraints.md").read_text().splitlines():
        if line.startswith("| ") and not line.startswith("| Entry "):
            entry, reason = line.split(" | ")[0][2:], line.rsplit(" | ", 1)[1].split(".")[0]
            scope, address = entry.split("/")
            t = index[scope, int(address, 16)]
            require(entry not in seen and t["status"] == "match" and
                    reason in ("Allocation", "Lifetime", "State"), "constraint row")
            reasons[reason] += 1
            seen.add(entry)
            size += t["end"] - t["start"]
    require(seen, "missing table")
    return dict(reasons=dict(reasons), count=len(seen), size=size)


def inventory(manifest):
    files = set(git("ls-files", "--", "src").splitlines())
    units = Counter(r["unit"] for r in manifest)
    validate_sources(manifest, (Path(p) for p in files if p.endswith(".c")))
    names = sum(bool(re.fullmatch(r"func_[0-9a-fA-F]{8}", r["name"])) for r in manifest)
    return dict(files=sum(p.endswith(".c") for p in files), headers=sum(p.endswith(".h") for p in files),
                units=len(units), single=sum(n == 1 for n in units.values()), address=names)


def pickup(manifest):
    keys = {tuple(line.split()) for line in (SITE / "records/callbacks.tsv").read_text().splitlines()[1:]}
    keys.update({("global", "pickup_manager"), ("global", "shinnok_amulet"),
                 ("overlay_temple", "temple_map"), *(("overlay_fire", f"fire_script_{i}") for i in range(3))})
    group = [r for r in manifest if (r["scope"], r["name"]) in keys]
    require(len(group) == len(keys) == 25, "review pickup membership against tools/progress.py")
    exact = [r for r in group if r["status"] == "match"]
    def size(group):
        return sum(int(r["end"], 16) - int(r["start"], 16) for r in group)
    return dict(count=len(exact), total=len(group), size=size(exact), bytes=size(group))


def gaps(scopes):
    return {s["id"]: [(t["start"], t["end"]) for t in s["tiles"] if t["status"] == "gap"]
            for s in scopes}


def holds(remaining):
    # Literal only. Importing gap_audit would require the private-build toolchain.
    tree = ast.parse(Path("tools/gap_audit.py").read_text())
    assignment, = [n for n in tree.body if isinstance(n, ast.Assign) and
                   getattr(n.targets[0], "id", "") == "NOTES"]
    notes = ast.literal_eval(assignment.value)
    details = json.loads((SITE / "records/trials.json").read_text())
    result = []
    reports = {}
    for path in Path("docs/campaigns").rglob("*.md"):
        if path.name == "README.md":
            continue
        require(path.stem not in reports, f"ambiguous campaign report {path.stem}")
        reports[path.stem] = path.as_posix()
    for (scope, addr), note in notes.items():
        reason, report = note.split(":")
        require(re.fullmatch(r"[\w+-]+", reason) and re.fullmatch(r"[\w-]+", report), "invalid note")
        size = details.get(scope + "/" + addr)
        a = int(addr, 16)
        if any(lo <= a < hi for lo, hi in remaining[scope]):
            if size is not None:
                require(size > 0 and any(lo <= a and a + size <= hi for lo, hi in remaining[scope]),
                        "trial overlaps reviewed range")
            require(report in reports or report == "PR89", f"missing campaign report {report}")
            result.append(dict(scope=scope, address=addr, reason=reason, report=report,
                               path=reports.get(report), size=size))
    return result


def pairs(remaining):
    panel = rows("ps1/panel.tsv")
    expansion = rows("ps1/task3/expansion.tsv")
    matrix = {}
    for scope in remaining:
        original = [r for r in panel if r["scope"] == scope]
        tiers = Counter(r["tier"] for r in expansion if r["scope"] == scope)
        require(set(tiers) <= {"anchor_supported", "context_supported", "structural", "exploratory"},
                "unknown pair tier")
        matrix[scope] = dict(panel=len(original), oracles=sum(r["rank"] == "oracle" for r in original),
                             tiers=dict(tiers))
    require(sum(r["panel"] for r in matrix.values()) == len(panel) and
            sum(sum(r["tiers"].values()) for r in matrix.values()) == len(expansion), "pair scope")
    leads = []
    intervals = {}
    for name in ("large", "held"):
        for r in rows(f"ps1/task3/{name}-backlog.tsv"):
            scope = r["scope"]
            a = int(r["n64"], 16)
            b = a + int(r["n_bytes"])
            require(a < b and re.fullmatch("[0-9A-F]{8}", r["ps1"]) and re.fullmatch(IDENT, r["ps1_scope"])
                    and re.fullmatch(IDENT, r["tier"]), "bad pair")
            if any(lo <= a and b <= hi for lo, hi in remaining[scope]):
                seen = intervals.setdefault(scope, [])
                require(all(b <= x or a >= y for x, y in seen), "overlapping candidates")
                seen.append((a, b))
                leads.append(dict(scope=scope, address=r["n64"], ps1=r["ps1"], bank=r["ps1_scope"],
                                  size=b-a, tier=r["tier"], held=name == "held"))
    return dict(matrix=matrix, leads=leads)


def switches():
    tables = rows("config/switches.tsv")
    return dict(tables=len(tables), size=sum(int(r["count"]) * 4 for r in tables),
                files=len(rows("config/files.tsv")))


PORTABILITY = SITE / "records/portability-history.tsv"
PORTABILITY_COUNTS = ("units", "rejected_32", "rejected_64", "error_roots_64", "layout_only_64",
                      "objects_rejected_32", "register_binding_units", "cast_align_32",
                      "pointer_to_int_64", "int_to_pointer_64", "layout_types", "layout_m64_different",
                      "layout_m32_different", "assertion_sites")


def portability():
    """Repeated host diagnostics from tools/portability_history.py, one method per row."""
    milestones = {r["milestone"]: r["pr"] for r in rows(dashboard.HISTORY)}
    result, seen = [], set()
    for r in rows(PORTABILITY):
        require(set(r) == {"milestone", "pr", "revision", "method", "compiler", *PORTABILITY_COUNTS},
                "portability fields")
        require(milestones.get(r["milestone"]) == r["pr"] and re.fullmatch("[a-f0-9]{40}", r["revision"]) and
                re.fullmatch(r"[\w.-]{1,32}", r["method"]) and r["compiler"] and
                (r["revision"], r["method"]) not in seen, "portability provenance")
        seen.add((r["revision"], r["method"]))
        counts = {k: int(r[k]) for k in PORTABILITY_COUNTS}
        require(all(v >= 0 for v in counts.values()) and counts["rejected_64"] <= counts["units"] and
                counts["layout_only_64"] <= counts["rejected_64"] and
                counts["layout_m64_different"] <= counts["layout_types"], "portability counts")
        result.append(dict(milestone=r["milestone"], pr=int(r["pr"]), revision=r["revision"],
                           method=r["method"], compiler=r["compiler"], **counts))
    require(result, "empty portability history")
    return result


NATIVE = SITE / "records/native-readiness.tsv"
NATIVE_LEVELS = ("compile_as_is", "compile_host", "link_closed", "linked", "link_closed_clean", "behavior_verified")
NATIVE_COUNTS = ("units", "exact_functions", "exact_bytes",
                 *(f"{level}_{bits}" for level in NATIVE_LEVELS for bits in (32, 64)),
                 *(f"link_closed_{what}_{bits}" for what in ("functions", "bytes") for bits in (32, 64)),
                 *(f"function_closed_{what}_{bits}" for what in ("functions", "bytes", "clean_functions")
                   for bits in (32, 64)),
                 "core_units", "core_bytes", "core_missing_code", "core_missing_sdk", "core_missing_c",
                 "lto_mismatches_32", "lto_mismatches_64", "layout_divergent_32", "layout_divergent_64")


def native_readiness():
    """Native readiness ladder from tools/native_readiness.py --at, one merged tree and method per row."""
    result, seen = [], set()
    for r in rows(NATIVE):
        require(set(r) == {"milestone", "pr", "revision", "method", "compiler", "clang", *NATIVE_COUNTS},
                "native readiness fields")
        require(re.fullmatch(r"[\w .-]{1,40}", r["milestone"]) and re.fullmatch(r"[1-9]\d*", r["pr"]) and
                re.fullmatch("[a-f0-9]{40}", r["revision"]) and re.fullmatch(r"[\w.-]{1,32}", r["method"]) and
                r["compiler"] and (r["revision"], r["method"]) not in seen, "native readiness provenance")
        seen.add((r["revision"], r["method"]))
        c = {k: int(r[k]) for k in NATIVE_COUNTS}
        require(all(v >= 0 for v in c.values()) and c["core_units"] <= c["units"] and
                all(c[f"linked_{b}"] <= c[f"link_closed_{b}"] <= c[f"compile_host_{b}"] <= c["units"] and
                    c[f"link_closed_clean_{b}"] <= c[f"link_closed_{b}"] and
                    c[f"compile_as_is_{b}"] <= c["units"] and c[f"behavior_verified_{b}"] <= c["units"] and
                    c[f"link_closed_bytes_{b}"] <= c[f"function_closed_bytes_{b}"] <= c["exact_bytes"] and
                    c[f"link_closed_functions_{b}"] <= c[f"function_closed_functions_{b}"] <= c["exact_functions"] and
                    c[f"function_closed_clean_functions_{b}"] <= c[f"function_closed_functions_{b}"]
                    for b in (32, 64)), "native readiness counts")
        result.append(dict(milestone=r["milestone"], pr=int(r["pr"]), revision=r["revision"], method=r["method"],
                           compiler=r["compiler"], clang=r["clang"] or None, **c))
    require(result, "empty native readiness history")
    return result


DEPENDENCY = SITE / "records/dependency-core.tsv"
DEPENDENCY_COUNTS = ("units", "exact_functions", "exact_bytes", "compile_v1_64", "compile_v2_32", "compile_v2_64",
                     "unit_core_units", "unit_core_functions", "unit_core_labels", "unit_core_distinct",
                     "unit_core_reverse", "unit_core_platform", "unit_core_runtime", "unit_core_c99",
                     "function_core_functions", "function_core_bytes", "function_core_reverse",
                     "function_core_platform", "closed_v1_64", "closed_v2_64", "closed_platform_64",
                     "closed_ceiling_32", "closed_ceiling_64", "closed_ceiling_bytes_64", "closed_all_64",
                     "reverse_total", "reverse_total_bytes", "decl_disagreements", "decl_hazard_32", "decl_hazard_64",
                     "layout_record_units_64", "layout_member_units_64", "full_link_32", "full_link_64")


def dependency_core():
    """Dependency core at function granularity from tools/dependency_core.py --at, one merged tree and method per row."""
    result, seen = [], set()
    for r in rows(DEPENDENCY):
        require(set(r) == {"milestone", "pr", "revision", "method", "compiler", "clang", *DEPENDENCY_COUNTS},
                "dependency core fields")
        require(re.fullmatch(r"[\w .-]{1,40}", r["milestone"]) and re.fullmatch(r"[1-9]\d*", r["pr"]) and
                re.fullmatch("[a-f0-9]{40}", r["revision"]) and re.fullmatch(r"[\w.-]{1,32}", r["method"]) and
                r["compiler"] and r["clang"] and (r["revision"], r["method"]) not in seen, "dependency core provenance")
        seen.add((r["revision"], r["method"]))
        c = {k: int(r[k]) for k in DEPENDENCY_COUNTS}
        require(all(v >= 0 for v in c.values()) and c["full_link_32"] in (0, 1) and c["full_link_64"] in (0, 1) and
                c["compile_v1_64"] <= c["compile_v2_64"] <= c["units"] and c["compile_v2_32"] <= c["units"] and
                c["unit_core_units"] <= c["units"] and c["unit_core_distinct"] <= c["unit_core_labels"] and
                c["unit_core_reverse"] + c["unit_core_platform"] + c["unit_core_runtime"] + c["unit_core_c99"]
                <= c["unit_core_distinct"] and
                c["function_core_functions"] <= c["unit_core_functions"] <= c["exact_functions"] and
                c["closed_v1_64"] <= c["closed_v2_64"] <= c["closed_platform_64"] <= c["closed_ceiling_64"]
                <= c["closed_all_64"] <= c["exact_functions"] and c["closed_ceiling_32"] <= c["exact_functions"] and
                c["closed_ceiling_bytes_64"] <= c["exact_bytes"] and
                c["decl_hazard_32"] <= c["decl_disagreements"] and c["decl_hazard_64"] <= c["decl_disagreements"] and
                c["layout_member_units_64"] <= c["layout_record_units_64"] <= c["units"], "dependency core counts")
        result.append(dict(milestone=r["milestone"], pr=int(r["pr"]), revision=r["revision"], method=r["method"],
                           compiler=r["compiler"], clang=r["clang"], **c))
    require(result, "empty dependency core history")
    return result


PLATFORM = SITE / "records/platform-foundations.tsv"
PLATFORM_COUNTS = ("units", "exact_functions", "abis", "abis_target_layout", "abis_strict_layout", "compile_assert_32", "compile_assert_64",
                   "links_32", "records_moved_64", "compat_keys", "compat_symbols_linked", "platform_placeholders_left",
                   "closed_none_64", "closed_compat_64", "closed_compat_bytes_64", "closed_ceiling_64",
                   "decl_rewritten", "decl_hazard_v2_32", "decl_hazard_v3_32", "decl_hazard_v2_64", "decl_hazard_v3_64",
                   "wasm_mismatch_v2", "wasm_mismatch_v3", "lto_v2_32", "lto_v3_32", "record_types", "record_members",
                   "record_native_reads", "exec_configs", "exec_production_lines", "arith_inputs", "arith_inexact")


def temple_execution(campaign=False):
    """Historical, media-free result of tools/temple_execution.py."""
    route = "campaign" if campaign else "temple"
    r = json.loads((SITE / f"records/{route}-execution.json").read_text())
    scopes = {"global", "overlay_temple"}
    if campaign:
        scopes.update(row["scope"] for row in rows("config/overlays.tsv"))
    methods = ("campaign-v1", "campaign-v2") if campaign else ("temple-v1", "temple-v2", "temple-v3")
    fields = {"steps", "bridge_calls", "bridge_functions", "interpreted_entries",
              "interpreted_functions", "mixed_functions", "matched_fetches", "interpreted", "baseline"}
    # temple-v2 adds the lifted recovered C and its comparison with the original instructions.
    lifted = {"lifted_available", "lifted_live", "lifted_functions", "lifted_calls", "lifted_compared",
              "lifted_mismatches"}
    # The next methods add threads on host stacks, C for hand-written assembly,
    # a ranking of original code that nobody has recovered, and the fast mode.
    # Matched code may no longer interpret at all.
    method = r.get("method")
    whole = method in ("temple-v3", "campaign-v2")
    if method != "temple-v1":
        fields |= lifted
    if whole:
        fields |= {"lifted_switched", "assembly_functions", "assembly_calls"}
    require(method in methods and set(r) == fields | {"method", "revision", "top"} | ({"unrecovered", "fast"} if whole else set())
            and re.fullmatch("[0-9a-f]{40}", r["revision"]), f"{route} replay identity")
    require(all(type(r[k]) is int and 0 <= r[k] < 2**53 for k in fields), f"{route} replay counts")
    native = r["bridge_functions"] + r.get("lifted_functions", 0)
    require(r["steps"] == (37376 if campaign else 4461) and r["baseline"] >= r["interpreted"] >= int(not whole)
            and r["bridge_functions"] <= r["bridge_calls"] and r["mixed_functions"] <= native
            and r["mixed_functions"] <= r["interpreted_functions"] <= r["interpreted_entries"]
            <= r["matched_fetches"] <= r["interpreted"] and r["baseline"] > 0, f"{route} replay counts")
    if method != "temple-v1":
        require(r["lifted_functions"] <= r["lifted_live"] <= r["lifted_available"]
                and r["lifted_functions"] <= r["lifted_calls"] and 0 < r["lifted_compared"] <= r["lifted_calls"]
                and r["lifted_mismatches"] == 0, f"{route} lifted counts")
    seen = set()
    previous = r["matched_fetches"]
    require(isinstance(r["top"], list) and (len(r["top"]) <= 5 if whole else len(r["top"]) == 5),
            f"{route} replay ranking")
    for row in r["top"]:
        identity = (row["scope"], row["start"])
        require(set(row) == {"scope", "start", "name", "fetches"} and identity not in seen
                and row["scope"] in scopes and re.fullmatch("8[0-9A-F]{7}", row["start"])
                and re.fullmatch(IDENT, row["name"]) and type(row["fetches"]) is int
                and 0 < row["fetches"] <= previous, f"{route} replay function")
        seen.add(identity)
        previous = row["fetches"]
    require(sum(row["fetches"] for row in r["top"]) <= r["matched_fetches"], f"{route} replay total")
    require(bool(r["top"]) == bool(r["matched_fetches"]), f"{route} replay ranking")
    rest = r["interpreted"] - r["matched_fetches"]
    for row in r.get("unrecovered", ()):
        require(set(row) == {"scope", "start", "end", "fetches"} and row["scope"] in scopes
                and re.fullmatch("8[0-9A-F]{7}", row["start"]) and re.fullmatch("8[0-9A-F]{7}", row["end"])
                and row["start"] < row["end"] and type(row["fetches"]) is int and 0 < row["fetches"] <= rest,
                f"{route} unrecovered code")
        rest -= row["fetches"]
    if whole:
        fast = r["fast"]
        require(set(fast) == {"interpreted", "matched_fetches", "interpreted_functions", "lifted_functions",
                              "lifted_calls", "lifted_compared", "lifted_mismatches", "lifted_switched"}
                and all(type(n) is int and 0 <= n < 2**53 for n in fast.values())
                and fast["interpreted_functions"] <= fast["matched_fetches"] <= fast["interpreted"] <= r["interpreted"]
                and r["lifted_functions"] <= fast["lifted_functions"] <= r["lifted_live"]
                and 0 < fast["lifted_compared"] <= fast["lifted_calls"] and fast["lifted_mismatches"] == 0,
                f"{route} fast mode counts")
    return r


def platform_foundations():
    """Host platform foundations from tools/platform_foundations.py --at, one merged tree and method per row."""
    result, seen = [], set()
    for r in rows(PLATFORM):
        require(set(r) == {"milestone", "pr", "revision", "method", "compiler", "clang", *PLATFORM_COUNTS},
                "platform foundations fields")
        require(re.fullmatch(r"[\w .-]{1,40}", r["milestone"]) and re.fullmatch(r"[1-9]\d*", r["pr"]) and
                re.fullmatch("[a-f0-9]{40}", r["revision"]) and re.fullmatch(r"[\w.-]{1,32}", r["method"]) and
                r["compiler"] and r["clang"] and (r["revision"], r["method"]) not in seen,
                "platform foundations provenance")
        seen.add((r["revision"], r["method"]))
        c = {k: int(r[k]) for k in PLATFORM_COUNTS}
        require(all(v >= 0 for v in c.values()) and
                c["abis_strict_layout"] <= c["abis_target_layout"] <= c["abis"] and
                c["links_32"] <= c["abis_target_layout"] and
                c["compile_assert_64"] <= c["compile_assert_32"] <= c["units"] and
                c["closed_none_64"] <= c["closed_compat_64"] <= c["closed_ceiling_64"] <= c["exact_functions"] and
                c["decl_hazard_v3_32"] <= c["decl_hazard_v2_32"] and c["decl_hazard_v3_64"] <= c["decl_hazard_v2_64"] and
                c["wasm_mismatch_v3"] <= c["wasm_mismatch_v2"] and c["lto_v3_32"] <= c["lto_v2_32"] and
                c["record_native_reads"] <= c["record_members"] and c["compat_symbols_linked"] > 0 and
                c["arith_inexact"] <= c["arith_inputs"], "platform foundations counts")
        result.append(dict(milestone=r["milestone"], pr=int(r["pr"]), revision=r["revision"], method=r["method"],
                           compiler=r["compiler"], clang=r["clang"], **c))
    require(result, "empty platform foundations history")
    return result


def receipts():
    data = json.loads((SITE / "records/evidence.json").read_text())
    require(set(data) == {"build", "suite", "regression", "audit", "behavior", "midway"}, "receipt groups")
    fields = {
        "build": {"revision", "pr", "observed", "method", "results", "checks"},
        "suite": {"revision", "observed", "run", "method", "passed", "failed", "skipped", "errors"},
        "regression": {"revision", "report", "method", "exe", "sectors", "files", "overlays"},
        "audit": {"revision", "report", "method", "units", "findings", "host"},
    }
    for name, expected in fields.items():
        require(set(data[name]) == expected, "unexpected receipt fields")
        stamp = data[name].get("observed")
        if stamp is not None:
            require(stamp.endswith("Z") and datetime.fromisoformat(stamp).tzinfo is not None, "UTC timestamp")
    for name in fields:
        r = data[name]
        require(re.fullmatch("[a-f0-9]{40}", r["revision"]) and r["method"], "missing provenance")
    build = data["build"]
    require(type(build["pr"]) is int and set(build["results"]) == {"Assembly", "Mixed", "External SDK"}
            and all(v in ("identical", "different", "not run", None) for v in build["results"].values())
            and isinstance(build["checks"], list), "build result")
    reg = data["regression"]
    suite = data["suite"]
    require(type(suite["run"]) is int and suite["run"] > 0, "missing test run")
    for k in ("passed", "failed", "skipped", "errors"):
        require(suite[k] is None or type(suite[k]) is int and suite[k] >= 0, "invalid test count")
    for k in ("exe", "sectors", "files", "overlays"):
        require(reg[k] is None or type(reg[k]) is int and reg[k] >= 0, "invalid measurement")
    audit = data["audit"]
    require(audit["units"] > 0 and isinstance(audit["findings"], dict) and
            all(type(n) is int and n >= 0 for n in audit["findings"].values()) and
            all(isinstance(pair, list) and len(pair) == 2 and all(type(n) is int and n >= 0 for n in pair)
                for pair in audit["host"].values()), "audit measurements")
    paths = [reg["report"], audit["report"]]
    for name, length in (("behavior", 5), ("midway", 4)):
        for row in data[name]:
            require(len(row) == length and all(isinstance(x, str) for x in row), "research record")
            paths.append(row[-1])
    require(all(re.fullmatch(r"(docs|ps1)/(?:[\w-]+/)*[\w-]+\.md", p) and Path(p).is_file() for p in paths),
            "unknown evidence link")
    return data


def github(sha):
    """Two bounded, optional, public reads. Never retain names, bodies, logs or credentials."""
    def fetch(path):
        with urllib.request.urlopen(f"https://api.github.com/repos/{REPO}/{path}", timeout=6) as response:
            return json.loads(response.read(2_000_000))
    prs = fetch("pulls?state=open&per_page=100")
    runs = fetch(f"actions/workflows/verify.yml/runs?head_sha={sha}&per_page=5")["workflow_runs"]
    return dict(observed=utc(), prs=[dict(number=int(p["number"]), draft=bool(p["draft"])) for p in prs],
                runs=[dict(id=int(r["id"]), result=r["conclusion"] or r["status"])
                      for r in runs if r["head_sha"] == sha])


def sdk_measurement():
    """Game code and SDK library side by side. Neither changes the matching total."""
    from external_sdk import measure
    result = measure()
    game, sdk = result["game"], result["sdk"]
    require(game["matching_c"] + game["assembly"] + game["zeros"] == game["bytes"] and
            sdk["routines"] + sdk["padding"] == sdk["bytes"] and
            sdk["reproduced"] <= sdk["identified"], "SDK partition")
    return result


def snapshot(published=False, enrich=False):
    current = dashboard.current()
    regions, _ = layout()
    manifest = rows("config/functions.tsv")
    scopes = make_map(treemap.collect(), manifest)
    composition = validate(scopes, current, regions)
    census, checks = check_evidence(manifest, scopes, current[2])
    require(all(r["status"] in C for r in manifest), "unknown maintained status")
    for path, expected in ((dashboard.SVG, dashboard.render(rows(dashboard.HISTORY), current)),
                           (dashboard.TREEMAP, treemap.render(treemap.collect(), current))):
        require(path.read_text() == expected, f"stale {path.name}")
    disk = storage(regions)
    require(disk["cpu"] == current[2], "ROM CPU drift")
    sha, seconds = git("show", "-s", "--format=%H %ct", "HEAD").split()
    if published:
        require(os.getenv("GITHUB_REF") == "refs/heads/main" and os.getenv("GITHUB_SHA") == sha and
                os.getenv("GITHUB_REPOSITORY") == REPO and os.getenv("GITHUB_EVENT_NAME") in
                ("push", "workflow_dispatch") and not git("status", "--porcelain"), "require clean main build")
    index = {(s["id"], t["start"]): t for s in scopes for t in s["tiles"]}
    remaining = gaps(scopes)
    return dict(schema_version=1, generator_version="1.10", repo=REPO, sha=sha,
                committed=utc(seconds), generated=utc(os.getenv("SOURCE_DATE_EPOCH")), published=published,
                semantics=semantics.attach(manifest, scopes),
                map=MAP, scopes=scopes, composition=composition, storage=disk, census=census, checks=checks,
                coverage=dict(count=current[0], size=current[1], total=current[2], maintained=len(manifest)),
                history=history(rows(dashboard.HISTORY), current), inventory=inventory(manifest),
                constraints=optional("constraints", lambda: constraints(index)),
                pickup=optional("pickup", lambda: pickup(manifest)), switches=optional("switches", switches),
                holds=optional("holds", lambda: holds(remaining)), pairs=optional("pairs", lambda: pairs(remaining)),
                sdk=optional("SDK reproduction", sdk_measurement),
                receipts=optional("receipts", receipts), portability=optional("portability", portability),
                native_readiness=optional("native readiness", native_readiness),
                dependency_core=optional("dependency core", dependency_core),
                campaign_execution=optional("Campaign execution", lambda: temple_execution(True)),
                temple_execution=optional("Temple execution", temple_execution),
                platform_foundations=optional("platform foundations", platform_foundations),
                activity=optional("GitHub", lambda: github(sha)) if enrich else None)


def serialize(data):
    # External script works over file:// too. No HTML parsing or interpolation of script text.
    raw = json.dumps(data, ensure_ascii=True, separators=(",", ":"), allow_nan=False)
    require(not re.search(r"/(?:home|Users|workspace|tmp|private|root)/|[A-Za-z]:\\\\|github_pat_|gh[pousr]_[a-zA-Z0-9]{30,}", raw),
            "private path or credential in snapshot")
    return "window.SNAPSHOT=" + raw.replace("<", "\\u003c").replace(">", "\\u003e").replace("&", "\\u0026") + ";\n"


def build(data, dest):
    dest.mkdir(parents=True, exist_ok=True)
    require(not dest.is_symlink() and all(p.is_file() and not p.is_symlink() and
            p.name in (*ASSETS, "snapshot.js") for p in dest.iterdir()), "unexpected tracker output files")
    for file in ASSETS:
        shutil.copyfile(SITE / file, dest / file)
    (dest / "snapshot.js").write_text(serialize(data))


def main():
    os.chdir(dashboard.ROOT)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="validate in memory without writing files")
    parser.add_argument("--published", action="store_true", help="only in the merged-main workflow")
    parser.add_argument("--github", action="store_true", help="optional live public PR and CI snapshot")
    args = parser.parse_args()
    data = snapshot(args.published, args.github)
    if not args.check:
        build(data, OUTPUT)
    else:
        serialize(data)
    print(data["sha"], data["coverage"], data["composition"])


if __name__ == "__main__":
    main()
