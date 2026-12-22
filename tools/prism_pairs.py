"""Prism III: run paired N64 and PS1 routines on one synthetic world.

Each side is interpreted from its own stock instructions and its own stock
initialized data. Everything else is supplied once, in platform-neutral form:
arguments, call results, cleared globals and record fields get the same
numbers on both sides, laid out in each platform's byte order. Callees are
never entered. A run records, between calls, which shared cells changed, and
at each call the callee and the arguments both sides prepared.

Agreement means equal callees, arguments, stores and order of calls for these
inputs. It does not cover callee behavior, timing, hardware or untaken paths.
"""

from bisect import bisect_right
from dataclasses import dataclass
import hashlib

from layout import BASE, layout
from ports import OVR, PS
from prism_atlas import GP, narrowed, partner_scope, signed

M = 0xFFFFFFFF
HEAP, HEAP_END = 0x90000000, 0xA0000000
STACK = 0xB0100000
RETURN = 0xC0000000
SHIFT = 0x300                              # controller private stack, N64 minus PS1
CONTROLLER = range(0x638, 0x720)           # N64 controller words after that stack
CONTEXT = range(0x10, 0x638), range(0x10, 0x338)   # saved registers and stack of a controller
# Input profiles, by seed: three small ones, one mixed, then wild numbers that test arithmetic.
# Small does not mean in range: no profile was checked against every stock table.
PROFILES = ((0, 1, 2, 3), (1, 0, 4, 0xFFFFFFFF), tuple(range(30)), (0, 1, 7, 0x40, 0x100, 0xFFFFFE00),
            (0, 1, 2, 3, 5, 0xFFFFFFFF, 0x40, 0x100, 0x1234, 0xFFFFFE00, 0x8000, 0x2A0000))
DICTIONARY = 5                             # from this seed on, also draw the bodies' own constants
LIMIT = 4000


class Stop(Exception):
    pass


class Retry(Exception):
    pass


def number(*key):
    return int.from_bytes(hashlib.blake2s(repr(key).encode(), digest_size=8).digest(), "big")


def inputs(functions):
    """Argument registers each body reads before writing, through direct callees."""
    known = {k: set() for k in functions}

    def scan(f):
        live, dead, homes = set(), set(), {}
        code = list(f.code)
        for i in range(len(code) - 2, -1, -1):    # a delay slot runs before the callee
            if code[i] >> 26 == 3:
                code[i], code[i + 1] = code[i + 1], code[i]
        for w in code:
            op, rs, rt, rd = w >> 26, w >> 21 & 31, w >> 16 & 31, w >> 11 & 31
            if op == 3:
                t = 0x80000000 | (w & 0x3FFFFFF) << 2
                live |= known.get((f.scope if t >= (BASE if f.platform == "n64" else OVR)
                                   else "global" if f.platform == "n64" else "resident", t),
                                  set()) - dead
                dead |= {4, 5, 6, 7}
                continue
            if op in (2, 15) or w == 0:
                reads, write = (), rt if op == 15 else 0
            elif op == 0:
                reads, write = (rs, rt), rd
            elif op in (4, 5, 20, 21) or 40 <= op <= 46 or op in (57, 63):
                reads, write = (rs, rt), 0
            elif op in (1, 6, 7, 22, 23, 17, 18, 49, 50, 58):
                reads, write = (rs,), 0
            else:
                reads, write = (rs,), rt
            if 43 == op and rs == 29 and 4 <= rt <= 7 and rt not in dead:
                homes[w & 0xFFFF] = rt            # homing an argument is a use only if read back
            else:
                live |= {r for r in reads if 4 <= r <= 7} - dead
            if 32 <= op <= 38 and rs == 29 and (w & 0xFFFC) in homes:
                live.add(homes[w & 0xFFFC])
            if 4 <= write <= 7:
                dead.add(write)
        return live

    for _ in range(4):
        before = {k: set(v) for k, v in known.items()}
        for k, f in functions.items():
            known[k] = scan(f)
        if known == before:
            break
    return known


