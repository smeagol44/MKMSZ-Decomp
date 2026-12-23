"""Independent Python oracles for the Delta VII fixtures.

Each function returns the exact lines a fixture in experiments/delta7 must
print. The production oracles follow recorded contracts and stated rules,
not the C bodies:

* inventory: config/contracts/pickups.tsv (count across all 1,024 occupancy
  masks, untouched output for an empty list, insert into the first empty slot
  and return 0 when full, selection moves) and the stock sanitizer comment.
* XP tier: the Wiki thresholds 85 ... 7354 that
  tools/traces/inventory/trace_inventory_use.py checks against the stock
  routine, and its clamp rule (only a clamp replaces the argument).
* transforms: signed Q12 coefficients, halfword stores, wrap-around where the
  source comments state it, truncating division, IEEE binary32 per operation,
  signed 16.16 with the integer words first.

Inputs are regenerated with the same xorshift32 the fixtures state. No game
code, ROM or media is read.
"""

import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from delta6_oracles import M32, ROOT, XorShift, s16, s32, trunc_div  # noqa: E402,F401

THRESHOLDS = (85, 258, 834, 1410, 2323, 3315, 4503, 5911, 7354)
EMPTY = -1
SLOTS = 10


def f32(x):
    return struct.unpack("<f", struct.pack("<f", x))[0]


def fbits(x):
    return struct.unpack("<I", struct.pack("<f", x))[0]


def bitsf(u):
    return struct.unpack("<f", struct.pack("<I", u & M32))[0]


def hx(v, digits):
    return f"{v & ((1 << (4 * digits)) - 1):0{digits}x}"


# ---------------------------------------------------------------------------
# production_inventory.c

FILL = (0, 7, -2, 46, 11, 0x7FFFFFFF, 12, -0x80000000, 35, 1)
CAPS = (85, 3350, 0, 257, 7354, 32767, 258, 1, 5911, 20000)


def _mask(mask):
    return [FILL[i] if mask >> i & 1 else EMPTY for i in range(SLOTS)]


def tier_model(stage, argument, global_xp, caps=CAPS):
    """Return (tier, global XP after). Only a clamp replaces the argument."""
    effective = argument
    if stage < 10 and caps[stage] < global_xp:
        effective = global_xp = caps[stage]
    return sum(effective >= t for t in THRESHOLDS), global_xp


def sanitize(items):
    # Remove the strength urn (11) and IDs 13..46; the sentinel and 12 stay.
    return [EMPTY if (13 <= v <= 46 or v == 11) else v for v in items]


def production_inventory(pointer_bits):
    out = [f"pointer_bits {pointer_bits}"]
    for mask in range(1024):
        inv = _mask(mask)
        occupied = [i for i, v in enumerate(inv) if v != EMPTY]
        first = occupied[0] if occupied else 99
        out.append(f"inv mask {mask} {len(occupied)} {first}")
    for mask in range(0, 1024, 8):
        m = 1023 if mask == 1016 else mask
        inv = _mask(m)
        r = 0
        if EMPTY in inv:
            inv[inv.index(EMPTY)] = 23
            r = 1
        out.append(f"inv insert {m} {r} " + " ".join(map(str, inv)))
    items = [-1, 0, 1, 10, 11, 12, 13, 14, 25, 35, 45, 46, 47, 48, 100, 0x7FFFFFFF,
             -0x80000000, -2, -13, 2, 3, 4, 5, 6, 30, 31, 32, 33, 34, 36]
    for base in range(0, len(items), SLOTS):
        out.append(f"inv sanitize {base} " + " ".join(map(str, sanitize(items[base:base + SLOTS]))))
    template = [i * 5 - 7 if i % 3 else EMPTY for i in range(SLOTS)]
    out.append("inv default " + " ".join(map(str, template)))
    edges = (0, 1, 84, 85, 86, 257, 258, 833, 834, 1409, 1410, 2322, 2323, 3314, 3315,
             3350, 4502, 4503, 5910, 5911, 7353, 7354, 7355, 20000, 32767, 200000)
    stages = (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 0xFFFFFFFF)
    for s in stages:
        for e in edges:
            tier, g = tier_model(s, e, e)
            out.append(f"xp tier {s} {e} {tier} {g}")
    pairs = ((85, 0), (0, 85), (7354, 100), (100, 7354), (3350, 20000), (20000, 3349))
    for k in range(3):
        s = stages[10 if k == 2 else k]
        for arg, g in pairs:
            tier, g2 = tier_model(s, arg, g)
            out.append(f"xp pair {s} {arg} {g} {tier} {g2}")
    return out


