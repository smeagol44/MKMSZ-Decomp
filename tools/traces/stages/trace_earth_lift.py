"""Earth lift, boss and controller handoffs on original USA Rev. 0 instructions.

Use the partial Earth scene from trace_earth_rope. Supply the player's
inputs and states, a deliberately isolated lift and a synthetic second
actor and pose. No graphics, sound or gameplay reachability claim.
"""

from argparse import ArgumentParser
from unicorn import UC_HOOK_CODE

from engine_contracts import ARGS, CURRENT, FREE_ACTOR, Probe
from layout import read_rom, require
from traces.stages.trace_earth_rope import (
    ACTIVE, AUDIO, CONTROL, DISPATCH, PLAYER, SLOT6, chain, scene,
)

POSE, BOSS, ACTOR = 0x80378000, 0x80373000, 0x80374000
CHECK, REACTION, DAMAGE, END = 0x800664C0, 0x8006AFA4, 0x8006AC7C, 0x8006B824
HP, ACTION, KIND = 0x654, 0x6AA, 0x78
MASK = 0xFFFFFFFF
EDGE = 0x2309C6


def boss(p, x, y, hp):
    p.put(0x8009A8D8, 1)
    p.put(0x8010BCA0, POSE)
    p.put(0x800C11CC, BOSS)
    p.put(0x802C1900, ACTOR)
    p.put(BOSS + 0x6E0, ACTOR)
    p.put(BOSS + HP, hp, 2)
    p.put(ACTOR + KIND, 30, 2)
    p.put(ACTOR + 0x2C, x)
    p.put(ACTOR + 0x30, y)


def boundaries(rom):
    p = Probe(rom, "overlay_earth")
    mesh, floors = 0x80310000, 0x80320000
    p.put(0x80111FF8, mesh)
    p.put(0x800C2568, floors)
    p.put(0x802E73DC, PLAYER)
    p.put(0x800C114E, 0xDD, 2)
    x, y = 7898, 2979
    p.put(mesh + 0xDD*72 + 44, x)
    p.put(mesh + 0xDD*72 + 48, y)
    for dx in (-166, -165, 0, 165, 166):
        for pose_y in (-13, 0, 13):
            p.put(POSE + 0x48 + 48, pose_y & MASK)
            for dy in (19, 20):
                # Approach the threshold with all fractional bits set.
                boss(p, (x + dx)*256 + 255, (y + dy - (pose_y*224 >> 8))*256 + 255, 100)
                p.put(BOSS + 8, 0)
                hit = abs(dx) < 166 and dy < 20
                require(p.run(CHECK)[0] == int(hit)
                        and p.get(BOSS + 8) == (REACTION if hit else 0),
                        ("pose and region edges", dx, pose_y, dy))
    p.put(0x8009A8D8, 0)
    p.put(0x802C1900, MASK)
    require(p.run(CHECK)[0] == 0, "inactive gate before actor")
    p.put(floors + 184*11 + 4, y)
    for dy in (-100, -99, 99, 100):
        p.put(PLAYER + 48, (y + dy)*256 + 255)
        require(p.run(0x802EF288)[0] == int(abs(dy) < 100), "floor 11 vertical proximity")


def health(rom):
    p = Probe(rom)
    p.put(0x802E73DC, PLAYER)
    p.put(PLAYER + 44, 0x2309C7)
    p.put(CURRENT, BOSS)
    for difficulty in range(5):
        boss(p, 0x200000, 0, 100)
        p.put(0x802E7DC8, difficulty, 2)
        calls = []

        def record(uc, pc, *_):
            calls.append(p.reg(ARGS[0]))

        hook = p.cpu.hook_add(UC_HOOK_CODE, record, begin=DAMAGE, end=DAMAGE)
        # Real facing, damage and restart. Stub sound, pan and pose playback.
        p.run(REACTION, end=0x8007CB84,
              stubs={0x80065200: 0, 0x80064C18: 0, 0x80067CD0: 0, 0x80067C34: 0})
        p.cpu.hook_del(hook)
        require(calls == [20] and p.get(BOSS + HP, 2) == 100 - 5*(6 - difficulty)
                and p.get(BOSS + ACTION, 2) == 0x503 and p.get(BOSS + 8) == 0x8006A594,
                ("scaled contact damage and restart", difficulty))
    p.put(0x802E7DC8, 2, 2)
    # Lethal contact can leave one HP, transfer or restart the victim.
    for render, x, action, survives in (
            (0, 0x1C12FF, 0, True), (0, 0x1C1300, 0, False),
            (0x10, 0x220700, 0, False), (0x10, 0x220701, 0, True),
            (0x10, 0x220700, 0x300, True)):
        for current in (CONTROL, BOSS):
            boss(p, x, 0, 1)
            p.put(BOSS + ACTION, action, 2)
            p.put(BOSS + 8, 0)
            p.put(ACTOR + 0x8C, render, 2)
            p.put(CURRENT, current)
            if current == BOSS and not survives:
                p.run(DAMAGE, end=0x8007CB84, args=(1,))
            else:
                p.run(DAMAGE, args=(1,))
            require(p.get(BOSS + HP, 2) == int(survives)
                    and p.get(BOSS + 8) == (0 if survives else END),
                    ("lethal damage transfer", current, x, render, action))