def constants(code):
    """Literals, masks and bounds in a body, with their neighbours."""
    out = {0, 1, M}
    for w in code:
        op, rs = w >> 26, w >> 21 & 31
        if op in (9, 13) and rs == 0 or op in (10, 11, 12) or op == 9 and rs not in (28, 29):
            v = w & 0xFFFF if op in (12, 13) else signed(w & 0xFFFF) & M
            out |= {v, v + 1 & M, -v & M}
    return sorted(out)


class World:
    """Initial values and the types learned while running, shared by both sides."""

    def __init__(self, seed, words=()):
        self.words = tuple(words)
        self.seed, self.pointers, self.types, self.controllers = seed, set(), {}, set()
        self.objects = {}

    def word(self, key):
        h = number(self.seed, key)
        if key in self.pointers:
            slot = self.objects.setdefault(key, len(self.objects) + 1)
            return HEAP + (slot << 16)
        values = PROFILES[min(self.seed, len(PROFILES) - 1)]
        if self.seed >= DICTIONARY and self.words and h >> 48 & 3:
            values = self.words               # numbers this pair compares against or masks
        if self.seed >= 4 and not h >> 40 & 3:
            return h >> 8 & M & (0x7FFFFFFF if h >> 36 & 15 == 9 else M)   # never by chance a record
        return values[h % len(values)]

    def cell(self, key, little):
        """Four native bytes for one shared word."""
        kind = self.types.get(key, 4)
        order = "little" if little else "big"
        if kind == 4:
            return bytearray(self.word(key).to_bytes(4, order))
        out = bytearray()
        for i in range(0, 4, kind):
            v = self.word((key, i)) & (1 << 8 * kind) - 1
            out += v.to_bytes(kind, order)
        return out


class Images:
    """Stock bytes and the pairing used to translate addresses."""

    def __init__(self, rom, images, atlas):
        self.rom, self.images, self.atlas = rom, images, atlas
        self.regions = {r.name: r for r in layout()[0]}
        self.maps = {}
        self.inputs = inputs(atlas.n64) | inputs(atlas.ps1)
        self.answers = {(f.scope if target >= (BASE if f.platform == "n64" else OVR)
                         else "global" if f.platform == "n64" else "resident", target)
                        for f in (*atlas.n64.values(), *atlas.ps1.values())
                        for at, target in f.calls.items() if narrowed(f, at) != "unseen"}

    def n64_bytes(self, scope, a):
        if 0x80000400 <= a < 0x800B43C0:
            off = a - 0x7FFFF400
        elif scope != "global" and BASE <= a:
            r = self.regions[scope]
            off = r.start + a - BASE
            size = self.overlay_end(scope)
            if off >= size:
                return None
        else:
            return None
        return self.rom[off:off + 4]

    def overlay_end(self, scope):
        r = self.regions[scope]
        return next(x.end for x in self.regions.values() if x.start == r.end)

    def ps1_bytes(self, scope, a):
        if PS <= a < 0x800D7B40:
            return self.images["resident"][0][a - PS:a - PS + 4]
        if scope != "resident" and OVR <= a < OVR + len(self.images[scope][0]) // 4 * 4:
            return self.images[scope][0][a - OVR:a - OVR + 4]
        return None

    def map(self, scope):
        """PS1 data address to N64, by the nearest paired base below it."""
        if scope not in self.maps:
            table = self.atlas.globals_for(scope)
            keys = sorted(table)
            back = {x: y for y, x in table.items()}
            self.maps[scope] = (keys, table), (sorted(back), back)
        return self.maps[scope]

    def to_n64(self, scope, a, table=0):
        keys, pairs = self.map(scope)[table]
        i = bisect_right(keys, a) - 1
        if i < 0 or a - keys[i] > 0x2000:
            return None
        return pairs[keys[i]] + a - keys[i]

    def to_ps1(self, scope, a):
        return self.to_n64(partner_scope(scope), a, 1)

    def stock(self, side, a, name, sub):
        """Initialized bytes, unless only one linker kept the variable in its image.

        PS1 overlays carry their cleared variables as zeros and N64 ones do not.
        Such a variable is state, so both sides take it from the shared world.
        """
        n, p = (name[1], a - sub) if side.little else (a - sub, self.to_ps1(side.scope, a - sub))
        if name[0] == "ps1":
            raw = self.ps1_bytes(side.scope, p if p is not None else a - sub)
            return raw if raw and len(raw) == 4 else None
        scope = "global" if side.n64_scope == "global" else side.n64_scope
        x = self.n64_bytes(scope, n)
        y = self.ps1_bytes(partner_scope(scope), p) if p is not None else x
        if not x or not y or len(x) < 4 or len(y) < 4:
            return None
        return y if side.little else x


