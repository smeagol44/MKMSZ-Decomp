"""Probe the USA Rev 0 boot handshake, pulse packets and teardown with stubbed SI."""
import argparse

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_SP

from engine_contracts import ARGS, Probe, STACK, phys
from layout import read_rom, require
from traces.platform.trace_pad_pif import ACQUIRE, COMMAND, COUNT, PIF, PORTS, PRESENT, RECEIVE, RELEASE, TRANSFER

QUEUE, DEVICE, REPLY = 0x802E72A8, 0x802C1888, 0x802E8250
START, STOP = 0x800C2848, 0x802E72D0
WRITE, READ = 0x80093880, 0x800934A0
PROBE, PREPARE = 0x8008B430, 0x8008D2F0
PULSE = ((0x8008D160, START, 1, 0xEB), (0x8008CFD0, STOP, 0, 0))


def boot(p, clock, now):
    """Execute the 64-bit time reader and divider. Stub the CP0 and timer services."""
    timer, send = 0x8008F5C0, 0x8008F320
    p.put(0x800A8F70, 0)
    p.put(0x800A8FC0, clock, 8)
    p.put(0x80111FB0, now, 8)
    p.put(0x800BF300, 0)
    calls = []
    stubs = {0x8008EAB0: 0, 0x8008E910: 0, 0x8008EAD0: 0, timer: 0, send: 0,
             TRANSFER: 0, RECEIVE: 0}

    def service(cpu, pc, *_):
        if pc not in (timer, send, TRANSFER, RECEIVE):
            return
        a, b, c, d = map(p.reg, ARGS)
        if pc == timer:
            sp = p.reg(UC_MIPS_REG_SP)
            require((a, c << 32 | d, p.get(sp + 16, 8), p.get(sp + 24), p.get(sp + 28)) ==
                    (sp + 32, clock // 2 - now, 0, sp + 64, sp + 88), "one-shot timer")
        if pc == TRANSFER:
            require(b == PIF and p.get(COUNT, 1) == 4, "boot SI packet")
            stubs[TRANSFER] = 7 if a else 9
            if not a:
                for i in range(4):
                    p.put(PIF + 8 * i + 2, i << 6, 1)
        if pc == RECEIVE:
            require(c == 1 and b == STACK - 40, "blocking receive")
        calls.append((pc, a))

    hook = p.cpu.hook_add(UC_HOOK_CODE, service)
    try:
        args = (QUEUE, PRESENT, PORTS)
        require(p.run(PROBE, args=args, stubs=stubs)[0] == 9, "read return")
        expected = [(timer, STACK - 96), (RECEIVE, STACK - 64)] if now < clock // 2 else []
        expected += [(TRANSFER, 1), (RECEIVE, QUEUE), (TRANSFER, 0), (RECEIVE, QUEUE),
                     (send, 0x802ECE00)]
        require(calls == expected and p.get(PRESENT, 1) == 1 and p.get(COMMAND, 1) == 0 and
                p.get(0x802E83D0) == 1 and p.get(0x802E83D4) == 0x802C0FFC, "boot handshake")
        calls.clear()
        require(p.run(PROBE, args=args, stubs=stubs)[0] == 0 and not calls, "boot latch")
    finally:
        p.cpu.hook_del(hook)


def prepare(p, channel, writes, read, last, result):
    p.fill(DEVICE, 0x68, 0x55)
    for _, base, *_ in PULSE:
        p.fill(base, 4 * 64, 0xAA)
    calls = []
    stubs = {WRITE: 0, READ: read}

    def ram(cpu, pc, *_):
        if pc not in stubs:
            return
        queue, port, block, data = map(p.reg, ARGS)
        require((queue, port, block) == (QUEUE, channel, 0x400), "RAM request")
        if pc == WRITE:
            require(p.get(p.reg(UC_MIPS_REG_SP) + 16) == 0 and
                    cpu.mem_read(phys(data), 32) == b"\x80" * 32, "RAM write")
            stubs[WRITE] = writes[len(calls)]
        else:
            p.fill(data, 31, 0x55)
            p.put(data + 31, last, 1)
        calls.append(pc)

    hook = p.cpu.hook_add(UC_HOOK_CODE, ram)
    try:
        code = p.run(PREPARE, args=(QUEUE, DEVICE, channel), stubs=stubs)[0]
    finally:
        p.cpu.hook_del(hook)
    require(code == result and calls == [WRITE] * len(writes) + ([READ] if not writes[-1] else []),
            "setup outcomes")
    require([p.get(DEVICE + off) for off in (0, 4, 8)] == [0, QUEUE, channel] and
            p.get(DEVICE + 0x65, 1) == 0x80, "descriptor before probe")
    for _, base, value, crc in PULSE:
        for port in range(4):
            start = base + 64 * port
            packet = p.cpu.mem_read(phys(start), 64)
            if result or channel != port:
                require(packet == b"\xaa" * 64, "unselected command modified")
                continue
            expected = b"\0" * port + b"\xff\x23\x01\x03\xc0\x1b" + bytes([value]) * 32 + b"\xff"
            # Skip the byte of tail padding copied with the packet.
            require(packet[:port + 39] == expected and packet[port + 40:] ==
                    b"\xfe" + bytes(22 - port) + b"\1", "command layout")
            require(p.run(0x80093438, args=(start + port + 6,))[0] == crc, "stock data CRC")


def transfers(p, channel):
    events = []
    stubs = {ACQUIRE: 0, RELEASE: 0, TRANSFER: 7, RECEIVE: 9}

    def observe(cpu, pc, *_):
        if pc in stubs:
            args = tuple(map(p.reg, ARGS))
            n = {TRANSFER: 2, RECEIVE: 3}.get(pc, 0)
            events.append((pc, *args[:n]))

    hook = p.cpu.hook_add(UC_HOOK_CODE, observe)
    try:
        wait = (RECEIVE, QUEUE, 0, 1)
        for pc, base, _, crc in PULSE:
            for flags in range(4):
                for mismatch in (0, 1):
                    p.fill(REPLY, 64, 0xFF)
                    p.put(REPLY + channel + 2, flags << 6 | 1, 1)
                    p.put(REPLY + channel + 38, crc ^ mismatch, 1)
                    events.clear()
                    code = p.run(pc, args=(DEVICE,), stubs=stubs)[0]
                    require(code == (flags * 4 or mismatch * 4), "response precedence")
                    require(p.get(COMMAND, 1) == 3 and events == [
                        (ACQUIRE,), (TRANSFER, 1, base + 64 * channel), wait,
                        (TRANSFER, 0, REPLY), wait, (RELEASE,)], "SI serialization")
    finally:
        p.cpu.hook_del(hook)


def teardown(p):
    # Re-initialization failure leaves the old packet live. Follow the real
    # worker with synchronous waits and the separate cancellation entry.
    remove, wait, exit_process = 0x80028488, 0x80028794, 0x80028564
    events = []
    stubs = {WRITE: 7, ACQUIRE: 0, RELEASE: 0, TRANSFER: 0, RECEIVE: 0,
             wait: 0, exit_process: 0, remove: 0}

    def observe(cpu, pc, *_):
        a, b = map(p.reg, ARGS[:2])
        if pc == TRANSFER and a:
            events.append(b)
        elif pc == wait:
            events.append((a, p.get(0x8009A5A4)))
        elif pc in (WRITE, exit_process, remove):
            events.append(pc)

    hook = p.cpu.hook_add(UC_HOOK_CODE, observe)
    try:
        p.put(0x800A0318, 1)
        p.put(0x802C19F8, 1, 2)
        p.put(0x800EEB88, 2, 2)
        p.put(0x800BF310, 3, 2)
        p.fill(REPLY, 64, 0xFF)
        p.run(0x8000209C, stubs=stubs)
        require(events == [START, (2, 1), STOP, (3, 0), WRITE, STOP, exit_process] and
                p.get(0x802C19F8, 2) == 0xFFFC, "worker ignores status and completes both waits")
        events.clear()
        p.run(0x80001F0C, stubs=stubs)
        require(events == [WRITE, STOP, remove], "cancellation order")
    finally:
        p.cpu.hook_del(hook)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    p = Probe(read_rom(parser.parse_args().rom))
    for now in (0, 40, 41, 42, 0x100000000):
        boot(p, 83, now)
    boot(p, 0x400000002, 0xFFFFFFFF)
    for case in [([1], 0, 0, 1), ([2, 2], 0, 0, 2), ([0], 2, 0, 4),
                 ([0], 5, 0, 5), ([0], 0, 0x7F, 11)]:
        prepare(p, 0, *case)
    for port in (1, 2, 3, 0):
        prepare(p, port, [2, 0], 0, 0x80, 0)
        transfers(p, port)
    teardown(p)
    print("Six boot boundaries, nine setups, 64 pulse responses and two teardown paths passed")
