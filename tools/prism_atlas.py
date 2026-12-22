"""Prism III: one correspondence map for the whole N64 program and SLUS-00476.

Read-only. Functions, globals and record offsets are paired from four kinds of
evidence that can contradict each other:

  shape    two bodies are each other's best match and no other body is close
  call     a paired caller reaches both at the same aligned instruction
  address  a paired function forms both addresses at the same aligned site
  order    both sit in the gap between the same paired neighbours, and are alike
  gap      the same with a weaker likeness, accepted last and used for nothing else

A pair is a statement about source lineage. It is not a claim that the bodies
are equal, and never a PS1 matching or coverage figure. No media bytes, words
or listings are written, only addresses, counts and scores.
"""

from collections import Counter, defaultdict
from dataclasses import dataclass, field
import struct

from rapidfuzz.distance import Levenshtein
from rapidfuzz import process

from layout import BASE, layout, require, rows
from ports import OVR, PS, load_ps

GP = 0x800D75AC
PS_CODE = 0x80015EC0, 0x800ABE7C       # first routine to the first decision table (Prism II)
STAGES = "bridge earth fire fortress prison temple water wind".split()
TABLE_BYTES = dict(bridge=128, fire=108, water=332, wind=408)     # ps1/README.md
JR_RA = 0x03E00008
LOADS = {32: 1, 33: 2, 34: 4, 35: 4, 36: 1, 37: 2, 38: 4, 49: 4, 55: 8, 53: 8}
STORES = {40: 1, 41: 2, 42: 4, 43: 4, 46: 4, 57: 4, 63: 8, 61: 8}
MEMORY = LOADS | STORES
SEED_LENGTH = 30
CARRIER = .60


def signed(value):
    return value - 0x10000 if value & 0x8000 else value


@dataclass
class Function:
    platform: str
    scope: str
    start: int
    code: tuple
    name: str = ""
    kind: str = "game"
    pcs: list = field(default_factory=list)      # address of each kept instruction
    tokens: str = ""
    calls: dict = field(default_factory=dict)    # token index: target
    addresses: dict = field(default_factory=dict)  # token index: address
    widths: dict = field(default_factory=dict)   # token index: access width
    fields: dict = field(default_factory=dict)   # token index: (offset, width, store)

    @property
    def key(self):
        return self.scope, self.start

    @property
    def end(self):
        return self.start + 4 * len(self.code)

    @property
    def size(self):
        return 4 * len(self.code)


def token(w):
    """Operation identity without registers, addresses, offsets or scheduling hints."""
    op = w >> 26
    if op == 0:
        fn = w & 63
        # Copies are addu or or with $zero. Both compilers use either.
        if fn in (33, 37, 45) and (w >> 16 & 31) == 0:
            return 60
        return 64 + {45: 33, 47: 35}.get(fn, fn)
    if op == 1:
        return 130 + (w >> 16 & 1)
    if op == 25:                              # daddiu
        op = 9
    if op == 9 and w >> 21 & 31 == 0 or op == 13 and w >> 21 & 31 == 0:
        return 0x1000 + (w & 0xFFFF)          # literal
    if 20 <= op <= 23:
        op -= 16                              # likely branches
    return op


