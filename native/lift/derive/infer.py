"""Find where native code must store what for a function to keep the
original's registers and stack frame.

Input are paired logs of the original and of traced native code: see
record.h. Every activation is cut into stretches that end at a call or at
the return, because only there can anything else look at the registers and
the frame. For each instruction of the original that sets a saved register
or a stack word, this picks a point of the native code (`x3`, the fourth
write of a local; `c1`, the second call's result; ...) and an expression
over native values, such that at the end of every stretch in every log the
register or word is what the original left. The result is one row of
layouts.tsv. ../README.md describes the row and the names of points.

Nothing here is a proof. Code that no log reached gets markers that report
it when it does run, and a function whose rules do not explain every log
gets no row."""
import collections
import itertools
import re

import numpy as np

MAGIC = 0x46554E43
WORD = 0xFFFFFFFF
SAVED = [16, 17, 18, 19, 20, 21, 22, 23, 30]
GENERATED_SP = 0x807F0000  # generate.c enters with this sp
HOST_RETURN = 0x807FF000  # ra of a function that the host serves
CLOBBERED = 0xDEADBEEF
WIDTH = {43: 4, 41: 2, 40: 1, 57: 4}  # sw sh sb swc1
MASK = {4: WORD, 2: 0xFFFF, 1: 0xFF}
LOADS = {32: "lb", 33: "lh", 35: "lw", 36: "lbu", 37: "lhu"}
IMMEDIATE = {9: "add", 10: "slt", 11: "sltu", 12: "and", 13: "or", 14: "xor"}
REGISTER = {33: "add", 35: "sub", 36: "and", 37: "or", 38: "xor", 39: "nor", 42: "slt", 43: "sltu",
            0: "sll", 2: "srl", 3: "sra", 4: "sll", 6: "srl", 7: "sra"}
MOVES = (33, 37)  # addu, or
MISSING, UNKNOWN = -1, -2  # no value yet; one that only a run can tell


def signed(value, bits=32):
    value &= (1 << bits) - 1
    return value - (1 << bits) if value >> (bits - 1) else value


def signed_array(values):
    return np.where(values >> 31 & 1, values - (1 << 32), values)


def fields(op):
    return op >> 26, op >> 21 & 31, op >> 16 & 31


def destination(op):
    kind, rs, rt = fields(op)
    if kind == 0:
        return 0 if op & 63 in (8, 13, 17, 19, 24, 25, 26, 27) else op >> 11 & 31
    if 8 <= kind < 16 or 32 <= kind < 40 or (kind == 17 and rs == 0):
        return rt
    return 0


def is_call(op):
    return op >> 26 == 3 or (op >> 26 == 0 and op & 63 == 9)


def is_jump(op):
    kind, rs, _ = fields(op)
    return 1 <= kind <= 7 or 20 <= kind <= 23 or (kind == 17 and rs == 8) or (kind == 0 and op & 63 in (8, 9))


def is_quiet(words):
    """Code that neither uses the stack or a saved register nor calls
    anything. What those registers hold meanwhile is lost on everyone."""
    inside = range(len(words))
    for i, op in enumerate(words):
        kind, rs, rt = fields(op)
        used = {rs, rt}
        if kind == 0:
            if op & 63 == 8 and rs == 31:
                continue
            used.add(op >> 11 & 31)
        elif kind == 1:
            used = {rs}
            if rt & 16:  # bltzal, bgezal
                return False
        elif kind == 2:
            continue  # derive.py allows it only inside the function
        elif kind == 15:
            used = {rt}
        elif kind == 17:
            used = {rt} if rs in (0, 2, 4, 6) else set()
        elif kind in (49, 53, 57, 61):
            used = {rs}
        if is_call(op) or op & 63 == 8 and kind == 0 or used & {*range(16, 24), 29, 30, 31}:
            return False
        if is_jump(op) and kind and i + 1 + signed(op, 16) not in inside:
            return False
    return True


def writes_nothing(words):
    """Code that calls nothing and stores only to its own frame."""
    return not any(is_call(op) or op >> 26 == 0 and op & 63 == 8 and op >> 21 & 31 != 31 or
                   op >> 26 >= 40 and op >> 26 not in (47, 49, 53) and op >> 21 & 31 != 29 for op in words)


def kind_of(point):
    """The letter of a point such as `b3/x1`, `x6?y3=5` or `b3|b7`."""
    return point.split("?")[0].split("/")[-1][0]


# In order of preference: values that mean something in the source first.
VALUE_RANK = {"y": 0, "c": 1, "l": 2, "r": 2, "x": 0, "p": 0, "v": 3, "w": 3, "t": 4, "a": 5}
POINT_RANK = {"x": 0, "c": 1, "b": 2, "s": 3, "e": 4}
CONSTANT_RANK = {"e": 0, "b": 1, "c": 2, "s": 3, "x": 4}

# placed: the native locals already lie where the original has them.
Run = collections.namedtuple("Run", "number original native odd placed", defaults=[False])
Definition = collections.namedtuple("Definition", "stretch value registers count order")
Choice = collections.namedtuple("Choice", "score point text")
Call = collections.namedtuple("Call", "events original native original_frame native_frame")


def read_log(path):
    """(function index, runs) for each function in one output of generate.c or play.c."""
    words, at = np.fromfile(path, dtype="<u4"), 0
    while at < len(words):
        if words[at] != MAGIC:
            raise ValueError(f"{path}: not a log at word {at}")
        index, count = int(words[at + 1]), int(words[at + 2])
        at += 6
        runs = []
        for _ in range(count):
            number, a, b, _, differs = (int(x) for x in words[at:at + 5])
            at += 5
            runs.append(Run(number, words[at:at + a], words[at + a:at + a + b], bool(differs)))
            at += a + b
        yield index, runs


def paired(function, run):
    """In a play both machines count activations. If they once count
    differently, they log different calls: compare the arguments."""
    kinds = function["params"]
    if kinds[:1] in (["f32"], ["f64"]) or any(k in ("f64", "s64", "u64") for k in kinds[:4]):
        return True
    waiting = {i: int(name[1:]) for i, (name, _, _) in enumerate(function["points"], 1) if re.fullmatch(r"p\d", name)}
    for at in range(0, min(len(run.native) - 1, 400), 2):
        if run.native[at] >> 24 != 1:
            break
        k = waiting.pop(int(run.native[at] & 0xFFFFFF), None)
        if k is None or k > 3:
            continue
        mask = {"s16": 0xFFFF, "u16": 0xFFFF, "s8": 0xFF, "u8": 0xFF}.get(kinds[k], WORD)
        if (int(run.native[at + 1]) ^ int(run.original[5 + k])) & mask:
            return False
    return True


class Code:
    """The original's instructions and its frame."""

    def __init__(self, words, start):
        self.words, self.start = list(words), start
        self.size = len(words)
        self.frame = next((-signed(op, 16) for op in words if op >> 16 == 0x27BD and op & 0x8000), 0)
        self._find_saves(words)
        self.leaf = not any(map(is_call, words))
        self.leaders = collections.defaultdict(list)  # {branch target: branches}
        for i, op in enumerate(words):
            kind, rs, _ = fields(op)
            if kind in (1, 4, 5, 6, 7, 20, 21, 22, 23) or (kind == 17 and rs == 8):
                self.leaders[i + 1 + signed(op, 16)].append(i)
            elif kind == 2:
                self.leaders[((op & 0x3FFFFFF) << 2 | 0x80000000) - start >> 2].append(i)
        # What sets a register or stack word: {instruction: register or (offset, width)}
        self.target = {}
        for i, op in enumerate(words):
            kind, base, reg = fields(op)
            to = destination(op)
            if to in SAVED and not (kind == 35 and base == 29 and self.saves.get(reg) == signed(op, 16)):
                self.target[i] = to
            elif kind in WIDTH and base == 29 and i not in self.on_entry:
                self.target[i] = (signed(op, 16), WIDTH[kind])
        self.address, self.supplier = {}, {}  # of the copies that split() makes

    def _find_saves(self, words):
        """The caller's registers: stored before anything sets them, and
        loaded again. Those before the first branch are always stored."""
        self.saves, self.on_entry = {}, set()
        restored = {(op >> 16 & 31, signed(op, 16)) for op in words if op >> 21 == 35 << 5 | 29}
        changed, branched = set(), False
        for i, op in enumerate(words):
            kind, base, reg = fields(op)
            place = reg, signed(op, 16)
            if kind == 43 and base == 29 and reg in (*SAVED, 31) and reg not in changed and place in restored:
                if reg not in self.saves:
                    self.saves[reg] = place[1]
                    if not branched:
                        self.on_entry.add(i)
            changed.add(31 if is_call(op) else destination(op))
            branched |= i > 0 and is_jump(words[i - 1])

    def before(self, at, limit):
        """Instructions that must have run just before this one, last first."""
        for _ in range(limit):
            if at in self.leaders:
                # A block with a single way in continues the branch's block.
                behind = self.words[at - 2] if at > 1 else 0
                closed = behind >> 26 == 2 or behind >> 16 == 0x1000 or (behind >> 26 == 0 and behind & 63 == 8)
                if len(self.leaders[at]) > 1 or not closed:
                    return
                at = self.leaders[at][0] + 2
            at -= 1
            if at < 0:
                return
            yield at

    def split(self, at, supplier):
        """A copy of a move that stands for one source of its value."""
        copy = len(self.words)
        self.words.append(self.words[at])
        self.address[copy], self.supplier[copy] = at, supplier
        self.target[copy] = self.target[at]
        return copy

    def where(self, at):
        if isinstance(at, tuple):
            return max(map(self.where, at))
        return self.address.get(at, at)

    def moved(self, at):
        """The register that a move or store copies, else 0."""
        kind, rs, rt = fields(self.words[at])
        if kind in WIDTH:
            return rt if kind != 57 else 0
        if kind == 0 and self.words[at] & 63 in MOVES:
            return rs if not rt else rt if not rs else 0
        return 0

    def magnitude(self, at):
        """Whether the last branch before an instruction compares sizes."""
        for q in range(at - 1, max(at - 12, 0), -1):
            kind, rs, rt = fields(self.words[q])
            if kind in (1, 6, 7, 22, 23):
                return True
            if kind in (4, 5, 20, 21):
                made = [w for w in self.words[max(q - 4, 0):q] if (w >> 11 & 31) == rs and w >> 26 == 0 and w & 63 in (42, 43)
                        or w >> 26 in (10, 11) and (w >> 16 & 31) == rs]
                return not rt and bool(made)
        return False

    def constant(self, at):
        """The instruction always gives the same value."""
        if at in self.supplier:
            return self.words[at] >> 26 != 57 and self.supplier[at] >= 0 and self.constant(self.supplier[at])
        kind, rs, rt = fields(self.words[at])
        move = kind == 0 and self.words[at] & 63 in MOVES

        def held(reg):
            for q in range(at - 1, max(-1, at - 40), -1):
                if destination(self.words[q]) == reg:
                    return self.constant(q)
                if reg < 16 and self.words[q] >> 26 == 3 and q < at - 1:  # not the call whose delay slot this is
                    return False
            return False

        if kind in WIDTH:
            return kind != 57 and (rt == 0 or held(rt))
        if move and rt == 0:
            return not rs or held(rs)
        if kind == 15 or (kind in (9, 13) and rs == 0):
            return True
        if kind in (9, 13):
            for q in range(at - 1, max(-1, at - 40), -1):
                op = self.words[q]
                if destination(op) == rs:
                    return op >> 26 == 15 or (op >> 26 in (9, 13) and op >> 21 & 31 == 0)
        return False

    def shadowed(self, at):
        """Something always sets the register again before anything can see this value."""
        reg, store = destination(self.words[at]), self.words[at] >> 26 in WIDTH
        at = self.where(at)
        if store or (at and is_jump(self.words[at - 1])):
            return False
        for q in range(at + 1, min(self.size, at + 30)):
            op = self.words[q]
            if destination(op) == reg:
                return True
            if is_jump(op):
                kind, _, rt = fields(op)
                likely = kind in (17, 20, 21, 22, 23) or (kind == 1 and rt & 2)
                return q + 1 < self.size and destination(self.words[q + 1]) == reg and not likely
        return False


