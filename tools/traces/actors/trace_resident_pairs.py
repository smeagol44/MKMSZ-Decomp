"""Check independently located N64/PS1 resident entries with synthetic inputs."""
import argparse
import itertools
import struct

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (UC_MIPS_REG_A0, UC_MIPS_REG_PC, UC_MIPS_REG_RA,
                                UC_MIPS_REG_S0, UC_MIPS_REG_SP, UC_MIPS_REG_V0)

from behavior import Machine, RETURN
from layout import DELTA, read_rom, require
from ports import JR, load_ps
from workpkg import closing_jump_target, epilogue_word, tail_references

CTRL, ACTOR, OTHER, PAD, DATA = 0x180000, 0x181000, 0x182000, 0x183000, 0x184000
K0 = 0x80000000
MASK = 0xFFFFFFFF


def machine(rom, exe, ps):
    m = Machine(exe if ps else rom[0x1000:0xB4FC0], ps)
    m.write(0xD8118 if ps else 0x2ECE20, [K0 + CTRL])
    m.write(CTRL + (0x3E0 if ps else 0x6E0), [K0 + ACTOR])
    return m


def call(m, start, end, *args):
    cpu = m.cpu
    require(m.read(start - K0 - 8, 1) == (JR,) and m.read(end - K0 - 8, 1) == (JR,),
            f"flanking returns {start:08X}")
    saved = {UC_MIPS_REG_SP: 0x801C0000, **{UC_MIPS_REG_S0 + i: 0xACE0 + i for i in range(8)}}
    for reg, value in saved.items():
        cpu.reg_write(reg, value)
    for i, arg in enumerate(args):
        cpu.reg_write(UC_MIPS_REG_A0 + i, arg & MASK)
    cpu.reg_write(UC_MIPS_REG_RA, RETURN)
    cpu.emu_start(start, RETURN, count=600)
    require(cpu.reg_read(UC_MIPS_REG_PC) == RETURN, f"return {start:08X}")
    require(all(cpu.reg_read(r) == v for r, v in saved.items()), "caller state")
    return cpu.reg_read(UC_MIPS_REG_V0)


def animation(m):
    edges = ((0x80042288, 0x8004229C, 0x800422B0, 0x800422C8, 0x800422E0) if m.ps else
             (0x80030298, 0x800302AC, 0x800302C0, 0x800302D4, 0x800302E8))
    offset = 0x300 if m.ps else 0x600
    for left, right in [(0, K0 + OTHER), (K0 + ACTOR, 0), (K0 + OTHER, K0 + ACTOR)]:
        for i, value in enumerate((3, 6, left, right)):
            base = CTRL + offset
            image = bytearray(b"\xa5" * 0x120)
            struct.pack_into(m.fmt + "I", image, 0x3C, left)
            struct.pack_into(m.fmt + "I", image, 0x48, right)
            m.cpu.mem_write(base, bytes(image))
            call(m, edges[i], edges[i + 1])
            if i < 2:
                struct.pack_into(m.fmt + "H", image, 0xA6, value)
            else:
                struct.pack_into(m.fmt + "I", image, 0x114, value)
            require(m.cpu.mem_read(base, len(image)) == image, "controller write")


def player(m):
    kind, poll, wait = (((0x8003CC58, 0x8003CC88), (0x8003CDF0, 0x8003CE78), 0x800389B8)
                        if m.ps else
                        ((0x8002B0D4, 0x8002B0F8), (0x8002B234, 0x8002B2B0), 0x80028794))
    for key in (0, 1, 0x7FFF, 0x8000, 0xFFFF):
        m.cpu.mem_write(ACTOR + 0x78, struct.pack(m.fmt + "H", key))
        for arg in (key, key + 1, key | 0x10000):
            require(call(m, *kind, arg) == (0x8000 if key == arg else 0x4000), "kind")

    def sample(cpu, pc, size, data):
        nonlocal tick
        require(cpu.reg_read(UC_MIPS_REG_A0) == 1, "wait length")
        tick += 1
        cpu.mem_write(PAD, struct.pack(m.fmt + "H", keys[tick]))
        cpu.reg_write(UC_MIPS_REG_PC, cpu.reg_read(UC_MIPS_REG_RA))

    m.write(CTRL + (0x338 if m.ps else 0x638), [K0 + PAD])
    hook = m.cpu.hook_add(UC_HOOK_CODE, sample, begin=wait, end=wait)
    masks = (0, 0x1000, 0x2000, 0x3000, 0x8000, 0x9000, 0xBFFF)
    for seq in itertools.product(masks, repeat=3):
        tick = 0
        keys = (*seq, 0xFFFF)
        m.cpu.mem_write(PAD, struct.pack(m.fmt + "H", keys[0]))
        result = call(m, *poll)
        first = next((i for i, key in enumerate(keys)
                      if key & 0x3000 == 0x3000 or key & 0x9000 == 0x9000), 3)
        want = 0 if first == 3 else 1 if keys[first] & 0x3000 == 0x3000 else 2
        require((result, tick) == (want, first), (seq, result, tick))
    m.cpu.hook_del(hook)