def analyse(fn):
    """Tokens plus calls, formed addresses and record accesses at token positions."""
    known, out = {}, []
    code = fn.code
    for i, w in enumerate(code):
        if w == 0:
            continue
        op, rs, rt, rd, imm = w >> 26, w >> 21 & 31, w >> 16 & 31, w >> 11 & 31, w & 0xFFFF
        at = len(out)
        if op == 15:
            known[rt] = imm << 16
            continue                          # paired half is recorded, the lui is not an operation
        out.append(chr(0xE000 + token(w) if token(w) < 0x1000 else 0x10000 + token(w)))
        fn.pcs.append(fn.start + 4 * i)
        if op == 3:
            fn.calls[at] = 0x80000000 | (w & 0x3FFFFFF) << 2
            continue
        if op in MEMORY:
            fn.widths[at] = MEMORY[op]
            if rs in known:
                fn.addresses[at] = (known[rs] + signed(imm)) & 0xFFFFFFFF
            elif rs == 28 and fn.platform == "ps1":
                fn.addresses[at] = GP + signed(imm)
            elif rs != 29:
                fn.fields[at] = signed(imm), MEMORY[op], op in STORES
            if op in LOADS and op not in (49, 53):
                known.pop(rt, None)
            continue
        if op in (9, 13, 25):
            if rs in known:
                value = known[rs] + signed(imm) if op != 13 else known[rs] | imm
                known.pop(rt, None)
                fn.addresses[at] = value & 0xFFFFFFFF
                known[rt] = value & 0xFFFFFFFF
            elif rs == 28 and fn.platform == "ps1":
                fn.addresses[at] = known[rt] = GP + signed(imm)
            else:
                known.pop(rt, None)
            continue
        if op == 0:
            fnc = w & 63
            if fnc in (33, 45) and rs in known and rt != 0:
                known[rd] = known[rs]         # base + index keeps the table address
            elif fnc in (33, 45) and rt in known and rs != 0:
                known[rd] = known[rt]
            elif fnc in (33, 37, 45) and rt == 0 and rs in known:
                known[rd] = known[rs]
            elif fnc not in (8, 9, 17, 19, 24, 25, 26, 27, 12, 13):
                known.pop(rd, None)
        elif 8 <= op <= 14 or 24 <= op <= 27:
            known.pop(rt, None)
    fn.tokens = "".join(out)
    return fn