class Side:
    def __init__(self, images, world, fn, code, little, n64_scope, enter=frozenset()):
        self.enter = enter                     # callees to execute, where one compiler inlined
        self.known = images.atlas.ps1 if little else images.atlas.n64
        self.im, self.w, self.fn, self.code, self.little = images, world, fn, code, little
        self.order = "little" if little else "big"
        self.scope = fn.scope
        self.n64_scope = n64_scope
        self.memory, self.stack, self.dirty = {}, {}, {}
        self.last, self.widths = None, {}
        self.events, self.outs = [], []
        self.visited = set()
        self.unmapped = False
        self.inlined = {}
        self.poisoned = False

    # Addresses -------------------------------------------------------------
    def locate(self, a):
        """Shared name of the aligned word holding an address, and the offset inside it."""
        if HEAP <= a < HEAP_END:
            slot, off = a >> 16, a & 0xFFFF
            if self.little and slot in self.w.controllers and off + SHIFT in CONTROLLER:
                off += SHIFT
            return ("record", slot, off & ~3), a & 3
        if self.little:
            x = self.im.to_n64(self.scope, a)
            if x is None:
                return ("ps1", a & ~3), a & 3
            return ("global", x & ~3), x & 3   # both linkers align variables on their own
        return ("global", a & ~3), a & 3

    def cell(self, a):
        name, sub = self.locate(a)
        if name not in self.memory:
            raw = self.im.stock(self, a, name, sub) if name[0] != "record" else None
            if name[0] == "ps1" and raw is None:
                self.unmapped = True
            self.memory[name] = bytearray(raw) if raw is not None else self.w.cell(name, self.little)
        return self.memory[name], name, sub

    def valid(self, a):
        if HEAP <= a < HEAP_END:
            return True
        return PS <= a < 0x80200000 if self.little else 0x80000400 <= a < 0x80400000

    def on_stack(self, a):
        return STACK - 0x10000 <= a < STACK + 0x1000

    def load(self, a, size, origin):
        if self.on_stack(a):
            k = a & ~3
            if k not in self.stack:
                self.stack[k] = self.fresh_stack(k, size)
            raw = self.stack[k]
        else:
            if not self.valid(a):
                self.wild(origin)
            raw, name, sub = self.cell(a)
            self.last = name if sub == 0 else None
            self.widths.setdefault(name, set()).add((sub, size))
            if sub % size:
                raise Stop("misplaced variable")
            if not self.little and HEAP <= a < HEAP_END and (a & 0xFFFF) in CONTROLLER:
                if a >> 16 not in self.w.controllers:
                    self.w.controllers.add(a >> 16)
            return int.from_bytes(raw[sub:sub + size], self.order)
        return int.from_bytes(raw[a & 3:(a & 3) + size], self.order)

    def fresh_stack(self, k, size):
        if k >= STACK + 16:
            return self.w.cell(("stack argument", k - STACK), self.little)
        for n, (call, i, base) in enumerate(reversed(self.outs)):
            if base <= k < base + 0x60:
                name = "out", call, i, k - base
                self.w.types.setdefault(name, size) if size < 4 else None
                return self.w.cell(name, self.little)
        self.poisoned = True
        return bytearray((0x5A5A0000 | k & 0xFFFF).to_bytes(4, self.order))

    def store(self, a, size, v, origin):
        if self.on_stack(a):
            k = a & ~3
            if k not in self.stack:
                self.stack[k] = bytearray(b"\x5a" * 4)
            self.stack[k][a & 3:(a & 3) + size] = (v & (1 << 8 * size) - 1).to_bytes(size, self.order)
            return
        if not self.valid(a):
            self.wild(origin)
        raw, name, sub = self.cell(a)
        if sub % size:
            raise Stop("misplaced variable")
        raw[sub:sub + size] = (v & (1 << 8 * size) - 1).to_bytes(size, self.order)
        self.widths.setdefault(name, set()).add((sub, size))
        self.dirty[name] = True
        if not self.little and HEAP <= a < HEAP_END and (a & 0xFFFF) in CONTROLLER:
            self.w.controllers.add(a >> 16)

    def wild(self, origin):
        if origin is None or origin in self.w.pointers or origin[0] == "ps1":
            raise Stop("wild address")
        self.w.pointers.add(origin)
        raise Retry

    # Execution -------------------------------------------------------------
    def flush(self):
        out = {}
        for k in self.dirty:
            out[k] = bytes(self.memory[k])
        self.dirty = {}
        return out

    def run(self):
        w = self.w
        self.r = r = [0] * 32
        self.o = o = [None] * 32               # shared cell a register was loaded from
        for i in range(1, 32):
            r[i] = (0x5EED0000 if self.little else 0x7EED0000) | i
        for i in range(4):
            r[4 + i] = w.word(("argument", i))
            o[4 + i] = ("argument", i)
        r[29], r[31] = STACK, RETURN
        if self.little:
            r[28] = GP
        self.hi = self.lo = 0
        self.fresh = set(range(4, 8))
        pc, steps = self.fn.start, 0
        try:
            while True:
                nxt = self.step(pc)
                steps += 1
                if steps > LIMIT:
                    raise Stop("limit")
                if nxt == RETURN:
                    self.events.append(("return", None, {2: r[2]}, self.flush()))
                    return "return"
                pc = nxt
        except Stop as e:
            self.events.append(("stop", None, {}, self.flush()))
            return str(e)

    def fetch(self, pc):
        i = (pc - self.fn.start) >> 2
        if 0 <= i < len(self.code):
            self.visited.add(i)
            return self.code[i]
        for start, code in self.inlined.items():
            i = (pc - start) >> 2
            if 0 <= i < len(code):
                return code[i]
        raise Stop("left body")

    def step(self, pc):
        w = self.fetch(pc)
        op = w >> 26
        r = self.r
        if op == 2 or op == 3:
            target = pc & 0xF0000000 | (w & 0x3FFFFFF) << 2
            self.plain(pc + 4)
            if op == 2:
                if not self.inside(target):
                    self.call(target)
                    return self.r[31]
                return target
            return self.call(target, pc + 8)
        if op == 0 and w & 63 in (8, 9):
            rs = w >> 21 & 31
            target, link = r[rs], w & 63 == 9
            self.plain(pc + 4)
            if link:
                return self.call(target, pc + 8)
            if target != RETURN and not self.inside(target):
                raise Stop("computed jump")
            return target
        if op == 1 or 4 <= op <= 7 or 20 <= op <= 23:
            rs, rt = w >> 21 & 31, w >> 16 & 31
            a = r[rs] - (r[rs] >> 31 << 32)
            if op == 1:
                if rt not in (0, 1, 2, 3):
                    raise Stop("unsupported")
                taken, likely = (a >= 0) == bool(rt & 1), rt & 2
            else:
                k = op & 3
                taken = (r[rs] == r[rt], r[rs] != r[rt], a <= 0, a > 0)[k]
                likely = op >= 20
            if taken or not likely:
                self.plain(pc + 4)
            return pc + 4 + (signed(w & 0xFFFF) << 2) if taken else pc + 8
        self.plain(pc)
        return pc + 4

    def inside(self, a):
        return (self.fn.start <= a < self.fn.end
                or any(s <= a < s + 4 * len(c) for s, c in self.inlined.items()))

    def call(self, target, back=None):
        """Record a call and supply its results, or enter a body the other side inlined."""
        far = target >= (OVR if self.little else BASE)
        name = self.scope if far else "resident" if self.little else "global", target
        if name in self.enter and back is not None:
            self.inlined[target] = self.known[name].code
            self.r[31] = back
            return target
        args = {i: self.r[i] for i in range(4, 8) if i in self.fresh}
        n = len(self.events)
        for i in range(4, 8):
            if self.on_stack(self.r[i]) and i in self.fresh:
                self.outs.append((n, i, self.r[i]))
        stacked = {}
        for j in range(4):
            k = self.r[29] + 16 + 4 * j
            if k in self.stack and k in self.fresh_stack_args:
                stacked[16 + 4 * j] = int.from_bytes(self.stack[k], self.order)
        self.events.append(("call", target, args, self.flush(), stacked))
        for i in (1, *range(3, 16), 24, 25):
            self.r[i] = (0x5EED0000 if self.little else 0x7EED0000) | i
            self.o[i] = None
        for i, reg in enumerate((2, 3)):
            self.r[reg] = self.w.word(("result", n, i))
            self.o[reg] = ("result", n, i)
        self.fresh = set()
        self.fresh_stack_args = set()
        return back

    fresh_stack_args = frozenset()

    def plain(self, pc):
        w = self.fetch(pc)
        if w == 0:
            return
        r, o = self.r, self.o
        op, rs, rt, rd = w >> 26, w >> 21 & 31, w >> 16 & 31, w >> 11 & 31
        imm = w & 0xFFFF
        if op == 0:
            f, sa = w & 63, w >> 6 & 31
            a, b, source = r[rs], r[rt], None
            if f in (33, 45, 32):
                v = a + b
                if rs == 0:
                    source = o[rt]
                elif rt == 0:
                    source = o[rs]
                else:                         # base plus index: the known pointer, else the loaded word
                    known = [x for x in (o[rs], o[rt]) if x in self.w.pointers]
                    source = (known or [x for x in (o[rs], o[rt]) if x] or [None])[0]
            elif f in (35, 47, 34):
                v = a - b
            elif f == 37:
                v = a | b
                source = o[rt] if rs == 0 else o[rs] if rt == 0 else None
            elif f == 36:
                v = a & b
            elif f == 38:
                v = a ^ b
            elif f == 39:
                v = ~(a | b)
            elif f == 0:
                v = b << sa
            elif f == 2:
                v = b >> sa
            elif f == 3:
                v = (b - (b >> 31 << 32)) >> sa
            elif f == 4:
                v = b << (a & 31)
            elif f == 6:
                v = b >> (a & 31)
            elif f == 7:
                v = (b - (b >> 31 << 32)) >> (a & 31)
            elif f == 42:
                v = a - (a >> 31 << 32) < b - (b >> 31 << 32)
            elif f == 43:
                v = a < b
            elif f == 16:
                v = self.hi
            elif f == 18:
                v = self.lo
            elif f in (24, 25):
                if f == 24:
                    a, b = a - (a >> 31 << 32), b - (b >> 31 << 32)
                p = a * b
                self.lo, self.hi = p & M, p >> 32 & M
                return
            elif f in (26, 27):
                if f == 26:
                    a, b = a - (a >> 31 << 32), b - (b >> 31 << 32)
                if b == 0:
                    self.lo, self.hi = M, a & M
                    return
                q = abs(a) // abs(b)
                q = -q if (a < 0) != (b < 0) else q
                self.lo, self.hi = q & M, (a - q * b) & M
                return
            elif f == 13:
                raise Stop("trap")
            elif f == 52 and a != b:
                return
            else:
                raise Stop("unsupported")
            if rd:
                r[rd], o[rd] = int(v) & M, source
                self.fresh.add(rd)
            return
        if op == 15:
            v, source = imm << 16, None
        elif op in (8, 9, 24, 25):
            v = r[rs] + signed(imm)
            source = o[rs]
        elif op == 10:
            v, source = (r[rs] - (r[rs] >> 31 << 32)) < signed(imm), None
        elif op == 11:
            v, source = r[rs] < (signed(imm) & M), None
        elif op == 12:
            v, source = r[rs] & imm, None
        elif op == 13:
            v, source = r[rs] | imm, None
        elif op == 14:
            v, source = r[rs] ^ imm, None
        elif op in (32, 33, 35, 36, 37, 39):
            a = r[rs] + signed(imm) & M
            size = {32: 1, 33: 2, 35: 4, 36: 1, 37: 2, 39: 4}[op]
            if a % size:
                self.wild(o[rs])
            v = self.load(a, size, o[rs])
            if op == 32:
                v -= v >> 7 << 8
            elif op == 33:
                v -= v >> 15 << 16
            source = self.last if op == 35 and not self.on_stack(a) else None
            if op == 35 and self.on_stack(a):
                source = self.spilled.get(a) if self.spilled else None
        elif op in (40, 41, 43):
            a = r[rs] + signed(imm) & M
            size = {40: 1, 41: 2, 43: 4}[op]
            if a % size:
                self.wild(o[rs])
            self.store(a, size, r[rt], o[rs])
            if op == 43 and self.on_stack(a):
                self.spilled[a] = o[rt]
                self.fresh_stack_args = self.fresh_stack_args | {a}
            return
        elif op in (55, 63) and rs == 29:         # 64-bit register save and restore
            a = r[29] + signed(imm) + 4 & M
            if op == 63:
                self.store(a, 4, r[rt], None)
                self.spilled[a] = o[rt]
                return
            v, source = self.load(a, 4, None), self.spilled.get(a)
        elif op in (34, 38, 42, 46):
            self.unaligned(op, r[rs] + signed(imm) & M, rt, o[rs])
            return
        elif op in (47, 51):
            return
        else:
            raise Stop({17: "float", 49: "float", 57: "float", 53: "float", 61: "float",
                        18: "geometry unit", 50: "geometry unit", 58: "geometry unit"}
                       .get(op, "unsupported"))
        if rt:
            r[rt], o[rt] = int(v) & M, source
            self.fresh.add(rt)

    @property
    def spilled(self):
        return self.__dict__.setdefault("_spilled", {})

    def unaligned(self, op, a, rt, origin):
        """lwl lwr swl swr as byte moves in the native order."""
        base, at = a & ~3, a & 3
        left = op in (34, 42)
        if self.little:
            count = at + 1 if left else 4 - at
            place = range(base, a + 1) if left else range(a, base + 4)
        else:
            count = 4 - at if left else at + 1
            place = range(a, base + 4) if left else range(base, a + 1)
        reg = bytearray(self.r[rt].to_bytes(4, self.order))
        first = (left != self.little) and 0 or 4 - count
        for i, p in enumerate(place):
            if op in (34, 38):
                reg[first + i] = self.load(p, 1, origin)
            else:
                self.store(p, 1, reg[first + i], origin)
        if op in (34, 38) and rt:
            self.r[rt] = int.from_bytes(reg, self.order)
            self.o[rt] = None
            self.fresh.add(rt)


