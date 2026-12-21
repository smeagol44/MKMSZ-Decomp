"""Check stock track message construction, delivery and callback identity."""
import argparse
import struct

from unicorn import UC_HOOK_CODE

from engine_contracts import (
    ARGS, Probe, QUEUE_COUNT, QUEUE_CURSOR, QUEUE_FULL, QUEUE_OPCODES,
    QUEUE_PAYLOAD, phys,
)
from layout import read_rom, require

STATE = 0x80300000
SLOT = 0x80300100
INDICES = 0x80300200
TRACK = 0x80300300
ORIGINAL = 0x80300400
SCRATCH = 0x800BA560
LOCKS = {0x80083C3C: 0, 0x80083C7C: 0}
# Sender, final parameter callback (none for queue opcode 5), driver command.
ROUTES = (
    (0x80082F50, 0x800829C0, 7),
    (0x80082F7C, None, 17),
    (0x80083174, 0x8008311C, 18),
    (0x800831A0, 0x80082A24, 9),
    (0x80083228, 0x800831D0, 10),
    (0x800832AC, 0x80083254, 11),
    (0x800832D8, 0x80082A88, 12),
    (0x80083304, 0x80082AE0, 13),
    (0x80083388, 0x80083330, 14),
    (0x8008340C, 0x800833B4, 15),
    (0x80083490, 0x80083438, 16),
)


def check(p):
    p.put(0x800BA54C, STATE)
    p.put(0x800A7F88, 1)
    p.put(0x800A8014, 1)
    p.put(STATE + 0x18, SLOT)
    p.put(STATE + 0x1C, TRACK)
    p.put(SLOT, 0xC0, 1)
    p.put(SLOT + 12, INDICES)
    p.put(INDICES + 2, 0, 1)
    p.put(TRACK, 0xA0, 1)
    p.put(TRACK + 0x34, ORIGINAL)
    p.put(QUEUE_CURSOR, QUEUE_PAYLOAD)
    p.put(QUEUE_COUNT, 0)
    p.put(QUEUE_FULL, 0)
    total = 0
    for sender, callback, cmd in ROUTES:
        for value in (0, 0x7FFF, 0x8000, 0xFEDC):
            low, high = value & 255, value >> 8
            if cmd == 7:
                encoded = value
            elif cmd == 9:
                encoded = value if value < 0x8000 else value - 0x10000
            else:
                encoded = low
            args = (1, 2, encoded, high)
            payload = struct.pack(">ii", *args[:2])
            message = bytes([cmd, low])
            if callback:
                payload += struct.pack(">iI", encoded, callback)
                if cmd in (7, 9):
                    message += bytes([high])
            else:
                payload += bytes([low, high])
                message += bytes([high])
            for driver in (0, 1):
                p.put(TRACK + 0x10, driver, 1)
                table = p.get(0x800A7FD0 + driver * 4)
                target = p.get(table + cmd * 4)
                p.fill(SCRATCH, 4, 0xA5)
                p.run(sender, args=args, stubs=LOCKS)
                require(p.get(QUEUE_COUNT) == 1 and p.get(QUEUE_FULL) == 0, "queue count")
                require(p.get(QUEUE_OPCODES, 1) == (4 if callback else 5), "queue opcode")
                require(p.get(QUEUE_CURSOR) == QUEUE_PAYLOAD + len(payload), "write cursor")
                require(p.cpu.mem_read(phys(QUEUE_PAYLOAD), len(payload)) == payload, "payload")
                seen = []

                def record(cpu, pc, *_):
                    seen.append((p.reg(ARGS[0]), p.get(TRACK + 0x34)))

                hook = p.cpu.hook_add(UC_HOOK_CODE, record, begin=target, end=target)
                try:
                    p.run(0x80084718, stubs={**LOCKS, target: 0})
                finally:
                    p.cpu.hook_del(hook)
                require(seen == [(TRACK, SCRATCH)], "driver dispatch")
                require(p.cpu.mem_read(phys(SCRATCH), 4) == message.ljust(4, b"\xA5"), "command")
                require(p.get(TRACK + 0x34) == ORIGINAL, "command restoration")
                require(p.get(0x800BC9A0) == QUEUE_PAYLOAD + len(payload), "read cursor")
                require(p.get(QUEUE_COUNT) == 0 and p.get(QUEUE_CURSOR) == QUEUE_PAYLOAD,
                        "queue reset")
                total += 1
    return total


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    print(check(Probe(read_rom(parser.parse_args().rom))), "track queue cases passed")
