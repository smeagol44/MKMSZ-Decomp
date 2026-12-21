"""Inspect unmodified C with host GCC. No linking, ROM or target compiler."""

import argparse
from collections import Counter
import json
import os
from pathlib import Path
import subprocess

FLAGS = [
    "-std=gnu99", "-ffreestanding", "-nostdinc", "-Isrc/n64/include", "-Isrc", "-fsyntax-only",
    "-fdiagnostics-format=json", "-Wcast-align=strict", "-Wstrict-prototypes",
    "-Wpointer-arith", "-Wshift-negative-value", "-Wcast-function-type",
    "-Wpointer-to-int-cast", "-Wint-to-pointer-cast", "-Wreturn-type",
]
# GCC 14 rejects these C99 violations by default. Older GCC only warns, so the
# rejected-unit count depended on the compiler release. Request them explicitly
# when supported. On GCC 14 this changes nothing. Delta IV, docs/campaigns/delta/delta4.md.
STRICT_C = [
    "-Werror=implicit-function-declaration", "-Werror=int-conversion",
    "-Werror=incompatible-pointer-types", "-Werror=implicit-int",
    "-Werror=return-mismatch", "-Werror=declaration-missing-parameter-type",
]


def strict_flags(cc):
    """The GCC 14 default errors that this compiler understands."""
    ok = []
    for flag in STRICT_C:
        p = subprocess.run([cc, flag, "-fsyntax-only", "-x", "c", "-"], input="int x;",
                           capture_output=True, text=True)
        if p.returncode == 0 and not p.stderr:
            ok.append(flag)
    return ok


def check(cc, bits, path, extra=()):
    # Preserve the including unit as well as a header's own location.
    cmd = [cc, f"-m{bits}", *FLAGS, *extra, str(path)]
    p = subprocess.run(cmd, capture_output=True, text=True, env=dict(os.environ, LC_ALL="C"))
    try:
        data = json.loads(p.stderr)
    except ValueError as e:
        raise RuntimeError(f"{cmd}: unsupported GCC diagnostics: {p.stderr[:400]}") from e
    events = []
    for entry in data:
        if entry["kind"] not in ("error", "warning"):
            raise RuntimeError(f"unexpected compiler diagnostic: {entry}")
        if not entry.get("locations"):
            raise RuntimeError(f"compiler configuration error: {entry['message']}")
        site = entry["locations"][0]["caret"]
        events.append(dict(unit=str(path), file=site["file"], line=site["line"],
                           column=site.get("column"), level=entry["kind"],
                           option=entry.get("option", "unclassified").replace("-Werror=", "-W"),
                           message=entry["message"]))
    if p.returncode != int(any(e["level"] == "error" for e in events)):
        raise RuntimeError(f"unexplained compiler exit {p.returncode}: {cmd}")
    return events


def profile(cc, bits, paths, extra=None):
    # Fail on broken or absent multilib support, even if there are source errors.
    preflight = f"_Static_assert(sizeof(void*)*8 == {bits}, \"pointer width\");"
    subprocess.run([cc, f"-m{bits}", "-fsyntax-only", "-x", "c", "-"],
                   input=preflight, text=True, check=True)
    if extra is None:
        extra = strict_flags(cc)
    events = [e for path in paths for e in check(cc, bits, path, extra)]
    errors = sorted({e["unit"] for e in events if e["level"] == "error"})
    distinct = {(e["file"], e["line"], e["column"], e["level"], e["option"]) for e in events}
    return dict(units=len(paths), rejected=errors, per_location=Counter(k[-1] for k in distinct),
                events=events, strict=list(extra))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc", default="gcc", help="host GCC with -m32 and -m64")
    args = parser.parse_args()
    paths = sorted(Path("src").rglob("*.c"))
    if not paths:
        parser.error("run at the repository root")
    version = subprocess.check_output([args.cc, "--version"], text=True).splitlines()[0]
    result = dict(compiler=version, flags=FLAGS + strict_flags(args.cc))
    for bits in (32, 64):
        data = profile(args.cc, bits, paths)
        print(bits, "bits:", len(data["rejected"]), "rejected units of", len(paths),
              "diagnostics by unique site", dict(data["per_location"]))
        result[str(bits)] = data
    result["only_64"] = sorted(set(result["64"]["rejected"]) - set(result["32"]["rejected"]))
    path = Path("build/portability.json")
    path.parent.mkdir(exist_ok=True)
    path.write_text(json.dumps(result, sort_keys=True, indent=2) + "\n")
    print(version, path)


if __name__ == "__main__":
    main()
