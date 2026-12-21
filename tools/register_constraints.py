"""Compare maintained C constraints with their review table and coverage ledger."""

import difflib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import re
import subprocess

from source_tree import source as unit_source

from coverage_map import FIXED_REGISTERS
from native import records

DOC = Path("docs/register-constraints.md")
ASM = re.compile(r'\b(?:asm|__asm|__asm__)\b')
TOKEN = re.compile(r'''"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|\w+|[^\s]''')


def constraints(tokens):
    """Current GNU C register declarations and empty templates only."""
    for i, token in enumerate(tokens):
        if not ASM.fullmatch(token):
            continue
        j = i + 1
        volatile = tokens[j] in ("volatile", "__volatile__", "__volatile")
        j += int(volatile)
        if tokens[j] != "(":
            raise ValueError(tokens[i:i+8])
        template = tokens[j+1]
        if re.fullmatch(r'"\$f?(?:[0-9]|[12][0-9]|3[01])"', template) and tokens[j+2] == ")" and not volatile:
            yield tokens[i-1] + "=" + template[1:-1]
        elif template == '""':
            end = tokens.index(";", j)
            if tokens[end-1] != ")":
                raise ValueError(tokens[i:end])
            yield ("volatile" if volatile else "") + "".join(tokens[j+2:end-1])
        else:
            raise ValueError(f"review new asm form: {tokens[i:i+8]}")


def inventory(code, names):
    """Find top-level bodies, including direct calls to local inline helpers."""
    if not ASM.search(code):
        return {}
    bodies = {}
    pending = []
    depth = 0
    for token in TOKEN.findall(code):
        if token == "{":
            if depth == 0:
                header = pending
                pending = []
            depth += 1
        elif token == "}":
            depth -= 1
            if depth == 0:
                if header and header[-1] == ")":
                    name = header[header.index("(") - 1]
                    bodies[name] = pending
                elif list(constraints(pending)):
                    raise ValueError("asm outside recognized function")
                pending = []
        elif depth == 0 and token == ";":
            if any(ASM.fullmatch(t) for t in pending):
                raise ValueError("file-scope asm")
            pending = []
        else:
            pending.append(token)
    direct = {name: list(constraints(body)) for name, body in bodies.items()}
    helpers = {n for n in bodies if n not in names and direct[n]}
    unused = helpers.copy()
    result = {}
    for name in sorted(names & bodies.keys()):
        items = direct[name].copy()
        body = bodies[name]
        for helper in sorted(helpers):
            count = sum(t == helper and body[i+1] == "(" for i, t in enumerate(body[:-1]))
            if count:
                unused.discard(helper)
                items.append(f"{helper}×{count} " + " ".join(direct[helper]))
        if items:
            result[name] = " ".join(items)
    if unused:
        raise ValueError(f"unattributed constraints in {sorted(unused)}")
    return result


def preprocess(path):
    return path.stem, subprocess.check_output(
        ["cpp", "-P", "-undef", "-nostdinc", "-Isrc/n64/include", "-Isrc", path], text=True)


def reviewed_rows():
    manifest = {(r["unit"], r["name"]): r for r in records()}
    found = {}
    with ThreadPoolExecutor(max_workers=4) as pool:
        for unit, code in pool.map(preprocess, sorted(Path("src").rglob("*.c"))):
            if ASM.search(code):
                names = {n for u, n in manifest if u == unit}
                for name, sites in inventory(code, names).items():
                    if name in found:
                        raise ValueError(f"ambiguous constrained name: {name}")
                    found[name] = manifest[unit, name], sites
    if found.keys() != FIXED_REGISTERS:
        raise ValueError(f"source only: {sorted(found.keys() - FIXED_REGISTERS)}, "
                         f"ledger only: {sorted(FIXED_REGISTERS - found.keys())}")
    size = 0
    lines = []
    for r, sites in sorted(found.values(), key=lambda item: (item[0]["scope"], item[0]["start"])):
        size += int(r["end"], 16) - int(r["start"], 16)
        lines.append(f'| {r["scope"]}/{r["start"]} | [{r["name"]}](../{unit_source(r["unit"])}) | '
                     f'`{sites}` |')
    return lines, size


def verify():
    current, size = reviewed_rows()
    reviewed = []
    for line in DOC.read_text().splitlines():
        if line.startswith("| ") and not line.startswith("| Entry "):
            evidence, classification = line.rsplit(" | ", 1)
            if not re.match(r"(Allocation|Lifetime|State)\. .+ \|$", classification):
                raise ValueError(f"missing constraint classification: {line}")
            reviewed.append(evidence + " |")
    if reviewed != current:
        print("\n".join(difflib.unified_diff(reviewed, current, "review", "source", lineterm="")))
        raise ValueError("review register inventory drift")
    return len(current), size


if __name__ == "__main__":
    count, size = verify()
    print(f"{count} constrained functions, {size:,} bytes")
