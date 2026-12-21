"""Contrast two input schedules using stock inventory, pause and controller code."""
from argparse import ArgumentParser

from engine_contracts import (
    CONTROLLER_COUNT, FREE_ACTOR, FREE_CONTROLLER, POOL, RETURN, SENTINEL, STRIDE, Probe,
)
from layout import read_rom, require

PRESS_START, PRESS_Z, PRESS_A = 0x1000, 0x2000, 0x8000
DOWN, UP = 0x400, 0x800
QUEUE, CURSOR = 0x800C1310, 0x800C11D4
MODE, SCHEDULER, SAVED_NEXT = 0x802ECE18, 0x802ECE2C, 0x802C0F98
DISPATCH, FRONTEND = 0x80028610, 0x800144E8
NODES = {POOL + STRIDE * i for i in range(65)}

# No interrupts, hardware clock, palette setup, Controller Pak query,
# sound, menu drawing or SI I/O. Supply raw buttons at the pad buffer.
STUBS = dict.fromkeys((
    0x800008D4, 0x800008DC, 0x8008E910, 0x8001C4E8, 0x8003C5CC,
    0x800804F4, 0x800807D4, 0x80064C18, 0x80074084, 0x80073E74,
    0x80077A28, 0x800728B0, 0x8008F1A0, 0x8008B2D0,
), 0)


def chain(p, root):
    nodes = []
    node = p.get(root)
    while node:
        require(node in NODES and node not in nodes, "invalid controller link")
        nodes.append(node)
        node = p.get(node)
    return nodes


def exercise(rom, late, *, participant=None):
    if participant is None:
        p = Probe(rom)
        stubs = STUBS
        p.run(0x800145D8, stubs=stubs)
        p.run(0x80028280)
        sleepers = 32
    else:
        # A prepared controller with live resources. Run the real
        # palette cache reset if requested anywhere on this route.
        p = participant
        stubs = STUBS.copy()
        del stubs[0x8001C4E8]
        require(chain(p, SENTINEL) == [POOL], "one prepared controller")
        p.run(0x800145D8, stubs=stubs)
        sleepers = 31
    # One synthetic sleeper satisfies the inventory gate.
    for _ in range(sleepers):
        player = p.run(0x8002830C, args=(0x15, RETURN))[0]
        p.put(player + 0x6DA, 5000, 2)
    prior = chain(p, SENTINEL)
    require(len(prior) == 32, "prior population")
    p.put(0x8009A910, 2)
    p.put(0x802C18F8, 1, 2)
    p.put(0x802C1AC0, player)
    p.put(player + 0x654, 1, 2)
    p.put(player + 0x6AA, 0x302, 2)
    p.put(MODE, 2, 2)
    p.put(SCHEDULER, 0, 2)
    p.put(0x800C255A, 0, 2)
    p.put(0x8009AFF6, 0, 2)
    p.put(0x800C1248, 0)
    p.put(0x800A0318, 0)

    def state(mode, scheduler, queued=()):
        require((p.get(MODE, 2), p.get(SCHEDULER, 2)) == (mode, scheduler), "mode")
        require(p.get(CURSOR) == QUEUE + 2 * len(queued), "queue depth")
        for i, key in enumerate(queued):
            require(p.get(QUEUE + 2 * i, 2) == key, "input index")

    def tick():
        p.run(0x80015950)

    def read(buttons):
        # Supply the two post-dispatch ticks required by 80014280.
        tick()
        tick()
        p.put(0x802C1950, buttons, 2)
        p.run(0x800019F0, stubs=stubs)

    def drain():
        p.run(0x800130F8, end=0x800131A4)

    def dispatch(end=RETURN):
        p.run(DISPATCH, end=end, stubs=stubs, count=200000)

    def frame(buttons, end=RETURN):
        read(buttons)
        tick()
        drain()
        dispatch(end)

    frame(0)
    frame(PRESS_START)
    state(0x1B, 3)
    frame(0)
    frame(0)
    frame(PRESS_START)
    state(2, 1)

    # First publish Start + Z. Only the new Z press enters the queue.
    read(PRESS_START | PRESS_Z)
    drain()
    dispatch()
    read(PRESS_Z)
    state(2, 1, (40,))
    if late:
        drain()
        tick()
    else:
        tick()
        drain()
    dispatch()
    state(0x16, 1, (11,) if late else ())
    require(len(chain(p, SENTINEL)) == 1, "isolated inventory")
    saved = chain(p, SAVED_NEXT)
    if late:
        require(saved == prior, "old list only")
    else:
        require(saved[1:] == prior and p.get(saved[0] + 8) == 0x80015428, "saved release")

    frame(PRESS_Z)
    if not late:
        state(0x16, 1)
        frame(PRESS_START | PRESS_Z)
        state(0x16, 1)
        frame(0)
        frame(PRESS_Z)
        state(2, 0)
        require(chain(p, SENTINEL) == prior, "rejoined list")
        require(set(prior + chain(p, FREE_CONTROLLER)) == NODES, "recycled inputs")
        return

    state(2, 0)
    frame(PRESS_START | PRESS_Z)
    state(0x1B, 3)
    require(len(chain(p, SENTINEL)) == 2, "nested pause")
    for buttons in (0, 0, PRESS_Z, DOWN, PRESS_A, UP, PRESS_A):
        frame(buttons)
    state(6, 0)
    require(p.get(FREE_ACTOR) == 0x8010BD20, "actor reset")
    frame(0, end=FRONTEND)
    active = chain(p, SENTINEL)
    free = chain(p, FREE_CONTROLLER)
    require((len(active), len(free)) == (1, 32), "front end population")
    require(chain(p, SAVED_NEXT) == prior and set(active + free + prior) == NODES, "stranded list")
    require(p.get(CONTROLLER_COUNT, 2) == len(prior) + 1, "counter includes sleepers")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    exercise(rom, False)
    exercise(rom, True)
    print("Before drain, all 32 sleepers rejoin. After drain, quit strands 32 at 800144E8.")
