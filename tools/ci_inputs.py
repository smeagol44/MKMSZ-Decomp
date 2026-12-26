"""Operation Delta XI: the input digest that lets a CI report job reuse its own earlier result.

A report job (native-readiness, dependency-core and the three platform-foundations parts)
measures the whole tree. Its result depends on the tracked files it reads and on the runner's
toolchain. This tool hashes both: every tracked blob except Markdown, by path, mode and Git
object id, plus a fingerprint of the runner (its image version and the version of every
compiler, linker, Node.js, Python and installed Python package the jobs use). Equal digests
mean byte-identical inputs, so an earlier successful result of the same job is the result
this run would compute.

The default hashes every non-Markdown input. With --isolated the five report
jobs additionally omit the native engine and application. Neither directory
may exist in that checkout. This bounds even the inputs of compiler subprocesses.
New report dependencies on these directories must restore full checkout and hashing.
The audit hook still rejects excluded reads. Unit and native jobs use full trees.

    python3 tools/ci_inputs.py digest --job platform-foundations-abi
    python3 tools/ci_inputs.py run    --job platform-foundations-abi -- tools/platform_foundations.py --part abi
    python3 tools/ci_inputs.py stamp  --job platform-foundations-abi --digest D --dir build/ci-results/platform-foundations-abi
    python3 tools/ci_inputs.py check  --job platform-foundations-abi --digest D --dir build/ci-results/platform-foundations-abi
"""

import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

SCHEMA = 2
ROOT = Path(__file__).resolve().parents[1]
JOBS = ("native-readiness", "dependency-core", "platform-foundations-abi", "platform-foundations-declarations",
        "platform-foundations-services")
# Files the result directory must hold, per job: the JSON report and the log of the run.
RESULT = {job: (f"{job}.json", "summary.txt") for job in JOBS}
PROVENANCE = "provenance.json"


NATIVE = ("absolute-zero", "byward")


def check_isolation(root):
    for name in NATIVE:
        if os.path.lexists(Path(root) / name):
            raise SystemExit(f"--isolated requires a report checkout without {name}/")


def excluded(path, isolated=False):
    return path.endswith(".md") or (isolated and path.split("/", 1)[0] in NATIVE)


def tracked(root=ROOT):
    """(mode, object id, path) of every tracked file, from the index (not the work tree)."""
    out = subprocess.run(["git", "ls-files", "-s", "-z"], cwd=root, capture_output=True, check=True).stdout
    rows = []
    for entry in out.decode("utf-8", "surrogateescape").split("\0"):
        if not entry:
            continue
        meta, path = entry.split("\t", 1)
        mode, oid, stage = meta.split()
        if stage != "0":
            raise SystemExit(f"{path}: unmerged index entry")
        rows.append((mode, oid, path))
    return sorted(rows, key=lambda r: r[2])


# Version probes of everything the report jobs run. A missing tool is recorded as absent.
PROBES = [["gcc", "--version"], ["clang", "--version"], ["cpp", "--version"], ["nm", "--version"],
          ["ld", "--version"], ["ld.lld", "--version"], ["lld-link", "--version"], ["wasm-ld", "--version"],
          ["llvm-nm", "--version"], ["llvm-readobj", "--version"], ["node", "--version"],
          [sys.executable, "--version"], [sys.executable, "-m", "pip", "freeze", "--all"]]


def toolchain():
    """The runner image and the first line of every probe, as one text."""
    lines = [f"image {os.environ.get('ImageOS', '-')} {os.environ.get('ImageVersion', '-')}",
             f"python {sys.version.split()[0]}"]
    for cmd in PROBES:
        try:
            p = subprocess.run(cmd, capture_output=True, text=True, timeout=60)
            out = (p.stdout or p.stderr).strip()
            text = out if cmd[-1] == "--all" else (out.splitlines() or [""])[0]
            lines.append(f"{' '.join(cmd[-2:])}: {text if p.returncode == 0 else 'absent'}")
        except (OSError, subprocess.TimeoutExpired):
            lines.append(f"{' '.join(cmd[-2:])}: absent")
    return "\n".join(lines) + "\n"


def digest(job, toolchain_text, root=ROOT, *, isolated=False):
    if job not in JOBS:
        raise SystemExit(f"unknown job {job}")
    if isolated:
        check_isolation(root)
    h = hashlib.sha256()
    h.update(f"delta11-ci-inputs schema {SCHEMA} isolated={isolated}\njob {job}\n".encode())
    h.update(b"toolchain\n" + toolchain_text.encode() + b"\nfiles\n")
    count = 0
    for mode, oid, path in tracked(root):
        if excluded(path, isolated):
            continue
        h.update(f"{mode} {oid} {path}\n".encode("utf-8", "surrogateescape"))
        count += 1
    if not count:
        raise SystemExit("no tracked inputs")
    return h.hexdigest(), count


def stamp(job, value, directory):
    """Record which run produced a result directory, once its files are complete."""
    d = Path(directory)
    for name in RESULT[job]:
        if not (d / name).is_file() or not (d / name).stat().st_size:
            raise SystemExit(f"{d / name}: missing or empty; nothing is recorded")
    json.loads((d / RESULT[job][0]).read_text())
    prov = dict(schema=SCHEMA, job=job, digest=value,
                files={n: hashlib.sha256((d / n).read_bytes()).hexdigest() for n in RESULT[job]},
                **{k.lower(): os.environ.get(k) for k in ("GITHUB_RUN_ID", "GITHUB_RUN_ATTEMPT", "GITHUB_SHA",
                                                          "GITHUB_REF", "GITHUB_EVENT_NAME", "GITHUB_SERVER_URL",
                                                          "GITHUB_REPOSITORY")})
    (d / PROVENANCE).write_text(json.dumps(prov, indent=1, sort_keys=True) + "\n")
    return prov


