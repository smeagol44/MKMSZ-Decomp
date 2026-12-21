"""Prism II: stage-world records of N64 USA Rev. 0 against PS1 SLUS-00476.

Private inputs, read only. Parses collision files by record, the Bridge scene
object list, the ordinary enemy command streams and the fighter descriptor
table on both sides. Prints counts and record indices, never media bytes.
Record sizes come from src/n64/resident/render/scene_parser.c and src/n64/resident/actors/enemy_commands.c and were
checked on the PS1 side by consuming every file and stream to its end.
"""

import argparse
import difflib
import math
import struct
from collections import Counter

from layout import require
from prism_assets import GEOMETRY, SCENES, Inputs, groups

# Counted tables after the magic word, in file order (src/n64/resident/render/scene_parser.c).
TABLES = (("blocks", 60), ("floors", 184), ("ropes", 184), ("triggers", 60),
          ("placements", 24), ("paths", 0x270))
# Enemy streams: N64 address, PS1 address. The PS1 address is where its stage code points.
STREAMS = {
    "TEMPLE": (0x800B2D40, 0x80010000), "EARTH": (0x800B2EB8, 0x80010178),
    "WATER": (0x800B2F9C, 0x8001025C), "WIND": (0x800B30E4, 0x800103A4),
    "FORTRESS": (0x800B33A8, 0x80010684), "PRISON": (0x800B361C, 0x800108F8),
    "FIRE": (0x800B3890, 0x80010B6C), "FIRE boss": (0x800B3A54, 0x80010D30),
    "BRIDGE": (0x800B3A7C, 0x80010D58), "FORTRESS boss": (0x800B3C88, 0x80010F64),
}
COMMAND_WORDS = {0: 7, 1: 7, 2: 2, 3: 2, 4: 2, 5: 1, 6: 8, 7: 2, 8: 1, 9: 7}
SPAWN = {0: 1, 1: 1, 6: 2, 9: 1}     # index of the first position word
STOP = 0xFFFF
DESCRIPTORS = (0x800B13D0, 0x8009034C, 60)


def tables(data, fmt):
    """Records of one collision file. Raises unless the tables end exactly at its end."""
    offset, out = 4, {}
    for name, size in TABLES:
        count, = struct.unpack_from(fmt + "i", data, offset)
        require(0 <= count < 10000, (name, count))
        offset += 4
        out[name] = [data[offset + i * size:offset + (i + 1) * size] for i in range(count)]
        offset += count * size
    require(offset == len(data), (offset, len(data)))
    return out


def equal(n64, ps1):
    return len(n64) == len(ps1) and not groups(n64, ps1)["other"]


def floor_shape(record, fmt):
    """Header, (x, y) of each used point and the words after the points, as numbers.

    The second word of each point is left out: it differs in Bridge only, and
    no reader of it is known."""
    count, = struct.unpack_from(fmt + "i", record, 12)
    require(0 < count <= 16, count)
    return (struct.unpack_from(fmt + "4i", record),
            [struct.unpack_from(fmt + "2h", record, 16 + 8 * i) for i in range(count)],
            struct.unpack_from(fmt + "10I", record, 0x90))


def record_differences(n64, ps1):
    """Per table: both counts, then indices whose records differ in the shared range."""
    return {name: (len(n64[name]), len(ps1[name]),
                   [i for i, (a, b) in enumerate(zip(n64[name], ps1[name])) if not equal(a, b)])
            for name, _ in TABLES}


def scene_objects(data, fmt):
    """Matrix halfwords and translation of each 0x48-byte scene object."""
    count = struct.unpack_from(fmt + "4I", data)[1]
    return [struct.unpack_from(fmt + "9h", data, 0x30 + 0x48 * k) +
            struct.unpack_from(fmt + "3i", data, 0x44 + 0x48 * k) for k in range(count)]


def playback(data, fmt):
    """Scenery steps per animated object: nine rotation halfwords, three translation words.

    Steps follow the object table in object order (src/n64/resident/render/scene_parser.c, src/n64/include/scene_playback.h)."""
    count = struct.unpack_from(fmt + "2I", data)[1]
    offset, out = 0x18 + 0x48 * count, {}
    for k in range(count):
        steps, = struct.unpack_from(fmt + "h", data, 0x18 + 0x48 * k + 0x3A)
        if steps > 0:
            out[k] = [struct.unpack_from(fmt + "9h", data, offset + 32 * i) +
                      struct.unpack_from(fmt + "3i", data, offset + 32 * i + 20)
                      for i in range(steps)]
            offset += 32 * steps
    return out


def step_change(a, b):
    """(rotation in degrees, translation in pixels) between two scenery steps."""
    trace = sum(x * y for x, y in zip(a[:9], b[:9])) / 4096 ** 2
    return (math.degrees(math.acos(max(-1.0, min(1.0, (trace - 1) / 2)))),
            math.dist(a[9:], b[9:]))


