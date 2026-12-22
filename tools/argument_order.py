"""List calls and expressions whose result depends on operand evaluation order.

GCC 2.7.2 evaluates call arguments left to right for this target. C leaves
the order unspecified, and GCC on i386 and x86-64 goes right to left. When two
operands of one call or one arithmetic expression both draw from the random
generator, a host build consumes the sequence in another order. A second
class, two operands that call other game functions, needs a reading of both
callees and is only counted unless --all is given.

    python3 tools/argument_order.py [--all] [UNIT ...]

Media-free. Sources are preprocessed with the host compiler, so macros count
where they expand.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import re
import subprocess

from layout import require, rows

RANDOM = {"random_uniform", "random_spread", "random_permille", "random_word", "random_step"}
TOKEN = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[A-Za-z_]\w*|\d[\w.]*|->|\+\+|--|<<=?|>>=?|&&|\|\||[-+*/%&|^=!<>]=|\S')
KEYWORDS = {"if", "while", "for", "switch", "return", "sizeof", "do", "else", "__asm__", "__attribute__"}
SEQUENCED = {"&&", "||", "?", ":", ",", ";", "{", "}"}
OPERATORS = set("+-*/%&|^<>") | {"<<", ">>", "==", "!=", "<=", ">=", "=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="}


def preprocess(path, cc):
    done = subprocess.run([cc, "-E", "-P", "-w", "-Isrc/n64/include", str(path)], capture_output=True, text=True)
    require(done.returncode == 0, f"{path}: {done.stderr[:200]}")
    return done.stdout


def spans(tokens, start):
    """Split the balanced parenthesis at start into top-level operands."""
    depth, parts, current = 0, [], []
    for i in range(start, len(tokens)):
        token = tokens[i]
        if token in "([" and len(token) == 1:
            depth += 1
            if depth == 1:
                continue
        elif token in ")]" and len(token) == 1:
            depth -= 1
            if depth == 0:
                return parts + [current], i
        if token == "," and depth == 1:
            parts.append(current)
            current = []
        else:
            current.append(token)
    return parts + [current], len(tokens)


def called(tokens, names):
    return {t for t, after in zip(tokens, [*tokens[1:], ""]) if after == "(" and t in names}


def expressions(tokens):
    """Yield operand lists of arithmetic runs. Sequencing operators end a run."""
    depth, runs = 0, {0: [[]]}
    for token in tokens:
        if token in ("(", "["):
            for run in runs.values():
                run[-1].append(token)
            depth += 1
            runs[depth] = [[]]
            continue
        if token in (")", "]"):
            yield runs.pop(depth, [[]])
            depth = max(depth - 1, 0)
            runs.setdefault(depth, [[]])
            for run in runs.values():
                run[-1].append(token)
            continue
        for level, run in runs.items():
            if level == depth and token in SEQUENCED:
                yield list(run)
                run[:] = [[]]
            elif level == depth and token in OPERATORS:
                run.append([])
            else:
                run[-1].append(token)
    yield from runs.values()


def scan(text, names):
    """Return (random, other) descriptions for one preprocessed unit."""
    tokens = TOKEN.findall(text)
    found = {"random": [], "other": []}

    def record(kind, operands):
        hits = [called(part, names) for part in operands]
        if sum(bool(h & RANDOM) for h in hits) > 1:
            found["random"].append((kind, tuple("+".join(sorted(h & RANDOM)) for h in hits if h & RANDOM)))
        elif sum(bool(h) for h in hits) > 1:
            found["other"].append((kind, tuple("+".join(sorted(h)) for h in hits if h)))

    for i, token in enumerate(tokens[:-1]):
        if tokens[i + 1] == "(" and re.match(r"[A-Za-z_]", token) and token not in KEYWORDS:
            parts, _ = spans(tokens, i + 1)
            if len(parts) > 1:
                record(token, parts)
    for operands in expressions(tokens):
        if len(operands) > 1:
            record("expression", operands)
    return found


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("unit", nargs="*")
    parser.add_argument("--all", action="store_true", help="also print operand pairs without a random call")
    parser.add_argument("--cc", default="gcc")
    args = parser.parse_args()
    names = {r["name"] for r in rows("config/functions.tsv")}
    require(RANDOM <= names, "random family changed")
    paths = [p for p in sorted(Path("src/n64").rglob("*.c")) if not args.unit or p.stem in args.unit]
    with ThreadPoolExecutor(4) as pool:
        results = list(zip(paths, pool.map(lambda p: scan(preprocess(p, args.cc), names), paths)))
    for path, found in results:
        for kind in ("random", "other") if args.all else ("random",):
            for where, operands in found[kind]:
                print(f"{kind:6} {path.stem:32} {where}: {' | '.join(operands)}")
    count = {k: sum(len(f[k]) for _, f in results) for k in ("random", "other")}
    units = {k: sum(bool(f[k]) for _, f in results) for k in ("random", "other")}
    print(f"{count['random']} order-dependent random draws in {units['random']} units. "
          f"{count['other']} other operand pairs that both call game functions in {units['other']} units.")


if __name__ == "__main__":
    main()