class Compare:
    """Three-valued equality of numbers, routine pairs and paired addresses."""

    def __init__(self, images, a, b):
        self.im, self.a, self.b, self.atlas = images, a, b, images.atlas

    packed = inherited = narrowed = False

    def name(self, platform, a):
        if platform == "n64":
            return (self.a.scope if a >= BASE else "global"), a
        return (self.b.scope if a >= OVR else "resident"), a

    def value(self, x, y):
        if x == y:
            return True
        atlas = self.atlas
        n, p = self.name("n64", x), self.name("ps1", y)
        if n in atlas.n64 or p in atlas.ps1:
            if atlas.pairs.get(n) == p:
                return True
            return None if n not in atlas.pairs and p not in atlas.back else False
        if HEAP <= x < HEAP_END and HEAP <= y < HEAP_END:
            same = x >> 16 == y >> 16 and x >> 16 in self.a.w.controllers
            x, y = x & 0xFFFF, y & 0xFFFF
            return same and (x - y == SHIFT and x in CONTROLLER or x in CONTEXT[0] and y in CONTEXT[1])
        if x >> 16 == 0x7EED and y >> 16 == 0x5EED or x >> 16 == y >> 16 == 0x5A5A:
            self.inherited = True             # a register or stack word nobody set
            return None
        if x == (y >> 16 | y << 16 & M):
            self.packed = True                # two halfwords moved as one word
            return True
        if y < 0x100 and x == (y - 0x100 & M if y & 0x80 else y):
            self.narrowed = True              # a char extended by sign on N64 and by zero on PS1
            return True
        data = self.im.to_n64(self.b.scope, y)
        if data == x:
            return True
        if self.a.on_stack(x) and self.b.on_stack(y):
            return True
        if (0x80098270 <= x < 0x80400000) and (PS <= y < 0x80200000):
            return None                       # two addresses without a common pairing
        return False