def commands(data, fmt, offset):
    """Split one enemy stream into commands. Unknown opcodes raise."""
    out = []
    while True:
        op, = struct.unpack_from(fmt + "I", data, offset)
        if op == STOP:
            return out
        require(op in COMMAND_WORDS, hex(op))
        out.append(struct.unpack_from(f"{fmt}{COMMAND_WORDS[op]}i", data, offset))
        offset += 4 * COMMAND_WORDS[op]


def spawns(stream):
    """(x, y, z, type, quota, mode) of every spawn command."""
    return [tuple(c[SPAWN[c[0]]:SPAWN[c[0]] + 6]) for c in stream if c[0] in SPAWN]


def edits(n64, ps1):
    """Commands only on one side after ordered alignment."""
    matcher = difflib.SequenceMatcher(None, n64, ps1, autojunk=False)
    removed, added = [], []
    for tag, i, j, k, m in matcher.get_opcodes():
        if tag != "equal":
            removed += n64[i:j]
            added += ps1[k:m]
    return removed, added


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", required=True, help="clean N64 USA Rev. 0 image")
    parser.add_argument("--ps1", required=True, help="unpacked SLUS-00476 ZIP")
    args = parser.parse_args()
    inp = Inputs(args.rom, args.ps1)
    from ports import PS, load_ps
    rom, exe = inp.rom, load_ps(args.ps1)[0]

    clean = 0
    for name, ident in GEOMETRY.items():
        a, b = tables(inp.n64(ident), ">"), tables(inp.ps1(f"LEVELS/{name}.WAL"), "<")
        diff = record_differences(a, b)
        changed = {k: v for k, v in diff.items() if v[0] != v[1] or v[2]}
        clean += not changed
        if changed:
            shapes = [i for i, (x, y) in enumerate(zip(a["floors"], b["floors"]))
                      if floor_shape(x, ">") != floor_shape(y, "<")]
            changed["floors"] = changed["floors"][:2] + (shapes,)
            print(f"collision {name}, (N64 count, PS1 count, differing records): {changed}")
    print(f"collision files equal record for record: {clean} of {len(GEOMETRY)}")

    a = scene_objects(inp.n64(SCENES["BRIDGE"]), ">")
    b = scene_objects(inp.ps1("LEVELS/BRIDGE/BRIDGE.LVL"), "<")
    removed, added = edits(a, b)
    print(f"Bridge scene objects {len(a)} | {len(b)}: only on N64 {len(removed)}, only on PS1 "
          f"{len(added)}, x from {min(o[9] for o in removed + added)} "
          f"to {max(o[9] for o in removed + added)}")

    same = turns = 0
    moves, wraps = [], []
    for name, ident in SCENES.items():
        a = playback(inp.n64(ident), ">")
        b = playback(inp.ps1(f"LEVELS/{name}/{name}.LVL"), "<")
        require(list(a.values()) == list(b.values()), name)
        same += len(a)
        turns += sum(map(len, a.values()))
        for steps in a.values():          # step 0 is the rest pose, playback uses 1 onward
            moves += [step_change(x, y) for x, y in zip(steps[1:], steps[2:])]
            if len(steps) > 2:
                wraps.append(step_change(steps[-1], steps[1]))
    print(f"scenery animation equal on both: {same} objects, {turns} steps")
    print("largest rotation and move between neighbouring steps:",
          *(f"{max(m[i] for m in moves):.1f}" for i in (0, 1)), "| at the loop point:",
          *(f"{max(m[i] for m in wraps):.1f}" for i in (0, 1)))
    print("neighbouring steps that turn more than 10 degrees:", sum(m[0] > 10 for m in moves),
          "of", len(moves), "| loop points that move over 100 pixels:",
          sum(m[1] > 100 for m in wraps), "of", len(wraps))

    total = Counter()
    for name, (n64, ps1) in STREAMS.items():
        a = commands(rom, ">", n64 - 0x80000000 + 0xC00)
        b = commands(exe, "<", ps1 - PS)
        total.update(n64=len(spawns(a)), ps1=len(spawns(b)), equal=a == b)
        if a != b:
            print(f"enemy stream {name}: only on N64 {edits(a, b)[0]}, only on PS1 {edits(a, b)[1]}")
    print(f"enemy streams equal: {total['equal']} of {len(STREAMS)}; spawn commands "
          f"{total['n64']} | {total['ps1']}")

    n64, ps1, count = DESCRIPTORS
    a = struct.unpack_from(f">{count}I", rom, n64 - 0x80000000 + 0xC00)
    b = struct.unpack_from(f"<{count}I", exe, ps1 - PS)
    print("fighter types whose bank descriptor offset differs:",
          [i for i in range(count) if a[i] != b[i]], "of", count)


if __name__ == "__main__":
    main()