def newest_of(definitions):
    """The last definition of each stretch, with the number of all of them."""
    newest = {}
    for d in definitions:
        old = newest.get(d.stretch)
        count = d.count + (old.count if old else 0)
        newest[d.stretch] = (d if not old or d.order > old.order else old)._replace(count=count)
    return [newest[i] for i in sorted(newest)]


class Trace:
    """All logs of one function, as arrays over points and stretches."""

    def __init__(self, function, code, runs):
        self.function, self.code = function, code
        self.names = [""] + [name for name, _, _ in function["points"]]
        self.place = {name: i for i, name in enumerate(self.names)}
        self.definitions = collections.defaultdict(list)  # {instruction: [Definition]}, the last of each stretch
        self.calls, self.differing = [], 0
        self.run_of, self.ends = [], []  # per stretch: where its run and where itself begins and ends
        self.entry_sp, self.under, self.start, entries = {}, {}, {}, {}
        self.runs = list(runs)
        self.placed = set()  # runs whose native frame says nothing about where the slots go
        events = collections.defaultdict(lambda: ([], [], []))  # {point: (positions, values, stretches)}
        position = 0
        by_source = collections.defaultdict(list)
        for run in runs:
            first = position
            entries[first] = [int(run.original[1 + r]) for r in SAVED]
            self.entry_sp[first] = int(run.original[30])
            if run.placed:
                self.placed.add(first)
            self.start[first] = {r: int(run.original[1 + r]) for r in (*range(1, 16), 31)}
            for call, last in self._stretches(run, first):
                for order, ((at, source), (value, registers, count)) in enumerate(last.items()):
                    by_source[at, source].append(Definition(len(self.calls), value, registers, count, order))
                for point, value in call.events:
                    for column, x in zip(events[point], (position, value, len(self.calls))):
                        column.append(x)
                    position += 1
                self.calls.append(call)
                self.run_of.append(first)
                self.ends.append(position)
        self._split_moves(by_source)
        self.count = len(self.calls)
        self.run_of = np.array(self.run_of, dtype=np.int64)
        self.ends = np.array(self.ends, dtype=np.int64)
        self.sp = np.array([self.entry_sp[int(r)] for r in self.run_of], dtype=np.int64)
        self.returning = np.array([c.original[0] == 1 for c in self.calls], dtype=bool)
        self.framed = np.array([len(c.original_frame) > 0 for c in self.calls], dtype=bool)
        self.left = np.array([c.original[6:15] for c in self.calls], dtype=np.int64).reshape(self.count, 9)
        self.entry = np.array([entries[int(r)] for r in self.run_of], dtype=np.int64).reshape(self.count, 9)
        self.at, self.values, self.stretches = {}, {}, {}
        for point, columns in events.items():
            self.at[point], self.values[point], self.stretches[point] = (np.array(c, dtype=np.int64) for c in columns)
        self._cells()
        shape = (len(self.names), self.count)
        self.fires, self.times = np.zeros(shape, bool), np.zeros(shape, np.int32)
        self.last = np.full(shape, MISSING, np.int64)
        for point in events:
            self._count(point)
        self._join_calls()

    def _stretches(self, run, first):
        original, native = run.original.tolist(), run.native.tolist()
        code, registers, writer = self.code, original[1:33], {}
        moves = {at: code.moved(at) for at in code.target}
        i, j, called = 33, 0, 0
        if i < len(original) and original[i] >> 24 == 4:
            n = original[i] & 0xFFFFFF
            self.under[first] = original[i + 1:i + 1 + n]
            i += 1 + n
        recorded = self.entry_sp[first] != GENERATED_SP
        while True:
            last, events = {}, []
            while i < len(original) and original[i] >> 24 == 1:
                at, value = original[i] & 0xFFFFFF, original[i + 1]
                op = code.words[at]
                if at in code.target:
                    key = at, writer.get(moves[at], MISSING) if moves[at] else None
                    before = last.pop(key, None)
                    seen = value & MASK[code.target[at][1]] if isinstance(code.target[at], tuple) else value
                    last[key] = seen, registers[:], (before[2] if before else 0) + 1
                to = destination(op)
                if to:
                    registers[to], writer[to] = value, at
                if is_call(op):
                    called = at
                i += 2
            while j < len(native) and native[j] >> 24 == 1:
                events.append((native[j] & 0xFFFFFF, native[j + 1]))
                j += 2
            if i >= len(original) or j >= len(native):
                return
            a, result, n = original[i + 1:i + 17], original[i + 17:i + 19], original[i + 19]
            frame = original[i + 20:i + 20 + n]
            i += 20 + n
            b, n = native[j + 1:j + 17], native[j + 19]
            native_frame = native[j + 20:j + 20 + n]
            j += 20 + n
            if recorded and a[15] == HOST_RETURN:
                # The host serves the callee, and the watcher saw what comes after it.
                a[15], a[0], frame = code.start + 4 * (called + 2), b[0], []
            if b[0] and a[0] != b[0] and not (recorded and a[0] == a[15]):
                self.differing += 1
                return
            yield Call(events, a, b, frame, native_frame), last
            registers[1:16] = [CLOBBERED] * 15
            registers[2:4] = result
            writer[2] = writer[3] = -2 - (a[15] & 0xFFFFFF)

    def _split_moves(self, by_source):
        """A move or store takes its value from whichever instruction ran
        last: give each such source a definition of its own."""
        sources = collections.defaultdict(list)
        for at, source in by_source:
            sources[at].append(source)
        for at, found in sources.items():
            if len(found) == 1:
                self.definitions[at] = by_source[at, found[0]]
                continue
            if len(found) > 4 and self.code.moved(at) in SAVED:  # a switch: name the register, not every case
                self.definitions[at] = newest_of(d for source in found for d in by_source[at, source])
                continue
            for source in sorted(found):
                self.definitions[self.code.split(at, source)] = by_source[at, source]
            del self.code.target[at]

    def _cells(self):
        """{name: (positions, values)} of points with a value and of locals."""
        self.local, self.cells = [""], {}
        writes = collections.defaultdict(list)
        for point, (name, local, kind) in enumerate(self.function["points"], 1):
            self.local.append(local)
            if point not in self.at:
                continue
            if kind_of(name) not in "sbe" and kind != "void":
                self.cells[name] = self.at[point], self.values[point]
            if local:
                writes[local].append(point)
        for local, points in writes.items():
            at = np.concatenate([self.at[p] for p in points])
            order = np.argsort(at)
            self.cells[local] = at[order], np.concatenate([self.values[p] for p in points])[order]
        self.cell_names = list(self.cells)
        columns = [self.cells[c] for c in self.cell_names] or [(np.zeros(0, np.int64),) * 2]
        self._keys = np.concatenate([at + (i << 40) for i, (at, _) in enumerate(columns)])
        self._values = np.concatenate([values for _, values in columns])

    def _count(self, point):
        self.fires[point, self.stretches[point]] = True
        self.last[point, self.stretches[point]] = self.at[point]
        np.add.at(self.times[point], self.stretches[point], 1)

    def add_point(self, name, at, stretches, values):
        point = len(self.names)
        self.names.append(name)
        self.local.append("")
        self.at[point], self.stretches[point], self.values[point] = at, stretches, values
        self.fires = np.vstack([self.fires, np.zeros((1, self.count), bool)])
        self.times = np.vstack([self.times, np.zeros((1, self.count), np.int32)])
        self.last = np.vstack([self.last, np.full((1, self.count), MISSING, np.int64)])
        self._count(point)
        return point

    def _join_calls(self):
        """The compiler merges equal calls: one call of the original can be
        several of the source's. `b3|b7` stands for either."""
        places = collections.defaultdict(set)
        for call in self.calls:
            if call.events and call.original[0] != 1 and kind_of(self.names[call.events[-1][0]]) == "b":
                places[call.original[15]].add(call.events[-1][0])
        for points in places.values():
            if len(points) > 1:
                points = sorted(points)
                at, stretches, values = (np.concatenate([x[p] for p in points]) for x in (self.at, self.stretches, self.values))
                order = np.argsort(at)
                self.add_point("|".join(self.names[p] for p in points), at[order], stretches[order], values[order])

    def cell(self, name, at, runs):
        """The cell's value at each position, MISSING where its run has not set it yet."""
        where, values = self.cells[name]
        i = np.searchsorted(where, at, "right") - 1
        some = np.where(i >= 0, i, 0)
        return np.where((i >= 0) & (where[some] >= runs), values[some], MISSING)

    def table(self, at, runs):
        """cell() for all cells at once."""
        n = len(self.cell_names)
        if not n:
            return np.zeros((0, len(at)), np.int64)
        base = np.arange(n, dtype=np.int64)[:, None] << 40
        i = np.searchsorted(self._keys, (base + at[None, :]).ravel(), "right").reshape(n, -1) - 1
        some = np.where(i >= 0, i, 0)
        return np.where((i >= 0) & (self._keys[some] >= base + runs[None, :]), self._values[some], MISSING)


