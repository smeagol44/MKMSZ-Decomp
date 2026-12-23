"""Watch the stock story books move their pictures, and play the credits.

A page with a negative time runs one of eleven panel routines. The probe plays
each book without buttons and records the first and last position of every
picture. The pictures and texts themselves are never printed.

    tools/run_trace.py story_panels ROM [--table]
"""
import argparse
from concurrent.futures import ProcessPoolExecutor

from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_A2, UC_MIPS_REG_A3

from layout import read_rom, require
from traces.inventory.frontend_lab import A, FrontEnd

BOOKS, PLAY, CREDITS, SEQUENCE = 0x8009E94C, 0x80023A98, 0x80024234, 0x8009F670
FADE_IN, FADE_OUT, FIND = 0x800241B4, 0x80024138, 0x80028510
ROUTINES = {-1: 0x80020410, -2: 0x80020A14, -3: 0x80021014, -4: 0x80022C58, -7: 0x80021520, -8: 0x800219A8,
            -9: 0x80021EB4, -10: 0x800223C0, -11: 0x800228B8}
ABSENT = 0, 1, 2, 3, 4, 5, *range(14, 18), *range(19, 28)
# (book, page, time): frames, then the first and last x, y of each picture.
MOTION = {
    (6, 0, -2): (270, ((68, 25), (324, 25), (94, 45)), ((-25, 25), (231, 25), (538, 179))),
    (6, 1, -3): (240, ((68, 25), (324, 25)), ((-61, 25), (195, 25))),
    (6, 29, -7): (600, ((68, -15), (135, -55)), ((68, 25), (135, 25))),
    (7, 23, -8): (240, ((68, 25), (324, 25)), ((-53, 25), (203, 25))),
    (7, 27, -9): (240, ((68, 25), (324, 25)), ((-53, 25), (203, 25))),
    (10, 1, -4): (600, ((68, 25), (324, 25), (461, 33)), ((-116, 25), (140, 25), (93, 33))),
    (10, 2, -4): (600, ((-116, 25), (140, 25), (93, 33)), ((-116, 25), (140, 25), (93, 33))),
    (11, 1, -11): (600, ((11, 25),), ((68, 25),)),
    (13, 0, -10): (240, ((-53, 25), (203, 25)), ((68, 25), (324, 25))),
    (13, 11, -3): (240, ((68, 25), (324, 25)), ((-61, 25), (195, 25))),
    (18, 0, -1): (300, ((68, 25), (68, 217), (68, 265)), ((68, -95), (68, 97), (68, 25))),
}


def lab(rom):
    front = FrontEnd(rom)
    front.on(0x80020384, lambda: front._draw("panel", front.reg(UC_MIPS_REG_A0) & 0xFFFF,
                                             (front.signed(UC_MIPS_REG_A2, 16), front.signed(UC_MIPS_REG_A3, 16))))
    return front


def book(rom, number):
    front, marks = lab(rom), []
    for time, address in ROUTINES.items():
        front.on(address, lambda t=time: marks.append((front.reg(UC_MIPS_REG_A2), t, len(front.frames))))
    require(front.play(PLAY, number, limit=60000, count=2_000_000_000) == "return", f"book {number} must end")
    header = front.get(BOOKS + 4 * number)
    pages, times = front.get(header + 8), []
    for page in range(front.get(header + 4)):
        times.append(front.get(pages + 32 * page + 24, signed=True))
    require([(i, t) for i, t in enumerate(times) if t in ROUTINES] == [(page, t) for page, t, _ in marks],
            f"book {number} selects its routines by page time")
    out, spent = {}, 0
    for page, time, start in marks:
        frames = MOTION[number, page, time][0]
        seen = [tuple(p[2] for p in frame if p[0] == "panel") for frame in front.frames[start:start + frames]]
        out[number, page, time] = (frames, seen[0], seen[-1])
        spent += frames + (front.waits[start + frames] == 3)
    # Every other page lasts its time in seconds at two retraces per frame, or a scroll of its own.
    plain = sum(30 * t for t in times if t > 0)
    scrolls = sum(1 for t in times if t in (-5, -6))
    require(len(front.frames) == plain + spent + 1 + (600 * scrolls if scrolls else 0), f"book {number} frame count")
    return out


def skip(rom):
    """A new press of A ends the panel, and the wait after it is three retraces."""
    front = lab(rom)
    require(front.play(PLAY, 18, tape=[0] * 10 + [A], limit=400) == "return" and len(front.frames) == 12, "skip")


def credits(rom):
    """The fades never run here, so the check for a running fade answers no."""
    front = lab(rom)
    count, pages = front.get(SEQUENCE + 4), front.get(SEQUENCE + 8)
    require((count, [front.get(pages + 12 * i) for i in range(count)]) == (21, [10] * 21), "21 pages of ten seconds")
    front.on(FIND, front.leave)
    require(front.play(CREDITS, tape=lambda i: A * (i & 1), limit=20000) == "return", "the credits end")
    require([p for _, p in front.clones] == [FADE_IN, FADE_OUT] * count, "a fade at each end of a page")
    require(len(front.frames) == 300 * count + 1 and set(front.waits[:-1]) == {2}, "two retraces a frame")


def verify(rom, table=False):
    front = FrontEnd(rom)
    require(all(front.get(BOOKS + 4 * n) == 0 for n in ABSENT), "absent books")
    seen = {}
    with ProcessPoolExecutor(4) as pool:
        jobs = [pool.submit(book, rom, number) for number in (6, 7, 10, 13, 11, 18)]
        extra = pool.submit(skip, rom), pool.submit(credits, rom)
        for job in jobs:
            seen.update(job.result())
        extra[0].result()
        extra[1].result()
    if table:
        for key, value in sorted(seen.items()):
            print(*key, *value)
    require(seen == MOTION, "the picture motion differs")
    print(f"  Story: {len(seen)} moving pages in six books, and 21 credit pages of ten seconds. "
          "A press ends a page but never the credits.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    parser.add_argument("--table", action="store_true")
    args = parser.parse_args()
    verify(read_rom(args.rom), args.table)
