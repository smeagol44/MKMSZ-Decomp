"""Headless stock controller rosters and a separate, conditional pause-quit experiment."""
import argparse
from array import array
from collections import Counter
from contextlib import contextmanager
from hashlib import sha256
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

from engine_contracts import CONTROLLER_COUNT, FREE_ACTOR, FREE_CONTROLLER, SENTINEL, Probe
from layout import layout, read_rom, require
from traces.stages.trace_water_startup import roots
from traces.inventory.trace_inventory_isolation import (
    CURSOR, DISPATCH, DOWN, MODE, NODES, PRESS_A, PRESS_START,
    PRESS_Z, QUEUE, SAVED_NEXT, SCHEDULER, STUBS, UP, chain,
)

# Retropad masks. The high three bits drive the right analog stick.
A, START, NORTH, SOUTH, EAST, Z = 1, 8, 0x10, 0x20, 0x80, 0x1000
C_LEFT, C_RIGHT = 0x10000, 0x20000
WATER, EARTH, FIRE = "ZVRKDM", "CNSZDG", "JYPPHD"
SAVED_HEAD, STAGE, PLAYER, PAD = 0x80111FC0, 0x8009A910, 0x802E73DC, 0x800BF2EE
GLYPHS = "BCDFGHJKLMNPQRSTVWXYZ"
# Additional buttons held through the first unpause to vary queued successors.
HELD = {28: 0x10001, 29: 0x10003, 30: 0x10803, 31: 0x50803}
STOCK = ("temple", "water", "earth", "water-window", "earth-window")
SWEEPS = ("water-sweep", "earth-sweep")
CONDITIONAL = ("water47", "fire47", "fire28", "fire29", "fire30", "fire31")


def password(target, initial=GLYPHS[:6], observe=False):
    # Title -> Options -> Password. The edited text survives a quit.
    yield from [(6, SOUTH), (10, 0), (6, A), (50, 0)]
    yield from [(4, SOUTH), (4, 0)] * 3
    yield from [(4, A), (16, 0)]
    if target != initial:
        for i, (before, after) in enumerate(zip(initial, target)):
            if i:
                yield from [(4, EAST), (4, 0)]
            n = (GLYPHS.index(after) - GLYPHS.index(before) + 10) % 21 - 10
            yield from [(4, C_LEFT if n < 0 else C_RIGHT), (4, 0)] * abs(n)
    yield from [(4, SOUTH), (4, 0), (4, A), (40, 0), (4, A), (40, 0)]
    if observe:
        yield from [(4, A), (72, 0, "stage1"), (4, 0, "stage2"), (16, 0, "stage3"), (24, 0)]
    if target == EARTH:
        yield from [(4, A), (96, 0)] * 8
    else:
        yield from [(4, A), (116, 0)] * (4 if observe else 5)


def route(case):
    # Each named sample is taken after retro_run. Never load an emulator state.
    earth = case.startswith("earth") or case.startswith("fire") and case != "fire47"
    initial = EARTH if earth else WATER
    yield 1000, 0
    if case == "temple":
        yield from [(5, START), (35, 0), (5, START), (1150, 0)]
    else:
        yield from password(initial, observe=case == "water")
    yield 0, 0, "idle"
    if case.endswith("-window"):
        yield from [(8, START), (16, 0)] if earth else [(6, START), (10, 0)]
        held = HELD[31] if earth else 0
        if held:
            yield 8, held
        yield 8, START | held
        buttons = Z | NORTH | EAST if earth else Z
        # One sample of the overlap followed by Start up.
        yield (2 if earth else 1), START | buttons
        for i in range(10):
            yield 1, buttons, f"edge{i}"
        return

    if earth:
        held = HELD[int(case[-2:])] if case in CONDITIONAL else HELD[31]
        yield from [(8, START), (16, 0), (8, held), (8, held | START), (8, held),
                    (12, Z | NORTH | EAST)]
    yield 16, Z, "inventory"
    if case in CONDITIONAL:
        # The synthetic intervention is made once, immediately after "inventory".
        yield 10, Z, "released"
        yield 8, Z | START
    else:
        yield 8, 0
        yield 10, Z
        yield 12, 0, "rejoined"
        if case == "temple":
            return
        yield 8, START
    yield 12, 0, "pause"
    for button in (Z, SOUTH, A, NORTH, A):
        yield from [(6, button), (8, 0)]
    yield 70, 0, "title"
    yield from password(FIRE if case.startswith("fire") or earth else WATER, initial)
    yield 0, 0, "restart"
    if earth:
        yield 16, Z, "second-open"
        yield 12, 0
        yield 10, Z
        yield 12, 0, "second-close"
    yield 120, EAST, "right"
    yield 12, START
    yield 12, 0, "start"