def check(job, value, directory):
    """Problems with a restored result directory; empty when it is this job's result for this digest."""
    d = Path(directory)
    try:
        prov = json.loads((d / PROVENANCE).read_text())
    except (OSError, ValueError) as e:
        return [f"provenance unreadable: {e}"]
    problems = []
    if prov.get("schema") != SCHEMA or prov.get("job") != job:
        problems.append("provenance is for another schema or job")
    if prov.get("digest") != value:
        problems.append("provenance digest differs from this run's inputs")
    for name in RESULT[job]:
        f = d / name
        if not f.is_file():
            problems.append(f"{name} missing")
        elif hashlib.sha256(f.read_bytes()).hexdigest() != prov.get("files", {}).get(name):
            problems.append(f"{name} differs from the file the producing run recorded")
    if not problems:
        try:
            json.loads((d / RESULT[job][0]).read_text())
        except ValueError:
            problems.append("report is not JSON")
    return problems


def audited_run(script, args, root=ROOT, *, isolated=False):
    """Run a report tool in this process under an audit hook. Returns (exit code, excluded reads).

    The hook sees every open() of the tool and of its threads, and every subprocess it starts;
    an excluded tracked file in either is a read the digest did not cover.
    """
    import runpy
    if isolated:
        check_isolation(root)
    names = {p for _, _, p in tracked(root)}
    root_s = str(Path(root).resolve())
    seen = set()

    def tracked_excluded(value):
        if isinstance(value, bytes):
            value = os.fsdecode(value)
        if not isinstance(value, (str, os.PathLike)):
            return
        full = os.path.abspath(os.fspath(value))
        if full.startswith(root_s + os.sep):
            rel = os.path.relpath(full, root_s).replace(os.sep, "/")
            if rel in names and excluded(rel, isolated):
                seen.add(rel)

    def hook(event, hargs):
        if event == "open" and hargs:
            tracked_excluded(hargs[0])
        elif event == "subprocess.Popen" and len(hargs) > 1:
            for a in hargs[1] if isinstance(hargs[1], (list, tuple)) else [hargs[1]]:
                tracked_excluded(a)
    sys.addaudithook(hook)
    old_argv, old_path = sys.argv, list(sys.path)
    sys.argv = [str(script), *args]
    sys.path.insert(0, str(Path(script).resolve().parent))
    code = 0
    try:
        runpy.run_path(str(script), run_name="__main__")
    except SystemExit as e:
        code = e.code if isinstance(e.code, int) else (0 if e.code is None else 1)
    finally:
        sys.argv, sys.path[:] = old_argv, old_path
    return code, sorted(seen)


def origin(prov):
    if prov.get("github_run_id") and prov.get("github_repository"):
        return (f"{prov.get('github_server_url') or 'https://github.com'}/{prov['github_repository']}"
                f"/actions/runs/{prov['github_run_id']}")
    return "an unrecorded run"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("command", choices=("digest", "run", "stamp", "check"))
    ap.add_argument("--job", required=True, choices=JOBS)
    ap.add_argument("--isolated", action="store_true", help="report checkout without the two native directories")
    ap.add_argument("--toolchain", type=Path, help="digest: a fingerprint file in place of probing this host")
    ap.add_argument("--digest", help="stamp, check: the digest of this run")
    ap.add_argument("--dir", type=Path, help="stamp, check: the result directory")
    argv = list(sys.argv[1:] if argv is None else argv)
    tool = argv[argv.index("--") + 1:] if "--" in argv else []
    args = ap.parse_args(argv[:argv.index("--")] if "--" in argv else argv)
    if args.command == "run":
        if not tool:
            ap.error("run needs -- TOOL [ARGS]")
        sys.stdout.flush()
        top = subprocess.run(["git", "rev-parse", "--show-toplevel"], capture_output=True, text=True, check=True)
        code, reads = audited_run(Path(tool[0]), tool[1:], Path(top.stdout.strip()), isolated=args.isolated)
        sys.stdout.flush()
        if reads:
            print(f"{args.job}: read {len(reads)} input(s) the cache digest excludes: "
                  + ", ".join(reads) + ". Remove the exclusion in tools/ci_inputs.py.", file=sys.stderr)
            return 3
        print(f"[ci_inputs] {args.job}: audited; no excluded input was read (exit {code})", file=sys.stderr)
        return code
    if args.command == "digest":
        text = args.toolchain.read_text() if args.toolchain else toolchain()
        value, count = digest(args.job, text, isolated=args.isolated)
        if args.dir:
            args.dir.mkdir(parents=True, exist_ok=True)
            (args.dir / "toolchain.txt").write_text(text)
        print(f"digest={value}")
        print(f"inputs={count}")
        return 0
    if not (args.digest and args.dir):
        ap.error(f"{args.command} needs --digest and --dir")
    if args.command == "stamp":
        stamp(args.job, args.digest, args.dir)
        print(f"recorded {args.job} result for inputs {args.digest}")
        return 0
    problems = check(args.job, args.digest, args.dir)
    if problems:
        print("cannot reuse: " + "; ".join(problems), file=sys.stderr)
        return 1
    prov = json.loads((args.dir / PROVENANCE).read_text())
    print(f"Reusing the {args.job} result of {origin(prov)} (commit {prov.get('github_sha')}, "
          f"{prov.get('github_event_name')}): its inputs are byte-identical to this run's, digest {args.digest}.")
    print((args.dir / RESULT[args.job][1]).read_text(), end="")
    return 0


if __name__ == "__main__":
    sys.exit(main())
