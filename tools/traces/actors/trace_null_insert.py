"""Replay original Earth rope and Prison actor-list insertion under forced shortage."""
from argparse import ArgumentParser

from unicorn import UC_ERR_READ_PROT, UC_ERR_WRITE_PROT, UC_PROT_EXEC, UcError
from unicorn.mips_const import UC_MIPS_REG_PC

from engine_contracts import ARGS, FREE_ACTOR, POOL, phys
from layout import read_rom, require
from traces.actors.trace_effect_ownership import ACTIVE, fixture
from traces.stages.trace_prison_intro import RESOURCE, payload
from traces.stages.trace_rope_contact import TABLE, WORK, geometry


def check(rom, prison, spare, protected):
    p = fixture(rom, scope="overlay_prison" if prison else "overlay_earth")
    old = p.run(0x800245A4)[0]
    p.put(old + 0x5C, 0xFFFF, 2)
    p.put(ACTIVE, old)
    first = p.get(FREE_ACTOR)
    second = p.get(first)
    if spare == 0:
        p.put(FREE_ACTOR, 0)
    elif spare == 1:
        p.put(first, 0)
    if protected:
        p.cpu.mem_protect(0, 0x1000, UC_PROT_EXEC)
    if prison:
        p.put(0x80112008, RESOURCE)
        p.cpu.mem_write(phys(RESOURCE), bytes(payload(rom, "8F")))
        p.put(0x80290998, 0)  # Empty floor list.
        entry, end = 0x802F0754, 0x802F08E0
        fault, errno = 0x802F0818, UC_ERR_WRITE_PROT
    else:
        rope = bytes(next(geometry(rom, ["35"]))[0])
        p.put(0x80111FF0, TABLE)
        p.cpu.mem_write(phys(TABLE), rope)
        p.cpu.mem_write(phys(WORK), rope)
        p.put(POOL + 0x714, 0)
        p.put(POOL + 0x718, WORK)
        entry, end = 0x80036964, 0x80036B5C
        fault, errno = 0x800246A4, UC_ERR_READ_PROT
    shortage = spare < (2 if prison else 1)
    try:
        p.run(entry, end, count=200000)
        if prison and spare:
            # Step through animation only on a nonzero actor. Stop before
            # the same call on the second trip, including zero arguments.
            require(p.reg(ARGS[0]) == first and p.get(first) == old, "first prisoner")
            p.run(end, end + 8, count=200000)
            p.run(end + 8, end, count=200000)
    except UcError as exc:
        require(protected and shortage and exc.errno == errno and p.reg(UC_MIPS_REG_PC) == fault,
                (prison, spare, exc, hex(p.reg(UC_MIPS_REG_PC))))
        require(p.get(first if spare else ACTIVE) == old, "old tail still reachable")
        return
    require(not (protected and shortage), "missing fault")
    link = first if prison and spare else ACTIVE
    if shortage:
        require(p.get(0) == old and p.get(link) == 0, "lost list suffix")
        if prison:
            require(p.reg(ARGS[0]) == 0 and p.get(0xC) == 0x7D0000 and
                    p.get(0x9C, 2) == 0x21 + spare, "zero argument at animation call")
        else:
            require(p.get(0x98) == WORK, "rope backpointer")
    else:
        require(p.get(ACTIVE) == first and p.get(second if prison else first) == old,
                "successful list")
        if prison:
            require(p.get(first) == second and p.reg(ARGS[0]) == second, "second prisoner")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    image = read_rom(parser.parse_args().rom)
    for stage in (False, True):
        for slots in range(3 if stage else 2):
            for guard in (False, True):
                check(image, stage, slots, guard)
    print("10 synthetic Earth and Prison insertion checks")
