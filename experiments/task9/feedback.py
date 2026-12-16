"""Compile candidate C only, export linked candidate bytes; never read game files."""
import hashlib
import json
import re
import subprocess
import tempfile
from pathlib import Path

import native

ROOT = Path("experiments/task9")
OUT = Path("build/task9-feedback.jsonl")
ADDR = 0x8006D204

def variants(source):
    yield "base", source
    yield "signed-scale", source.replace(
        "((int)((unsigned)((int)((unsigned)(n) * 112u) >> 8) << 8))",
        "(((n) * 112 >> 8) * 256)")

def main():
    rows = native.records()
    defined = set(re.findall(r"^\s*(\w+)\s*=", Path("config/symbols.ld").read_text(), re.M))
    defined.update(r["name"] for r in rows if r["scope"] == "global")
    extra = "\n".join(line for line in (ROOT / "symbols.ld").read_text().splitlines()
                      if line.split()[0] not in defined) + "\n"
    head = subprocess.check_output(["git","rev-parse","HEAD"], text=True).strip()
    OUT.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as d, OUT.open("w") as out:
        native.OUT = Path(d)
        def emit(name, variant, got, source):
            record = dict(commit=head, name=name, variant=variant, length=len(got),
                          sha256=hashlib.sha256(got).hexdigest(),
                          source_sha256=hashlib.sha256(source.encode()).hexdigest(),
                          candidate_hex=got.hex())
            line = json.dumps(record, sort_keys=True)
            print("TASK9_FEEDBACK " + line, flush=True)
            out.write(line + "\n")
        name = f"func_{ADDR:08X}"
        row = dict(scope="global", name=name, start=f"{ADDR:08X}")
        for variant, source in variants((ROOT / "task9_8006d204.c").read_text()):
            path = Path(d) / "task9_8006d204.c"
            path.write_text(source)
            body = dict(native.compile_unit("task9_8006d204", "-O2", path))[name]
            got = native.link(name, body, ADDR, native.symbols_for(row, rows)+extra, "-O2")
            emit(name, variant, got, source)
        # Change return declarations in the complete maintained translation unit.
        unit = "sequence_actions"
        original = (Path("src") / (unit + ".c")).read_text()
        edited, n = re.subn(r"\bvoid func_80064E90\(int slot\)\s*\{\s*func_8007EFA0\(field_800A1730\[slot\]\.sequence\);\s*\}",
                             "int func_80064E90(int slot)\n{\n    return func_8007EFA0(field_800A1730[slot].sequence);\n}", original)
        assert n == 1
        edited, n = re.subn(r"\bvoid (func_8007EFA0\s*\()", r"int \1", edited)
        # Declaration may be in a combined extern; inspect and fail rather than silently skip.
        if not n:
            edited, n = re.subn(r"\bextern void ([^;]*?),\s*(func_8007EFA0\([^;]*?\))\s*;", r"extern void \1;\nextern int \2;", edited)
        assert n == 1, "callee declaration not replaced"
        group = [r for r in rows if r["unit"] == unit]
        baseline = {}
        changed = []
        for variant, source in (("abi-original", original), ("abi-return-int", edited)):
            path = Path(d) / (unit + ".c")
            path.write_text(source)
            bodies = dict(native.compile_unit(unit, "-O2", path))
            assert set(bodies) == {r["name"] for r in group}
            for r in group:
                got = native.link(r["name"], bodies[r["name"]], int(r["start"],16),
                                  native.symbols_for(r,rows), "-O2")
                if variant == "abi-original":
                    baseline[r["name"]] = got
                elif got != baseline[r["name"]]:
                    changed.append(r["name"])
                    print("ABI_CHANGED " + r["name"], flush=True)
                if r["name"] == "func_80064E90" or (variant == "abi-return-int" and got != baseline[r["name"]]):
                    emit(r["name"], variant, got, source)
        print("ABI_GROUP " + json.dumps(dict(functions=len(group), changed=changed)), flush=True)

if __name__ == "__main__":
    main()
