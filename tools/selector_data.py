"""Rebuild the initial resident action slots addressed by 80032FBC."""

import struct
from layout import require

BASE = 0x8009FB08
SIZE = 25 * 4
# Observed range through the largest constant selector, inclusive. Some
# slots are initially empty. The runtime may change these pointers.
TARGETS = {
    11: 0x8002FBD4,
    16: 0x80033384,
    17: 0x800332F8,
    18: 0x80033218,
    19: 0x80033010,
    20: 0x800330C0,
    21: 0x80033174,
    22: 0x8003354C,
    23: 0x80033408,
}


def relocate(region, payload, resident):
    offset = BASE - region.vma
    data = bytearray(SIZE)
    require(0 <= offset <= len(payload) - len(data), "selector data location")
    for slot, address in TARGETS.items():
        require(
            resident.vma <= address < resident.vma + resident.end - resident.start
            and address % 4 == 0,
            "selector target",
        )
        struct.pack_into(">I", data, slot * 4, address)
    return payload[:offset] + data + payload[offset + len(data) :], len(data)
