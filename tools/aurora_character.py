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
tick rates. Every component parameter is required and typed. Target bindings
are opaque objects at this stage, because no consumer interprets them yet.

    python3 tools/aurora_character.py MANIFEST [FILE ...]
"""

import hashlib
import json
from pathlib import Path
import re
import sys

FORMAT = "aurora-character/1"
TOOL_VERSION = "1"
ID = re.compile(r"[a-z0-9][a-z0-9-]{0,47}")      # used with fullmatch: no trailing newline
HEX64 = re.compile(r"[0-9a-f]{64}")
PLATFORMS = {"n64", "ps1", "native"}
KINDS = {"span"}
# Engine-neutral components and their parameters (a subset of the charter's
# examples). Every listed parameter is required. Value kinds: "u16" and "s16"
# are integers in those ranges, "bool" is true or false, "resource" names a
# declared resource and "event" is one of EVENTS.
COMPONENTS = {
    "play_animation": {"slot": "u16", "loop": "bool"},
    "wait_ticks": {"ticks": "u16"},
    "play_sound": {"sound": "u16"},
    "set_velocity": {"x": "s16", "y": "s16"},
    "face_target": {},
    "spawn_projectile": {"resource": "resource", "speed": "s16", "lifetime_ticks": "u16"},
    "strike_box": {"x": "s16", "y": "s16", "w": "u16", "h": "u16", "damage": "u16"},
    "wait_until": {"event": "event", "timeout_ticks": "u16"},
}
EVENTS = {"landed", "contact", "animation_end"}
CODECS = {"raw"}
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
    if not isinstance(value, str) or not ID.fullmatch(value):
        raise ManifestError(f"{where}: identifier must match {ID.pattern}")


def _text(value, where, limit):
    if not isinstance(value, str) or not 0 < len(value) <= limit or not value.isprintable():
        raise ManifestError(f"{where}: 1 to {limit} printable characters")


def _hex64(value, where):
    if not isinstance(value, str) or not HEX64.fullmatch(value):
        raise ManifestError(f"{where}: 64 lower-case hex digits")


def _param(kind, value, where, resources):
    if kind == "bool":
        ok = type(value) is bool
    elif kind == "u16":
        ok = type(value) is int and 0 <= value <= 0xFFFF
    elif kind == "s16":
        ok = type(value) is int and -0x8000 <= value <= 0x7FFF
    elif kind == "resource":
        ok = isinstance(value, str) and value in resources
    elif kind == "event":
        ok = isinstance(value, str) and value in EVENTS
    else:
        ok = False
    if not ok:
        raise ManifestError(f"{where}: expected {kind}")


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
    _text(manifest.get("display_name"), "display_name", 32)
    sources = manifest.get("sources", [])
    for i, s in enumerate(sources):
        _keys(s, SOURCE_KEYS, f"sources[{i}]")
        _ident(s.get("id"), f"sources[{i}].id")
        if s.get("platform") not in PLATFORMS:
            raise ManifestError(f"sources[{i}].platform must be one of {sorted(PLATFORMS)}")
        _text(s.get("title"), f"sources[{i}].title", 64)
        _text(s.get("revision"), f"sources[{i}].revision", 32)
        _uint(s.get("size"), f"sources[{i}].size", 1 << 31)
        _hex64(s.get("sha256"), f"sources[{i}].sha256")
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
        _hex64(r.get("sha256"), f"resources[{i}].sha256")
        if r.get("codec") not in CODECS:
            raise ManifestError(f"resources[{i}].codec must be one of {sorted(CODECS)}")
    by_resource = _unique(resources, "resources")
    for i, m in enumerate(manifest.get("moves", [])):
        _keys(m, MOVE_KEYS, f"moves[{i}]")
        _ident(m.get("id"), f"moves[{i}].id")
        if not isinstance(m.get("program"), list) or not m["program"]:
            raise ManifestError(f"moves[{i}].program: a non-empty list")
        _text(m.get("input"), f"moves[{i}].input", 64)
        for j, step in enumerate(m["program"]):
            where = f"moves[{i}].program[{j}]"
            if not isinstance(step, dict) or step.get("op") not in COMPONENTS:
                raise ManifestError(f"{where}: unknown component")
            params = COMPONENTS[step["op"]]
            _keys(step, {"op"} | set(params), where)
            missing = set(params) - set(step)
            if missing:
                raise ManifestError(f"{where}: missing parameters {sorted(missing)}")
            for k, kind in params.items():
                _param(kind, step[k], f"{where}.{k}", by_resource)
    _unique(manifest.get("moves", []), "moves")
    # Target bindings are opaque at this stage: no consumer interprets them
    # yet, so only their names and their object shape are checked.
    targets = manifest.get("targets", {})
    if not isinstance(targets, dict) or not set(targets) <= {"n64-mkmszr", "native"}:
        raise ManifestError("targets: only n64-mkmszr and native are defined")
    for name, binding in targets.items():
        if not isinstance(binding, dict):
            raise ManifestError(f"targets.{name}: expected an object (contents are opaque for now)")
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