# ---------------------------------------------------------------------------
# production_selection.c


def select(inv, start, step):
    """Move to the next occupied slot in the given direction, if any."""
    i = start + step
    while 0 <= i < SLOTS:
        if inv[i] != EMPTY:
            return 0x8000, i, 5 + step
        i += step
    return 0x4000, start, 5


def production_selection(pointer_bits):
    out = [f"pointer_bits {pointer_bits}"]
    for mask in range(1024):
        inv = [i * 3 if mask >> i & 1 else EMPTY for i in range(SLOTS)]
        for name, step in (("next", 1), ("prev", -1)):
            cells = []
            for start in range(SLOTS):
                r, slot, row = select(inv, start, step)
                cells.append(f"{r:04x}:{slot}:{row}")
            out.append(f"sel {name} {mask} " + " ".join(cells))
    return out


# ---------------------------------------------------------------------------
# production_transform.c

ANGLES = ((4096, 0), (0, 4096), (2896, 2896), (-4096, 0), (3547, 2048), (-2048, 3547), (4095, 1), (1, -4095))


class Xform:
    def __init__(self, m=None, t=(0, 0, 0)):
        self.m = [row[:] for row in m] if m else [[0] * 3 for _ in range(3)]
        self.t = list(t)

    def line(self, key):
        return key + " " + " ".join(str(v) for row in self.m for v in row) + " " + " ".join(map(str, self.t))


def _coef(r, big):
    return s16(r) if big else r % 8193 - 4096


def _random_xform(rnd, big):
    m = [[_coef(rnd(), big) for _ in range(3)] for _ in range(3)]
    return Xform(m, [s32(rnd()) for _ in range(3)])


def rot_product(left, right):
    """Q12 rotation product in binary32: right read first, x*b0 + y*b1 + z*b2."""
    out = [[0] * 3 for _ in range(3)]
    for i in range(3):
        x, y, z = (float(v) for v in left[i])
        for j in range(3):
            v = f32(f32(f32(x * right[0][j]) + f32(y * right[1][j])) + f32(z * right[2][j]))
            out[i][j] = s16(int(v) >> 12)
    return out


def _elementary(c, s):
    rx = [[4096, 0, 0], [0, c[0], s16(-s[0])], [0, s[0], c[0]]]
    ry = [[c[1], 0, s[1]], [0, 4096, 0], [s16(-s[1]), 0, c[1]]]
    rz = [[c[2], s16(-s[2]), 0], [s[2], c[2], 0], [0, 0, 4096]]
    return rx, ry, rz


def _dot(row, a, b, c):
    return s32((s16(a) * row[0] + s16(b) * row[1] + s16(c) * row[2]) & M32) >> 12


def split_words(t, v):
    hi = [trunc_div(x, 65536) for x in v]
    out = []
    for r in range(3):
        lo_part, hi_part = _dot(t.m[r], *v), _dot(t.m[r], *hi)
        out.append(s32(((hi_part << 16) + lo_part + t.t[r]) & M32))
    return out


def pack16(values):
    """Signed 16.16: eight integer-half words, then eight fraction-half words."""
    upper, lower = [], []
    for i in range(4):
        for j in range(2):
            a = int(values[4 * i + 2 * j] * 65536.0) & M32
            b = int(values[4 * i + 2 * j + 1] * 65536.0) & M32
            upper.append((a & 0xFFFF0000) | (b >> 16))
            lower.append(((a << 16) & 0xFFFF0000) | (b & 0xFFFF))
    return upper + lower


def unpack16(words):
    out = []
    for k in range(8):
        hi, lo = words[k], words[8 + k]
        a = s32((hi & 0xFFFF0000) | (lo >> 16))
        b = s32(((hi << 16) & 0xFFFF0000) | (lo & 0xFFFF))
        out += [f32(f32(float(a)) / 65536.0), f32(f32(float(b)) / 65536.0)]
    return out


def scale_triples(buf, offsets, factor):
    for base in offsets:
        for i in range(base, base + 3):
            buf[i] = trunc_div(s32(buf[i] * factor), 128) & 0xFF