@contextmanager
def session(exe, rom, case):
    mode = "synthetic" if case in CONDITIONAL else "stock"
    print(f"{case} ({mode})", flush=True)
    rd, wr = os.pipe()
    with TemporaryDirectory() as cwd, os.fdopen(rd, "rb") as source:
        with subprocess.Popen([exe, rom, str(wr), mode], pass_fds=(wr,), cwd=cwd,
                              stdin=subprocess.PIPE, stdout=subprocess.DEVNULL) as child:
            os.close(wr)

            def advance(n, buttons, sample=0):
                child.stdin.write(f"{n} {buttons} {sample}\n".encode())
                if sample:
                    child.stdin.flush()
                    data = array("I", source.read(0x400000))
                    require(len(data) == 0x100000, (case, "short RDRAM sample"))
                    data.byteswap()
                    return data.tobytes()

            try:
                yield advance
                child.stdin.close()
                require(child.wait() == 0, (case, "core error", child.returncode))
            finally:
                if child.poll() is None:
                    child.kill()


def replay(exe, rom, case):
    frame = 0
    with session(exe, rom, case) as advance:
        for n, buttons, *label in route(case):
            frame += n
            sample = 2 if label == ["inventory"] and case in CONDITIONAL else int(bool(label))
            data = advance(n, buttons, sample)
            if label:
                yield frame, label[0], data


def describe(p, node):
    # controller_wait saves a generic resume PC. Its caller's RA is still
    # on this same process's stack. Check the actual call before reporting it.
    pc = p.get(node + 8)
    if pc == 0x800287B8:
        sp = p.get(node + 12)
        require(node + 0x40 <= sp <= node + 0x618 and sp % 4 == 0, "saved stack range")
        pc = p.get(sp + 0x10)
        require(p.get(pc - 8) == 0x0C00A1E5, f"unexpected wait caller {pc:08X}")
    return f"{p.get(node + 0x6D8, 2):03X}/{pc:08X}"


def partition(p, detached):
    active, free = chain(p, SENTINEL), chain(p, FREE_CONTROLLER)
    require(len(active) + len(free) + len(detached) == 65 and
            set(active + free + detached) == NODES, "partition")
    require(p.get(CONTROLLER_COUNT, 2) == 65 - len(free), "live count")
    return active


def queue(p):
    cursor = p.get(CURSOR)
    require(QUEUE <= cursor <= QUEUE + 32 and not cursor % 2, "queue bounds")
    return [p.get(i, 2) for i in range(QUEUE, cursor, 2)]


def modes(p):
    return p.get(MODE, 2), p.get(SCHEDULER, 2)