def referenced(words, base, lo, hi, extra=()):
    """Addresses called or formed as pointers that follow a control transfer."""
    found, known = set(extra), {}
    for i, w in enumerate(words[(lo - base) // 4:(hi - base) // 4]):
        op, rs, rt = w >> 26, w >> 21 & 31, w >> 16 & 31
        if op == 3:
            found.add(0x80000000 | (w & 0x3FFFFFF) << 2)
        elif op == 15:
            known[rt] = (w & 0xFFFF) << 16
        elif op == 9 and rs in known:
            a = known[rs] + signed(w & 0xFFFF) & 0xFFFFFFFF
            k = (a - base) // 4
            if a % 4 == 0 and lo < a < hi and transfers(words[k - 2]):
                found.add(a)
    return {a for a in found if lo <= a < hi and a % 4 == 0}


def transfers(w):
    op = w >> 26
    return (op in (2, 3) or op == 0 and w & 63 in (8, 9)
            or op == 4 and w >> 21 & 31 == w >> 16 & 31)


def sweep(words, base, lo, hi, tables=lambda a: (), forced=()):
    """Partition straight-line code into functions by reach, not by first return."""
    forced = {(a - base) // 4 for a in forced}
    result, i, end = {}, (lo - base) // 4, (hi - base) // 4
    while i < end:
        if words[i] == 0:
            i += 1
            continue
        start = i
        reach, known = i, {}
        while i < end and (i == start or i not in forced):
            w = words[i]
            op, rs, rt = w >> 26, w >> 21 & 31, w >> 16 & 31
            stop = False
            if op == 15:
                known[rt] = (w & 0xFFFF) << 16
            elif op in (9, 35) and rs in known:
                known["last"] = (known[rs] + signed(w & 0xFFFF)) & 0xFFFFFFFF
                if op == 9:
                    known[rt] = known["last"]
            if op in (4, 5, 6, 7) or op == 1:
                target = i + 1 + signed(w & 0xFFFF)
                if start <= target < start + 4096:
                    reach = max(reach, target)
                stop = op == 4 and rs == rt
            elif op == 2:
                target = ((w & 0x3FFFFFF) << 2 | 0x80000000) - base >> 2
                if start <= target < i + 2048:
                    reach = max(reach, target)
                stop = True
            elif op == 0 and w & 63 == 8:
                stop = True
                if rs != 31 and "last" in known:
                    for t in tables(known["last"]):
                        t = (t - base) // 4
                        if start < t < start + 8192:
                            reach = max(reach, t)
            if stop and reach <= i + 1:
                i += 2
                break
            i += 1
        result[base + 4 * start] = tuple(words[start:min(i, end)])
    return result


def n64_functions(rom):
    regions = {r.name: r for r in layout()[0] if r.role == "cpu"}
    names = {(r["scope"], int(r["start"], 16)): (int(r["end"], 16), r["name"])
             for r in rows("config/functions.tsv")}
    sdk = {}
    for path in ("config/sdk.tsv", "config/sdk_external.tsv", "config/context.tsv"):
        for r in rows(path):
            sdk[int(r["start"], 16)] = int(r["size"]), r["name"]
    out = {}
    for r in rows("build/entries.tsv"):
        scope, start = r["scope"], int(r["entry"], 16)
        if r["class"] == "after_return" and int(r["bytes"]) <= 8:
            continue
        end = next(int(x.split("-")[1], 16) for x in r["ranges"].split(",")
                   if int(x.split("-")[0], 16) == start)
        name, kind = "", "game"
        if (scope, start) in names:
            end, name = names[scope, start]
        if scope == "global" and start in sdk:
            end, name, kind = start + sdk[start][0], sdk[start][1], "sdk"
        region = regions[scope]
        off = region.start + start - region.vma
        code = struct.unpack_from(f">{(end - start) // 4}I", rom, off)
        out[scope, start] = analyse(Function("n64", scope, start, code, name, kind))
    return out


def ps1_functions(archive):
    exe, overlays = load_ps(archive)
    images = {"resident": (exe, PS, *PS_CODE)}
    for s in STAGES:
        raw = overlays[f"OVERLAYS/{s.upper()}.OVR"]
        images[s] = raw, OVR, OVR + TABLE_BYTES.get(s, 0), OVR + len(raw) // 4 * 4
    called = defaultdict(set)
    for scope, (raw, base, lo, hi) in images.items():
        for w, in struct.iter_unpack("<I", raw[lo - base:hi - base]):    # code only, data can look like a call
            if w >> 26 == 3:
                t = 0x80000000 | (w & 0x3FFFFFF) << 2
                called[scope if t >= OVR else "resident"].add(t)
    out = {}
    for scope, (raw, base, lo, hi) in images.items():
        words = struct.unpack(f"<{len(raw) // 4}I", raw[:len(raw) // 4 * 4])

        def table(a):
            i = (a - base) // 4
            if a % 4 or not 0 <= i < len(words):
                return
            while i < len(words) and lo <= words[i] < hi and words[i] % 4 == 0:
                yield words[i]
                i += 1
        for start, code in sweep(words, base, lo, hi, table, referenced(words, base, lo, hi, called[scope])).items():
            out[scope, start] = analyse(Function("ps1", scope, start, code))
    return out, images


def narrowed(f, at):
    """How a caller first uses a call result: cut to a halfword or byte, used whole, or not seen."""
    i = (f.pcs[at] - f.start) // 4 + 2
    for w in f.code[i:i + 6]:
        op, rs, rt = w >> 26, w >> 21 & 31, w >> 16 & 31
        if op == 12 and rs == 2:
            return {0xFFFF: "u16", 0xFF: "u8"}.get(w & 0xFFFF, "masked")
        if op == 0 and w & 63 == 0 and rt == 2 and w:
            return {16: "s16", 24: "s8"}.get(w >> 6 & 31, "scaled")
        if op in (2, 3) or op == 0 and w & 63 == 8:
            break
        if w and (2 in (rs, rt) if op in (0, 4, 5, 40, 41, 43) else rs == 2 and op != 15):
            return "whole"
        if (w >> 11 & 31 if op == 0 else rt if op in LOADS or 8 <= op <= 15 else 0) == 2:
            break                             # another value now
    return "unseen"


def partner_scope(scope):
    return "resident" if scope == "global" else scope.removeprefix("overlay_")


def similarity(a, b):
    return Levenshtein.normalized_similarity(a.tokens, b.tokens)


def shape_seeds(n64, ps1, floor=.80, margin=.08):
    """Reciprocal best bodies with a clear runner-up gap on both sides."""
    pools = defaultdict(lambda: ({}, {}))
    for f in n64.values():
        if len(f.tokens) >= SEED_LENGTH:
            pools[partner_scope(f.scope)][0][f.key] = f.tokens
    for f in ps1.values():
        if len(f.tokens) >= SEED_LENGTH:
            pools[f.scope][1][f.key] = f.tokens

    def best(seq, others):
        got = process.extract(seq, others, scorer=Levenshtein.normalized_similarity,
                              limit=2, score_cutoff=.5)
        if not got:
            return None, 0, 0
        return got[0][2], got[0][1], got[1][1] if len(got) > 1 else 0

    out = {}
    for left, right in pools.values():
        back = {}
        for a, seq in left.items():
            b, score, runner = best(seq, right)
            if b is None or score < floor or score - runner < margin:
                continue
            if b not in back:
                back[b] = best(right[b], left)
            c, _, other = back[b]
            if c == a and score - other >= margin:
                out[a] = b, score, score - max(runner, other)
    return out


def alignment(a, b, run=3):
    """Token index pairs inside equal runs of two bodies. Short runs are chance."""
    for op in Levenshtein.opcodes(a.tokens, b.tokens):
        if op.tag == "equal" and op.src_end - op.src_start >= min(run, len(a.tokens)):
            yield from zip(range(op.src_start, op.src_end), range(op.dest_start, op.dest_end))


class Atlas:
    """Mutual votes from aligned sites, recomputed from every accepted pair."""

    def __init__(self, n64, ps1):
        self.n64, self.ps1 = n64, ps1
        self.pairs, self.why = {}, {}
        self.back = {}
        self.calls, self.data = defaultdict(Counter), defaultdict(Counter)
        self.rcalls = defaultdict(Counter)
        self.score = {}
        self.word_sites = set()

    def scope(self, platform, scope, address):
        if platform == "n64":
            return scope if address >= BASE else "global"
        return scope if address >= OVR else "resident"

    def accept(self, a, b, why):
        require(a not in self.pairs and b not in self.back, (a, b))
        self.pairs[a], self.back[b], self.why[a] = b, a, why
        self.vote(a, b)

    def vote(self, a, b):
        f, g = self.n64[a], self.ps1[b]
        seen = set()
        self.score[a] = similarity(f, g)
        if self.score[a] < CARRIER:
            return                            # a different body cannot testify about its callees
        for i, j in alignment(f, g):
            if i in f.calls and j in g.calls:
                x, y = f.calls[i], g.calls[j]
                x = self.scope("n64", f.scope, x), x
                y = self.scope("ps1", g.scope, y), y
                self.calls[x][y] += 1
                self.rcalls[y][x] += 1
            elif i in f.addresses and j in g.addresses:
                x, y = f.addresses[i], g.addresses[j]
                x = self.scope("n64", f.scope, x), x
                y = self.scope("ps1", g.scope, y), y
                if f.widths.get(i) == g.widths.get(j) == 4:
                    self.word_sites.add((x, y))
                if (x, y) not in seen:
                    seen.add((x, y))
                    self.data[x][y] += 1
                    if x in self.n64 and y in self.ps1:
                        self.calls[x][y] += 1
                        self.rcalls[y][x] += 1

    def propagate(self):
        """Accept every unpaired callee whose votes agree in both directions."""
        fresh = []
        for a, votes in self.calls.items():
            if a in self.pairs or a not in self.n64:
                continue
            (b, count), = votes.most_common(1)
            if b in self.back or b not in self.ps1:
                continue
            (c, other), = self.rcalls[b].most_common(1)
            if c != a or count <= sum(votes.values()) / 2 or count <= sum(self.rcalls[b].values()) / 2:
                continue
            fresh.append((-count, a, b))
        for _, a, b in sorted(fresh):
            if a not in self.pairs and b not in self.back:
                self.accept(a, b, "call")
        return len(fresh)

    def fill(self, floor=.62, short=6, why="order", widest=1000):
        """Best monotone alignment of the bodies left between paired neighbours."""
        fresh = []
        for scope in sorted({f.scope for f in self.n64.values()}):
            left = sorted(k for k in self.n64 if k[0] == scope)
            right = sorted(k for k in self.ps1 if k[0] == partner_scope(scope))
            place = {k: i for i, k in enumerate(right)}
            anchors = [(-1, None)] + [(i, place.get(self.pairs[k])) for i, k in enumerate(left)
                                      if k in self.pairs] + [(len(left), None)]
            for (i, x), (j, y) in zip(anchors, anchors[1:]):
                gap = left[i + 1:j]
                if not gap:
                    continue
                after, before = [], []        # free bodies next to either neighbour
                k = 0 if x is None and i < 0 else x + 1 if x is not None else len(right)
                while k < len(right) and right[k] not in self.back:
                    after.append(right[k])
                    k += 1
                k = len(right) if y is None and j == len(left) else y if y is not None else 0
                while k and right[k - 1] not in self.back:
                    before.insert(0, right[k - 1])
                    k -= 1
                other = after if after == before else after + [k for k in before if k not in after]
                if other and len(gap) * len(other) <= 60000 and max(len(gap), len(other)) <= widest:
                    for a, b in list(self.chain(gap, other, floor, short)):
                        if b not in self.back:
                            self.accept(a, b, why)
                            fresh.append(a)
        return len(fresh)

    def chain(self, gap, other, floor, short):
        value = [[0] * (len(other) + 1) for _ in range(len(gap) + 1)]
        gain = {}
        for i in range(len(gap) - 1, -1, -1):
            a = self.n64[gap[i]]
            for j in range(len(other) - 1, -1, -1):
                b = self.ps1[other[j]]
                best = max(value[i + 1][j], value[i][j + 1])
                n = min(len(a.tokens), len(b.tokens))
                if n >= short and max(len(a.tokens), len(b.tokens)) <= 2 * n:
                    s = similarity(a, b)
                    if s >= floor:
                        gain[i, j] = (s - floor / 2) * n
                        best = max(best, value[i + 1][j + 1] + gain[i, j])
                value[i][j] = best
        i = j = 0
        while i < len(gap) and j < len(other):
            if (i, j) in gain and value[i][j] == value[i + 1][j + 1] + gain[i, j]:
                yield gap[i], other[j]
                i, j = i + 1, j + 1
            elif value[i][j] == value[i + 1][j]:
                i += 1
            else:
                j += 1

    def globals_for(self, scope):
        """PS1 to N64 data addresses with mutual, uncontested support."""
        if not hasattr(self, "_globals"):
            back = defaultdict(Counter)
            for x, votes in self.data.items():
                for y, c in votes.items():
                    back[y][x] += c
            words = {(x, y) for x, y in self.word_sites}
            self._globals = {}
            for x, votes in self.data.items():
                # A halfword read of a word names its other half on the other byte order.
                whole = {y: c for y, c in votes.items() if (x, y) in words}
                (y, c), = Counter(whole or votes).most_common(1)
                (z, _), = back[y].most_common(1)
                if whole:
                    votes = whole
                if z == x and 2 * c > sum(votes.values()) and data_address(x[1], y[1]):
                    self._globals[y] = x
        return {y[1]: x[1] for y, x in self._globals.items()
                if y[0] in ("resident", scope)}


def data_address(n, p):
    return 0x80098270 <= n < 0x80400000 and PS <= p < 0x80200000


def build(n64, ps1, seeds=None):
    atlas = Atlas(n64, ps1)
    seeds = shape_seeds(n64, ps1) if seeds is None else seeds
    for a, (b, *_) in seeds.items():
        atlas.accept(a, b, "shape")
    while True:
        while atlas.propagate():
            pass
        if not atlas.fill():
            break
    # Leftovers in short gaps. Too different to vote, so nothing else depends on them.
    atlas.fill(floor=.40, short=25, why="gap", widest=12)
    return atlas