def arguments_of(text):
    parts, depth, part = [], 0, ""
    for ch in text + ",":
        if ch == "," and depth == 0:
            parts.append(part)
            part = ""
            continue
        depth += (ch == "(") - (ch == ")")
        part += ch
    return parts


OPERATION = {
    "add": lambda a, b: a + b & WORD, "sub": lambda a, b: a - b & WORD, "mul": lambda a, b: a * b & WORD,
    "and": lambda a, b: a & b, "or": lambda a, b: a | b, "xor": lambda a, b: a ^ b, "nor": lambda a, b: ~(a | b) & WORD,
    "sll": lambda a, b: a << (b & 31) & WORD, "srl": lambda a, b: a >> (b & 31),
    "sra": lambda a, b: signed_array(a) >> (b & 31) & WORD,
    "slt": lambda a, b: (signed_array(a) < signed_array(b)).astype(np.int64),
    "sltu": lambda a, b: (a < b).astype(np.int64),
}


class Solver:
    """Chooses rules. A rule is (instruction or instructions of the
    original, point, expression)."""

    def __init__(self, trace):
        self.trace, self.code = trace, trace.code
        self.solved, self.banned, self.deep = {}, set(), set()
        self.used = {to for to in self.code.target.values() if isinstance(to, int)}
        self.entry_points = {p for p, n in enumerate(trace.names) if re.fullmatch(r"e|p\d+", n)}
        self.owner = 0

    # What each target must hold

    def wanted(self, to):
        t = self.trace
        if isinstance(to, int):
            return t.left[:, SAVED.index(to)], WORD
        offset, width = to
        shift, i = (4 - width - (offset & 3)) * 8, offset // 4
        return np.array([c.original_frame[i] >> shift & MASK[width] if i < len(c.original_frame) else 0
                         for c in t.calls], dtype=np.int64), MASK[width]

    def on_entry(self, to):
        t = self.trace
        if isinstance(to, int):
            return t.entry[:, SAVED.index(to)]
        offset, width = to
        if offset >= self.code.frame:
            return np.full(t.count, MISSING, np.int64)
        filled = 0xA5000000 | (GENERATED_SP - self.code.frame + (offset & ~3) & 0xFFFF)  # by generate.c
        i = offset // 4
        under = [filled if sp == GENERATED_SP else t.under[int(run)][i] if i < len(t.under.get(int(run), ())) else MISSING
                 for sp, run in zip(t.sp, t.run_of)]
        words = np.array(under, dtype=np.int64)
        return np.where(words < 0, MISSING, words >> (4 - width - (offset & 3)) * 8 & MASK[width])

    def written_here(self, instructions, to):
        """What a stack word would hold if only this function wrote it."""
        out, newest = self.on_entry(to).copy(), {}
        for at in instructions:
            for d in self.trace.definitions.get(at, ()):
                if d.stretch not in newest or d.order > newest[d.stretch].order:
                    newest[d.stretch] = d
        current, run = MISSING, None
        for i in range(self.trace.count):
            if self.trace.run_of[i] != run:
                run, current = self.trace.run_of[i], MISSING
            if i in newest:
                current = newest[i].value
            if current >= 0:
                out[i] = current
        return out

    def uncertain(self, name, point):
        """Could code reach the point without having had this value?

        If a value comes from a branch that the point isn't in, the logs may
        just lack the case in which that branch was skipped."""
        t = self.trace
        regions, places = t.function["regions"], t.place
        if name not in regions:
            return False  # a local or a parameter
        above = regions[name]
        return any(places[p] < places[name] or regions[p][:len(above)] != above
                   for p in t.names[point].split("?")[0].split("|") if p in regions)

    def fresh(self, text, point, definitions):
        """Whether the cell was always set since the call before. A register
        that calls overwrite can't come from an older one: the original has
        computed it again, from memory that may have changed."""
        t, stretches = self.trace, np.array([d.stretch for d in definitions])
        begins = np.where(stretches > 0, t.ends[stretches - 1], 0)
        for name in set(re.findall(r"[a-z][\w/]*", text)) & t.cells.keys():
            where, _ = t.cells[name]
            if (where[np.searchsorted(where, t.last[point, stretches], "right") - 1] < begins).any():
                return False
        return True

    # Expressions

    def from_values(self, point, stretches, values, mask=WORD, offsets=True, scaled=True):
        """Expressions over cells that give `values` at the point's last time in each stretch, best first."""
        t = self.trace
        at, runs, found = t.last[point, stretches], t.run_of[stretches], []
        some = np.arange(len(at))
        if len(at) > 12:  # a few from everywhere, and of different values
            some = np.union1d(np.linspace(0, len(at) - 1, 8).astype(int), np.unique(values, return_index=True)[1][:8])
        table = t.table(at[some], runs[some])
        few, known = values[some], (table >= 0).all(1)
        own = t.names[point], t.local[point]
        apart = few - (table & mask) & WORD
        for i in np.nonzero(known & (apart == apart[:, :1]).all(1))[0]:
            name = t.cell_names[i]
            x = t.cell(name, at, runs)
            if (x < 0).any():
                continue
            difference = values - (x & mask) & WORD
            if (difference != difference[0]).any():
                continue
            k = signed(int(difference[0]))
            if abs(k) > 0x20000 or (k and not offsets):
                continue
            found.append(((self.uncertain(name, point), k != 0, name not in own, VALUE_RANK[kind_of(name)], abs(k), name.count("/")),
                          name + (f"{k:+d}" if k else "")))
        if found or not scaled or mask != WORD:
            return sorted(found)
        into = values - (t.sp[stretches] - self.code.frame)
        framed = ((into >= 0) & (into < self.code.frame)).all()
        if framed and (into == into[0]).all():
            return [((False, 3), f"sp+{int(into[0])}")]
        if len(set(values[:200].tolist())) > 1:
            found = self._scaled(point, at, runs, into if framed else values, table, known, some, framed)
        return sorted(found)

    def _scaled(self, point, at, runs, values, table, known, some, framed):
        """value = cell * m + b, as for the address of an array's element."""
        t, few, out = self.trace, values[some], []
        far, index = np.argmax(table != table[:, :1], axis=1), np.arange(len(table))
        dx = signed_array(table[index, far] - table[:, 0] & WORD)
        dy = signed_array(few[far] - few[0] & WORD)
        m = np.where(dx != 0, dy // np.where(dx == 0, 1, dx), 0)
        good = known & (dx != 0) & (m * dx == dy) & (m != 0) & (m != 1) & (abs(m) <= 0x10000)
        good &= (((table - table[:, :1]) * m[:, None] - (few - few[0])) & WORD == 0).all(1)
        own = t.names[point], t.local[point]
        for name in [t.cell_names[i] for i in np.nonzero(good)[0]] if len(some) >= 8 else t.cell_names:
            x = t.cell(name, at, runs)
            other = np.nonzero(x != x[0])[0]
            if (x < 0).any() or not len(other):
                continue
            i = other[0]
            dx, dy = signed(int(x[i]) - int(x[0])), signed(int(values[i]) - int(values[0]))
            m = dy // dx
            if dy % dx or m in (0, 1) or abs(m) > 0x10000:
                continue
            b = int(values[0]) - m * int(x[0]) & WORD
            if ((x * m + b & WORD) != values).any():
                continue
            text = f"mul({name},#{m & WORD:X})"
            out.append(((self.uncertain(name, point), 2, name not in own, VALUE_RANK[kind_of(name)], abs(m), name.count("/")),
                        f"add({text},sp+{b})" if framed else f"add({text},#{b:X})" if b else text))
        return out

    def expression(self, point, op, stretches, values, mask, offsets):
        found = self.from_values(point, stretches, values, mask, offsets)
        alike = (values == values[0]).all()
        if found:
            # few equal values prove little, and an offset from one proves nothing
            return found[0] if not alike or len(stretches) <= 3 or not found[0][0][1] else None
        kind = op >> 26
        if kind not in (32, 33, 36, 37):
            return None
        # part of a word that the native load reads whole
        bits = 16 if kind & 1 else 8
        low = (1 << bits) - 1
        found = self.from_values(point, stretches, values & low, low, scaled=False)
        if not found:
            return None
        score, text = found[0]
        extended = f"and({text},#{low:X})" if kind >= 36 else f"sra(sll({text},#{32 - bits:X}),#{32 - bits:X})"
        return (score[0], 1, *score[2:]), extended

    def computations(self, point, at, definitions):
        """The original's own computation in up to two forms, and whether each uses an uncertain value."""
        out = {}
        for self.through in (False, True):
            self.guessed = False
            text = self.as_computed(point, at, definitions)
            if text:
                out.setdefault(text, self.guessed)
        return out.items()

    def as_computed(self, point, at, definitions, depth=0):
        """The original's own computation, with registers that it still holds
        at the point and native values for the others."""
        code = self.code
        if at in code.supplier:
            source, place = code.supplier[at], code.address[at]
            if source < 0:
                return None
            gone = {destination(code.words[x]) for x in range(source, place)} if source < place else {*range(16), 24, 25}
            return self.as_computed(point, source, forget(definitions, gone), depth + 1)
        op = code.words[at]
        kind, rs, rt = fields(op)

        def value(reg):
            return self._register(point, at, reg, definitions, depth)

        if kind in WIDTH:
            return None if kind == 57 else value(rt)
        if kind == 15:
            return f"#{(op & 0xFFFF) << 16:X}"
        if kind == 9 and rs == 29:
            return f"sp+{signed(op, 16)}"
        if kind == 0 and op & 63 in REGISTER:
            name = REGISTER[op & 63]
            if op & 63 < 4:
                b = value(rt)
                return b and f"{name}({b},#{op >> 6 & 31:X})"
            a, b = value(rs), value(rt)
            if not a or not b:
                return None
            if op & 63 in MOVES and "#0" in (a, b):
                return a if b == "#0" else b
            return f"{name}({b},and({a},#1F))" if op & 63 in (4, 6, 7) else f"{name}({a},{b})"
        if kind in IMMEDIATE or kind in LOADS:
            a = value(rs)
            if not a:
                return None
            i = op & 0xFFFF if kind in (12, 13, 14) else signed(op, 16) & WORD
            return f"{IMMEDIATE[kind]}({a},#{i:X})" if kind in IMMEDIATE else f"{LOADS[kind]}(add({a},#{i:X}))"
        return None

    def _register(self, point, at, reg, definitions, depth):
        """What `reg` holds just before the instruction."""
        code, words, place = self.code, self.code.words, self.code.where(at)
        if reg == 0:
            return "#0"
        if reg == 31:
            return "$31"  # native calls set it too

        def computed(q):
            gone = {destination(words[x]) for x in range(q, at)}
            return self.as_computed(point, q, forget(definitions, gone), depth + 1)

        if reg in self.used:
            if depth < 5:
                # Set right before and again right after: no rule stores that value.
                for q in range(at - 1, max(-1, at - 30), -1):
                    if q + 1 in code.leaders or (q and is_jump(words[q - 1])) or is_jump(words[q]):
                        break
                    if destination(words[q]) == reg:
                        plain = words[q] >> 26 in (15, *LOADS)
                        text = computed(q) if code.shadowed(q) and (plain or self.through) else None
                        if text:
                            return text
                        break
            if reg != self.owner or self.same_times:
                return f"${reg}"
        values = [d.registers[reg] for d in definitions]
        if None not in values and CLOBBERED not in values and len(set(values)) > 1:
            found = self.from_values(point, np.array([d.stretch for d in definitions]), np.array(values, dtype=np.int64))
            if found and not found[0][0][0] and self.fresh(found[0][1], point, definitions):
                return found[0][1]
        else:
            found = []
        if reg == 29:
            return "sp+0"
        if 4 <= reg < 8 and depth < 3 and point in self.entry_points and at not in code.supplier:
            # an argument, still as the caller left it
            if not any(destination(words[q]) == reg or is_jump(words[q]) for q in range(place)):
                return f"${reg}"
        path = set()
        for q in code.before(at, 14) if depth < 5 and at not in code.supplier else ():
            if q == place - 1 and is_call(words[q]):  # this is its delay slot
                continue
            path.add(destination(words[q]))
            if destination(words[q]) == reg:
                text = self.as_computed(point, q, forget(definitions, path), depth + 1)
                if text:
                    return text
                break
            if is_call(words[q]) or (words[q] >> 26 == 0 and words[q] & 63 == 8):
                break
        if found:
            self.guessed = True
            return found[0][1]
        return None

    # Candidates for one instruction

    def merged(self, instructions):
        """Several instructions seen as one definition."""
        key = tuple(instructions)
        if key not in self.trace.definitions:
            self.trace.definitions[key] = newest_of(d for at in key for d in self.trace.definitions.get(at, ()))
        return key

    def candidates(self, at):
        """Ways to give what the definition gives, best first. None if it never ran."""
        if at in self.solved:
            return self.solved[at]
        t, definitions = self.trace, self.trace.definitions.get(at)
        if not definitions:
            return None
        one = at[0] if isinstance(at, tuple) else at
        op, joined = self.code.words[one], isinstance(at, tuple)
        kind, rs, rt = fields(op)
        stretches = np.array([d.stretch for d in definitions])
        values = np.array([d.value for d in definitions], dtype=np.int64)
        where, times = np.zeros(t.count, bool), np.zeros(t.count, np.int32)
        where[stretches], times[stretches] = True, [d.count for d in definitions]
        differ, missed = (t.fires != where).sum(1), (where & ~t.fires).sum(1)
        distinct = len(set(values.tolist()))
        arithmetic = kind == 9 or (kind == 0 and op & 63 in (33, 35)) or kind in WIDTH or joined
        offsets = arithmetic and (distinct > 3 or kind == 9)
        constant = not joined and self.code.constant(one) and distinct == 1
        # copies of one step such as `i++` are that step wherever they stand
        step = not joined or (kind == 9 and rs == rt and all(self.code.words[q] == op for q in at))
        mask = MASK[WIDTH[kind]] if kind in WIDTH else WORD
        self.owner = self.code.target.get(one)
        out, enough = [], 40

        def rank(point, table):
            return table.get(kind_of(t.names[point]), 5)

        def search(points):
            tried = taken = 0
            for point in points[:400]:
                extra = int((t.fires[point] & ~where).sum())
                if constant:
                    found = (False, 0), f"#{int(values[0]):X}"
                elif kind == 9 and rs == 29:
                    found = (False, 0), f"sp+{signed(op, 16)}"
                else:
                    found = self.expression(point, op, stretches, values, mask, offsets)
                    if not extra and tried < 24 and step:
                        self.same_times = (t.times[point] == times).all()
                        for text, guessed in self.computations(point, one, definitions):
                            tried += 1
                            if found:
                                out.append(Choice((0, 0, (guessed, 9), rank(point, POINT_RANK), point), point, text))
                            else:
                                found = (guessed, 9), text
                    if not found:
                        continue
                order = rank(point, CONSTANT_RANK if constant else POINT_RANK)
                out.append(Choice((extra > 0, extra, found[0], order, point), point, found[1]))
                taken += 1
                if taken >= enough:
                    break

        points = [int(p) for p in np.argsort(differ + missed * 1000, kind="stable")
                  if p and not missed[p] and t.fires[p].any()]
        if constant:
            # It fits everywhere. Take some points of every kind.
            alike = collections.defaultdict(list)
            for point in points[:400]:
                alike[t.fires[point].tobytes()].append(point)
            points = [p for same in alike.values() for p in same[::-(-len(same) // 6)]]
        search(points)
        if step and not constant:
            # What it reads may be set only later in the stretch.
            exact = [p for p in points if (t.fires[p] == where).all()]
            for point in exact[::-(-len(exact) // 16)] if exact else ():
                self.same_times = (t.times[point] == times).all()
                for text, guessed in self.computations(point, one, definitions):
                    if not any(c.point == point and c.text == text for c in out):
                        out.append(Choice((0, 0, (guessed, 9), rank(point, POINT_RANK), point), point, text))
        if not any(c.score[0] == 0 for c in out):
            # None is reached in just these stretches. Give the nearest ones a condition.
            near = [c.point for c in sorted(out, key=lambda c: c.score)[:12]] + points[:25]
            old = len(t.names)
            self.add_conditions(where, [p for p in dict.fromkeys(near) if not set("?|") & set(t.names[p])],
                                self.code.magnitude(one))
            search(range(old, len(t.names)))
            if not any(c.score[0] == 0 for c in out):
                old = len(t.names)
                self.add_orders(where, [p for p in dict.fromkeys(near) if not set("?|") & set(t.names[p])])
                search(range(old, len(t.names)))
        self.solved[at] = [self.guarded(c, where) for c in sorted(out, key=lambda c: c.score)[:enough + 24]]
        return self.solved[at]

    def guarded(self, choice, where):
        """The choice, but only once the cells it reads have been set."""
        t, (score, point, text) = self.trace, choice
        name = t.names[point]
        names = [c for c in re.findall(r"(?<![#$\w])(?:\w+/)*[a-z]\d+\b", text) if c in t.cells]
        if not names or set("?|") & set(name) or not (t.fires[point] & ~where).any():
            return choice
        at, stretches = t.at[point], t.stretches[point]
        for cell in dict.fromkeys(names):
            ready = t.cell(cell, at, t.run_of[stretches]) >= 0
            if ready.all():
                continue
            label = f"{name}?{cell}"
            if label not in t.names:
                t.add_point(label, at[ready], stretches[ready], t.values[point][ready])
            guard = t.names.index(label)
            return Choice(score, guard, text) if t.fires[guard][where].all() else choice
        return choice

    def add_conditions(self, where, points, magnitude=False):
        """Points with a test of a cell that holds in exactly the given stretches.
        After a comparison of sizes, the one value seen on the other side says
        little about the rest."""
        t = self.trace
        wanted, first, made = int(where.sum()), int(np.argmax(where)), 0
        for point in points:
            at, stretches = t.at[point], t.stretches[point]
            runs, inside = t.run_of[stretches], where[stretches]
            early = np.nonzero(stretches == first)[0][:12]
            for name in t.cells:
                start = t.cell(name, at[early], runs[early])
                if (start < 0).any():
                    continue
                x = t.cell(name, at, runs)
                outside = np.unique(x[~inside])
                tests = [("=", int(v)) for v in np.unique(start)[:6] if telling(int(v))] + [("!", 0), (">", 0), ("<", 0)]
                if len(outside) == 1 and 0 < outside[0] < 0x10000 and not magnitude:
                    tests.append(("!", int(outside[0])))
                for test, k in tests:
                    holds = {"=": x == k, "!": (x != k) & (x >= 0), ">": (x > 0) & (x < 1 << 31), "<": x >= 1 << 31}[test]
                    label = f"{t.names[point]}?{name}{test}{k:X}"
                    if not holds.any() or not inside[holds].all() or label in t.names:
                        continue
                    if len(np.unique(stretches[holds])) != wanted:
                        continue
                    t.add_point(label, at[holds], stretches[holds], t.values[point][holds])
                    made += 1
                    if made >= 12:
                        return

    def add_orders(self, where, points):
        """Points with a test of which of two others came last, `x4@x6` for
        x4 after x6. The compiler tests a loop's condition apart from the loop
        the first time, so one point of the source is several places in the
        original, and only the way there tells which."""
        t, made = self.trace, 0
        plain = [p for p in t.at if not set("?|") & set(t.names[p]) and kind_of(t.names[p]) in "xcbsp"]
        plain.sort(key=lambda p: (POINT_RANK.get(kind_of(t.names[p]), 5), p))
        for point in points[:8]:
            at, stretches = t.at[point], t.stretches[point]
            runs, inside = t.run_of[stretches], where[stretches]
            if inside.all() or not inside.any():
                continue
            others = [p for p in plain if p != point]
            newest = np.empty((len(others), len(at)), np.int64)
            for row, p in enumerate(others):
                i = np.searchsorted(t.at[p], at, "right") - 1
                some = np.where(i >= 0, i, 0)
                newest[row] = np.where((i >= 0) & (t.at[p][some] >= runs), t.at[p][some], MISSING)
            for row, p in enumerate(others):
                after = newest[row] > newest
                for other in np.nonzero((after == inside).all(1))[0][:2]:
                    label = f"{t.names[point]}?{t.names[p]}@{t.names[others[other]]}"
                    if label not in t.names:
                        t.add_point(label, at[inside], stretches[inside], t.values[point][inside])
                        made += 1
                if made >= 12:
                    return

    def allowed(self, at):
        found = self.candidates(at)
        return found and [c for c in found if (at, c.point, c.text) not in self.banned]

    # All instructions that set one register or stack word

    def evaluate(self, at, point, text):
        """The rule's value each time. UNKNOWN where it is missing. Registers
        and memory are what the original's instruction read."""
        t = self.trace
        stretches = t.stretches[point]
        if "$" in text or re.search(r"\bl[bhw]u?\(", text):
            given = {d.stretch: d.value for d in t.definitions[at]}
            return np.array([given.get(int(i), UNKNOWN) for i in stretches], dtype=np.int64)
        return self._evaluate(text, t.at[point], t.run_of[stretches], stretches)

    def _evaluate(self, text, at, runs, stretches, registers=None):
        match = re.fullmatch(r"(\w+)\((.*)\)", text)
        if match:
            a, b = (self._evaluate(part, at, runs, stretches, registers) for part in arguments_of(match[2]))
            return np.where((a < 0) | (b < 0), UNKNOWN, OPERATION[match[1]](a, b))
        if text[0] == "$":
            return registers[int(text[1:])]
        if text[0] == "#":
            return np.full(len(at), int(text[1:], 16), np.int64)
        if text.startswith("sp+"):
            return self.trace.sp[stretches] - self.code.frame + int(text[3:])
        name, offset = re.fullmatch(r"([^+-]+)([+-]\d+)?", text).groups()
        x = self.trace.cell(name, at, runs)
        return np.where(x < 0, 0, x) + int(offset or 0) & WORD  # native code starts with 0 in every cell

    def simulate(self, rules):
        """What the rules leave at the end of each stretch, MISSING before the first."""
        t = self.trace
        if not rules:
            return np.full(t.count, MISSING, np.int64)
        at = np.concatenate([t.at[p] for _, p, _ in rules])
        values = np.concatenate([self.evaluate(*rule) for rule in rules])
        order = np.lexsort((np.concatenate([np.full(len(t.at[p]), i) for i, (_, p, _) in enumerate(rules)]), at))
        at, values = at[order], values[order]
        i = np.searchsorted(at, t.ends, "left") - 1
        some = np.where(i >= 0, i, 0)
        return np.where((i >= 0) & (at[some] >= t.run_of), values[some], MISSING)

    def fit(self, to):
        """(stretches that the rules get wrong, rules, instructions without a rule)."""
        t, code = self.trace, self.code
        every = [at for at, k in code.target.items() if k == to]
        every.sort(key=lambda at: (code.where(at), at))
        wanted, mask = self.wanted(to)
        instructions = [at for at in every if to in self.deep or not code.shadowed(at)]
        choices, missing = self._steps(instructions, to), []
        for at in instructions:
            found = self.allowed(at)
            if found is None:
                missing.append((at, "never ran"))
                continue
            if any(isinstance(k, tuple) and at in k for k in choices):
                continue
            if found:
                choices[at] = found
                continue
            twins = [q for q in instructions if code.words[q] == code.words[at] and t.definitions.get(q)]
            group = self.merged(twins) if len(twins) > 1 else None
            found = self.allowed(group) if group else None
            if not found:
                missing.append((at, "no rule"))
                continue
            for q in twins:
                choices.pop(q, None)
            missing = [m for m in missing if m[0] not in twins]
            choices[group] = found
        if isinstance(to, int):
            # Nothing sees a value that is always replaced before the next call.
            newest = {}
            for at in every:
                for d in t.definitions.get(at, ()):
                    if not t.returning[d.stretch] and d.order >= newest.get(d.stretch, (0, 0))[0]:
                        newest[d.stretch] = d.order, at
            seen = {at for _, at in newest.values()}
            missing = [(at, why) for at, why in missing if why == "never ran" or at in seen]
        # At the return a register is restored. A stack word counts while
        # nothing but this function has written it.
        judged = ~t.returning if isinstance(to, int) else t.framed & (self.written_here(every, to) == wanted)
        entry = self.on_entry(to)

        def cost(chosen):
            left = self.simulate([(at, choices[at][i].point, choices[at][i].text) for at, i in chosen.items()])
            now = np.where(left == MISSING, entry, left)
            return int(((now & mask != wanted) & (left != UNKNOWN) & judged).sum())

        chosen = dict.fromkeys(choices, 0)
        wrong = cost(chosen)
        for _ in range(8):
            if not wrong:
                break
            best = None
            for at in choices:
                for i in range(len(choices[at])):
                    if i != chosen[at]:
                        now = cost({**chosen, at: i})
                        if now < (best[0] if best else wrong):
                            best = now, at, i
                    if best and not best[0]:
                        break
                if best and not best[0]:
                    break
            if not best:
                best = self._swap_two(choices, chosen, wrong, cost)
                if not best:
                    break
                wrong, chosen = best
                continue
            wrong, chosen[best[1]] = best[0], best[2]
        if wrong or missing:
            wrong, chosen, missing = self._join(instructions, choices, chosen, wrong, missing, cost)
        return wrong, [(at, choices[at][i].point, choices[at][i].text) for at, i in chosen.items()], missing

    def _steps(self, instructions, to):
        """The compiler copies the `i++` of a loop to where its body ends early."""
        choices, code = {}, self.code
        steps = [at for at in instructions if isinstance(to, int) and at not in code.supplier and
                 self.trace.definitions.get(at) and code.words[at] >> 26 == 9 and
                 fields(code.words[at])[1:] == (to, to)]
        while steps:
            group = [steps.pop(0)]
            while steps and steps[0] - group[-1] <= 40 and code.words[steps[0]] == code.words[group[0]]:
                group.append(steps.pop(0))
            found = self.allowed(self.merged(group)) if len(group) > 1 else None
            found = [c for c in found or () if not c.score[0] and "?" not in self.trace.names[c.point]]
            if found:
                choices[tuple(group)] = found
        return choices

    @staticmethod
    def _swap_two(choices, chosen, wrong, cost):
        """Two places can be wrong such that neither helps alone."""
        left = 6000
        for a, b in itertools.combinations(choices, 2):
            left -= len(choices[a]) * len(choices[b])
            if left < 0:
                return None
            for i, j in itertools.product(range(len(choices[a])), range(len(choices[b]))):
                both = {**chosen, a: i, b: j}
                now = cost(both)
                if now < wrong:
                    return now, both
        return None

    def _join(self, instructions, choices, chosen, wrong, missing, cost):
        """Neighbours can be one value of the source, such as `a ? b : c`."""
        ran = [at for at in instructions if self.trace.definitions.get(at)]
        for size in (2, 3, 4):
            for i in range(len(ran) - size + 1):
                part = ran[i:i + size]
                gain = {at for at, _ in missing} & set(part)
                if self.code.where(part[-1]) - self.code.where(part[0]) > 40 or not (gain or wrong):
                    continue
                if any(isinstance(k, tuple) and set(k) & set(part) for k in choices):
                    continue
                group = self.merged(part)
                found = self.allowed(group)
                if not found:
                    continue
                removed = {at: choices.pop(at) for at in part if at in choices}
                choices[group] = found
                rest = {at: k for at, k in chosen.items() if at not in part}
                now, best = min(((cost({**rest, group: k}), k) for k in range(min(len(found), 6))))
                if now < wrong or (now == wrong and gain):
                    wrong, chosen = now, {**rest, group: best}
                    missing = [m for m in missing if m[0] not in part]
                else:
                    del choices[group]
                    choices.update(removed)
        return wrong, chosen, missing

    def stale(self, fits):
        """Rules that read a register before native code has given it what the original read there."""
        t, code, history, bad = self.trace, self.code, {}, []
        for to, (_, rules, _) in fits.items():
            if rules:
                keys = np.concatenate([t.at[point] * 65536 + code.where(at) for at, point, _ in rules])
                given = [{d.stretch: d.value for d in t.definitions[at]} for at, _, _ in rules]
                values = np.concatenate([np.array([g.get(int(i), UNKNOWN) for i in t.stretches[point]], dtype=np.int64)
                                         for g, (_, point, _) in zip(given, rules)])
                order = np.argsort(keys, kind="stable")
                history[to] = keys[order], values[order]
        for to, (_, rules, _) in fits.items():
            for at, point, text in rules:
                reads = {int(r) for r in re.findall(r"\$(\d+)", text)} & set(SAVED)
                # a loop's own steps show only at its end
                seen = [d for d in t.definitions[at] if t.fires[point, d.stretch] and
                        (t.times[point, d.stretch] == 1 or to not in reads)] if reads else []
                if not seen:
                    continue
                stretches = np.array([d.stretch for d in seen])
                now, holds = t.last[point, stretches] * 65536 + code.where(at), {}
                for reg in reads:
                    held = t.entry[stretches, SAVED.index(reg)]
                    if reg in history:
                        keys, values = history[reg]
                        i = np.searchsorted(keys, now, "left") - 1
                        some = np.where(i >= 0, i, 0)
                        held = np.where((i >= 0) & (keys[some] // 65536 >= t.run_of[stretches]), values[some], held)
                    holds[reg] = held
                if re.search(r"\bl[bhw]u?\(|\$(?!16|17|18|19|20|21|22|23|30)", text):
                    # Only the instruction itself tells what it loaded: compare what it read.
                    wrong = any(((held != np.array([d.registers[reg] for d in seen])) & (held != UNKNOWN)).any()
                                for reg, held in holds.items())
                else:
                    mask = self.wanted(to)[1]
                    gives = self._evaluate(text, t.last[point, stretches], t.run_of[stretches], stretches, holds)
                    wrong = ((gives & mask != np.array([d.value & mask for d in seen])) & (gives != UNKNOWN)).any()
                if wrong:
                    bad.append((to, at, point, text))
        return bad

    def registers(self):
        """fit() for every saved register, such that rules may read registers."""
        fits = {to: self.fit(to) for to in sorted(self.used)}

        def badness(fit):
            return (fit[0] > 0) + sum(why == "no rule" for _, why in fit[2]), fit[0]

        for to in fits:
            if badness(fits[to])[0]:
                # a loop can step a register from a value that nothing else ever sees
                self.deep.add(to)
                again = self.fit(to)
                if badness(again) < badness(fits[to]):
                    fits[to] = again
                else:
                    self.deep.discard(to)
        for _ in range(40):
            bad = self.stale(fits)
            if not bad:
                return fits, []
            early = {to for to, _, _, text in bad if f"${to}" in text and to not in self.deep}
            self.deep |= early
            self.banned |= {(at, point, text) for to, at, point, text in bad if to not in early}
            for to in {b[0] for b in bad}:
                fits[to] = self.fit(to)
        return fits, [f"${to} reads a register too early" for to, *_ in self.stale(fits)]

    def stack_word(self, to, registers):
        """fit() for a stack word, whose rules may read registers as the rules in `registers` leave them."""
        for _ in range(40):
            result = self.fit(to)
            bad = {(at, point, text) for of, at, point, text in self.stale({**registers, to: result}) if of == to}
            if not bad:
                break
            self.banned |= bad
        return result


def forget(definitions, registers):
    """Definitions without what these registers held: they have been set since."""
    return [d._replace(registers=[None if i in registers else x for i, x in enumerate(d.registers)]) for d in definitions]


def telling(value):
    """A number that a test in the source could name. Heap addresses only identify a run."""
    return value < 0x10000 or value >= 0xFFFF0000 or 0x80000000 <= value < 0x800B0000 or 0x802ECE30 <= value < 0x80310000


def call_sites(trace, function, code):
    """({point: return address}, problems, whether a call never ran)."""
    sites, problems, unseen = collections.defaultdict(set), [], False
    for call in trace.calls:
        if call.original[0] != 1 and call.events and kind_of(trace.names[call.events[-1][0]]) == "b":
            sites[trace.names[call.events[-1][0]]].add(call.original[15])
        elif call.original[0] != 1:
            problems.append("a call without a point")
    seen = {place for places in sites.values() for place in places}
    calls = [(code.start + 4 * i + 8, (op & 0x3FFFFFF) << 2 | 0x80000000 if op >> 26 == 3 else None)
             for i, op in enumerate(code.words[:code.size]) if is_call(op)]
    rest = [(back, callee) for back, callee in calls if back not in seen]
    for back, callee in rest:
        # A call that never ran still has its address if only one with its callee is left.
        points = [name for name, _, _ in function["points"] if kind_of(name) == "b" and name not in sites and
                  name not in function["inlined"] and int(function["targets"].get(name, "0"), 16) == (callee or 0)]
        if points and sum(other == callee for _, other in rest) == 1:
            sites.update((name, {back}) for name in points)
        else:
            unseen = True
    return sites, sorted(set(problems)), unseen


def split_sites(trace, solver, sites):
    """The compiler can copy a call, for example when it tests a loop's
    condition apart the first time. Rules for those calls that do not return
    to the first address of their point, and problems. Leaves one address for
    each point in `sites`."""
    rules, problems = [], []
    for name, places in list(sites.items()):
        first, *others = sorted(places)
        sites[name] = first
        point = trace.place[name]
        for back in others:
            where = np.array([c.original[15] == back and bool(c.events) and c.events[-1][0] == point for c in trace.calls])
            old = len(trace.names)
            solver.add_conditions(where, [point])
            solver.add_orders(where, [point])
            if len(trace.names) == old:
                problems.append(f"{name} returns to {len(places)} addresses")
                break
            rules.append((1 << 20, trace.names[old], "$31", f"#{back:X}"))
    return rules, problems


def stack_slots(trace, function, code):
    """The original's offset of each native slot, None for one that no call
    reveals, and problems."""
    slots, size = function["slots"], function["size"]
    found = [set() for _ in slots]

    def match(native, original, replace):
        for i, (at, length) in enumerate(slots):
            if at <= native < at + length and (replace or not found[i]):
                found[i].add(original - (native - at))

    told = [(sp, call) for sp, run, call in zip(trace.sp, trace.run_of, trace.calls) if int(run) not in trace.placed]
    for only_stack in (False, True):  # addresses passed in registers, then those passed on the stack
        for sp, call in told:
            a, b = call.original, call.native
            if only_stack:
                n = min(len(call.original_frame), len(call.native_frame), 14)
                pairs = list(zip(call.original_frame[4:n], call.native_frame[4:n]))
            else:
                pairs = list(zip(a[2:6], b[2:6])) if sp == GENERATED_SP else []
            for x, y in pairs:
                into = x - a[1]
                if 0 <= y - b[1] < size and (0 <= into < code.frame if only_stack else 0x807E0000 < x < GENERATED_SP):
                    match(y - b[1], into, not only_stack)
    whole = [c for sp, c in told if sp == GENERATED_SP and
             len(c.original_frame) * 4 == code.frame + 16 and len(c.native_frame) * 4 == size + 16]
    if slots and whole:
        _match_contents(slots, found, whole, code, size)
    problems = [f"slot {i} at {sorted(x)}" for i, x in enumerate(found) if len(x) > 1]
    places = [min(x) if len(x) == 1 else None for x in found]
    for i in range(1, len(slots) - 1):
        # Nothing shows it, but there is only one gap between its neighbors and it fits.
        if places[i] is None and not found[i] and None not in (places[i - 1], places[i + 1]):
            start = (places[i - 1] + slots[i - 1][1] + 3) & ~3
            if start + (slots[i][1] + 3 & ~3) == places[i + 1] and not _only_native(whole, slots[i][0], start, code, size):
                places[i] = start
    return places, problems


def _only_native(calls, at, place, code, size):
    """Whether native code has filled a slot at a call where the original's
    word there is still blank: then the original keeps this local in a register."""
    blank, empty = (0xA5000000 | (GENERATED_SP - of + offset & 0xFFFF) for of, offset in ((code.frame, place), (size, at)))
    return any(c.original_frame[place // 4] == blank and c.native_frame[at // 4] != empty for c in calls)


def _match_contents(slots, found, calls, code, size):
    """Place slots by their bytes in both frames."""
    original = np.array([c.original_frame for c in calls], dtype=">u4").view(np.uint8).reshape(len(calls), -1)
    native = np.array([c.native_frame for c in calls], dtype=">u4").view(np.uint8).reshape(len(calls), -1)
    filled = np.array([0xA5000000 | (GENERATED_SP - size + at & 0xFFFF) for at in range(0, size, 4)], dtype=">u4").view(np.uint8)
    placed = {i: (min(x), min(x) + slots[i][1]) for i, x in enumerate(found) if len(x) == 1}
    taken = [*placed.values()]
    top = min(code.saves.values(), default=code.frame)
    for i in sorted(range(len(slots)), key=lambda i: -slots[i][1]):
        at, length = slots[i]
        written = native[:, at:at + length] != filled[at:at + length]
        if len(found[i]) == 1 or not written.any():
            continue
        lowest = 16 if length > 4 and not code.leaf else 0
        offsets = [*range(lowest, top - length + 1, 4 if length % 4 == 0 else 2 if length % 2 == 0 else 1)]
        if length <= 4:
            offsets += range(code.frame, code.frame + 16, 4)  # a parameter's home
        same = sorted(((((original[:, o:o + length] == native[:, at:at + length]) & written).sum() / written.sum(), -o)
                       for o in offsets if not any(o < b and a < o + length for a, b in taken)), reverse=True)
        if len(same) > 1 and same[1][0] == same[0][0]:
            # Equal candidates, as for an empty string. Compilers place locals in the order of the source.
            below = max((b for j, (a, b) in placed.items() if j < i), default=lowest)
            above = min((a for j, (a, b) in placed.items() if j > i), default=top)
            between = [x for x in same if x[0] == same[0][0] and below <= -x[1] and -x[1] + length <= above]
            same = between if len(between) == 1 else same
        if same and same[0][0] > 0.97 and (len(same) == 1 or same[1][0] < same[0][0]):
            found[i].clear()
            found[i].add(-same[0][1])
            taken.append((-same[0][1], -same[0][1] + length))
            placed[i] = taken[-1]


def passed_alike(trace, solver, to):
    """An argument that native calls store in the same word by themselves,
    and at the same time."""
    i = to[0] // 4
    for call, sp, wanted, before in zip(trace.calls, trace.sp, solver.wanted(to)[0], solver.on_entry(to)):
        if i >= len(call.original_frame):
            continue
        if i >= len(call.native_frame):
            return False
        if wanted == before:  # not stored yet
            before = 0xA5000000 | (call.native[1] + to[0] & 0xFFFF) if sp == GENERATED_SP else call.native_frame[i]
        else:
            before = MISSING
        if call.native_frame[i] not in (wanted, before):
            return False
    return True


class Replay:
    """What native code with a row leaves at every call, from the events of
    a traced log. The rules run in the order and with the state that they
    have in the native build, unlike in Solver.simulate()."""

    def __init__(self, function, row):
        self.names = [""] + [name for name, _, _ in function["points"]]
        self.local = [""] + [local for _, local, _ in function["points"]]
        self.frame, self.sites, self.rules = int(row[3]), {}, collections.defaultdict(list)
        self.quiet = set(function.get("quiet", ()))
        for site in row[6].split():
            point, back = site.split("=")
            self.sites[point] = int(back, 16)
        self.saves = [int(x.split("@")[0]) for x in row[5].split()]
        for rule in filter(None, row[7].split("; ")):
            point, to, text = rule.split(" ", 2)
            name, _, guard = point.partition("?")
            if to[0] == "$":
                self.rules[name].append((self._guard(guard), int(to[1:]), self._value(text)))
            elif to != "?":
                offset, _, width = to[3:].partition(":")
                self.rules[name].append((self._guard(guard), (int(offset), int(width or 4)), self._value(text)))
        loose = {int(x) for x in row[8].split()}
        self.words = sorted({to for rules in self.rules.values() for _, to, _ in rules
                             if isinstance(to, tuple) and to[0] & ~3 not in loose})
        self.at = [(name, self.local[i], self.rules.get(name), self.sites.get(name)) for i, name in enumerate(self.names)]

    @staticmethod
    def _value(text):
        """A function of (cells, registers, frame address). None if only memory can tell."""
        match = re.fullmatch(r"(\w+)\((.*)\)", text)
        if match:
            parts = [Replay._value(p) for p in arguments_of(match[2])]
            if match[1] not in PLAIN or None in parts:
                return None
            operation, (a, b) = PLAIN[match[1]], parts
            return lambda k, r, sp: operation(a(k, r, sp), b(k, r, sp))
        if text[0] == "#":
            constant = int(text[1:], 16)
            return lambda k, r, sp: constant
        if text[0] == "$":
            register = int(text[1:])
            return lambda k, r, sp: r[register]
        name, offset = re.fullmatch(r"([^+-]+)([+-]\d+)?", text).groups()
        offset = int(offset or 0)
        if name == "sp":
            return lambda k, r, sp: sp + offset & WORD
        return lambda k, r, sp: k.get(name, 0) + offset & WORD

    @staticmethod
    def _guard(text):
        if not text:
            return None
        if "@" in text:
            newer, older = text.split("@")
            return lambda k: k.get(newer + "@", 0) > k.get(older + "@", 0)
        name, test, word = re.fullmatch(r"([\w/]+)(?:([=!<>])(\w+))?", text).groups()
        if not test:
            return lambda k: name in k
        constant = int(word, 16)
        return {"=": lambda k: k.get(name, 0) == constant, "!": lambda k: k.get(name, 0) != constant,
                ">": lambda k: 0 < k.get(name, 0) < 1 << 31, "<": lambda k: k.get(name, 0) >= 1 << 31}[test]

    def run(self, trace, first, last, all_of_them=None):
        """The first call among stretches first to last-1, all of one run, where
        something differs: (stretch, register, original, native). None if nothing does.
        With a list, put every difference there and go on with the original's value."""
        cells, sp, now = {}, int(trace.sp[first]) - self.frame, 0
        registers = dict(zip(SAVED, trace.entry[first].tolist()))
        registers.update(trace.start[int(trace.run_of[first])])
        generated, under = sp + self.frame == GENERATED_SP, trace.under.get(int(trace.run_of[first]), ())
        memory = {}  # what lay there on entry: in a play, what the thread left before
        for to in self.words:
            i = to[0] // 4
            word = 0xA5000000 | (sp + 4 * i & 0xFFFF) if generated else int(under[i]) if i < len(under) else None
            memory[to] = None if word is None else word >> (4 - to[1] - (to[0] & 3)) * 8 & MASK[to[1]]
        for i in range(first, last):
            call = trace.calls[i]
            for point, value in call.events:
                name, local, rules, back = self.at[point]
                cells[name] = value
                cells[name + "@"] = now = now + 1
                if local:
                    cells[local] = value
                if back:
                    registers[31] = back
                for guard, to, value_of in rules or ():
                    if guard is None or guard(cells):
                        try:
                            result = value_of(cells, registers, sp) if value_of else None
                        except TypeError:  # from something that only memory can tell
                            result = None
                        if not isinstance(to, tuple):
                            registers[to] = result
                        elif to in memory:
                            memory[to] = None if result is None else result & MASK[to[1]]
            if call.original[0] == 1:
                return None
            for register, wanted in zip(SAVED, call.original[6:15] if call.original[0] not in self.quiet else ()):
                if registers[register] is not None and registers[register] != wanted:
                    if all_of_them is None:
                        return i, register, wanted, registers[register]
                    all_of_them.append((i, register, wanted, registers[register]))
                    registers[register] = wanted
            if call.original[15] != registers[31]:
                if all_of_them is None:
                    return i, 31, call.original[15], registers[31]
                all_of_them.append((i, 31, call.original[15], registers[31]))
            for (offset, width), value in memory.items():
                if value is None or offset // 4 >= len(call.original_frame):
                    continue
                wanted = call.original_frame[offset // 4] >> (4 - width - (offset & 3)) * 8 & MASK[width]
                if wanted != value:
                    if all_of_them is None:
                        return i, f"sp+{offset}", wanted, value
                    all_of_them.append((i, f"sp+{offset}", wanted, value))
                    memory[offset, width] = wanted
            for register in range(1, 16):
                registers[register] = None
        return None


PLAIN = {
    "add": lambda a, b: a + b & WORD, "sub": lambda a, b: a - b & WORD, "mul": lambda a, b: a * b & WORD,
    "and": lambda a, b: a & b, "or": lambda a, b: a | b, "xor": lambda a, b: a ^ b, "nor": lambda a, b: ~(a | b) & WORD,
    "sll": lambda a, b: a << (b & 31) & WORD, "srl": lambda a, b: a >> (b & 31), "sra": lambda a, b: signed(a) >> (b & 31) & WORD,
    "slt": lambda a, b: int(signed(a) < signed(b)), "sltu": lambda a, b: int(a < b)}


def split_runs(trace):
    """The stretches of each run, as (first, last)."""
    if not trace.count:
        return []
    edges = [0, *(np.nonzero(np.diff(trace.run_of))[0] + 1).tolist(), trace.count]
    return list(zip(edges, edges[1:]))


def refute(function, words, row, runs):
    """The runs that a row gets wrong, one for each kind of difference first:
    [(what differs, run)]."""
    code = Code(words, int(function["start"], 16))
    if not row or not code.frame:
        return []
    replay, found, kinds = Replay(function, row), [], collections.Counter()
    for one in runs:
        trace = Trace(function, Code(words, code.start), [one])
        for first, last in split_runs(trace):
            wrong = replay.run(trace, first, last)
            if wrong:
                stretch, what, original, native = wrong
                back = trace.calls[stretch].original[15]
                kinds[what, back] += 1
                found.append((kinds[what, back], len(one.original), len(found),
                              f"{what if isinstance(what, str) else f'${what}'} before {back:x}: {original:x}, not {native:x}", one))
    return [(what, one) for *_, what, one in sorted(found, key=lambda x: x[:3])]


def strays(function, code, places, run):
    """Whether the original reached its own frame through a pointer, but none
    of its locals: an index past the end of an array. The game's data never
    does that, and each compiler has something else there."""
    words, registers = code.words, run.original[1:33].tolist()
    entry, i, original = registers[29], 33, run.original.tolist()
    if len(original) > i and original[i] >> 24 == 4:
        i += 1 + (original[i] & 0xFFFFFF)
    inside = [(p, p + n) for p, (_, n) in zip(places, function["slots"]) if p is not None]
    while i < len(original):
        if original[i] >> 24 != 1:
            result, n = original[i + 17:i + 19], original[i + 19]
            registers[2:4] = result
            i += 20 + n
            continue
        op = words[original[i] & 0xFFFFFF]
        kind, base, _ = fields(op)
        if kind >= 32 and base != 29:
            at = (registers[base] + signed(op, 16) & WORD) - (entry - code.frame)
            if 0 <= at < code.frame + 16 and not any(a <= at < b for a, b in inside):
                return True
        to = destination(op)
        if to:
            registers[to] = original[i + 1]
        i += 2
    return False


def learn(function, words, runs, others, rounds=20, more=8):
    """derive() from few runs, then look for others that refute the row and
    add those. `others` are lists of runs that only judge at first.
    Returns (row, problems, unseen, the runs that decided)."""
    code = Code(words, int(function["start"], 16))
    runs, loose, blamed = list(runs), set(), collections.Counter()
    clean, places = not function["slots"] or not code.frame, ()
    for turn in range(rounds):
        row, problems, unseen = derive(function, words, runs, loose, places)
        if not row:
            break
        if not clean:
            clean = True
            places = [None if x == "-" else int(x) for x in row[4].split()]  # what is left may no longer show them
            kept = [[one for one in part if not strays(function, code, places, one)] for part in (runs, *others)]
            changed = len(kept[0]) < len(runs)
            runs, others = kept[0], kept[1:]
            if changed:
                row, problems, unseen = derive(function, words, runs, loose, places)
        if problems:
            break
        wrong, known = [], {id(one) for one in runs}
        for part in (runs, *others):
            wrong += refute(function, words, row, part)
            if len(wrong) >= more + 2 * turn:
                break
        if not wrong:
            break
        problems = [f"refuted: {wrong[0][0]}"]
        for word in {what.split()[0] for what, _ in wrong if what.startswith("sp+")}:
            # Few such words matter (see loose in ../README.md). Give one up that no rule explains.
            blamed[word] += 1
            if blamed[word] > 3 or all(id(one) in known for _, one in wrong):
                loose.add(int(word[3:]) & ~3)
        fresh = [one for _, one in wrong if id(one) not in known][:more + 2 * turn]
        if not fresh and not loose:
            break
        runs += fresh
    if row and not problems and "? ?" in row[7]:
        # Runs that only judged have proven the places they passed.
        passed = {name for part in (runs, *others) for name in reached(function, code, part)}
        row[7] = "; ".join(rule for rule in row[7].split("; ") if not (rule.endswith(" ? ?") and rule.split()[0] in passed))
        unseen = "? ?" in row[7]
    return row, problems, unseen, runs


def reached(function, code, runs):
    if not runs:
        return set()
    trace = Trace(function, Code(code.words, code.start), runs)
    return {name for point, (name, _, _) in enumerate(function["points"], 1) if trace.fires[point].any()}


def patch(function, row, trace, solver, tries=4):
    """Where the rules leave a wrong register at a call, look for a value that
    is right each time the native code gets to that call, and set it there."""
    row = list(row)

    def wrong_now():
        replay, found = Replay(function, row), []
        for first, last in split_runs(trace):
            replay.run(trace, first, last, found)
        return [w for w in found if isinstance(w[1], int) and w[1] != 31], found

    registers, every = wrong_now()
    for _ in range(tries):
        if not registers:
            break
        places = collections.defaultdict(set)
        for stretch, register, *_ in registers:
            if trace.calls[stretch].events:
                places[trace.calls[stretch].events[-1][0], register].add(stretch)
        before = row[7]
        for (point, register), stretches in sorted(places.items(), key=lambda p: -len(p[1])):
            text = _value_at(trace, solver, point, register, stretches)
            if text:
                row[7] = "; ".join(filter(None, [row[7], f"{text[0]} ${register} {text[1]}"]))
        now, all_now = wrong_now() if row[7] != before else (registers, every)
        if len(now) >= len(registers):
            row[7] = before
            break
        registers, every = now, all_now
    return row, every


def _value_at(trace, solver, point, register, failing):
    """(point, value): right for every visit of the call, or for those that fail and share a condition."""
    left = trace.left[:, SAVED.index(register)]
    ending = np.array([bool(c.events) and c.events[-1][0] == point for c in trace.calls])
    visits = np.nonzero(ending & ~trace.returning)[0]
    solver.owner, solver.same_times = register, True

    def value(point, stretches):
        values = left[stretches]
        found = [f for f in solver.from_values(point, stretches, values) if not f[0][0]]
        alike = (values == values[0]).all()
        if found and not (alike and found[0][0][1]):
            return found[0][1]
        return f"#{int(values[0]):X}" if alike and telling(int(values[0])) else None

    text = value(point, visits)
    if text:
        return trace.names[point], text
    if set("?|") & set(trace.names[point]):
        return None
    where = np.zeros(trace.count, bool)
    where[list(failing)] = True
    old = len(trace.names)
    solver.add_conditions(where, [point])
    solver.add_orders(where, [point])
    for guarded in range(old, len(trace.names)):
        text = value(guarded, np.nonzero(where)[0])
        if text:
            return trace.names[guarded], text
    return None


def derive(function, words, runs, loose=(), known=()):
    """(row for layouts.tsv or None, problems, whether code was never reached).

    Some generated runs leave different memory in the two forms: objects
    overlap as the game's never do, or code reads a stack word that nobody
    set. Their values disagree for that reason. If no rules fit every run,
    those that fit all the others will do."""
    result = _derive(function, words, runs, loose, known)
    alike = [r for r in runs if not r.odd]
    if result[1] and 10 <= len(alike) < len(runs):
        again = _derive(function, words, alike, loose, known)
        if not again[1]:
            return again
    return result


def _derive(function, words, runs, given_up=(), known=(), ends=None):
    code = Code(words, int(function["start"], 16))
    if not code.frame:
        return None, [], False
    code.target.update(ends or {})
    trace = Trace(function, code, runs)
    solver = Solver(trace)
    fits, problems = solver.registers()
    rules, unseen = [], False
    for to, (wrong, found, missing) in fits.items():
        if wrong:
            problems.append(f"${to} is wrong {wrong} times in {trace.count}")
        for at, why in missing:
            if why == "never ran":
                unseen = True
            else:
                problems.append(f"${to} at {code.start + 4 * code.where(at):X} has no rule")
        rules += [(code.where(at), trace.names[point], f"${to}", text) for at, point, text in found]
    places, more = stack_slots(trace, function, code)
    places = [other if p is None else p for p, other in zip(places, known or places)]
    problems += more
    beside = sum(-(-length // 8) * 8 for p, (_, length) in zip(places, function["slots"]) if p is None)
    if beside > code.frame:
        problems.append("its locals do not fit beside the frame")
    if trace.differing * 2 > len(runs):
        problems.append(f"calls differ in {trace.differing} of {len(runs)} runs")
    sites, more, never = call_sites(trace, function, code)
    problems += more
    split, more = split_sites(trace, solver, sites)
    problems += more
    rules += split
    unseen |= never

    def in_slot(offset, width):
        return any(p is not None and p <= offset and offset + width <= p + length for p, (_, length) in zip(places, function["slots"]))

    if ends is None:
        # Of a word that is stored over the end of a slot, a rule sets the rest.
        ends = {}
        for at, to in code.target.items():
            for p, (_, length) in zip(places, function["slots"]):
                rest = to[0] + 4 - (p + length) if isinstance(to, tuple) and to[1] == 4 and p is not None and p <= to[0] else 0
                if rest in (1, 2):
                    ends[at] = p + length, rest
        if ends:
            return _derive(function, words, runs, given_up, known, ends)

    # Locals that already have the original's place (leftovers.tsv): native
    # code must keep these words by itself.
    homes = {o: function["size"] - code.frame + o for below, n in function.get("homes", ())
             for o in range(code.frame - below, code.frame - below + n, 4)}

    loose = set(given_up)
    for op in code.words[:code.size]:
        kind, base, _ = fields(op)
        offset = signed(op, 16)
        if kind in (42, 46, 61) and base == 29 and not in_slot(offset & ~3, 8 if kind == 61 else 4):  # swl swr sdc1
            loose |= {offset & ~3} | ({(offset & ~3) + 4} if kind == 61 else set())
    for to in sorted({k for k in code.target.values() if isinstance(k, tuple) and not in_slot(*k)}):
        offset, width = to
        if offset & ~3 in loose or offset & ~3 in homes:
            continue
        if width == 4 and offset >= 16 and passed_alike(trace, solver, to):
            continue
        wrong, found, missing = solver.stack_word(to, fits)
        if wrong or any(why != "never ran" for _, why in missing):
            loose.add(offset & ~3)
        else:
            unseen |= bool(missing)
            name = f"sp+{offset}" + ("" if width == 4 else f":{width}")
            rules += [(code.where(at), trace.names[point], name, text) for at, point, text in found]
    checked = {offset & ~3 for offset, _ in (k for k in code.target.values() if isinstance(k, tuple) and not in_slot(*k))}
    loose |= {o for o, at in homes.items() if any(
        c.original_frame[o // 4] != c.native_frame[at // 4] for c in trace.calls
        if o // 4 < len(c.original_frame) and at // 4 < len(c.native_frame))}
    loose |= astray(function, code, places, trace, checked | loose | set(homes))
    rows = []
    # At one point the original's order holds: a rule may read what another sets.
    for _, points, to, text in sorted(rules, key=lambda r: r[0]):
        both = re.fullmatch(r"add\(#(\w+),#(\w+)\)", text)
        if both:
            text = f"#{int(both[1], 16) + int(both[2], 16) & WORD:X}"
        text = re.sub(r"#(\w+)", lambda m: on_frame(int(m[1], 16), code.frame) or m[0], text)
        rows += [f"{point} {to} {text}" for point in points.split("|")]
    if unseen and (code.saves or code.target):  # else it leaves nothing that anyone could find
        rows += [f"{name} ? ?" for point, (name, _, _) in enumerate(function["points"], 1)
                 if kind_of(name) in "sb" and not trace.fires[point].any()]
    early = {code.words[i] >> 16 & 31 for i in code.on_entry}
    row = [function["scope"], function["start"], function["source"], str(code.frame),
           " ".join("-" if p is None else str(p) for p in places),
           " ".join(f"{reg}@{offset}" + ("" if reg in early else "?") for reg, offset in code.saves.items()),
           " ".join(f"{name}={back:08X}" for name, back in sorted(sites.items(), key=lambda s: by_number(s[0]))),
           "; ".join(rows), " ".join(map(str, sorted(loose)))]
    row, wrong = patch(function, row, trace, solver)
    if not wrong:
        # An instruction without a rule matters only if a call shows what it left.
        problems = [p for p in problems if p[0] != "$"]
    return row, problems, unseen


def astray(function, code, places, trace, checked):
    """Frame words that the original wrote through a pointer and that native
    code would not leave there: no slot holds them, or the slot's contents
    differ. `checked` words have rules of their own."""
    size, found = function["size"], set()
    kept = {o for at in code.saves.values() for o in (at, at + 4 if at % 8 == 0 and code.leaf else at)}
    source = {}  # {offset in the original's frame: in the native one}
    for p, (at, length) in zip(places, function["slots"]):
        if p is not None and p & 3 == at & 3:
            source.update({o: o - p + at for o in range(p & ~3, p + length, 4)})
    odd = {int(first) for first, run in zip(trace.entry_sp, trace.runs) if run.odd}
    stray = {}
    for sp, first, call in zip(trace.sp, trace.run_of, trace.calls):
        first = int(first)
        if sp != GENERATED_SP or first in trace.placed or first in odd or len(call.original_frame) * 4 < code.frame:
            continue
        for o in range(16, code.frame, 4):
            if o in checked or o in kept or o in found:
                continue
            word, blank = call.original_frame[o // 4], 0xA5000000 | (GENERATED_SP - code.frame + o & 0xFFFF)
            at = source.get(o)
            if at is None or at // 4 >= len(call.native_frame):
                same = word == blank
            else:
                other, empty = call.native_frame[at // 4], 0xA5000000 | (GENERATED_SP - size + at & 0xFFFF)
                same = word == other or (0x807E0000 < word < GENERATED_SP and 0x807E0000 < other < GENERATED_SP) or all(
                    (word >> n & 255) == (other >> n & 255) or ((word ^ blank) >> n & 255) == ((other ^ empty) >> n & 255) == 0
                    for n in (0, 8, 16, 24))
            if not same:
                if first not in stray:
                    stray[first] = strays(function, code, places, trace.runs[list(trace.entry_sp).index(first)])
                if stray[first]:
                    break
                found.add(o)
    return found


def on_frame(value, frame):
    """A constant that is a frame address of the generated state, said so."""
    inside = value - (GENERATED_SP - frame)
    return f"sp+{inside}" if 0 <= inside < frame + 16 else None


def by_number(name):
    return [int(x) if x.isdigit() else x for x in re.split(r"(\d+)", name)]
