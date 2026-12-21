"""Run the resident stage gate and opponent-selection tasks on synthetic queues."""
from argparse import ArgumentParser

from engine_contracts import ARGS, CURRENT, FREE_CONTROLLER, RETURN, SENTINEL, Probe
from layout import read_rom, require
from traces.inventory.trace_inventory_isolation import DISPATCH, MODE, SCHEDULER, chain
from unicorn import UC_HOOK_CODE

CLONE, REMOVE = 0x8002830C, 0x80028408
PLAYER, EXTRA = 0x802C1AC0, 0x802ECD44


def sleeper(p, kind):
    node = p.run(CLONE, args=(kind, RETURN))[0]
    require(node, "unexpected exhaustion")
    p.put(node + 0x6DA, 5000, 2)
    return node


def stage_gate(p):
    p.run(0x80028280)
    p.put(MODE, 6, 2)
    p.put(SCHEDULER, 1, 2)
    p.put(0x8009A910, 2)
    p.put(0x8009A9C8, 2)
    p.put(0x802C1A04, 0, 2)
    blocker = sleeper(p, 0x101)
    gate = p.run(CLONE, args=(0x75, 0x80017024))[0]

    def step(extra, delay):
        p.put(EXTRA, extra, 2)
        p.run(DISPATCH)
        require(p.get(gate + 0x6DA, 2) == delay, "gate wait")
        require(p.get(MODE, 2) == 7 and p.get(SCHEDULER, 2) == 1, "premature release")

    step(0, 8)
    p.put(0x8009A9C8, 0)
    step(7, 2)  # Class 101 alone holds the gate.
    p.run(REMOVE, args=(blocker,))
    p.put(0x8009A9C8, 1)
    step(1, 2)  # The positive counter alone also holds it.
    p.put(0x8009A9C8, 0)
    p.put(EXTRA, 1, 2)
    p.run(DISPATCH)
    require(p.get(MODE, 2) == 2 and not p.get(SCHEDULER, 2) and
            p.get(0x802C1A04, 2) == 1 and not p.get(SENTINEL), "gate completion")

    # No implicit substitute when this final clone fails.
    p.put(CURRENT, SENTINEL)
    p.put(MODE, 6, 2)
    for _ in range(65):
        sleeper(p, 0x15)
    require(not p.get(FREE_CONTROLLER) and not p.run(CLONE, args=(0x75, 0x80017024))[0], "full")
    p.run(DISPATCH)
    require(p.get(MODE, 2) == 6 and len(chain(p, SENTINEL)) == 65, "missing gate")


def opponents(p):
    p.run(0x80028280)
    player = sleeper(p, 1)
    fighters = [sleeper(p, i) for i in range(2, 6)]
    for i, node in enumerate([player] + fighters):
        actor = 0x80300000 + i * 0x118
        p.put(node + 0x6E0, actor)
        p.put(actor + 0x2C, (100, 80, 120, 130, 100)[i])
        p.put(node + 0x6AC, 9, 2)
    p.put(PLAYER, player)
    p.run(CLONE, args=(0x15, 0x8006363C))
    p.run(CLONE, args=(0x15, 0x80063C3C))
    calls = []
    cull = 0x80063748
    p.cpu.hook_add(UC_HOOK_CODE, lambda *_: calls.append(p.reg(ARGS[0])), begin=cull, end=cull)
    p.run(DISPATCH)

    def step(expected, targets):
        calls.clear()
        p.put(EXTRA, 59, 2)
        p.run(DISPATCH, stubs={cull: 0})
        require(calls == targets, "cull visitor order")
        require([p.get(c + 0x6AC, 2) for c in fighters] == expected, "nearest eligible")

    step([0, 1, 1, 9], fighters[:3])  # Equal absolute X, lower class wins.
    p.put(fighters[0] + 0x69C, 0x8000)
    step([1, 0, 1, 9], fighters[:3])
    p.put(fighters[1] + 0x6AA, 0x610, 2)
    step([1, 1, 0, 9], fighters[:3])
    p.put(p.get(fighters[2] + 0x6E0) + 0x64, 0x100)
    step([1, 1, 1, 9], fighters[:3])
    p.run(REMOVE, args=(fighters[1],))
    step([1, 1, 1, 9], [fighters[0], fighters[2]])
    p.put(PLAYER, 0)
    p.put(fighters[0] + 0x6AC, 9, 2)
    step([9, 1, 1, 9], [])


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    stage_gate(Probe(rom))
    opponents(Probe(rom))
    print("Stage gate, exhaustion, opponent selection and culling order verified.")