def cells(cmp, left, right, types):
    """Unequal numbers in shared cells written by both sides, and whether any are unknown."""
    unknown, bad = False, []
    for k in sorted(left.keys() | right.keys(), key=repr):
        if k[0] == "ps1":
            unknown = True
            continue
        kind = types.get(k, 4)
        if k not in left or k not in right:
            side = cmp.b if k in left else cmp.a
            if k not in side.memory:
                unknown = True                # one linker's variable has no known partner
                continue
            raw = bytes(side.memory[k])
            left_raw, right_raw = (left[k], raw) if k in left else (raw, right[k])
        else:
            left_raw, right_raw = left[k], right[k]
        for i in range(0, 4, kind):
            x = int.from_bytes(left_raw[i:i + kind], "big")
            y = int.from_bytes(right_raw[i:i + kind], "little")
            same = cmp.value(x, y) if kind == 4 else x == y
            if same is None:
                unknown = True
            elif not same:
                bad.append((*k, i, x, y))
    return bad, unknown


def execute(images, a, b, seed, mutate=None, enter=(frozenset(), frozenset())):
    """Run one pair on one world until pointer and width facts are stable."""
    world = World(seed, constants(a.code) if seed >= DICTIONARY else ())
    for _ in range(60):
        left = Side(images, world, a, a.code, False, a.scope, enter[0])
        right = Side(images, world, b, mutate or b.code, True, a.scope, enter[1])
        before = len(world.controllers)
        try:
            one, two = left.run(), right.run()
        except Retry:
            continue
        if len(world.controllers) != before:
            continue
        # A sub-word access picks its half by number on a word and by offset on a pair.
        changed = False
        for k in left.widths.keys() & right.widths.keys():
            if k in world.types:
                continue
            small = min(s for _, s in left.widths[k] | right.widths[k])
            if small == 4:
                continue
            x = {o for o, s in left.widths[k] if s == small}
            y = {o for o, s in right.widths[k] if s == small}
            flipped = {4 - small - o for o in x}
            world.types[k] = 4 if y and y != x and y == flipped else small
            changed = True
        for side in (left, right):
            for k, seen in side.widths.items():
                small = min(s for _, s in seen)
                if k not in world.types and small < 4:
                    world.types[k] = small
                    changed = True
        if not changed:
            return left, right, one, two
    return None


