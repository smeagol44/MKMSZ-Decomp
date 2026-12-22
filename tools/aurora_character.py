"""Aurora custom-character manifests: a media-free prototype.

A manifest describes a character in data only. It names the external sources
it needs by platform, revision, size and SHA-256 digest, never by path or by
content, and locates each resource as a span inside one of those sources,
checked by the digest of the span itself. The user supplies the sources
locally. Nothing in a manifest, or in this repository, contains game media.

Resolution is local and one-way, as docs/architecture.md asks for media:

1. validate the manifest strictly (unknown keys, identifiers, duplicates and
   case collisions, span bounds, component names);
2. identify each user file by size and digest, never by its name;
3. check every span's digest before handing out bytes;
4. derive a cache key from the manifest, the source digests and the tool
   version, so a stale cache is never reused.

Behaviour is a list of engine-neutral components with parameters, after the
MKMSZR fighter-recompiler charter. Each target (the N64 patcher, a native
build) lowers them itself; a manifest never carries addresses, registers or
tick rates.

    python3 tools/aurora_character.py MANIFEST [FILE ...]
"""

import hashlib
import json
from pathlib import Path
import re
import sys

FORMAT = "aurora-character/1"
TOOL_VERSION = "1"
ID = re.compile(r"^[a-z0-9][a-z0-9-]{0,47}$")
HEX64 = re.compile(r"^[0-9a-f]{64}$")
PLATFORMS = {"n64", "ps1", "native"}
KINDS = {"span"}
# Engine-neutral components and their parameters (a subset of the charter's examples).
COMPONENTS = {
    "play_animation": {"slot", "loop"},
    "wait_ticks": {"ticks"},
    "play_sound": {"sound"},
    "set_velocity": {"x", "y"},
    "face_target": set(),
    "spawn_projectile": {"resource", "speed", "lifetime_ticks"},
    "strike_box": {"x", "y", "w", "h", "damage"},
    "wait_until": {"event", "timeout_ticks"},
}
TOP = {"format", "id", "display_name", "sources", "resources", "moves", "targets"}
SOURCE_KEYS = {"id", "platform", "title", "revision", "size", "sha256"}
RESOURCE_KEYS = {"id", "source", "kind", "offset", "length", "sha256", "codec"}
MOVE_KEYS = {"id", "input", "program"}


class ManifestError(ValueError):
    pass


def _keys(obj, allowed, where):
    if not isinstance(obj, dict):
        raise ManifestError(f"{where}: expected an object")
    extra = set(obj) - allowed
    if extra:
        raise ManifestError(f"{where}: unknown keys {sorted(extra)}")


def _ident(value, where):
    if not isinstance(value, str) or not ID.match(value):
        raise ManifestError(f"{where}: identifier must match {ID.pattern}")


def _unique(items, where):
    seen = {}
    for item in items:
        low = item["id"].lower()
        if low in seen:
            raise ManifestError(f"{where}: duplicate or case-colliding id {item['id']!r}")
        seen[low] = item
    return seen


def _uint(value, where, limit=1 << 32):
    if type(value) is not int or not 0 <= value < limit:
        raise ManifestError(f"{where}: expected an integer from 0 to {limit - 1}")


