"""Independent Python oracles for the Delta VI synthetic fixtures.

Each function returns the exact lines a fixture in experiments/delta6 must
print. Where an earlier campaign already wrote a pure model, the oracle runs
that model's own source text: `established()` extracts the named definitions
from the tool with `ast` and executes only them, so the Unicorn and ROM
imports of those tools are never needed. Everything else is written here from
the contract stated in docs/campaigns/delta/delta6.md. No game code, ROM or media is read.
"""

import ast
import hashlib
import math
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
M32 = 0xFFFFFFFF


def established(relpath, names):
    """Execute only the named top-level definitions of a repository tool."""
    path = ROOT / relpath
    tree = ast.parse(path.read_text(), str(path))
    wanted, found = set(names), {}
    body = []
    for node in tree.body:
        if isinstance(node, (ast.FunctionDef, ast.ClassDef)) and node.name in wanted:
            body.append(node)
            found[node.name] = True
        elif isinstance(node, ast.Assign):
            targets = [t.id for t in node.targets if isinstance(t, ast.Name)]
            targets += [e.id for t in node.targets if isinstance(t, ast.Tuple)
                        for e in t.elts if isinstance(e, ast.Name)]
            if wanted & set(targets):
                body.append(node)
                found.update({t: True for t in targets})
    missing = wanted - set(found)
    if missing:
        raise KeyError(f"{relpath} no longer defines {sorted(missing)}")
    namespace = {}
    exec(compile(ast.Module(body=body, type_ignores=[]), str(path), "exec"), namespace)
    return namespace


def sigma_model():
    return established("tools/sigma_engine.py", ["K0", "MASK", "YES", "s16", "s32", "RandomModel"])


def prism_model():
    return established("tools/prism_timing.py", ["s16", "model_dispatch", "model_phase_ticks",
                                                  "model_rate_advances", "latency_table"])


def s32(v):
    v &= M32
    return v - (1 << 32) if v & 0x80000000 else v


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def s8(v):
    v &= 0xFF
    return v - 0x100 if v & 0x80 else v


def h8(v):
    return f"{v & M32:08x}"


class XorShift:
    """xorshift32 (13, 17, 5), the input generator every C fixture states."""

    def __init__(self, state):
        self.state = state

    def __call__(self):
        x = self.state
        x ^= (x << 13) & M32
        x ^= x >> 17
        x ^= (x << 5) & M32
        self.state = x
        return x


def trunc_div(a, b):
    q = abs(a) // abs(b)
    return -q if (a < 0) != (b < 0) else q


# ---------------------------------------------------------------------------
# components.c