@dataclass
class Verdict:
    result: str              # agree, numbers, control, unknown, stopped
    complete: bool           # both sides returned
    events: int              # calls and returns compared
    numbers: list            # unequal constants: role, position, N64, PS1
    reason: str = ""
    packed: bool = False
    inherited: bool = False
    narrowed: bool = False
    visited: int = 0         # bit set of executed N64 words
    entered: int = 0
    extra: tuple = ()        # side and callee that only one body calls


def judge(images, left, right, one, two):
    """Compare two runs. Unequal numbers are collected, unequal control ends the comparison."""
    cmp = Compare(images, left, right)
    unknown = left.unmapped or right.unmapped
    types, numbers = left.w.types, []
    events, reason, control = 0, "", False
    for x, y in zip(left.events, right.events):
        if "stop" in (x[0], y[0]):
            reason = f"{one} / {two}"
            break
        if x[0] != y[0]:
            control, reason = True, f"{x[0]} against {y[0]}"
            break
        if x[0] == "call":
            same = cmp.value(x[1], y[1])
            if same is None:
                unknown = True
            elif not same:
                control, reason = True, f"calls {x[1]:08X} against {y[1]:08X}"
                break
        bad, vague = cells(cmp, x[3], y[3], types)
        unknown |= vague
        numbers += [("store", *b) for b in bad]
        if x[0] == "call":
            used = images.inputs.get(cmp.name("n64", x[1])), images.inputs.get(cmp.name("ps1", y[1]))
            both = x[2].keys() & y[2].keys()
            if None not in used:
                both &= used[0] & used[1]
            for i in sorted(both):
                same = cmp.value(x[2][i], y[2][i])
                if same is None:
                    unknown = True
                elif not same:
                    numbers.append(("argument", x[1], i - 4, x[2][i], y[2][i]))
        elif x[0] == "return" and {left.fn.key, right.fn.key} <= images.answers:
            same = cmp.value(x[2][2], y[2][2])
            if same is None:
                unknown = True
            elif not same:
                numbers.append(("result", x[2][2], y[2][2]))
        events += 1
    complete = one == two == "return" and not control
    if control:
        result = "control"
    elif not events:
        result = "stopped"
    elif numbers:
        result = "numbers"
    else:
        result = "unknown" if unknown else "agree"
    return Verdict(result, complete, events, numbers, reason, cmp.packed, cmp.inherited, cmp.narrowed)


