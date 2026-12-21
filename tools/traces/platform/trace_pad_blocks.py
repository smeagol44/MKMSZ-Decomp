"""Replay the two block builders and both stock SI request loops, off hardware."""
import argparse
from unicorn import UC_HOOK_CODE

from engine_contracts import ARGS, Probe, STACK, phys
from layout import read_rom, require
from traces.platform.trace_pad_pif import ACQUIRE, RELEASE, TRANSFER, RECEIVE
from traces.platform.trace_resident_io import check_contract

PACK_READ, PACK_WRITE = 0x800936D4, 0x80093AA0
READ, WRITE = 0x800934A0, 0x80093880
PIF, DATA, QUEUE = 0x802E8250, 0x80302000, 0x80302100
ADDRESS, CHECK, STATUS = 0x800933F0, 0x80093438, 0x8008CED0
PAYLOAD = bytes(range(32))


def builders(rom):
    p = Probe(rom)
    p.cpu.mem_write(phys(DATA), PAYLOAD)
    for channel in range(4):
        for block in (0, 1, 7, 0x400, 0x600, 0x7FF):
            addr = ((block << 5) | p.run(ADDRESS, args=(block,))[0]).to_bytes(2, "big")
            for entry in (PACK_READ, PACK_WRITE):
                write = entry == PACK_WRITE
                command = bytes((0xFF, 35, 1, 3) if write else (0xFF, 3, 33, 2))
                body = PAYLOAD if write else bytes([0xFF])*32
                for pad in (0x00, 0xAB, 0xFF):
                    p.fill(PIF-1, 66, 0xCD)
                    p.put(STACK-0x58+0x37, pad, 1)
                    p.run(entry, args=(channel, block, DATA))
                    expected = bytearray(64)
                    expected[-1] = 1
                    expected[channel:channel+41] = command + addr + body + bytes((255, pad, 254))
                    require(p.cpu.mem_read(phys(PIF-1), 66) == b"\xCD" + expected + b"\xCD",
                            (entry, channel, block, pad))


def transactions(rom):
    for entry in (READ, WRITE):
        for port in range(4):
            for fault, code, attempts in (("ok", 0, 1), ("bad reply", 1, 1),
                                          ("retry", 0, 2), ("persistent", 4, 4)):
                p = Probe(rom)
                p.cpu.mem_write(phys(DATA), PAYLOAD)
                crc = p.run(CHECK, args=(DATA,))[0] & 255
                if entry == READ:
                    p.fill(DATA, 32, 0xA5)
                events = []

                def device(cpu, pc, *_):
                    if pc == TRANSFER:
                        direction = p.reg(ARGS[0])
                        require(p.reg(ARGS[1]) == PIF, "shared buffer")
                        events.append(direction)
                        if direction == 0:
                            start = PIF + port
                            if fault == "bad reply":
                                p.put(start+2, p.get(start+2, 1) | 0x40, 1)
                            if entry == READ:
                                p.cpu.mem_write(phys(start+6), PAYLOAD)
                            bad = fault == "persistent" or (fault == "retry" and events.count(0) == 1)
                            p.put(start+38, crc ^ int(bad), 1)
                    else:
                        events.append(pc)

                for pc in (TRANSFER, ACQUIRE, RELEASE, RECEIVE, STATUS, PACK_READ, PACK_WRITE):
                    p.cpu.hook_add(UC_HOOK_CODE, device, begin=pc, end=pc)
                p.put(STACK+16, 0)
                stubs = dict.fromkeys((TRANSFER, ACQUIRE, RELEASE, RECEIVE, STATUS), 0)
                result = p.run(entry, args=(QUEUE, port, 0x400, DATA), stubs=stubs, count=20000)[0]
                kind = PACK_READ if entry == READ else PACK_WRITE
                want = [ACQUIRE]
                for i in range(attempts):
                    want.extend((0, RECEIVE) if i else (kind, 1, RECEIVE, 0, RECEIVE))
                    if fault == "persistent" or (fault == "retry" and i == 0):
                        want.append(STATUS)
                require(result == code and events == want + [RELEASE], (entry, port, fault, result, events))
                expected = PAYLOAD if entry == WRITE or not code else bytes([0xA5])*32
                require(p.cpu.mem_read(phys(DATA), 32) == expected, "data commit")


def nested_status(rom):
    # Unlike the short status stub above, a successful status command
    # uses the very same PIF buffer as the outer request.
    for entry in (READ, WRITE):
        for port in range(4):
            p = Probe(rom)
            p.cpu.mem_write(phys(DATA), PAYLOAD)
            p.put(0x80111EB6, 4, 1)
            p.put(STACK+16, 0)
            calls = []
            reply = [None]

            def device(cpu, pc, *_):
                direction = p.reg(ARGS[0])
                calls.append((direction, p.get(0x802C0FE8, 1)))
                if len(calls) == 2:
                    start = PIF + port
                    p.fill(start+6, 32, 0)
                    p.put(start+38, 1, 1)
                elif len(calls) == 4:
                    for i in range(4):
                        p.put(PIF + 8*i+6, 1, 1)
                    reply[0] = p.cpu.mem_read(phys(PIF), 64)
                elif len(calls) == 5:
                    require(p.cpu.mem_read(phys(PIF), 64) == reply[0], "shared status packet")
            p.cpu.hook_add(UC_HOOK_CODE, device, begin=TRANSFER, end=TRANSFER)
            stubs = dict.fromkeys((TRANSFER, ACQUIRE, RELEASE, RECEIVE), 0)
            command = 2 if entry == READ else 3
            after = 0x80093530 if entry == READ else 0x80093930
            p.run(entry, end=after, args=(QUEUE, port, 0x400, DATA), stubs=stubs)
            p.run(after, end=0x80093538 if entry == READ else 0x80093938, stubs=stubs)
            p.run(0x80093538 if entry == READ else 0x80093938, end=after, stubs=stubs)
            require(calls == [(1, command), (0, command), (1, 0), (0, 0), (0, 0)],
                    ("status fallback", entry, port, calls))


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("rom")
    data = read_rom(ap.parse_args().rom)
    check_contract(data)
    builders(data)
    transactions(data)
    nested_status(data)
    print("144 packet images, 32 block transactions and 8 nested status paths passed")
