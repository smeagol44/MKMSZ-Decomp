"""Predict with synthetic native fixtures before running the scoped ROM reference."""

import argparse
from hashlib import sha256
from itertools import permutations
import json
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

from source_tree import source as unit_source

ROOT = Path(__file__).resolve().parents[1]
HOST = ROOT / "experiments/pickup/host.c"
FIELDS = ("event step a b c state action request collected_A collected_B active free "
          "hidden_A hidden_B phase_A phase_B script selector").split() + [
              f"slot{i}" for i in range(10)]
STAGES = ("bridge", "wind", "temple")


def check(condition, message):
    if not condition:
        raise ValueError(message)


def section(file, start, end=None):
    """Extract whole source spans. Ambiguous boundaries must fail closed."""
    path = unit_source(Path(file).stem, ROOT)
    text = path.read_text()
    check(text.count(start) == 1, start)
    a = text.index(start)
    b = len(text) if end is None else text.index(end, a + len(start))
    line = 1 + text.count("\n", 0, a)
    return f'#line {line} "{path.relative_to(ROOT)}"\n' + text[a:b] + "\n"


def decisions(mutant=False):
    # Target ABI checks remain in their original files. The host supplies
    # its own layout. The stream is an offset, never a host pointer word.
    batch = section("manager.c", "enum { LIMIT", "typedef char check_batch")
    body = section("manager.c", "extern byte *pickup_resources;")
    before = ("entry = (u32 *)*entry;\n"
              "        g_current_controller->stream = pickup_resources + (u32)entry;")
    check(body.count(before) == 1, "review stream conversion")
    body = body.replace(before, "g_current_controller->stream = pickup_resources + *entry;\n")
    if mutant:
        skip = "if (records[i].collected) continue;"
        check(body.count(skip) == 2, "review scan mutant")
        left, right = body.rsplit(skip, 1)
        body = left + "/* deliberately omit the rescan guard */" + right
    return "".join([
        batch,
        section("actors.c", "void actor_list_insert(", "void actor_remove_tagged("),
        section("actors.c", "int actor_left_fixed(", "int actor_right_pixels("),
        section("actors.c", "int actor_right_fixed(", "void actor_setup_0("),
        section("awards.c", "void bridge_icon_award(", "void fire_icon_award("),
        section("awards.c", "void temple_type8_award(", "void earth_type8_award("),
        body,
    ])


def build(directory, cc, mutant=False):
    inc = directory / "decisions.inc"
    inc.write_text(decisions(mutant))
    exe = directory / ("mutant" if mutant else "host")
    subprocess.run([*shlex.split(cc), "-std=c11", "-O2", "-Wall", "-Werror",
                    "-I", str(directory), "-I", str(ROOT / "src/n64/include"),
                    "-I", str(unit_source("inventory", ROOT).parent), str(HOST),
                    "-o", str(exe)], check=True, timeout=120)
    return exe


def native(exe, stage, pair, slots):
    # In particular do not pass a ROM path, expected trace or inventory result.
    env = {"LC_ALL": "C"}
    if "LSAN_OPTIONS" in os.environ:
        env["LSAN_OPTIONS"] = os.environ["LSAN_OPTIONS"]
    p = subprocess.run([exe, stage, *map(str, pair), str(slots)], cwd=exe.parent,
                       env=env, capture_output=True, text=True, timeout=5)
    check(p.returncode == 0, f"host exit {p.returncode}: {p.stderr}")
    trace = []
    for line in p.stdout.splitlines():
        name, *values = line.split()
        trace.append(dict(zip(FIELDS, [name, *map(int, values)], strict=True)))
    check([e["step"] for e in trace if e["event"] == "wait"] == list(range(13)),
          "incomplete host execution")
    return trace


def difference(host, reference):
    """Return the first ordered disagreement, including missing rows or columns."""
    for i in range(max(len(host), len(reference))):
        if i >= len(host) or i >= len(reference):
            return f"row {i} premature end on {'host' if i >= len(host) else 'reference'}"
        h, r = host[i], reference[i]
        for field in FIELDS:
            if field not in h or field not in r:
                return f"row {i} missing {field}"
            if h[field] != r[field]:
                return (f"row {i} step {h['step']} {field}: host {h[field]} "
                        f"reference {r[field]} (host a={h.get('a')})")
        if set(h) != set(FIELDS) or set(r) != set(FIELDS):
            return f"row {i} unexpected columns"
    return None


def key(stage, pair, slots):
    return f"{stage}/{pair[0]}-{pair[1]}/{slots}"


def encode(value):
    return (json.dumps(value, sort_keys=True, separators=(",", ":")) + "\n").encode()


def forecast(directory, cc):
    """Sweep the entire small synthetic domain, with no reference inputs."""
    exe = build(directory, cc)
    predictions = {key(stage, pair, n): native(exe, stage, pair, n)
                   for stage in STAGES for pair in permutations(range(3), 2)
                   for n in (8, 9, 10)}
    split = native(exe, "split", (0, 1), 8)
    check([e["event"] for e in split if e["event"].startswith("pointer_")]
          == ["pointer_B", "pointer_A"], "wrong synthetic function pointer")
    control = ("bridge", (0, 1), 9)
    expected = predictions[key(*control)]
    # Keep the clean include and executable independent of the disposable mutant.
    scratch = directory / "negative"
    scratch.mkdir()
    bad = native(build(scratch, cc, mutant=True), *control)
    error = difference(bad, expected)
    check(error and "step 4 event: host scan reference wait (host a=1)" in error,
          f"unexpected negative control: {error}")
    check(native(exe, *control) == expected, "clean replay changed")
    print(f"Negative control detected, {error}. Clean replay passed.")
    return predictions


def save(directory, predictions):
    """Persist a canonical prediction before the reference reads any ROM."""
    directory.mkdir(parents=True, exist_ok=True)
    data = encode(predictions)
    digest = sha256(data).hexdigest()
    path = directory / f"{digest}.json"
    if not path.exists():
        path.write_bytes(data)
    check(path.read_bytes() == data, "prediction receipt mismatch")
    print(f"{len(predictions)} synthetic predictions saved to {path}", flush=True)
    return path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc", default="gcc", help="native compiler command")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        predictions = forecast(Path(tmp), args.cc)
    save(ROOT / "build/pickup-replay", predictions)


if __name__ == "__main__":
    main()