def compare(images, a, b, seeds, mutate=None):
    """Judge every seed. Where the call order differs, enter the callee that only one side calls.

    The two compilers inlined different helpers. A callee is entered only if its
    partner, when it has one, is not called by the other body at all. The result
    stands only if every seed that had diverged then runs to a return on both
    sides: an extra wait or service call is a difference, not an inlined helper.
    """
    enter = [set(), set()]
    first = out = [trial(images, a, b, s, mutate, enter) for s in seeds]
    while any(v.result == "control" for v in out):
        grown = False
        for v in out:
            if v.extra and v.extra[1] not in enter[v.extra[0]]:
                enter[v.extra[0]].add(v.extra[1])
                grown = True
                break
        if not grown or sum(map(len, enter)) > 12:
            return first
        out = [trial(images, a, b, s, mutate, enter) for s in seeds]
        if any(u.result == "control" and v.result != "control" and not v.complete
               for u, v in zip(first, out)):
            return first
    return out


def trial(images, a, b, seed, mutate, enter):
    got = execute(images, a, b, seed, mutate, (frozenset(enter[0]), frozenset(enter[1])))
    if got is None:
        return Verdict("unstable", False, 0, [], "no stable types")
    left, right, one, two = got
    v = judge(images, left, right, one, two)
    v.visited = sum(1 << i for i in left.visited)
    v.entered = len(enter[0]) + len(enter[1])
    if v.result != "control":
        return v
    atlas = images.atlas
    cmp = Compare(images, left, right)
    for side, events, other in ((0, left.events, right.events), (1, right.events, left.events)):
        event = events[v.events]
        if event[0] != "call":
            continue
        name = cmp.name(("n64", "ps1")[side], event[1])
        known = (atlas.n64, atlas.ps1)[side]
        partner = (atlas.pairs, atlas.back)[side].get(name)
        called = {cmp.name(("ps1", "n64")[side], e[1]) for e in other if e[0] == "call"}
        if name in known and partner not in called and known[name].size <= 1024 and name not in enter[side]:
            v.extra = side, name
            break
    return v


