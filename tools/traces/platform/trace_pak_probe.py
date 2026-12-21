"""Probe retained accessory status and ID bytes in private copies of the borrowed stack."""
from argparse import ArgumentParser
from struct import pack, unpack

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_SP

from engine_contracts import ARGS, STACK, Probe, phys
from layout import read_rom, require
from traces.platform.trace_pad_pif import ACQUIRE, COUNT, RECEIVE, RELEASE, TRANSFER

PROBE, OPEN, PORT = 0x8003C5CC, 0x8008CB60, 0x8008CED0
REPLY, QUEUE, DEVICE = 0x802E8250, 0x802E72A8, 0x801AE688
CHECK, REPAIR, CHECKER = 0x80093FBC, 0x80093CDC, 0x800946F0
WRITE, READ = 0x80093880, 0x800934A0
SI = {TRANSFER: 0, RECEIVE: 0, ACQUIRE: 0, RELEASE: 0}


def port(p):
    p.put(COUNT, 1, 1)
    events = []

    def respond(cpu, pc, *_):
        if pc in (TRANSFER, RECEIVE):
            a, b, c = map(p.reg, ARGS[:3])
            events.append((a, b) if pc == TRANSFER else (a, c))
            if pc == TRANSFER and not a:
                p.put(REPLY + 2, (flags << 6) | 3, 1)
                p.put(REPLY + 6, status, 1)

    hook = p.cpu.hook_add(UC_HOOK_CODE, respond)
    try:
        for retained in range(8):
            for flags in range(4):
                for status in range(8):
                    events.clear()
                    p.put(STACK - 0x40 + 0x12, retained, 1)
                    result = p.run(PORT, args=(QUEUE, 0), stubs={**SI, TRANSFER: 7})[0]
                    value = retained if flags else status
                    expected = 2 if value & 3 == 3 else 1 if flags or not value & 1 else 4 if value & 4 else 7
                    require(result == expected, ("port status", flags, status, retained))
                    require(events == [(1, REPLY), (QUEUE, 1), (0, REPLY), (QUEUE, 1)], "SI order")
    finally:
        p.cpu.hook_del(hook)


def retries(rom, failures):
    p = Probe(rom)
    p.put(COUNT, 1, 1)
    p.put(0x80111ECC, 0x80300000)
    top = 0x80302008
    attempts, inherited = [], []

    def respond(cpu, pc, *_):
        if pc == PROBE:
            attempts.append(p.reg(UC_MIPS_REG_SP))
        if pc == TRANSFER and not p.reg(ARGS[0]):
            inherited.append(p.get(top - 0xBE, 1))
            n = len(attempts)
            # A successful status pair triggers recursion. Later errors
            # do not replace that pair. A clean absent reply breaks it.
            p.put(REPLY + 2, 0x43 if 1 < n <= failures + 1 else 3, 1)
            p.put(REPLY + 6, 3 if n == 1 else 0, 1)

    p.cpu.hook_add(UC_HOOK_CODE, respond)
    code = p.run(PROBE, stubs=SI, count=40000)[0]
    require(attempts == [STACK - i*32 for i in range(failures + 2)], "recursive stack growth")
    require(inherited == [0] + [3]*(failures + 1) and p.get(top) == STACK - len(attempts)*32,
            "same borrowed status byte, new parked stack")
    require(code == 1 and p.reg(UC_MIPS_REG_SP) == STACK and
            p.get(0x800A0314) == p.get(0x800A0318) == 0, "eventual unwind")


def identity(flags, banks, version):
    prefix = bytes(24) + pack(">HBB", flags, banks, version)
    words = unpack(">14H", prefix)
    return prefix + pack(">HH", sum(words) & 65535, sum(~v for v in words) & 65535)


def opening(p, seed, check=0, repair=0, label=0, checker=0, repaired=1):
    # A changed checksum forces the ID path. A matching stale checksum
    # can bypass that path even though the later filesystem check remains.
    original = STACK - 0x70 + 0x10
    p.cpu.mem_write(phys(original), seed)
    p.fill(DEVICE, 104, 0xDD)
    events = []
    stubs = {**SI, WRITE: 0, READ: label, CHECK: check, REPAIR: repair, CHECKER: checker}

    def service(cpu, pc, *_):
        if pc not in stubs:
            return
        a, b, c, d = map(p.reg, ARGS)
        if pc == TRANSFER and not a:
            p.put(REPLY + 2, 3, 1)
            p.put(REPLY + 6, 1, 1)
        if pc == WRITE:
            require((a, b, c) == (QUEUE, 0, 0x400) and
                    cpu.mem_read(phys(d), 32) == bytes(32), "bank zero")
        if pc == CHECK:
            require((a, b) == (DEVICE, original), "check address")
            cpu.mem_write(phys(b), identity(0, 2, 3))
        if pc == REPAIR:
            require((a, b, c) == (DEVICE, original, original + 32), "repair destination")
            cpu.mem_write(phys(c), identity(repaired, 4, 5))
        if pc == READ:
            require((a, b, c, d) == (QUEUE, 0, 7, DEVICE + 44), "label request")
        if pc in (WRITE, READ, CHECK, REPAIR, CHECKER):
            events.append(pc)

    hook = p.cpu.hook_add(UC_HOOK_CODE, service)
    try:
        code = p.run(OPEN, args=(QUEUE, DEVICE, 0), stubs=stubs)[0]
    finally:
        p.cpu.hook_del(hook)
    success = seed == identity(1, 1, 2)
    expected = [WRITE]
    if not success:
        expected += [CHECK] + ([] if check else [REPAIR])
    if not (check or repair) and repaired:
        expected += [READ] + ([] if label else [CHECKER])
        banks, version = (1, 2) if success else (4, 5)
        require(p.get(DEVICE + 100, 1) == banks and
                [p.get(DEVICE + off) for off in range(76, 100, 4)] ==
                [version, 16, 8, 8*(1 + banks), 8*(1 + 2*banks), 3 + 2*banks], "media layout")
    require(events == expected and code == (check or repair or (11 if not repaired else label or checker)),
            ("ID service path", events, code))
    require(p.get(DEVICE) == int(CHECKER in events), "state set despite checker error")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    p = Probe(rom)
    port(p)
    for n in (0, 1, 5):
        retries(rom, n)
    opening(p, identity(1, 1, 2))
    for kwargs in ({}, {"check": 4}, {"repair": 10}, {"repaired": 0}, {"label": 5}, {"checker": 3}):
        opening(p, bytes(32), **kwargs)
    print("256 retained-status cases, three retry chains and seven ID paths passed")
