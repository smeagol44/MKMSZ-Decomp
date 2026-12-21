"""Probe two stock actions beyond the first unchecked clone payload.

Stock packages, synthetic parent, resource slots, stage and shortages.
The dispatcher, waits, allocators and both attachment publications run in
ROM. The low page starts writable. An optional read barrier at resumption
is synthetic. Neither mapping nor pool pressure is inferred for play.
"""
from argparse import ArgumentParser

from unicorn import UC_ERR_READ_PROT, UC_HOOK_CODE, UC_PROT_EXEC, UcError
from unicorn.mips_const import UC_MIPS_REG_0, UC_MIPS_REG_PC

from engine_contracts import ARGS, CURRENT, FREE_ACTOR, FREE_CONTROLLER, POOL, STRIDE, phys
from layout import read_rom, require
from traces.actors.trace_effect_ownership import DISPATCH, FLOOR, TOP, fixture
from traces.stages.trace_prison_intro import ACTOR_POOL, RESOURCE, payload

CHILD, PARTNER = POOL + STRIDE, ACTOR_POOL + 0x118
LINK, WAIT = POOL + 0x648, 0x80028794
# Parent entry, clone call, child entry, child stores, post-wait link load.
PALETTE = (0x80044CB4, 0x80044D2C, 0x80044BEC, 0x80044C60, 0x80044C68, 0x80044D50)
PHASES = (0x80047E10, 0x80047F4C, 0x80047AD0, 0x80047B7C, 0x80047B94, 0x80047F7C)
ACTOR_EXIT, TEXTURE_EXIT = 0x80047030, 0x800470A8
CLEAR, SELECT_ACTOR = 0x800480CC, 0x8002FE5C


def examine(rom, file_id, stage, action, failure, block):
    entry, site, child_entry, publish, backlink, reload = action
    kind = 27 if action == PALETTE else 29
    second = failure == "second clone"
    request = 24 if second else 9 if action == PHASES else 6
    p = fixture(rom)
    p.put(FLOOR, 0x80380000)
    p.put(0x8009A910, stage)
    p.put(p.get(0x800A0324 + 4 * kind), RESOURCE)
    p.cpu.mem_write(phys(RESOURCE), bytes(payload(rom, file_id)))
    p.put(POOL + 8, entry)
    p.put(POOL + 0x6DA, 1, 2)
    actor = p.run(0x800281A0, args=(RESOURCE, 0, RESOURCE, 1))[0]
    require(actor == ACTOR_POOL and not p.get(LINK) and not p.get(4), "initial links")
    p.put(actor + 0x78, kind, 2)
    p.put(actor + 0x2C, 0x50000)
    p.put(actor + 0x30, 0x40000)
    p.put(actor + 0x34, 0x200)
    # Supply audio results and choose phase zero. For the second request,
    # model misses and keep the first detached partner in flight.
    stubs = {0x80064C18: 0, 0x80065200: 31, 0x80064FA4: 31, 0x80015F80: 777}
    if second:
        p.put(CHILD, 0)
        stubs.update({0x8002BA04: 0, 0x80035088: 0})
    elif failure == "clone":
        p.put(FREE_CONTROLLER, 0)
    elif failure == "actor":
        p.put(FREE_ACTOR, 0)
    elif failure == "texture":
        p.put(FLOOR, p.get(TOP) - 0x200)

    launches, events, loads = [], [], []

    def observe(cpu, pc, *_):
        if pc == site:
            launches.append((step, p.get(FREE_CONTROLLER), p.get(LINK)))
        elif pc == WAIT:
            if p.get(CURRENT) == POOL and step == request:
                require(launches and launches[-1][0] == step, "clone before wait")
                base = launches[-1][1]
                require(p.reg(ARGS[0]) == 2 and p.get(base + 0x680) == POOL, "payload before wait")
                if action == PHASES:
                    expected = (0x5000, 0x6400) if second else (0x3200, 0x9000)
                    require((p.get(base + 0x684), p.get(base + 0x688)) == expected, "phase offsets")
                events.append((step, WAIT))
        elif pc in (reload, reload + 4, SELECT_ACTOR):
            if step == request + 2:
                ins = p.get(pc)
                require(ins >> 26 == 0x23 and (ins & 0x8000) == 0, "word load")
                base = p.reg(UC_MIPS_REG_0 + ((ins >> 21) & 31))
                loads.append((pc, base + (ins & 0xFFFF)))
        else:
            require(p.get(CURRENT) == (POOL if pc == CLEAR else CHILD), "publication context")
            if pc == CLEAR:
                require(p.get(LINK) == PARTNER, "earlier phase still attached")
            events.append((step, pc))

    for pc in (site, WAIT, child_entry, publish, backlink, ACTOR_EXIT, TEXTURE_EXIT,
               CLEAR, reload, reload + 4, SELECT_ACTOR):
        p.cpu.hook_add(UC_HOOK_CODE, observe, begin=pc, end=pc)

    for step in range(request + 2):
        p.run(DISPATCH, stubs=stubs, count=150000)

    expected = [(9, CHILD, 0)] if second else []
    expected.append((request, 0 if failure == "clone" or second else CHILD, 0))
    require(launches == expected, ("free head and old link", launches))
    pubs = [child_entry, publish, backlink]
    if second:
        expected = [(9, pc) for pc in pubs] + [(20, CLEAR), (24, WAIT)]
    else:
        path = {"ok": pubs, "actor": [child_entry, ACTOR_EXIT],
                "texture": [child_entry, TEXTURE_EXIT], "clone": []}[failure]
        expected = [(request, pc) for pc in [WAIT, *path]]
    require(events == expected, ("child publication or early exit", events, expected))
    live = failure == "ok"
    partner, controller = (PARTNER, CHILD) if live else (0, 0)
    require(p.get(LINK) == partner, "post-wait partner")
    if failure in ("actor", "texture"):
        require(p.get(FREE_CONTROLLER) == CHILD and not p.get(POOL), "failed child retired")
    if live or second:
        require(p.get(PARTNER + 4) == CHILD and p.get(CHILD + 0x6E0) == PARTNER, "backlink")

    # Stop after animation_select_stream reads the installed controller's
    # actor. With a missing partner and a zero word at 4, that read is
    # itself low. Never interpret the resulting bits as an actor.
    step = request + 2
    if block:
        p.cpu.mem_protect(0, 4096, UC_PROT_EXEC)
    expected = [(reload, LINK), (reload + 4, partner + 4)]
    try:
        p.run(DISPATCH, SELECT_ACTOR + 4, stubs=stubs, count=150000)
    except UcError as error:
        require(block and not live and error.errno == UC_ERR_READ_PROT and
                p.reg(UC_MIPS_REG_PC) == reload + 4 and p.get(CURRENT) == POOL,
                ("unexpected trap", error))
    else:
        require((live or not block) and p.get(CURRENT) == controller, "installed controller")
        expected.append((SELECT_ACTOR, controller + 0x6E0))
        require(p.reg(ARGS[2]) == p.get(controller + 0x6E0), "selector actor load")
    require(loads == expected, ("reload addresses", loads, expected))


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    image = read_rom(parser.parse_args().rom)
    for file_id, stage, action in (("94", 4, PALETTE), ("93", 9, PALETTE), ("96", 9, PHASES)):
        cases = ["ok", "clone", "actor", "texture"]
        if action == PHASES:
            cases.append("second clone")
        for failure in cases:
            for block in (False, True):
                examine(image, file_id, stage, action, failure, block)
        print(f"{action[0]:08X} file {file_id}: {2*len(cases)} partner reload cases passed")