# Controls -----------------------------------------------------------------
SWAPS = {4: 5, 5: 4, 6: 7, 7: 6}               # beq/bne, blez/bgtz


def mutants(code, visited):
    """One-instruction edits of executed words that leave the stack frame alone."""
    for i in sorted(visited):
        w = code[i]
        op, rs, rt = w >> 26, w >> 21 & 31, w >> 16 & 31
        if op in SWAPS and not (op in (4, 5) and rs == rt):
            yield i, "branch", w & 0x03FFFFFF | SWAPS[op] << 26
        elif op in (9, 12, 13) and rs not in (28, 29) and rt != 29:
            yield i, "literal", w & 0xFFFF0000 | (w + (2 if op != 12 else -1)) & 0xFFFF
        elif op == 0 and w & 63 in (33, 35) and rt:
            yield i, "arithmetic", w ^ 2
        elif op in (32, 33, 35, 36, 37, 40, 41, 43) and rs not in (28, 29):
            yield i, "offset", w & 0xFFFF0000 | (w + 4) & 0xFFFF


def sensitivity(images, a, b, groups, draws=2):
    """Does the comparison notice single edits to the PS1 body?

    Yields the operator, whether the first group of seeds notices the edit, and
    whether any group does. Edits are drawn from words the first group executes.
    """
    runs = [execute(images, a, b, s) for s in groups[0]]
    visited = set().union(*(r[1].visited for r in runs if r))
    pool = list(mutants(b.code, visited))
    for d in range(min(draws, len(pool))):
        i, kind, w = pool.pop(number("mutant", b.key, d) % len(pool))
        code = b.code[:i] + (w,) + b.code[i + 1:]
        seen = [any(v.result != "agree" for v in compare(images, a, b, seeds, code)) for seeds in groups]
        yield kind, seen[0], any(seen), i, w
