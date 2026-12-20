"""Check Prison startup data, bounded intro occupancy and later allocation hazards."""
import argparse
from struct import unpack_from

from unicorn.mips_const import UC_MIPS_REG_A0

from engine_contracts import CURRENT, FREE_ACTOR, FREE_CONTROLLER, OBJECT, PARENT, Probe, phys
from layout import read_rom, require, rows
from packages import decode

RESOURCE = 0x80320000
ACTOR_POOL = 0x8010BD20


def payload(rom, name):
    row = next(r for r in rows("config/files.tsv") if r["id"] == name)
    blob = rom[int(row["start"], 16):int(row["end"], 16)]
    return decode(blob)[0] if row["flag"] == "1" else blob


def word(blob, pos):
    return unpack_from(">I", blob, pos)[0]


def frame(resource, selector):
    # 80030568 routes words 1 through 16 to commands. Larger values
    # bind one descriptor and return. A stream terminator is zero.
    offset = word(resource, selector*4)
    first = word(resource, offset)
    require(16 < first < len(resource) - 4, ("first descriptor", selector))


def startup(rom):
    bank = payload(rom, "9F")
    geometry = payload(rom, "4E")
    resources = payload(rom, "49")
    frame(payload(rom, "87"), 0)
    pickups = 10
    for i in range(pickups):
        record = 0x802F21F0 - 0x802ECE30 + 48*i
        require(word(bank, record + 16) != 4, "script pickup")
        frame(resources, word(bank, record + 36))
    actors = 0
    for address in (0x802F25C0, 0x802F2568, 0x802F24B8, 0x802F2510, 0x802F2460):
        for i in range(3):
            selector = word(bank, address - 0x802ECE30 + 20 + 16*i)
            if selector != 0xFFFFFFFF:
                actors += 1
                frame(resources, selector)
    require(actors == 11, "class 56 actor count")

    # Use selector one and stage four in the real placement routine.
    p = Probe(rom)
    p.put(0x802C18F8, 1, 2)
    p.put(0x8009A910, 4)
    p.run(0x8003BF4C, args=(OBJECT,))
    x, y = unpack_from(">ii", p.cpu.mem_read(phys(OBJECT + 0x2C), 8))
    x, y = x >> 8, y >> 8
    require((x, y) == (-653, 192), "initial player position")
    require(word(geometry, 0) == 0x112233, "geometry")
    pos = 4
    for stride in (60, 184, 184):
        pos += 4 + word(geometry, pos) * stride
    require(word(geometry, pos) == 24, "Prison triggers")
    for i in range(24):
        tx, ty, _, width, height, active = unpack_from(">6i", geometry, pos + 4 + 60*i)
        require(not (active and ty-height <= y <= ty and tx-width//2 <= x <= tx+width//2),
                ("initial trigger", i))
    # Two background entries, player and auxiliary model.
    return 4 + pickups + actors


def intro(rom, occupied, palette):
    p = Probe(rom, "overlay_prison")
    resource = payload(rom, "94")
    frame(resource, 0)
    p.cpu.mem_write(phys(RESOURCE), bytes(resource))
    p.put(0x802C1BFC, RESOURCE)
    p.put(CURRENT, PARENT)
    p.put(0x802C1AC0, OBJECT)
    p.run(0x80024520)
    for i in range(occupied):
        require(p.run(0x800245A4)[0] == ACTOR_POOL + 0x118*i, ("actor", i))
    # Stub the palette allocator, floor query and both child requests.
    # No scheduling or interaction with a child is simulated.
    stubs = {0x8001C528: palette, 0x80027D50: 0, 0x8002830C: 0}
    p.run(0x802ED990, end=0x802EDAAC, stubs=stubs)
    actor = ACTOR_POOL + 0x118*occupied
    require(p.get(PARENT + 0x6E0) == actor == p.get(0x80111C98), "linked intro actor")
    require(p.get(FREE_ACTOR) == actor + 0x118, "single intro allocation")
    require(p.get(PARENT + 0x6E4) == RESOURCE + word(resource, 0), "entry stream")
    require(p.get(actor + 0x9E, 2) == (palette - 128) & 0xFFFF, "palette conversion")
    require(p.get(actor + 0x2C) == 0xFFFF5F00 and p.get(actor + 0x30) == 0xC000, "position")
    # Keep animation, player action installation and removal. Stub waits,
    # the post-animation call and palette release. Stop before process exit.
    stubs.update({0x80028794: 0, 0x80044CB4: 0, 0x8001C64C: 0})
    p.run(0x802EDAAC, end=0x802EDB8C, stubs=stubs, count=60000)
    require(p.get(OBJECT + 8) == 0x802ED658, "player entry")
    require(p.get(FREE_ACTOR) == actor and not p.get(0x80111C98), "returned actor")
    require(p.get(0x802C18F8, 2) == 2, "selector")


def held(rom):
    # Inject failures, stopping before the offending stores. This tests
    # propagation, not whether these pool states occur during gameplay.
    for palette, texture, failure in (
        (0xFFFFFFFF, 0, 0x8005EFC8),
        (128, 0xFFFFFFFF, 0x8005F090),
        (128, 0x200, 0x8005F114),
    ):
        p = Probe(rom, "overlay_prison")
        p.put(CURRENT, PARENT)
        p.put(PARENT + 0x6E0, OBJECT)
        p.put(0x802E82B8, RESOURCE)
        p.cpu.mem_write(phys(RESOURCE), bytes(payload(rom, "49")))
        p.put(FREE_ACTOR, 0)
        stubs = {0x80015F80: 1, 0x8001C528: palette, 0x8001C2B4: texture,
                 0x8001C64C: 0, 0x8001C424: 0}
        p.run(0x802EFA80, end=failure, stubs=stubs)
        p.run(failure, end=0x802EFB30, stubs=stubs)
        require(not p.get(PARENT + 0x6E0) and not p.reg(UC_MIPS_REG_A0),
                ("effect missing actor", hex(failure)))

    p = Probe(rom, "overlay_prison")
    p.put(CURRENT, PARENT)
    p.put(0x80112008, RESOURCE)
    p.cpu.mem_write(phys(RESOURCE), bytes(payload(rom, "8F")))
    p.put(FREE_ACTOR, 0)
    p.run(0x802F0754, end=0x802F0818, stubs={0x8001C528: 128})
    require(not p.reg(UC_MIPS_REG_A0), "capture missing actor")

    # Independent cut at a later clone request in the capture loop.
    p = Probe(rom, "overlay_prison")
    p.put(CURRENT, PARENT)
    p.put(0x802C1AC0, OBJECT)
    p.put(FREE_CONTROLLER, 0)
    result = p.run(0x802F0C18, end=0x802F0C28, args=(0x15, 0x8005ED88, PARENT))[0]
    require(not result, "capture missing controller")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    count = startup(rom)
    for palette in (128, 0xFFFFFFFF):
        intro(rom, count, palette)
    held(rom)
    print("Five synthetic allocation failures propagated to unchecked store sites.")
    print(f"Prison startup data checked. Two intro slices after {count} synthetic allocations.")