def cycle(rom, hit):
    p = scene(rom, 5, 2, 0)
    owner = []

    def observe(uc, pc, *_):
        owner.append(p.get(CURRENT))

    p.cpu.hook_add(UC_HOOK_CODE, observe, begin=SLOT6, end=SLOT6)

    def advance(ticks):
        for _ in range(ticks):
            p.run(DISPATCH, stubs=AUDIO, count=1000000)

    advance(5)
    lift, = owner
    actor = p.get(lift + 0x6E0)
    require(actor in chain(p, ACTIVE) and len(chain(p, FREE_ACTOR)) == 56,
            "partial scene ownership")
    mesh, walls = p.get(0x80111FF8), p.get(0x802E729C)
    floor = p.get(0x800C2568) + 184*11
    trigger = p.get(0x801114F4) + 60*9
    levels = ([mesh + 72*i + 48 for i in range(0xDD, 0xE1)] + [floor + 4]
              + [walls + 60*i + 4 for i in (46, 33, 47)])
    base = [p.get(a) for a in levels]
    require(base[0] == 2979 and base[4] == 2936 and p.get(0x802F5E28) == base[0] + 800,
            "slot 6 origin")
    # Isolate the waiting owner, keeping its saved registers and actor.
    p.put(CURRENT, lift)
    p.run(0x80028870)
    p.put(CONTROL + ACTION, 0x303, 2)
    for x, keys, render in ((EDGE, 2, 0), (EDGE + 1, 2, 16), (EDGE + 1, 0, 0), (EDGE + 1, 2, 0)):
        p.put(PLAYER + 44, x)
        p.put(PLAYER + 0x8C, render, 2)
        p.put(p.get(CONTROL + 0x638), keys, 2)
        advance(2)
        enabled = x > EDGE and keys and not render
        require(p.get(CONTROL + 8) == (0x80028F3C if enabled else 0)
                and p.get(CONTROL + 0x6DC, 2) == (22 if enabled else 0)
                and p.get(0x800C2558, 2) == (0x30C if enabled else 0), "input gate")
    # Supply the action normally produced by the player. No player
    # context runs here. The boss controller is outside the active chain.
    p.put(CONTROL + ACTION, 0x30C, 2)
    p.put(PLAYER + 48, (base[4] + 798)*256)
    if hit:
        boss(p, p.get(levels[0] - 4)*256, 0, 100)
    heights = [0]
    for tick in range(1, 1041):
        advance(1)
        if tick == 40:
            p.put(CONTROL + ACTION, 0, 2)
        delta = p.get(levels[0]) - base[0]
        if delta != heights[-1]:
            require(all(p.get(a) == y + delta for a, y in zip(levels, base)), "shared motion")
            heights.append(delta)
    if hit:
        require(heights == [0, 14, 12, 10, 8, 6, 4, 2, 0] and p.get(BOSS + 8) == REACTION,
                ("early transfer and reversal", heights))
        require(p.get(0x802C1BB4) == 0x480, "short return never reaches count 90")
    else:
        offsets, step = [0], 16
        while offsets[-1] < 800:
            offsets.append(min(800, offsets[-1] + step))
            step += 4
        require(heights == offsets + list(range(798, -1, -2)), "full lift profile")
        require(p.get(0x802C1BB4) == 0x200 and not p.get(trigger + 20)
                and p.get(0x80111E0C) == 0x400, "restore window and defer trigger 9")
        p.put(PLAYER + 48, 0xF0001)
        advance(2)
        require(p.get(trigger + 20) == 1 and p.get(0x80111E0C) == 32, "trigger 9 rearm")


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    boundaries(rom)
    health(rom)
    for hit in (False, True):
        cycle(rom, hit)
    print("Earth slot 6: pose and floor edges, two lift cycles, trigger rearm, "
          "reaction scaling and lethal transfer paths passed.")


if __name__ == "__main__":
    main()
