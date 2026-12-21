"""A small software model of the PlayStation geometry coprocessor for bounded probes.

Unicorn has no COP2. This model replaces every COP2 instruction in a loaded
image with a no-op and applies its effect from a code hook, so delay slots
keep their meaning. It implements the register file and only the commands
that the probed SLUS-00476 routines execute. Any other command raises.

Behavior follows the public PSX-SPX description of the geometry engine
(https://psx-spx.consoledev.net/geometrytransformationenginegte/): 44-bit
accumulators are not modeled, register saturation and the reciprocal table
are. It has no timing and was not compared with hardware.
"""

import struct

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_0

from layout import require

RECIPROCAL = tuple(max(0, (0x40000 // (i + 0x100) + 1) // 2 - 0x101) for i in range(0x101))


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def s32(v):
    v &= 0xFFFFFFFF
    return v - 0x100000000 if v & 0x80000000 else v


def divide(h, z):
    """H / SZ3 in 16.16, saturating at 0x1FFFF, with the hardware reciprocal."""
    if h >= z * 2:
        return 0x1FFFF, True
    shift = 16 - z.bit_length()
    n, d = h << shift, z << shift
    u = RECIPROCAL[(d - 0x7FC0) >> 7] + 0x101
    d = (0x2000080 - d * u) >> 8
    d = (0x80 + d * u) >> 8
    return min(0x1FFFF, (n * d + 0x8000) >> 16), False


class Gte:
    def __init__(self):
        self.data = [0] * 32
        self.ctrl = [0] * 32
        self.commands = {}

    # Control registers 0-4 pack a rotation matrix, 5-7 hold the translation.
    def rotation(self):
        flat = []
        for word in self.ctrl[:4]:
            flat += [s16(word), s16(word >> 16)]
        flat.append(s16(self.ctrl[4]))
        return flat[0:3], flat[3:6], flat[6:9]

    def vector(self, n):
        require(n < 3, "vector from IR is not modeled")
        xy, z = self.data[2 * n], self.data[2 * n + 1]
        return s16(xy), s16(xy >> 16), s16(z)

    def clamp(self, value, low, high, bit):
        if value < low or value > high:
            self.flag |= 1 << bit
        return min(max(value, low), high)

    def transform(self, vector, translate, sf, lm):
        base = [s32(v) for v in self.ctrl[5:8]] if translate else (0, 0, 0)
        for i, (row, t) in enumerate(zip(self.rotation(), base)):
            total = (t << 12) + sum(a * b for a, b in zip(row, vector))
            require(-1 << 43 <= total < 1 << 43, "accumulator overflow is not modeled")
            self.data[25 + i] = (total >> 12 * sf) & 0xFFFFFFFF
            self.data[9 + i] = self.clamp(s32(self.data[25 + i]), 0 if lm else -0x8000, 0x7FFF,
                                          24 - i) & 0xFFFFFFFF

    def perspective(self, vector, sf, lm):
        self.transform(vector, True, sf, lm)
        self.data[16:19] = self.data[17:20]
        depth = s32(self.data[27]) >> (0 if sf else 12)
        self.data[19] = self.clamp(depth, 0, 0xFFFF, 18)
        ratio, overflow = divide(self.ctrl[26] & 0xFFFF, self.data[19])
        if overflow:
            self.flag |= 1 << 17
        x = (ratio * s32(self.data[9]) + s32(self.ctrl[24])) >> 16
        y = (ratio * s32(self.data[10]) + s32(self.ctrl[25])) >> 16
        x, y = self.clamp(x, -0x400, 0x3FF, 14), self.clamp(y, -0x400, 0x3FF, 13)
        self.data[12:14] = self.data[13:15]
        self.data[14] = (x & 0xFFFF) | (y & 0xFFFF) << 16
        fog = ratio * s16(self.ctrl[27]) + s32(self.ctrl[28])
        self.data[24] = fog & 0xFFFFFFFF
        self.data[8] = self.clamp(fog >> 12, 0, 0x1000, 12)

    def command(self, word):
        op, sf, lm = word & 0x3F, word >> 19 & 1, word >> 10 & 1
        self.commands[op] = self.commands.get(op, 0) + 1
        self.flag = 0
        if op == 0x01:                                  # RTPS
            self.perspective(self.vector(0), sf, lm)
        elif op == 0x30:                                # RTPT
            for n in range(3):
                self.perspective(self.vector(n), sf, lm)
        elif op == 0x12:                                # MVMVA, rotation matrix only
            require(word >> 17 & 3 == 0 and word >> 13 & 3 in (0, 3), f"MVMVA form {word:08X}")
            self.transform(self.vector(word >> 15 & 3), word >> 13 & 3 == 0, sf, lm)
        elif op == 0x06:                                # NCLIP
            (ax, ay), (bx, by), (cx, cy) = ((s16(v), s16(v >> 16)) for v in self.data[12:15])
            self.data[24] = (ax * (by - cy) + bx * (cy - ay) + cx * (ay - by)) & 0xFFFFFFFF
        elif op in (0x28, 0x3D):                        # SQR, GPF
            for i in range(3):
                ir = s32(self.data[9 + i])
                value = ir * (ir if op == 0x28 else s16(self.data[8])) >> 12 * sf
                self.data[25 + i] = value & 0xFFFFFFFF
                self.data[9 + i] = self.clamp(value, 0 if lm else -0x8000, 0x7FFF,
                                              24 - i) & 0xFFFFFFFF
        else:
            raise ValueError(f"unmodeled geometry command {word:08X}")
        if self.flag & 0x7F87E000:
            self.flag |= 1 << 31
        self.ctrl[31] = self.flag

    def read(self, n):
        if n == 15:
            return self.data[14]
        require(n not in (28, 29), "IRGB read is not modeled")
        return self.data[n] & 0xFFFFFFFF

    def write(self, n, value):
        if n == 15:
            self.data[12:15] = self.data[13:15] + [value]
        elif n in (1, 3, 5, 8, 9, 10, 11):
            self.data[n] = s16(value) & 0xFFFFFFFF
        elif n in (16, 17, 18, 19):
            self.data[n] = value & 0xFFFF
        else:
            require(n < 28 or n == 30, "IRGB writes are not modeled")
            self.data[n] = value & 0xFFFFFFFF
            if n == 30:                                 # leading bits equal to the sign
                self.data[31] = 32 - (value ^ (s32(value) >> 31) & 0xFFFFFFFF).bit_length()


def install(cpu, start, end):
    """Replace COP2 words in [start, end) of a little-endian guest. Returns the Gte."""
    gte, sites = Gte(), {}
    code = cpu.mem_read(start & 0x3FFFFF, end - start)
    for i, (word,) in enumerate(struct.iter_unpack("<I", bytes(code))):
        if word >> 26 in (0x12, 0x32, 0x3A):
            sites[start + 4 * i] = word
            cpu.mem_write((start + 4 * i) & 0x3FFFFF, bytes(4))

    def reg(n):
        return UC_MIPS_REG_0 + n

    def step(uc, pc, _size, _data):
        word = sites.get(pc)
        if word is None:
            return
        rs, rt, rd = word >> 21 & 31, word >> 16 & 31, word >> 11 & 31
        if word >> 26 == 0x12:
            if rs & 16:
                gte.command(word)
            elif rs == 0:
                uc.reg_write(reg(rt), gte.read(rd))
            elif rs == 2:
                uc.reg_write(reg(rt), gte.ctrl[rd])
            elif rs == 4:
                gte.write(rd, uc.reg_read(reg(rt)))
            elif rs == 6:
                gte.ctrl[rd] = uc.reg_read(reg(rt)) & 0xFFFFFFFF
            else:
                raise ValueError(f"coprocessor form {word:08X}")
            return
        address = (uc.reg_read(reg(rs)) + s16(word)) & 0x3FFFFF
        if word >> 26 == 0x32:
            gte.write(rt, struct.unpack("<I", uc.mem_read(address, 4))[0])
        else:
            uc.mem_write(address, struct.pack("<I", gte.read(rt)))

    cpu.hook_add(UC_HOOK_CODE, step)
    gte.sites = sites
    return gte
