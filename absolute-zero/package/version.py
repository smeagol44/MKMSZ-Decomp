#!/usr/bin/env python3
"""Single version policy for local builds, CI and the release planner."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[2]
SEMVER = re.compile(r"(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\Z")
SHA = re.compile(r"[0-9a-f]{40}\Z")


def numeric(value):
    value = value.removeprefix("v")
    if not SEMVER.fullmatch(value):
        raise ValueError("Expected a stable semantic version: vMAJOR.MINOR.PATCH")
    return tuple(map(int, value.split(".")))


def dotted(parts):
    return ".".join(map(str, parts))


def git(*args):
    p = subprocess.run(["git", "-C", str(ROOT), *args], text=True,
                       stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
    return p.stdout.strip() if p.returncode == 0 else ""


def tags(*args):
    return sorted(numeric(t) for t in git("tag", *args).splitlines()
                  if t.startswith("v") and SEMVER.fullmatch(t[1:]))


def next_version(base, history):
    if history and max(history) >= base:
        major, minor, patch = max(history)
        return major, minor, patch + 1
    return base


def release_history(state, history):
    """Reject incomplete publication before version allocation, even for an explicit request."""
    published, drafts = set(), set()
    for line in state.splitlines():
        kind, sep, tag = line.partition(":")
        if not sep or kind not in {"published", "draft"} or not tag:
            raise ValueError("Invalid GitHub release-state receipt")
        if tag.startswith("v") and SEMVER.fullmatch(tag[1:]):
            (drafts if kind == "draft" else published).add(numeric(tag))
    if drafts or set(history) != published:
        bad = sorted(drafts | (set(history) ^ published))
        versions = ", ".join("v" + dotted(v) for v in bad)
        raise ValueError(f"Incomplete release state ({versions}); review the tag/draft before choosing another version")
    return sorted(published)


def plan(request="", state=None):
    base = numeric((ROOT / "absolute-zero/VERSION").read_text().strip())
    history = tags()
    if state is not None:
        history = release_history(state, history)
    chosen = numeric(request) if request else next_version(base, history)
    if history and chosen <= max(history):
        raise ValueError("Release version must be newer than every existing stable tag")
    if chosen < base:
        raise ValueError("Release version must not precede the development target")
    return dotted(chosen)


def identity():
    base = numeric((ROOT / "absolute-zero/VERSION").read_text().strip())
    try:
        revision = git("rev-parse", "HEAD") if Path(git("rev-parse", "--show-toplevel")).resolve() == ROOT else ""
        clean = bool(revision) and not git("status", "--porcelain", "--untracked-files=no")
    except FileNotFoundError:
        revision, clean = "", False
    revision = revision if SHA.fullmatch(revision) else "unknown"
    override = os.environ.get("AZ_RELEASE_VERSION", "")
    kind = os.environ.get("AZ_BUILD_KIND", "")
    if override or kind:
        if not override or kind not in {"release", "dry-run"} or revision == "unknown" or not clean:
            raise ValueError("A release build requires a clean Git revision and an explicit release version/kind")
        base = numeric(override)
        expected = os.environ.get("AZ_SOURCE_REVISION", "")
        if expected != revision:
            raise ValueError("Release checkout does not match its planned revision")
    elif revision != "unknown" and clean and (exact := tags("--points-at", "HEAD")):
        base, kind = max(exact), "tagged"
    else:
        base = next_version(base, tags("--merged", "HEAD") if revision != "unknown" else [])
        kind = "pr" if os.environ.get("GITHUB_EVENT_NAME") == "pull_request" else "development"
    version = "v" + dotted(base)
    if kind != "release":
        label = {"development": "dev", "pr": "pr", "dry-run": "dryrun", "tagged": "tagged"}[kind]
        if kind == "pr":
            match = re.fullmatch(r"refs/pull/([0-9]+)/(?:merge|head)", os.environ.get("GITHUB_REF", ""))
            if match:
                label += "." + match[1]
        version += "-" + label + "+g" + (revision[:12] if revision != "unknown" else "unknown")
        if not clean and revision != "unknown":
            version += ".dirty"
    return {"base": dotted(base), "version": version, "kind": kind, "revision": revision}


def write_header(path, info):
    fields = {"AZ_VERSION": info["version"], "AZ_BUILD_KIND": info["kind"],
              "AZ_SOURCE_REVISION": info["revision"],
              "AZ_BUILD_INFO": f'Absolute Zero {info["version"]} ({info["kind"]}; revision {info["revision"]})'}
    content = "#pragma once\n" + "".join(f"#define {key} {json.dumps(value)}\n" for key, value in fields.items())
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.exists() or path.read_text() != content:
        path.write_text(content)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--plan", nargs="?", const="", metavar="VERSION")
    parser.add_argument("--release-state", type=Path, help="read-only GitHub published/draft tag receipt")
    parser.add_argument("--cmake", action="store_true")
    parser.add_argument("--header", type=Path)
    parser.add_argument("--check", type=Path, help="compare the installed binary with this checkout")
    args = parser.parse_args()
    try:
        if args.plan is not None:
            print(plan(args.plan, args.release_state.read_text() if args.release_state else None))
        else:
            info = identity()
            if args.check:
                expected = f'Absolute Zero {info["version"]} ({info["kind"]}; revision {info["revision"]})'
                observed = subprocess.check_output([str(args.check.resolve()), "--version"], text=True).strip()
                if observed != expected:
                    raise ValueError(f"Installed identity differs: {observed!r} != {expected!r}")
                print(observed)
            elif args.header:
                write_header(args.header, info)
            elif args.cmake:
                print(info["base"])
            else:
                print(json.dumps(info))
    except (ValueError, OSError) as exc:
        parser.exit(1, f"Version: {exc}\n")


if __name__ == "__main__":
    main()