def coefficients(m):
    starts = (0x80036934, 0x8003698C, 0x800369EC) if m.ps else (0x80026B70, 0x80026BC8, 0x80026C28)
    bases = [(-1, 3, -3, 1, 3, -6, 3, 0, -3, 3, 0, 0, 1, 0, 0, 0),
             (-1, 3, -3, 1, 3, -6, 3, 0, -3, 0, 3, 0, 1, 4, 1, 0)]
    for i, scale in enumerate((256, 8192)):
        m.cpu.mem_write(DATA - 4, b"\x5a" * 72)
        call(m, starts[i], starts[i + 1], K0 + DATA)
        want = struct.pack(m.fmt + "16i", *(scale * v for v in bases[i]))
        require(m.cpu.mem_read(DATA - 4, 72) == b"\x5a" * 4 + want + b"\x5a" * 4, "coefficients")


def triggers(m):
    actor, scalar, scan, upper, lower, count, table, flags = (
        ((0x800476D8, 0x8004770C), (0x80047770, 0x800477A0), 0x800478AC,
         0x80047978, 0x80047994, 0xD7E10, 0xD7D88, 0xF9198)
        if m.ps else
        ((0x80034BD0, 0x80034C00), (0x80034C60, 0x80034C8C), 0x80034D80,
         0x80034E40, 0x80034E58, 0x2C0D58, 0x2E729C, 0xC2458))
    m.write(count, [2])
    m.write(table, [K0 + DATA])
    m.write(DATA, [0, 0, 0, 999, 999])
    m.write(DATA + 0x3C, [10, 6, 0, 9, 8])
    for y in (-3, -2, 0, 6, 7):
        fixed = y * 256 + 255
        m.write(ACTOR + 0x30, [fixed & MASK])
        inside = -2 <= y <= 6
        require(call(m, *actor, K0 + ACTOR, K0 + DATA + 0x3C) == inside, "actor Y")
        require(call(m, *scalar, fixed, K0 + DATA + 0x3C) == inside, "scalar Y")
        for enable, margin, x in itertools.product((0, 128), (-1, 0, 1), range(4, 17)):
            m.cpu.mem_write(flags, bytes((0, enable)))
            m.write(ACTOR + 0x2C, [x * 256])
            want = bool(enable) and inside and abs(x - 10) <= 4 + margin
            require(call(m, scan, upper, K0 + ACTOR, margin) == want, (enable, margin, x, y))
    for x, step, limit in itertools.product((-2**31, -1, 0, 2**31 - 1), (-1, 0, 1), (-3, 0, 3)):
        for start, end, delta, bound in [(upper, lower, step, min),
                                         (lower, 0x800479B0 if m.ps else 0x80034E70, -step, max)]:
            wrapped = (x + delta + 2**31) % 2**32 - 2**31
            require(call(m, start, end, x, step, limit) == (bound(wrapped, limit) & MASK), "clamp")


def loop_tails(rom):
    for start, tail, end, top in ((0x8002F5CC, 0x8002F8A4, 0x8002F8C4, 0x8002F60C),
                                  (0x8002F8C4, 0x8002FAEC, 0x8002FB08, 0x8002F900)):
        head = rom[start - DELTA:tail - DELTA]
        words = [w for w, in struct.iter_unpack(">I", rom[tail - DELTA:end - DELTA])]
        require(closing_jump_target(head, start) == top, "back edge")
        require(all(map(epilogue_word, words)) and words.count(JR) == 1 and words[-2] == JR,
                "detached return")
        refs = tail_references(rom, "global", tail - 4, end, range(tail - DELTA, end - DELTA, 4))
        require(not refs, refs)