def late_callback(p, earth):
    """Reorder the input callback ONLY in a bounded copy of a real queue sample."""
    prior = partition(p, [])
    events = queue(p)
    expected = [40, 44, 45, 0, 1, 2, 4, 7] if earth else [40]
    require(events == expected and modes(p) == (2, 1), "expected pre-release events")

    def read(buttons):
        p.put(0x802C1950, buttons, 2)
        p.run(0x800019F0, stubs=STUBS)

    def dispatch():
        p.run(0x800130F8, end=0x800131A4)
        p.run(DISPATCH, stubs=STUBS, count=100000)

    def frame(buttons):
        p.run(0x80015950)
        p.run(0x80015950)
        read(buttons)
        p.run(0x80015950)
        dispatch()

    read(PRESS_Z | (UP | 0x100 if earth else 0))
    p.run(0x800130F8, end=0x800131A4)
    p.run(0x80015950)
    p.run(DISPATCH, stubs=STUBS, count=100000)
    saved = chain(p, SAVED_NEXT)
    require(modes(p) == (0x16, 1) and queue(p) == [11], "pending release")
    require(saved[len(events)-1:] == prior and len(partition(p, saved)) == 1, "inventory")
    require([p.get(c + 8) for c in saved[:len(events)-1]] ==
            [p.get(0x8009A9D8 + i * 8) for i in events[1:]], "queued successors")
    frame(PRESS_Z)
    require(modes(p) == (2, 0), "release")
    frame(PRESS_START | PRESS_Z)
    require(modes(p) == (0x1B, 3) and len(partition(p, saved)) == 2, "nested pause")
    for buttons in (0, 0, PRESS_Z, DOWN, PRESS_A, UP, PRESS_A):
        frame(buttons)
    require(modes(p) == (6, 0) and p.get(FREE_ACTOR) == 0x8010BD20, "quit")
    require(chain(p, SAVED_NEXT) == saved and len(partition(p, saved)) == 1, "stranded")
    print(f"  Synthetic callback after drain: {len(prior)} + {len(events)-1} stranded")


def reset_sites(rom):
    roots(rom)  # Prior direct-store inventory. Include both saved roots.
    calls = set()
    for r in layout()[0]:
        if r.role != "cpu":
            continue
        for pos in range(r.start, r.end, 4):
            word = int.from_bytes(rom[pos:pos + 4], "big")
            if word >> 26 in (2, 3):
                dst = 0x80000000 | ((word & 0x3ffffff) << 2)
                if dst in (0x80028280, 0x80028870, 0x800288A8):
                    calls.add((r.name, r.vma + pos - r.start, dst))
    require(calls == {("global", a, b) for a, b in (
        (0x80012F04, 0x80028280), (0x8002427C, 0x80028870), (0x800244CC, 0x800288A8),
        (0x80073688, 0x80028870), (0x80073BC8, 0x800288A8))}, "pool operation callers")
    require(bytes.fromhex("80028280") not in rom, "literal controller_pool_init pointer")


def check_window(exe, path, case, rom, cuts=False):
    p = Probe(rom)
    witness = False
    for frame, label, data in replay(exe, path, case):
        p.cpu.mem_write(0, data)
        if 40 in queue(p):
            print(f"  {frame} stock {p.get(PAD, 2):04X} queued {queue(p)}")
            if cuts:
                from traces.actors.trace_release_window import measure
                measure(rom, data, len(queue(p)))
            late_callback(p, case.startswith("earth"))
            witness = True
    require(witness and modes(p) == (2, 0) and not p.get(SAVED_HEAD), "stock window result")
    partition(p, [])
    print(f"  {frame} stock input resumed without isolation")