def production_transform(pointer_bits):
    rnd = XorShift(0x2545F491)
    out = [f"pointer_bits {pointer_bits}", "layout transform 32 20 28"]
    scales = ((4096, 4096, 4096), (2048, 8192, 1), (0, -4096, 65535), (-65535, 12288, 4095), (40000, -1, 3))
    for c in range(40):
        t = _random_xform(rnd, c >= 20)
        s = scales[c] if c < 5 else tuple(rnd() % 131071 - 65535 for _ in range(3))
        out.append(t.line("xf in"))
        out.append(f"xf scale {s[0]} {s[1]} {s[2]} 1")
        t.m = [[s16((t.m[i][j] * s[j]) >> 12) for j in range(3)] for i in range(3)]
        out.append(t.line("xf out"))
    inputs = ((0, 0, 0), (65536, -65536, 1), (0x7FFFFFFF, -0x80000000, -1),
              (-65535, 65535, 32768), (1 << 30, -(1 << 30), 123456789))
    for c in range(60):
        t = _random_xform(rnd, c >= 30)
        v = inputs[c] if c < 5 else tuple(s32(rnd()) for _ in range(3))
        if c in (5, 6):
            t.m = [[-32768 if c == 5 else 32767] * 3 for _ in range(3)]
            v = (s32(0xFFFF8000), s32(0xFFFF8000), s32(0xFFFF8000)) if c == 5 else (0x7FFF, 0x7FFF, 0x7FFF)
        out.append(t.line("split t"))
        out.append("split io " + " ".join(map(str, [*v, *split_words(t, v)])))
    special = (0x1000, 0, 0xF000, 0x0FFF, 0x1001, 0x8000, 0x7FFF, 0xFFFF)
    for c in range(24):
        words = []
        for _ in range(9):
            r = rnd()
            words.append(special[(r >> 3) & 7] if (c < 8 or (r & 3)) else (r >> 8) & 0xFFFF)
        m = [s16(w) for w in words]
        floats = [f32(v * f32(1.0 / 4096)) for v in m]
        flags = 0
        for k, f in enumerate(floats):
            if f == 1.0:
                flags |= 1 << (2 * k)
            elif f == 0.0:
                flags |= 2 << (2 * k)
        out.append("install " + " ".join(hx(w, 4) for w in words) + " m " + " ".join(map(str, m))
                   + " f " + " ".join(hx(fbits(f), 8) for f in floats) + f" flags {flags:08x}")
        t = Xform([m[0:3], m[3:6], m[6:9]], [s32(rnd()) for _ in range(3)])
        out.append(t.line("copy"))
    for c in range(40):
        a, b = _random_xform(rnd, False), _random_xform(rnd, False)
        if c >= 20:
            for k in range(9):
                a.m[k // 3][k % 3] = rnd() % 32769 - 16384
                b.m[k // 3][k % 3] = rnd() % 32769 - 16384
        if 20 <= c < 23:
            rows = (((-2682, 11904, -15020), (-1614, -15214, 9654)), ((8519, 2481, 12199), (-13116, -1370, 5480)),
                    ((3570, -13668, 11426), (12890, 15909, -12907)))[c - 20]
            for k in range(3):
                a.m[0][k], b.m[k][0] = rows[0][k], rows[1][k]
        out.append(a.line("fp mul a"))
        out.append(b.line("fp mul b"))
        out.append("fp mul ret 1")
        product = rot_product(a.m, b.m)
        out.append(Xform(product, a.t).line("fp mul out"))
        out.append(Xform(product, a.t).line("fp mul alias"))
    for c in range(16):
        ang = (c, c * 3 + 1, c * 5 + 2)
        v = [s32(rnd()) for _ in range(3)]
        t = _random_xform(rnd, False)
        cs = [ANGLES[a & 7][0] for a in ang]
        sn = [ANGLES[a & 7][1] for a in ang]
        rx, ry, rz = _elementary(cs, sn)
        out.append(Xform(rot_product(rot_product(rx, ry), rz), t.t).line("fp rot xyz"))
        out.append(Xform(rot_product(rot_product(ry, rx), rz), v).line("fp rot yxz"))
    ident = [1.0 if i == j else 0.0 for i in range(4) for j in range(4)]
    out.append("ident " + " ".join(hx(fbits(f), 8) for f in ident))
    out.append("pack ident " + " ".join(hx(w, 8) for w in pack16(ident)))
    for c in range(40):
        vals = []
        for _ in range(16):
            r = rnd()
            if c < 10:
                f = f32((r % 2001 - 1000) / 8.0)
            elif c < 30:
                f = f32(f32(float(s32(r))) / 65536.0)
            else:
                f = bitsf((r & 0x807FFFFF) | ((110 + r % 30) << 23))
            vals.append(f)
        words = pack16(vals)
        out.append("pack in " + " ".join(hx(fbits(f), 8) for f in vals))
        out.append("pack out " + " ".join(hx(w, 8) for w in words))
        out.append("unpack " + " ".join(hx(fbits(f), 8) for f in unpack16(words)))
    factors = (0, 1, 127, 128, 129, 255, 256, -1, -128, 0x00FFFFFF, 0x01000001, 0x7FFFFFFF, -0x80000000,
               0x40000000, -0x40000000)
    offsets = ((4,), (4, 16, 28, 40), (4, 12, 20, 28))
    for c in range(45):
        buf = [((k * 37 + 11) if c < 15 else rnd() >> 24) & 0xFF for k in range(56)]
        f = factors[c] if c < 15 else s32(rnd())
        which = c % 3
        scale_triples(buf, offsets[which], f)
        out.append(f"triple {which} {f} " + " ".join(hx(b, 2) for b in buf))
    for c in range(12):
        buf = [0x80 + k for k in range(40)]
        n = c if c < 4 else rnd() % 33
        v = 0 if c == 5 else 0xFF if c == 6 else rnd() >> 24
        buf[4:4 + n] = [v] * n
        out.append(f"fill {n} {v:02x} " + " ".join(hx(b, 2) for b in buf))
    for c in range(12):
        img = bytearray(rnd() >> 24 for _ in range(32))
        img[18] = img[19] = 0
        s = (rnd() % 8192, 4096, -(rnd() % 8192))
        m = [s16(img[2 * k] << 8 | img[2 * k + 1]) for k in range(9)]
        m = [s16((m[k] * s[k % 3]) >> 12) for k in range(9)]
        img2 = bytearray(img)
        for k in range(9):
            img2[2 * k:2 * k + 2] = struct.pack(">H", m[k] & 0xFFFF)
        out.append(f"codec {s[0]} {s[2]} {img.hex()} {img2.hex()}")
    return out


# Oracle mutants: plausible misreadings of a contract. Each must disagree
# with the unmodified production output, which shows the cases can tell the
# stated rule from the misreading.
def _mut_tier_noclamp(stage, argument, global_xp, caps=CAPS):
    return sum(argument >= t for t in THRESHOLDS), global_xp


def oracle_mutants():
    """Return (fixture, name, what, oracle function) rows."""
    def inv_with(**patch):
        def run(bits):
            saved = {k: globals()[k] for k in patch}
            globals().update(patch)
            try:
                return production_inventory(bits)
            finally:
                globals().update(saved)
        return run

    def xf_with(**patch):
        def run(bits):
            saved = {k: globals()[k] for k in patch}
            globals().update(patch)
            try:
                return production_transform(bits)
            finally:
                globals().update(saved)
        return run

    def sanitize_keep_urn(items):
        return [EMPTY if 13 <= v <= 46 else v for v in items]

    def tier_strict(stage, argument, global_xp, caps=CAPS):
        eff = argument
        if stage < 10 and caps[stage] < global_xp:
            eff = global_xp = caps[stage]
        return sum(eff > t for t in THRESHOLDS), global_xp

    def split_nowrap(t, v):
        hi = [trunc_div(x, 65536) for x in v]
        res = []
        for r in range(3):
            lo_p = (s16(v[0]) * t.m[r][0] + s16(v[1]) * t.m[r][1] + s16(v[2]) * t.m[r][2]) >> 12
            hi_p = (hi[0] * t.m[r][0] + hi[1] * t.m[r][1] + hi[2] * t.m[r][2]) >> 12
            res.append(s32(((hi_p << 16) + lo_p + t.t[r]) & M32))
        return res

    def triples_unsigned(buf, offsets, factor):
        for base in offsets:
            for i in range(base, base + 3):
                buf[i] = ((buf[i] * factor) & M32) // 128 & 0xFF

    def rot_double(left, right):
        out = [[0] * 3 for _ in range(3)]
        for i in range(3):
            for j in range(3):
                v = left[i][0] * right[0][j] + left[i][1] * right[1][j] + left[i][2] * right[2][j]
                out[i][j] = s16(int(v) >> 12)
        return out

    def pack_round(values):
        upper, lower = [], []
        for i in range(4):
            for j in range(2):
                a = round(values[4 * i + 2 * j] * 65536.0) & M32
                b = round(values[4 * i + 2 * j + 1] * 65536.0) & M32
                upper.append((a & 0xFFFF0000) | (b >> 16))
                lower.append(((a << 16) & 0xFFFF0000) | (b & 0xFFFF))
        return upper + lower

    return [
        ("production_inventory", "sanitize_keep_urn", "sanitizer that keeps the strength urn", inv_with(sanitize=sanitize_keep_urn)),
        ("production_inventory", "tier_noclamp", "tier without the stage cap", inv_with(tier_model=_mut_tier_noclamp)),
        ("production_inventory", "tier_strict", "thresholds compared with > instead of >=", inv_with(tier_model=tier_strict)),
        ("production_transform", "split_nowrap", "split-word dot product without 32-bit wrap", xf_with(split_words=split_nowrap)),
        ("production_transform", "triples_unsigned", "byte triples with an unsigned dividend", xf_with(scale_triples=triples_unsigned)),
        ("production_transform", "rot_double", "rotation product in exact arithmetic", xf_with(rot_product=rot_double)),
        ("production_transform", "pack_round", "16.16 packing that rounds instead of truncating", xf_with(pack16=pack_round)),
    ]


PRODUCTION = {
    "production_inventory": {
        "units": ("src/n64/resident/inventory/inventory.c", "src/n64/resident/inventory/evaluate_power_tier.c"),
        "functions": ("inventory_item_count", "inventory_find_first", "inventory_insert", "stock_inventory_sanitizer",
                      "stock_default_inventory_loader", "evaluate_power_tier"),
    },
    "production_selection": {
        "units": ("src/n64/resident/inventory/inventory_selection.c",),
        "functions": ("inventory_select_next", "inventory_select_previous"),
    },
    "production_transform": {
        "units": tuple(f"src/n64/resident/{u}.c" for u in (
            "math/transform_scale", "math/split_vector", "math/transform_install_rotation", "math/matrix_ops",
            "libultra/gu/guMtxF2L", "libultra/gu/guMtxL2F", "libultra/gu/guMtxIdentF", "libultra/gu/guMtxIdent",
            "math/scale_triples", "math/fill_bytes")),
        "functions": ("transform_copy_current", "transform_scale_columns", "transform_split_words",
                      "transform_install_rotation", "transform_multiply_rotation", "transform_set_translation",
                      "transform_rotation_xyz", "transform_rotation_yxz", "guMtxF2L", "guMtxL2F",
                      "guMtxIdentF", "guMtxIdent", "scale_single_byte_triple", "palette_scale_triples_12",
                      "palette_scale_triples_8", "fill_bytes"),
        "linked_not_counted": ("transform_premultiply_z", "view_project_packed_point"),
    },
}


# ---------------------------------------------------------------------------
# responsiveness.c

TICK_UNITS = 10**9          # ns x 30 per simulation tick
RATES = (30, 60, 75, 120, 144, 240, 1000, 0)


def jitter_schedule():
    rnd, t, out = XorShift(0x9E3779B9), 0, []
    for _ in range(600):
        out.append(t)
        t += 10**6 * (1 + rnd() % 50)
    return out


def event_times():
    return [((3 + e) * TICK_UNITS + e * TICK_UNITS // 16) // 30 for e in range(16)]


def response(frames, event):
    """Closed form: frame j shows ticks n = floor(30 t / 1e9); the event is
    latched by tick k = floor(30 e / 1e9) + 1."""
    k = 30 * event // TICK_UNITS + 1
    res = [[-1] * 3 for _ in range(2)]
    for t in frames:
        if t < event:
            continue
        n, alpha = divmod(30 * t, TICK_UNITS)
        lat = t - event
        shows = n >= k
        conds = ((shows, shows, shows),                                  # latest state
                 (shows, n > k or (n == k and alpha > 0), n >= k + 1))   # interpolated
        for p in range(2):
            for m in range(3):
                if res[p][m] < 0 and conds[p][m]:
                    res[p][m] = lat
    return res


def responsiveness(pointer_bits):
    out = [f"pointer_bits {pointer_bits}"]
    jit = jitter_schedule()
    for rate in RATES:
        frames = [j * 10**9 // rate for j in range(30 * rate)] if rate else jit
        for ev in event_times():
            r = response(frames, ev)
            out.append(f"resp {rate} {ev} " + " ".join(str(v) for row in r for v in row))
    return out


# ---------------------------------------------------------------------------
# lifetime.c

OVL_BASE = 0x802ECE30
BANK_SIZE = (0x4000, 0x9000, 0x2000, 0x6800)


def _ovl_lines():
    gens = [0] * 4
    state = {"resident": -1, "gen": 0}
    refs = []

    def load(b):
        gens[b] += 1
        state.update(resident=b, gen=gens[b])

    def unload():
        state["resident"] = -1

    def ref(b, off):
        refs.append((b, OVL_BASE + off, gens[b]))

    def resolve(r):
        b, a, g = r
        if a & 3:
            return "misaligned"
        if not OVL_BASE <= a < OVL_BASE + BANK_SIZE[b]:
            return "outside"
        if state["resident"] < 0:
            return "not_resident"
        if state["resident"] != b:
            return "other_bank"
        return "ok" if state["gen"] == g else "stale_load"

    def glob(a):
        b = state["resident"]
        return int(b >= 0 and OVL_BASE <= a < OVL_BASE + BANK_SIZE[b])

    out = []
    load(0)
    for off in (0x100, 0x3FFC, 0x4000, 0x102):
        ref(0, off)
    for step in range(6):
        if step == 1:
            unload(); load(1); ref(1, 0x100); ref(1, 0x8000)
        elif step == 2:
            unload()
        elif step == 3:
            load(0)
        elif step == 4:
            ref(0, 0x100)
        elif step == 5:
            unload(); load(3)
        cells = " ".join(f"{resolve(r)}/{glob(r[1])}" for r in refs)
        out.append(f"ovl step {step} resident {state['resident']} {state['gen']} {cells}")
    return out


def _pal_lines():
    n = 6
    active, size, refs, source, esize = [-1] * n, [0] * n, [0] * n, [0] * n, [0] * n
    out = []

    def show(op, result):
        out.append(f"pal {op} {result} " + " ".join(f"{active[i]}/{size[i]}/{refs[i]}" for i in range(n)))

    def free(i):
        active[i], esize[i], refs[i] = -1, 0, 0

    def acquire(src, sz):
        for i in range(n):                      # identity compared only for nonzero size entries
            if esize[i] and source[i] == src:
                refs[i] += 1
                return i + 0x80
        for i in range(n):                      # lowest free index (test choice)
            if active[i] == -1:
                active[i], size[i], source[i], refs[i], esize[i] = i, sz, src, 1, sz
                return i + 0x80
        return 0

    def release(h):
        i = h - 0x80
        if 0 <= i < n and active[i] != -1:
            refs[i] -= 1
            if refs[i] == 0:
                free(i)

    def bulk():
        for i in range(n):
            if active[i] != -1 and size[i] != 512:
                free(i)

    h0 = acquire(0x1000, 256); show("acquire", h0)
    h1 = acquire(0x2000, 512); show("acquire", h1)
    show("hit", acquire(0x1000, 256))
    show("acquire", acquire(0x3000, 256))
    release(h0); show("release", h0)
    show("hit", acquire(0x2000, 512))
    bulk(); show("bulk", 0)
    show("acquire", acquire(0x1000, 256))
    for _ in range(3):
        release(h1); show("release", h1)
    for k in range(7):
        show("fill", acquire(0x4000 + k * 16, 512 if k & 1 else 256))
    bulk(); show("bulk", 0)
    show("hit", acquire(0x4010, 512))
    return out


def lifetime(pointer_bits):
    return [f"pointer_bits {pointer_bits}", "layout handle 8 entry 8", *_ovl_lines(), *_pal_lines()]


def responsiveness_summary():
    """Mean and worst latency in ms per schedule, from the closed form."""
    labels = ("latest_pose", "latest_motion", "latest_full", "interp_pose", "interp_motion", "interp_full")
    rows = {}
    for line in responsiveness(64)[1:]:
        parts = line.split()
        rows.setdefault(parts[1], []).append([int(v) for v in parts[3:]])
    out = {}
    for rate, vals in rows.items():
        cols = list(zip(*vals))
        out["jitter" if rate == "0" else f"{rate}Hz"] = {
            labels[i]: {"mean_ms": round(sum(c) / len(c) / 1e6, 2), "max_ms": round(max(c) / 1e6, 2)}
            for i, c in enumerate(cols)}
    return out