def validate(manifest):
    """Return the manifest unchanged if it is well formed, else raise ManifestError."""
    _keys(manifest, TOP, "manifest")
    if manifest.get("format") != FORMAT:
        raise ManifestError(f"format must be {FORMAT}")
    _ident(manifest.get("id"), "id")
    if not isinstance(manifest.get("display_name"), str) or not 0 < len(manifest["display_name"]) <= 32:
        raise ManifestError("display_name: 1 to 32 characters")
    sources = manifest.get("sources", [])
    for i, s in enumerate(sources):
        _keys(s, SOURCE_KEYS, f"sources[{i}]")
        _ident(s.get("id"), f"sources[{i}].id")
        if s.get("platform") not in PLATFORMS:
            raise ManifestError(f"sources[{i}].platform must be one of {sorted(PLATFORMS)}")
        _uint(s.get("size"), f"sources[{i}].size", 1 << 31)
        if not isinstance(s.get("sha256"), str) or not HEX64.match(s["sha256"]):
            raise ManifestError(f"sources[{i}].sha256: 64 lower-case hex digits")
    by_source = _unique(sources, "sources")
    resources = manifest.get("resources", [])
    for i, r in enumerate(resources):
        _keys(r, RESOURCE_KEYS, f"resources[{i}]")
        _ident(r.get("id"), f"resources[{i}].id")
        if r.get("kind") not in KINDS:
            raise ManifestError(f"resources[{i}].kind must be one of {sorted(KINDS)}")
        src = by_source.get(str(r.get("source", "")).lower())
        if src is None or src["id"] != r.get("source"):
            raise ManifestError(f"resources[{i}].source names no declared source")
        _uint(r.get("offset"), f"resources[{i}].offset")
        _uint(r.get("length"), f"resources[{i}].length")
        if r["length"] == 0 or r["offset"] + r["length"] > src["size"]:
            raise ManifestError(f"resources[{i}]: span outside its source")
        if not isinstance(r.get("sha256"), str) or not HEX64.match(r["sha256"]):
            raise ManifestError(f"resources[{i}].sha256: 64 lower-case hex digits")
    by_resource = _unique(resources, "resources")
    for i, m in enumerate(manifest.get("moves", [])):
        _keys(m, MOVE_KEYS, f"moves[{i}]")
        _ident(m.get("id"), f"moves[{i}].id")
        if not isinstance(m.get("program"), list) or not m["program"]:
            raise ManifestError(f"moves[{i}].program: a non-empty list")
        for j, step in enumerate(m["program"]):
            where = f"moves[{i}].program[{j}]"
            if not isinstance(step, dict) or step.get("op") not in COMPONENTS:
                raise ManifestError(f"{where}: unknown component")
            _keys(step, {"op"} | COMPONENTS[step["op"]], where)
            for k, v in step.items():
                if k != "op" and k != "resource" and k != "event" and type(v) not in (int, bool):
                    raise ManifestError(f"{where}.{k}: integers only, no addresses or floats")
            if "resource" in step and step["resource"] not in by_resource:
                raise ManifestError(f"{where}.resource names no declared resource")
    _unique(manifest.get("moves", []), "moves")
    targets = manifest.get("targets", {})
    if not isinstance(targets, dict) or not set(targets) <= {"n64-mkmszr", "native"}:
        raise ManifestError("targets: only n64-mkmszr and native are defined")
    return manifest


def canonical(manifest):
    return json.dumps(manifest, sort_keys=True, separators=(",", ":"), ensure_ascii=True).encode()


def identify(manifest, files):
    """Map each declared source id to the bytes of the user file with the same size and digest."""
    found = {}
    for data in files:
        digest = hashlib.sha256(data).hexdigest()
        for s in manifest["sources"]:
            if s["size"] == len(data) and s["sha256"] == digest:
                found[s["id"]] = data
    missing = [s["id"] for s in manifest["sources"] if s["id"] not in found]
    return found, missing


def resolve(manifest, files):
    """Return (resources, cache_key) or raise ManifestError. Bytes stay in memory."""
    validate(manifest)
    found, missing = identify(manifest, files)
    if missing:
        raise ManifestError(f"missing or different sources: {missing}")
    out = {}
    for r in manifest["resources"]:
        span = found[r["source"]][r["offset"]:r["offset"] + r["length"]]
        if hashlib.sha256(span).hexdigest() != r["sha256"]:
            raise ManifestError(f"resource {r['id']}: span digest differs")
        out[r["id"]] = span
    key = hashlib.sha256(b"aurora-character-cache\0" + TOOL_VERSION.encode() + b"\0" + canonical(manifest)
                         + b"".join(bytes.fromhex(s["sha256"]) for s in manifest["sources"])).hexdigest()
    return out, key


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    if not argv:
        print(__doc__.strip().splitlines()[-1].strip())
        return 2
    manifest = json.loads(Path(argv[0]).read_text())
    try:
        validate(manifest)
        if len(argv) > 1:
            res, key = resolve(manifest, [Path(p).read_bytes() for p in argv[1:]])
            print(f"resolved {len(res)} resources, cache key {key[:16]}")
        else:
            print(f"valid manifest {manifest['id']}: {len(manifest['sources'])} sources, "
                  f"{len(manifest['resources'])} resources, {len(manifest.get('moves', []))} moves")
    except ManifestError as exc:
        print(f"rejected: {exc}")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