def check_sweep(exe, path, case, rom):
    """Vary unpause and overlap lengths on one continuous, unedited game."""
    p = Probe(rom)
    with session(exe, path, case) as advance:
        advance(1000, 0)
        for n, mask in password(WATER if case == "water-sweep" else EARTH):
            advance(n, mask)
        groups = [(24, 0), (24, NORTH | EAST)] if case == "water-sweep" else [(48, NORTH | EAST)]
        for attempts, directions in groups:
            totals = Counter()
            for i in range(attempts):
                advance(8, START)
                advance(12, 0)
                held = HELD[31]
                p.cpu.mem_write(0, advance(6, held, 1))
                require(modes(p) == (0x1B, 3), (i, "pause failed"))
                advance(6 + i//2 % 5, START | held)
                advance(1 + i%2, START | Z | directions)
                events = []
                player_ready = None
                for _ in range(14):
                    p.cpu.mem_write(0, advance(1, Z | directions, 1))
                    q = queue(p)
                    if q:
                        events.append(q)
                    if 40 in q and player_ready is None:
                        # Inventory checks these fields at dispatch. This is only
                        # a sample at the first observed 40, potentially earlier.
                        c = p.get(0x802C1AC0)
                        player_ready = c and p.get(c + 0x654, 2) and (
                            p.get(c + 0x6AA, 2) in (0x302, 0x303, 0x30F) or p.get(c + 0x6B0, 2))
                    require(not (p.get(SAVED_HEAD) and modes(p) == (2, 0)),
                            (i, directions, "possible nested pause window", events))
                button = next((q for q in events if 40 in q), [])
                if 11 in button:
                    totals["together"] += 1
                    if not player_ready:
                        totals["together_player_blocked"] += 1
                elif button and any(11 in q for q in events[events.index(button)+1:]):
                    totals["separate"] += 1
                else:
                    totals["other"] += 1
                opened = modes(p) == (0x16, 1)
                advance(8, 0)
                if opened:
                    totals["opened"] += 1
                    saved = chain(p, SAVED_NEXT)
                    require(any(p.get(t + 8) == 0x80015428 for t in saved), "release missing")
                    advance(8, Z)
                    advance(12, 0)
                p.cpu.mem_write(0, advance(i//10, 0, 1))
                require(modes(p) == (2, 0) and not p.get(SAVED_HEAD), (i, "resume failed"))
                partition(p, [])
            print(f"  directions {directions:02X} {dict(totals)}", flush=True)


def check_fire(p, active, missing):
    by_class = {p.get(t + 0x6D8, 2): t for t in active}
    first = by_class[0x1D]
    targets = [p.get(first + i) for i in (0x5F0, 0x5F4, 0x5F8)]
    count = 1 if missing == 47 else min(3, 31 - missing)
    expected = [t for t in active if p.get(t + 0x6D8, 2) == 0x28]
    require(len(expected) == count and targets == expected[::-1] + [0] * (3-count), "1D targets")
    if missing == 47:
        require(0x1E not in by_class, "unexpected 1E")
    else:
        require(p.get(by_class[0x1E] + 0x5F0) == by_class[0x32], "1E target")
    print(f"  1D targets {count}/3, 1E present {0x1E in by_class}")


def water_start(p, frame):
    gate, actors, caller, ticks = {
        1544: (30, 28, 0x802EF804, 30), 1548: (28, 29, 0x802EF804, 24),
        1564: (20, 30, 0x802EF9A8, 2),
    }[frame]
    require((p.get(STAGE), p.get(0x802C18F8, 2), modes(p), p.get(0x8009A9C8)) ==
            (2, 1, (7, 0), gate), "Water loading gate")
    actor = p.get(PLAYER)
    require([p.get(actor + off) >> 8 for off in (0x2C, 0x30)] ==
            [(-6085) & 0xFFFFFF, 7114], "Water player position")
    controllers = partition(p, [])
    require(len(controllers) == 49 and any(
        p.get(c + 8) == 0x800287B8 and p.get(p.get(c + 12) + 16) == caller and
        p.get(c + 0x6DA, 2) == ticks for c in controllers), "Water wait")
    nodes = {0x8010BD20 + 0x118*i for i in range(80)}
    for root, expected in ((0x80111C98, actors), (FREE_ACTOR, 80-actors)):
        cur = p.get(root)
        for _ in range(expected):
            require(cur in nodes, "invalid or duplicate actor")
            nodes.remove(cur)
            cur = p.get(cur)
        require(not cur, "actor count")
    print(f"  {frame} gate {gate} actors {actors} wait caller {caller:08X} ticks {ticks}")


def check_game(exe, path, case, rom):
    p = Probe(rom)
    saved, lost = [], []
    overwritten = False
    for frame, label, data in replay(exe, path, case):
        p.cpu.mem_write(0, data)
        if label.startswith("stage"):
            water_start(p, frame)
            continue
        detached = label in ("inventory", "released") or label == "pause" and case in CONDITIONAL
        if label == "idle":
            idle = chain(p, SENTINEL)
            original_player = p.get(0x802C1AC0)
            require(modes(p) == (2, 0) and p.get(0x802C1AC0) in idle, "gameplay")
        if label == "inventory":
            saved = chain(p, SAVED_NEXT)
            require(modes(p) == (0x16, 0) and p.get(SAVED_HEAD) == p.get(SENTINEL), "isolation")
            require(saved[-len(idle):] == idle, "gameplay population")
            if case in CONDITIONAL:
                lost = saved
                require(len(lost) == int(case[-2:]), "expected stranded population")
            print("  class / caller RA or pending entry, grouped")
            print("  " + " ".join(f"{job}x{n}" for job, n in Counter(describe(p, t) for t in saved).items()))
        if label == "second-open":
            require(chain(p, SAVED_NEXT) == fresh and p.get(SAVED_HEAD), "new isolation")
            overwritten = True
        if not overwritten and (detached or lost):
            require(saved == chain(p, SAVED_NEXT), "detached list changed")
        extra = fresh if label == "second-open" else []
        active = partition(p, saved if detached else lost + extra)
        print(f"  {frame:4} {label:10} mode {modes(p)} active {len(active)} free {len(chain(p, FREE_CONTROLLER))}")
        if label == "inventory":
            require(len(active) == 1 and p.get(active[0] + 0x6D8, 2) == 0x100, "inventory")
        elif label == "released":
            require(modes(p) == (2, 0) and len(active) == 1, "injected release")
        elif label == "rejoined":
            require(modes(p) == (2, 0) and not p.get(SAVED_HEAD) and active == idle, "rejoin")
        elif label == "pause":
            require(modes(p) == (0x1B, 3) and len(active) == (2 if lost else len(idle)+1), "pause")
        elif label == "title":
            require(modes(p) == (1, 0) and len(active) == 2 and
                    not p.get(PLAYER) and not p.get(0x802C1AC0), "menu")
        elif label == "restart":
            fire = case.startswith("fire") or case == "earth"
            require(p.get(STAGE) == (5 if fire else 2) and p.get(PLAYER), "new stage")
            fresh = active
            if case == "water47":
                require(p.get(original_player + 0x6E0) == p.get(PLAYER) and
                        original_player != p.get(0x802C1AC0), "reused player actor slot")
            x = p.get(p.get(PLAYER) + 0x2C)
            if fire:
                check_fire(p, active, len(lost))
            require(modes(p) == ((6, 0) if len(lost) == 47 else (2, 0)), "stage mode")
        elif label == "second-close":
            require(active == fresh and not p.get(SAVED_HEAD), "failed second rejoin")
        elif label == "right":
            after = p.get(p.get(PLAYER) + 0x2C)
            require((after == x) == (len(lost) == 47), "player displacement")
            print(f"  Player X {x:08X} -> {after:08X}")
        elif label == "start":
            require(modes(p) == ((6, 0) if len(lost) == 47 else (0x1B, 3)), "Start")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("core", type=Path, help="local Mupen64Plus-Next libretro shared object")
    parser.add_argument("include", type=Path, help="directory containing libretro.h")
    parser.add_argument("--case", action="append", choices=STOCK + CONDITIONAL + SWEEPS)
    parser.add_argument("--cuts", action="store_true",
                        help="also test conditional callback orders in the two -window cases")
    args = parser.parse_args()
    require(sys.byteorder == "little" and array("I").itemsize == 4, "need little-endian 32-bit words")
    path = args.rom.resolve()
    rom = read_rom(path)
    reset_sites(rom)
    print("Core SHA-256", sha256(args.core.read_bytes()).hexdigest())
    with TemporaryDirectory() as folder:
        exe = Path(folder) / "lifetime"
        subprocess.run(["g++", "-std=c++17", "-O2", "-I", args.include.resolve(),
                        Path(__file__).with_suffix(".cpp"), args.core.resolve(), "-o", exe], check=True)
        for case in args.case or STOCK:
            if case.endswith("-window"):
                check_window(exe, path, case, rom, args.cuts)
            elif case in SWEEPS:
                check_sweep(exe, path, case, rom)
            else:
                check_game(exe, path, case, rom)


if __name__ == "__main__":
    main()