def approach(m):
    # Each executable has distinct call targets, globals and controller offsets.
    names = ("clear", "init", "draw", "idle", "advance", "wait", "facing", "turn", "run",
             "high", "middle", "low", "first", "fixed")
    addresses = ((0x8003CD74, 0x800470DC, 0x80032C74, 0x80041E8C, 0x80043980, 0x800389B8,
                  0x80046E18, 0x80043E74, 0x800409A8, 0x80045778, 0x80045698, 0x80045678,
                  0x80045758, 0x80041A18) if m.ps else
                 (0x8002B1C0, 0x80034658, 0x80015F80, 0x8002FF50, 0x8003174C, 0x80028794,
                  0x800343E8, 0x80031C10, 0x8002EB38, 0x80032F9C, 0x80032EBC, 0x80032E9C,
                  0x80032F7C, 0x8002FB08))
    targets = dict(zip(addresses, names, strict=True))
    entries, ctrl, flag, owner, player = (
        ((0x80041484, 0x800417A8, 0x80041A18), CTRL + 0x300, 0xD8220, 0xD7F88, 0xD7E04)
        if m.ps else
        ((0x8002F5CC, 0x8002F8C4, 0x8002FB08), CTRL + 0x600, 0xC11D8, 0x2C1AC0, 0x2E73DC))
    m.write(player, [K0 + OTHER])
    m.write(OTHER + 0x2C, [0x7FFFFF00])

    def position(distance):
        m.write(ACTOR + 0x2C, [(0x7FFFFF00 + distance * 256) & MASK])

    def observe(cpu, pc, size, data):
        if start <= pc < end:
            return
        name = targets[pc]
        arg = cpu.reg_read(UC_MIPS_REG_A0)
        value = 0xDEADBEEF
        if name == "draw":
            if arg == 32 and "draw32" in events:
                cpu.emu_stop()
                return
            require(arg in (32, 256), "random bound")
            name += str(arg)
            value = choice if arg == 256 and "draw256" not in events and select else 2
        elif name == "clear":
            require(arg == K0 + ACTOR, "cached actor")
        elif name == "facing":
            value = facing
        elif name == "wait":
            require(arg == 1, "movement wait")
            tick = events.count("wait")
            if tick == 0:
                m.write(flag, [0])
            elif tick == 1:
                m.write(owner, [K0 + DATA])
            elif tick == 2:
                m.cpu.mem_write(ctrl + 0xCE, struct.pack(m.fmt + "H", int(dx <= 128)))
                position(dx)
            elif tick == 3:
                position(-96 if dx < 0 else 96)
        events.append(name)
        cpu.reg_write(UC_MIPS_REG_V0, value)
        cpu.reg_write(UC_MIPS_REG_PC, cpu.reg_read(UC_MIPS_REG_RA))

    hook = m.cpu.hook_add(UC_HOOK_CODE, observe)
    for index, (start, end) in enumerate(itertools.pairwise(entries)):
        select = index == 0
        require(m.read(start - K0 - 8, 1) == (JR,) and m.read(end - K0 - 8, 1) == (JR,), "frames")
        cases = itertools.chain.from_iterable(
            itertools.product([d], (64, 65, 120, 121, 180, 181) if select and abs(d) <= 128 else (64,),
                              (0x4000, 0x8000) if select else (0x8000,))
            for d in (-129, -128, 128, 129))
        for dx, choice, facing in cases:
            m.write(flag, [1])
            m.write(owner, [0])
            m.cpu.mem_write(ctrl + 0xCE, b"\0\0")
            m.cpu.mem_write(ctrl + 0xAA, b"\x55\x55")
            position(128)
            events = []
            m.cpu.reg_write(UC_MIPS_REG_SP, 0x801C0000)
            m.cpu.emu_start(start, RETURN, count=1000)
            require(m.cpu.reg_read(UC_MIPS_REG_PC) == addresses[2], "next draw")
            require(m.cpu.mem_read(ctrl + 0xAA, 2) == b"\0\0", "initial action")
            tick = ["advance", "wait"]
            expected = ["clear", "init", "draw32", "idle", "clear"] + tick * 3
            check = (["facing", "turn"] if facing == 0x4000 else ["facing"]) if select else []
            if abs(dx) > 128:
                expected += check + ["run"] + tick
            else:
                move = "high" if choice > 180 else "middle" if choice > 120 else "low" if choice > 64 else "first"
                expected += ["clear"] + check + (["draw256", move] if select else ["fixed"])
                expected += ["draw256", "idle"] + tick * 2
            require(events == expected, (start, dx, choice, facing, events))
    m.cpu.hook_del(hook)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    parser.add_argument("archive")
    args = parser.parse_args()
    rom, exe = read_rom(args.rom), load_ps(args.archive)[0]
    loop_tails(rom)
    for ps in (False, True):
        for test in (animation, player, coefficients, triggers, approach):
            test(machine(rom, exe, ps))
        print("PS1" if ps else "N64", "15 resident entries passed, including 32 scripted movement traces")
