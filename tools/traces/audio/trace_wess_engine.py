"""Check the stock sequence tick, command dispatch and mute path on synthetic records."""
import argparse

from unicorn import UC_HOOK_CODE

from engine_contracts import ARGS, Probe, phys
from layout import read_rom, require

STATE, TRACK, SLOT = 0x80300000, 0x80300100, 0x80300300
INDICES, STREAM, LABEL = 0x80300400, 0x80300500, 0x80300600
VOICES, ELAPSED, SYNTH = 0x80301000, 0x80302000, 0x80303000


def engine(p):
    p.put(0x800A8190, STATE)
    p.put(0x800A8188, TRACK)
    p.put(0x800A818C, SLOT)
    p.put(0x800A8184, 2, 1)
    p.put(0x800BCA70, STATE)
    p.put(STATE + 24, SLOT)
    p.put(STATE + 10, 1, 1)
    p.put(SLOT + 12, INDICES)
    p.put(LABEL, 8)
    calls = []

    def observe(uc, pc, *_):
        if pc in (0x800849E4, 0x80086954, 0x80084B80, 0x80086CD8, 0x80085AA4, 0x80085728):
            calls.append((pc, p.reg(ARGS[0])))

    hook = p.cpu.hook_add(UC_HOOK_CODE, observe)
    try:
        for driver in (0, 1):
            for mode in ("idle", "paused", "early", "command", "jump", "limit", "invalid"):
                p.fill(TRACK, 160, 0)
                # The first track is inactive. Its driver still supplies slot 2.
                p.put(TRACK + 16, 1 - driver, 1)
                current = TRACK + 80
                p.put(current + 16, driver, 1)
                p.put(current + 1, 1, 1)
                p.put(current, 0x80 | (mode == "paused") << 4 | (mode == "limit") << 3, 1)
                p.put(current + 8, 5 if mode == "early" else 2)
                p.put(current + 24, 1, 2)
                p.put(current + 28, 0x1C000)
                p.put(current + 32, 0x9000)
                p.put(current + 44, 2)
                p.put(current + 48, STREAM)
                p.put(current + 52, STREAM)
                p.put(current + 56, LABEL)
                p.put(STATE + 4, 1, 1)
                p.put(STATE + 5, int(mode != "idle"), 1)
                p.put(SLOT, 0x80, 1)
                p.put(SLOT + 4, 0x0101, 2)
                p.put(INDICES, 1, 1)
                p.fill(STREAM, 16, 0)
                offset = 8 if mode == "jump" else 0
                if offset:
                    p.put(STREAM, 32, 1)
                p.put(STREAM + offset, 0xFF if mode == "invalid" else 7, 1)
                p.put(STREAM + offset + 1, 0x3481, 2)
                p.put(STREAM + offset + 3, 0x8102, 2)
                calls.clear()
                p.run(0x80085C8C)
                tick = mode not in ("idle", "paused")
                dispatch = mode in ("jump", "command")
                expected = []
                if mode == "jump":
                    expected.append((0x80085AA4, current))
                if mode == "invalid":
                    expected.append((0x80085728, current))
                if dispatch:
                    expected.append(((0x80084B80, 0x80086CD8)[driver], current))
                expected.append(((0x80086954, 0x800849E4)[driver], TRACK))
                require(calls == expected, (driver, mode, calls))
                require(p.get(current + 32) == (0x5000 if tick else 0x9000)
                        and p.get(current + 40) == 2*tick, "fixed-point timing")
                if dispatch:
                    require(p.get(current + 4, 2) == (0x34, 0x8134)[driver], "driver value")
                    require(p.get(current + 8) == 130 and p.get(current + 52) == STREAM + offset + 5
                            and p.get(current + 36) == 0 and p.get(current, 1) == 128,
                            "command advance")
                if mode in ("invalid", "limit"):
                    require(p.get(INDICES, 1) == 255 and p.get(STATE + 5, 1) == 0, "stop")
    finally:
        p.cpu.hook_del(hook)


def mute(p):
    p.put(0x800BCA74, SLOT)
    p.put(0x800BCA7C, VOICES)
    p.put(0x800BCA88, ELAPSED)
    p.put(0x800BA460, SYNTH)
    p.put(ELAPSED, 70)
    p.put(SLOT + 2, 0x4567, 2)
    p.put(TRACK, 0x80040001)
    p.put(0x800A81F8, 250)
    # Inactive, wrong track, releasing, marked, eligible.
    records = ((0, 4, 0), (128, 2, 0), (192, 4, 0), (128, 4, 1), (160, 4, 0))
    p.put(0x800BCA80, len(records))
    for mask in (0, 1, 2):
        for remaining in (0, 1, 2, 3):
            for previous in (0, 32):
                p.run(0x80086074, args=(mask,))
                saved = p.get(0x800A81FC)
                p.put(saved, previous)
                p.put(TRACK + 17, remaining, 1)
                for i, (flags, index, mark) in enumerate(records):
                    v = VOICES + i*20
                    p.put(v, flags << 24 | i << 8 | index)
                    p.put(v + 4, 0x00345600 | mark)
                    p.put(v + 8, 0x80304000)
                    p.put(v + 12, 0x80305000)
                    p.put(v + 16, 0)
                p.run(0x80086B34, args=(TRACK,), stubs={0x80089B10: 0, 0x800899C0: 0})
                times = [p.get(VOICES + 20*i + 16) for i in range(len(records))]
                require(times == [0, 0] + [320]*remaining + [0]*(3-remaining), "mute selection")
                added = mask == 1 and remaining == 3 and previous < 32
                require(p.get(saved) == previous + added, "resume count")
                if added:
                    values = [p.get(saved + off) for off in (8, 12, 16, 20)]
                    require(values == [0x45670004, 0x34560000, 0x80304000, 0x80305000],
                            "resume record")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    probe = Probe(read_rom(parser.parse_args().rom))
    engine(probe)
    mute(probe)
    print("14 stock tick and 24 mute scenarios passed")