def _mips(a, b):
    sa, sb = s32(a), s32(b)
    mult = (sa * sb) & 0xFFFFFFFFFFFFFFFF
    multu = a * b
    fields = [h8(a), h8(b), h8(a + b), h8(a - b), h8(a << (b & 31)), h8(a >> (b & 31)),
              h8(sa >> (b & 31)), h8(mult >> 32), h8(mult), h8(multu >> 32), h8(multu)]
    if sb == 0:
        fields += ["fault", "fault"]
    else:
        q = trunc_div(sa, sb)
        fields += [h8(q), h8(sa - q * sb)]      # INT_MIN / -1 wraps to 80000000, remainder 0
    fields += ["fault", "fault"] if b == 0 else [h8(a // b), h8(a % b)]
    fields += [str(int(sa < sb)), str(int(a < b)), str(s16(a)), str(s8(a))]
    return "mips " + " ".join(fields)


def components(pointer_bits):
    rnd = XorShift(0x2545F491)
    out = [f"pointer_bits {pointer_bits}"]
    edge = [0, 1, 2, 3, 31, 32, 33, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0xFFFFFFFE, 0x8000, 0xFFFF8000]
    out += [_mips(a, b) for a in edge for b in edge]
    for _ in range(200):
        a = rnd()
        out.append(_mips(a, rnd()))

    sig = sigma_model()
    seeds = [(0, 0), (1, 1), (0x7FFF, 0x7FFF), (0x8000, 0x8000), (0xFFFF, 1), (0x1234, 0xFEDC), (3, 0xFFFD)]
    for s in range(16):
        a, b = seeds[s] if s < 7 else (rnd(), rnd())
        r = sig["RandomModel"](a, b)
        out.append(f"rng seed {a & 0xFFFF:04x} {b & 0xFFFF:04x} {r.c:04x}")
        out.append("rng words " + " ".join(str(r.word()) for _ in range(24)))
        ns = [0, 1, 2, 3, 7, 100, 1000, 0x7FFFFFFF, 0xFFFFFFFF]
        out.append("rng uniform " + " ".join(str(r.uniform(n)) for n in ns))
        spread = [r.spread(0), r.spread(5), r.spread(0x40000000)]
        permille = [r.permille(n) for n in (0, 500, 1000, 0x103E8)]
        out.append("rng spread " + " ".join(map(str, spread)) + " permille "
                   + " ".join(map(str, permille)) + f" product {r.product}")

    pm = prism_model()
    picks = [0x100, 0x400, 0x4FF, 0x200, 0x401, 0x040]
    extras = [[1] * 6, [2] * 6, [3] * 6, [1, 2, 1, 3, 1, 2], [0] * 6, [1, 1, 4, 1, 1, 6]]
    for sc in range(6):
        for mode in (0, 1, 2, 3, 5):
            waits, reload, classes = [], [], []
            for i in range(8):
                v = rnd()
                waits.append(-32768 if i == 0 else 32767 if i == 1 else 1 if i == 2 else s16(v))
                reload.append(i * 3 + 1 if i < 3 else s16(v >> 16))
                classes.append(picks[(v >> 8) % 6])
            for step in range(30):
                woken, waits = pm["model_dispatch"](waits, classes, extras[sc][step % 6], mode, reload)
                mask = sum(1 << i for i in woken)
                out.append(f"wait {sc} {mode} {step} {mask:02x} " + " ".join(map(str, waits)))
    ticks = [0, 1, 2, 3, 4, 5, 7, 8, 9, 15, 0x7FFF, 0x8000, 0x8001, 0xFFFF, 0x10003]
    out.append("phase " + " ".join(str(pm["model_phase_ticks"](t)) for t in ticks))
    for period in (0, 1, 2, 3, 7, 30, 0xFFE, 0xFFF, 0x1000):
        out.append(f"rate {period:04x} " + " ".join(str(pm["model_rate_advances"](period, c))
                                                for c in (0, 1, 2, 5, 60, 200)))
    for n, row in pm["latency_table"]([1, 2, 3, 4]):
        out.append(f"latency {n} " + " ".join(map(str, row)))

    inputs = list(range(1, 201)) + [0x7FFFFFFF, 0x40000000, 0x3FFF0001, 65536, 65535, 65537,
                                    1 << 30 | 1, 2147395600, 2147395601, 99980001]
    while len(inputs) < 400:
        inputs.append((rnd() & 0x7FFFFFFF) | 1)
    out += [f"root {v} {vector_root(v)}" for v in inputs]

    buf = bytearray((rnd() >> 24) for _ in range(96))
    for i in (9, 25, 41, 57, 73):
        buf[i] = 0
    for o in range(0, 93, 3):
        h, w = struct.unpack_from(">H", buf, o)[0], struct.unpack_from(">I", buf, o)[0]
        out.append(f"endian {o} {h:04x} {w:08x} {s16(h)} {s8(buf[o])}")
    out.append("endian faults 3")
    for o in range(0, 81, 16):
        addr, kind, wait, flags, _pad, lane, value = struct.unpack_from(">IHhBBHi", buf, o)
        again = struct.pack(">IHhBBHi", addr, kind, wait, flags, 0, lane, value)
        out.append(f"record {o} {addr:08x} {kind} {wait} {flags} {lane:04x} {value} {int(again == buf[o:o + 16])}")
    struct.pack_into(">I", buf, 1, 0xA1B2C3D4)
    struct.pack_into(">H", buf, 7, 0xBEEF)
    h = 2166136261
    for c in buf:
        h = ((h ^ c) * 16777619) & M32
    out.append(f"endian hash {h:08x}")

    out += pool_script()
    return out


def vector_root(square):
    """Omega's contract: sixteen corrections from 1, word-width first error."""
    estimate, error = 1, s32(1 - square)
    for _ in range(16):
        if estimate == 0:
            return "zero-divisor"
        estimate -= trunc_div(error, 2 * estimate)
        error = estimate * estimate - s32(square)
    return str(s32(estimate))


def pool_script():
    out = []
    for lifo in (True, False):
        rnd = XorShift(0x9E3779B9)
        gen, live, free = [0] * 6, [False] * 6, list(range(5, -1, -1))
        stats = {"fails": 0, "stale": 0, "alias": 0}

        def alloc():
            if lifo:
                slot = free.pop() if free else None
            else:
                slot = next((i for i in range(6) if not live[i]), None)
            if slot is None:
                stats["fails"] += 1
                return 0
            live[slot] = True
            gen[slot] = (gen[slot] + 1) & 0xFFFFFF
            return gen[slot] << 8 | (slot + 1)

        def valid(h):
            s = (h & 0xFF) - 1
            return h != 0 and 0 <= s < 6 and live[s] and gen[s] == h >> 8

        def release(h):
            if not valid(h):
                stats["stale"] += 1
                return
            s = (h & 0xFF) - 1
            live[s] = False
            if lifo:
                free.append(s)

        held, shown = [0] * 12, []
        for _ in range(60):
            r = rnd()
            k = r % 12
            if (r >> 8) % 3:
                if not held[k]:
                    held[k] = alloc()
                    shown.append(f"{held[k] & 0xFFFF:04x}")
                else:
                    old, held[k] = held[k], 0
                    release(old)
                    release(old)
            elif held[k]:
                raw = held[k] & 0xFF
                release(held[k])
                held[k] = 0
                nxt = alloc()
                if nxt and nxt & 0xFF == raw:
                    stats["alias"] += 1
                for i in range(12):
                    if not held[i]:
                        held[i] = nxt
                        break
        tag = "pool lifo" if lifo else "pool lowest"
        out.append(" ".join([tag] + shown))
        out.append(f"{tag} fails {stats['fails']} stale {stats['stale']} alias {stats['alias']}")
    return out


# ---------------------------------------------------------------------------
# addr_model.c

A_BASE, A_SIZE, A_REC = 0x80100000, 0x200, 24
A_SLOTS = [0x40, 0x100, 0x70, 0x1A0, 0xA0, 0x130]
A_HANDLERS = {0x8002B574: lambda a, b: s32(a + b), 0x8002B5A0: lambda a, b: a ^ b,
              0x8002B5C8: lambda a, b: s32(a - b)}
A_FAULTS = ("outside", "misaligned", "notobject", "stale", "unmapped")


def fnv1a(data):
    h = 2166136261
    for c in data:
        h = ((h ^ c) * 16777619) & M32
    return h


def addr_image():
    spec = [(1, 0x80100070, 0x8002B574, 0x801001A0, 1000), (2, 0, 0x8002B5A0, 77, -77),
            (3, 0x80100040, 0x8002B574, 0x80100040, 0x7FFF0000),
            (4, 0x80000010, 0x8002B5A0, 0xFFFFFFFB, 5),
            (5, 0x80100108, 0x80001234, 0x80100102, 42), (6, 0x801000A0, 0x8002B5C8, 0, -1)]
    img = bytearray(A_SIZE)
    struct.pack_into(">I", img, 0, A_BASE + A_SLOTS[0])
    for i, (kind, partner, handler, arg, value) in enumerate(spec):
        nxt = A_BASE + A_SLOTS[i + 1] if i + 1 < len(spec) else 0
        struct.pack_into(">IHHIIIi", img, A_SLOTS[i], nxt, kind, 0x8000 >> i, partner, handler, arg, value)
    return bytes(img)


def _addr_world(tag, semantics):
    """Run the scenario under 'address' (R1), 'contract' (R2) or 'permissive' rules."""
    img = bytearray(addr_image())
    live = {A_BASE + o: 1 for o in A_SLOTS}         # address -> generation
    faults = dict.fromkeys(A_FAULTS, 0)
    raw_reads = 0
    lines = []

    def resolve(word, gen=None):
        nonlocal raw_reads
        if semantics == "contract" and gen is not None and live.get(word) != gen:
            faults["stale"] += 1
            return None
        if word < A_BASE or word - A_BASE > A_SIZE - A_REC:
            faults["outside"] += 1
            return None
        if word & 3:
            faults["misaligned"] += 1
            return None
        if word not in live:
            if semantics != "permissive":
                faults["notobject"] += 1
                return None
            raw_reads += 1
        return word - A_BASE

    def value(o):
        return struct.unpack_from(">i", img, o + 20)[0]

    def step(o):
        _next, kind, _flags, partner, handler, arg, val = struct.unpack_from(">IHHIIIi", img, o)
        pv = 0
        if partner:
            g = ref_gen_for[(o, 8)]
            po = resolve(partner, g)
            if po is not None:
                pv = value(po)
        run = A_HANDLERS.get(handler)
        if run is None:
            faults["unmapped"] += 1
        result = run(val, pv) if run else val
        if kind & 1:
            to = resolve(arg, ref_gen_for[(o, 16)])
            if to is not None:
                struct.pack_into(">I", img, to + 20, (value(to) + 1) & M32)
        struct.pack_into(">i", img, o + 20, result)
        if semantics != "permissive":
            lines.append(f"{tag} {A_BASE + o:08x} {val} {pv} {result}")

    # Each stored reference remembers the generation it was decoded with (R2).
    ref_gen_for = {}
    for o in A_SLOTS:
        for field in (8, 16):
            word = struct.unpack_from(">I", img, o + field)[0]
            ref_gen_for[(o, field)] = live.get(word)
    a = struct.unpack_from(">I", img, 0)[0]
    while a:
        step(a - A_BASE)
        a = struct.unpack_from(">I", img, a - A_BASE)[0]
    o3, o4, o5 = A_SLOTS[3], A_SLOTS[4], A_SLOTS[5]
    struct.pack_into(">I", img, o3, struct.unpack_from(">I", img, o4)[0])
    live[A_BASE + o4] += 1                          # released and reused: a new object
    img[o4:o4 + A_REC] = bytes(A_REC)
    struct.pack_into(">H", img, o4 + 4, 9)
    struct.pack_into(">i", img, o4 + 20, 500)
    stale_before = faults["stale"]
    step(o5)
    alias = int(faults["stale"] == stale_before)
    if semantics == "permissive":
        return [f"r1p alias_undetected {alias} raw_reads {raw_reads}"]
    lines.append(f"{tag} faults " + " ".join(f"{k}={faults[k]}" for k in A_FAULTS))
    lines.append(f"{tag} alias_undetected {alias}")
    lines.append(f"{tag} image {fnv1a(img):08x}")
    return lines


def addr_model(pointer_bits):
    out = [f"pointer_bits {pointer_bits}", f"image {fnv1a(addr_image()):08x}"]
    out += _addr_world("r1", "address")
    out += _addr_world("r2", "contract")
    out.append("r2 roundtrip_identical 1")
    out += _addr_world("r1p", "permissive")
    return out


# ---------------------------------------------------------------------------
# timing.c

T_RATE, T_UNIT, T_WALL, T_MAXSTEP, T_TICKS = 30, 10**9, 320 * 256, 8, 300
T_RELOAD = (4, 6, 13)
T_INPUTS = (1234000000, 2500000000, 5000100000, 7770000000)
TEN_S = 10 * 10**9


class _Sim:
    def __init__(self):
        self.ax, self.avx, self.bx = 10 * 256, 900, 40 * 256
        self.pose = self.frame = self.teleport = 0
        self.timer, self.wait, self.tick = 1, list(T_RELOAD), 0

    def step(self, inputs):
        self.tick += 1
        self.avx += 64 * inputs
        self.ax += self.avx
        if self.ax > T_WALL:
            self.ax, self.avx = 2 * T_WALL - self.ax, -self.avx
        if self.ax < 0:
            self.ax, self.avx = -self.ax, -self.avx
        self.bx += 128
        self.teleport = 0
        for i in range(3):
            w = s16(self.wait[i] - 3)               # Prism I: subtract extra + 1, extra = 2
            if w <= 0:
                self.wait[i] = T_RELOAD[i]
                if i == 0:
                    self.pose ^= 1
                if i == 2:
                    self.bx, self.teleport = (self.bx + 160 * 256) % T_WALL, 1
            else:
                self.wait[i] = w
        self.timer = (self.timer - 1) & 0xFFFF
        if self.timer == 0:
            self.timer, self.frame = 3, (self.frame + 1) & 7

    def mix(self, h):
        for v in (self.ax, self.avx, self.bx, self.pose, self.frame, self.teleport):
            for b in (v & M32).to_bytes(4, "big"):
                h = ((h ^ b) * 16777619) & M32
        return h


def _present(rate):
    cur, alt = _Sim(), _Sim()
    h = ha = 2166136261
    acc = now = last = frames = dropped = at10 = 0
    nxt = seen = pending = 0
    rnd = XorShift(0xC0FFEE11)
    k = 1
    while cur.tick < T_TICKS or now <= TEN_S:
        if rate:
            now = k * 10**9 // rate
        else:
            now += 500000000 if k == 100 else 1000000 * (1 + rnd() % 50)
        acc += (now - last) * T_RATE
        last = now
        while seen < 4 and T_INPUTS[seen] <= now:
            seen, pending = seen + 1, pending + 1
        n = 0
        while acc >= T_UNIT and n < T_MAXSTEP:
            inputs = 0
            while nxt < 4 and T_INPUTS[nxt] * T_RATE < (cur.tick + 1) * T_UNIT:
                nxt, inputs = nxt + 1, inputs + 1
            cur.step(inputs)
            alt.step(pending)
            pending = 0
            if cur.tick <= T_TICKS:
                h, ha = cur.mix(h), alt.mix(ha)
            acc -= T_UNIT
            n += 1
        if acc >= T_UNIT:
            dropped += acc // T_UNIT
            acc %= T_UNIT
        if now <= TEN_S:
            at10 = cur.tick
        frames += 1
        k += 1
    name = rate or "jitter"
    return (f"present {name} frames {frames} ticks {cur.tick} at10s {at10} dropped {dropped} "
            f"trace {h:08x} frame_latched {ha:08x} bounds 0 smear 0")


def f32(x):
    return struct.unpack("<f", struct.pack("<f", x))[0]


def float_ticks(rate, single):
    """The float accumulator under IEEE binary64 or binary32 evaluation."""
    ticks = 0
    if single:
        acc, step, dt = 0.0, f32(1.0 / 30.0), f32(1.0 / rate)
        for _ in range(rate * 10):
            acc = f32(acc + dt)
            while acc >= step:
                acc, ticks = f32(acc - step), ticks + 1
    else:
        acc = 0.0
        for _ in range(rate * 10):
            acc += 1.0 / rate
            while acc >= 1.0 / 30.0:
                acc, ticks = acc - 1.0 / 30.0, ticks + 1
    return ticks


TIMING_RATES = (30, 60, 75, 120, 144, 240, 1000, 0)


def timing(pointer_bits):
    return [f"pointer_bits {pointer_bits}"] + [_present(r) for r in TIMING_RATES]


def timing_hazards():
    return [f"hazard float_ticks {r} {float_ticks(r, False)} {float_ticks(r, True)}" for r in TIMING_RATES[:-1]]


# ---------------------------------------------------------------------------
# seedplace.c

P_DOMAIN = b"DELTA6:SYNTHETIC:PLACEMENT:V1\0"
P_NEED = (0, 0, 0, 0, 1, 1, 1, 3, 3, 2, 5, 5, 7, 15, 16, 18)
P_SEEDS = ("", "0", "0123456789ABCDEF", "FFFFFFFFFFFFFFFF", "seed with spaces", "\u00d1and\u00fa-7",
           "\u6c37-Sub-Zero-like-but-original")
COMPAT_DOMAIN = b"MKMSZR:PICKUPS:GLOBAL:V2\0"
COMPAT_SEEDS = ("0123456789ABCDEF", "DEADBEEFCAFEF00D", "a", "")
COMPAT_ATTEMPTS = (0, 1, 0xFFFFFFFF)


def candidate(domain, seed, attempt, n):
    """SHA-256 Fisher-Yates as stated in seedplace.c."""
    values = list(range(n))
    for counter, index in enumerate(range(n - 1, 0, -1)):
        digest = hashlib.sha256(domain + seed.encode("utf-8") + b"\0" + attempt.to_bytes(4, "big")
                                + counter.to_bytes(4, "big")).digest()
        swap = int.from_bytes(digest[:8], "big") % (index + 1)
        values[index], values[swap] = values[swap], values[index]
    return values


def solve(assign):
    reached, tokens, upgrades, passes, sphere = set(), 0, 0, 0, [0] * len(P_NEED)
    while True:
        have = tokens | (8 if upgrades >= 2 else 0)
        newly = [loc for loc, need in enumerate(P_NEED) if loc not in reached and not need & ~have]
        if not newly:
            return reached, tokens, upgrades, passes, sphere
        passes += 1
        for loc in newly:
            reached.add(loc)
            sphere[loc] = passes
            item = assign[loc]
            tokens |= 1 << item if item < 3 else 16 if item == 5 else 0
            upgrades += item in (3, 4)


def _place(seed, all_locations, need_tokens, need_upgrades, name):
    for attempt in range(1000):
        a = candidate(P_DOMAIN, seed, attempt, len(P_NEED))
        reached, tokens, upgrades, passes, sphere = solve(a)
        if upgrades < need_upgrades or need_tokens & ~tokens:
            continue
        if all_locations and len(reached) != len(P_NEED):
            continue
        table = b"D6PL" + attempt.to_bytes(4, "big") + b"".join(
            struct.pack(">HHH", loc, a[loc], sphere[loc]) for loc in range(len(P_NEED)))
        raw = seed.encode("utf-8")
        return (f"place {name} {len(raw):02x} {raw.hex()} attempt {attempt} passes {passes} items "
                + " ".join(map(str, a)) + f" digest {hashlib.sha256(table).hexdigest()[:16]}")
    return f"place {name} none"


def seedplace(pointer_bits):
    out = [f"pointer_bits {pointer_bits}", "sha256 abc " + hashlib.sha256(b"abc").hexdigest()]
    for seed in P_SEEDS:
        out.append(_place(seed, True, 0, 0, "all"))
        out.append(_place(seed, False, 7, 2, "beatable"))
    for s, seed in enumerate(COMPAT_SEEDS):
        for attempt in COMPAT_ATTEMPTS:
            out.append(f"compat {s} {attempt} " + " ".join(map(str, candidate(COMPAT_DOMAIN, seed, attempt, 85))))
    return out


def mkmszr_compat(checkout):
    """Compare the compat lines with mkmszr.global_generation.candidate_permutation.

    Reads the other repository's Python only when a checkout path is given.
    Returns (compared, equal, revision note) without importing its patcher.
    """
    import importlib
    import sys
    src = Path(checkout) / "src"
    sys.path.insert(0, str(src))
    try:
        gg = importlib.import_module("mkmszr.global_generation")
    finally:
        sys.path.remove(str(src))
    if gg.GLOBAL_RNG_DOMAIN != COMPAT_DOMAIN or gg.TOTAL_GLOBAL_LOCATIONS != 85:
        return 0, 0
    compared = equal = 0
    for seed in COMPAT_SEEDS:
        for attempt in COMPAT_ATTEMPTS:
            compared += 1
            equal += list(gg.candidate_permutation(seed, attempt)) == candidate(COMPAT_DOMAIN, seed, attempt, 85)
    return compared, equal


# ---------------------------------------------------------------------------
# float_probe.c (IEEE binary32, every operation rounded)


def float_probe(pointer_bits):
    rnd = XorShift(0x6D2B79F5)

    def small():
        return rnd() % 20001 - 10000

    out = [f"pointer_bits {pointer_bits}"]
    nonzero = 0
    for _ in range(300):
        x, y, z = small(), small(), small()
        fx, fy, fz = f32(x), f32(y), f32(z)
        sq = f32(f32(f32(fx * fx) + f32(fy * fy)) + f32(fz * fz))
        length = f32(math.sqrt(sq))
        n = [0, 0, 0]
        if length != 0.0:
            n = [int(f32(f32(v * 4096.0) / length)) for v in (fx, fy, fz)]
            nonzero += 1
        out.append(f"norm {x} {y} {z} {n[0]} {n[1]} {n[2]}")
    acc = 0.0
    for _ in range(2000):
        a = f32(f32(small()) / 7.0)
        b = f32(f32(small()) / 13.0)
        acc = f32(acc + f32(a * b))
    out.append(f"chain {struct.unpack('<I', struct.pack('<f', acc))[0]:08x}")
    out.append(f"nonzero {nonzero}")
    return out


# ---------------------------------------------------------------------------
# production_probe.c (unmodified src/ units on a host)

PRODUCTION_UNITS = ("src/n64/resident/math/engine_math.c", "src/n64/resident/math/segment_wp_80015ea4.c", "src/n64/resident/math/segment_wp_80015f80.c",
                    "src/n64/resident/math/random_threshold.c", "src/n64/resident/math/vector_root.c")
PRODUCTION_FUNCTIONS = ("random_seed", "random_word", "random_spread", "random_step", "random_uniform",
                        "random_permille", "vector_length_estimate")


def production_probe(pointer_bits):
    rnd = XorShift(0x1B873593)
    sig = sigma_model()
    out = [f"pointer_bits {pointer_bits}"]
    seeds = [(0, 0), (1, 1), (0x7FFF, 0x7FFF), (0x8000, 0x8000), (0xFFFF, 1), (0x1234, 0xFEDC), (3, 0xFFFD)]
    for s in range(16):
        a, b = seeds[s] if s < 7 else (rnd(), rnd())
        r = sig["RandomModel"](a, b)
        out.append(f"rng seed {a & 0xFFFF:04x} {b & 0xFFFF:04x} {r.c:04x}")
        out.append("rng words " + " ".join(str(r.word()) for _ in range(24)))
        ns = [0, 1, 2, 3, 7, 100, 1000, 0x7FFFFFFF, 0xFFFFFFFF]
        out.append("rng uniform " + " ".join(str(r.uniform(n)) for n in ns))
        spread = [r.spread(0), r.spread(5), r.spread(0x40000000)]
        permille = [r.permille(n) for n in (0, 500, 1000, 0x103E8)]
        out.append("rng spread " + " ".join(map(str, spread)) + " permille "
                   + " ".join(map(str, permille)) + f" product {r.product}")
    for i in range(400):
        v = i + 1 if i < 200 else (rnd() & 0x7FFFFFFF) | 1
        out.append(f"root {v} {vector_root(v)}")
    return out
