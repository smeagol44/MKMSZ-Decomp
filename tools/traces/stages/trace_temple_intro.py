"""Stock Temple introduction. Stage-data checks and isolated process traces."""
from argparse import ArgumentParser
from struct import unpack_from

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_RA

from engine_contracts import ARGS, CURRENT, FREE_ACTOR, PARENT, Probe, phys
from layout import read_rom, require
from traces.audio.trace_geometry_sound import payload
from traces.stages.trace_prison_intro import frame

INTRO, WAIT, EXIT = 0x802EDA3C, 0x80028794, 0x80028564
WINDOW, LOCK, FLAG = 0x80111E08, 0x800EEC1C, 0x802F1A80
LINE, OTHER, SOUND = 0x8009A8A4, 0x800AA8A4, 0x802F1AC0
SCENE, PLAYER_FILE = 0x80320000, 0x80200000
MARKER, CURSOR = 0x802E7DE4, 0x80111ECC


def install(p, rom):
    """Link the relevant 65 table and install the unmodified animation bank."""
    p.cpu.mem_write(phys(0x802ECE30), payload(rom, "A0"))
    scene = payload(rom, "65")
    p.cpu.mem_write(phys(SCENE), scene)
    require(unpack_from(">I", scene)[0] == 0x112233, "scene signature")
    offset = 4
    for count, stride in ((26, 60), (10, 184), (1, 184)):
        require(unpack_from(">I", scene, offset)[0] == count, "scene record count")
        offset += 4 + count * stride
    require(unpack_from(">I", scene, offset)[0] == 33, "trigger count")
    triggers = SCENE + offset + 4
    p.put(0x801114F4, triggers)
    p.put(0x80291C10, PLAYER_FILE)
    p.cpu.mem_write(phys(PLAYER_FILE), payload(rom, "87"))
    return triggers + 16 * 60 + 20


def stage_data(rom):
    """Check the stock records in the opening area, before trigger 16 is enabled."""
    p = Probe(rom, "overlay_temple")
    triggers = install(p, rom) - 16 * 60 - 20
    mesh, items = payload(rom, "61"), payload(rom, "60")
    for i in range(7):
        record = 0x802F188C + 48 * i
        x, y = unpack_from(">ii", p.cpu.mem_read(phys(record), 8))
        require((x >> 8) > -6700 or (y >> 8) > 300, "pickup outside opening")
        require(p.get(record + 16) in (1, 8), "pickup kind")
        frame(items, p.get(record + 36))
    frame(items, 0)
    frame(payload(rom, "87"), 0)
    ids = [p.get(0x802F1A5C + 6 * i, 2) for i in range(4)]
    for index in ids + list(range(311, 315)):
        x, = unpack_from(">i", mesh, 24 + index * 72 + 44)
        require(x >= -5739, "gate or column")
    # Opening leap on the ground-level floor. Integrate through the
    # first nonnegative Y and allow one more horizontal advance.
    x, y, phase = -0x1FFB00, -0x5000, -0xB47AE
    for step in range(26):
        phase += 2 * 0x7851
        y += (phase >> 8) * 3
        x += (0xD28F5 >> 8) * 3
        require(-400 <= (y >> 8) <= 112 and (y >= 0) == (step == 25), "leap")
    require(((x + (0xD28F5 >> 8) * 3) >> 8) == -7122, "landing")
    hits = []
    for i in range(33):
        x, y, _, w, h, active, flags = unpack_from(">7i", p.cpu.mem_read(phys(triggers + 60 * i), 28))
        if active and y - h <= 112 and y >= -400 and x - w // 2 <= -7000 and x + w // 2 >= -8200:
            hits.append((i, flags))
    require(hits == [(3, 0x100), (5, 0x800)], "opening trigger routes")

    # Check the command records with all four gate bits clear. Use
    # the view offset sign used by 80071500, opposite the player's X.
    pc, groups = 0x800B2D40, []
    while p.get(pc) != 0xFFFF:
        command = p.get(pc)
        if command in (3, 4, 7):
            pc += 8
            continue
        require(command in (0, 1, 6), "Temple group command")
        mask = p.get(pc + 4) if command == 6 else 0
        pc += 4 + 4 * (command == 6)
        x, y, _, _, _, mode = unpack_from(">6i", p.cpu.mem_read(phys(pc), 24))
        require(mode != 2, "unbounded group")
        if not mask:
            require(x < 6800 - 1320 or y < -1000, "group near starting view")
        groups.append((mask, x))
        pc += 24
    require(len(groups) == 9 and (1, 7762) in groups, "masked first opponent")
    callbacks = [p.get(0x802F19DC + k) for k in (0x74, 0x78, 0x7C)]
    require(callbacks == [0x8003A2F0, 0x8003A4B8, 0x802F174C], "particle callbacks")
    # The texture process inherits a frame count in the actor word.
    p.put(CURRENT, PARENT)
    p.cpu.mem_write(0x360000, payload(rom, "63"))
    p.run(0x80002DA8, args=(0x80360000,))
    jobs = []

    def capture(cpu, pc, *_):
        if pc == 0x8002830C:
            jobs.append((p.reg(ARGS[1]), p.get(PARENT + 0x6E0)))

    p.cpu.hook_add(UC_HOOK_CODE, capture)
    p.run(0x80037CD0, args=(0,), stubs={0x8002830C: 0})
    require(jobs == [(0x8001BC98, 10)], "texture frame group")
    # Background pair, player, layer, pickups, map, mover, particle.
    return 2 + 1 + 1 + 7 + 1 + 1 + 1


def play(rom, occupied, line):
    p = Probe(rom, "overlay_temple")
    p.put(CURRENT, PARENT)
    p.run(0x80024520)
    for _ in range(occupied):
        p.run(0x800245A4)
    head = p.get(FREE_ACTOR)
    require(head == (0x8010BD20 + occupied * 0x118 if occupied < 80 else 0), "actor pool")
    p.run(0x8001C98C, count=50000)
    p.run(0x8001C4E8)
    active = install(p, rom)
    p.put(FLAG, 0xFF62, 2)
    p.put(LOCK, 1)
    p.put(MARKER, 0x80275220)
    p.put(LINE, line, 2)
    p.put(OTHER, 1 - (line & 1), 2)
    waits, updates, lines, tracks, releases = [], [], [], [], []
    final = 0

    def observe(cpu, pc, *_):
        nonlocal final
        if pc == WAIT:
            waits.append(p.reg(ARGS[0]))
            if p.reg(UC_MIPS_REG_RA) == 0x802EDD40:
                require(not p.get(active) and p.get(FREE_ACTOR) == head, "removed before final wait")
                p.put(WINDOW, 255 + final)
                final += 1
            elif len(waits) > 1:
                require(p.get(active) and p.get(WINDOW + 4) == 8, "trigger 16")
                require(p.get(PARENT + 0x6E0) == head and p.get(0x80111C98) == head, "published actor")
        elif pc == 0x80064C18:
            lines.append((len(waits), p.reg(ARGS[0])))
        elif pc == 0x80064EC8:
            tracks.append(tuple(p.reg(reg) for reg in ARGS))
        elif pc == 0x80080D40:
            require((p.reg(ARGS[0]), p.reg(ARGS[1])) == (3, SOUND), "tag and payload")
            require(p.get(SOUND) == 11 and p.get(SOUND + 5, 1) == 23, "sound mask and pan")
            updates.append(p.get(SOUND + 4, 1))
        elif pc == 0x8001C64C:
            require(p.get(FREE_ACTOR) == head and not p.get(0x80111C98), "release order")
            releases.append(p.reg(ARGS[0]))

    p.cpu.hook_add(UC_HOOK_CODE, observe)
    stubs = dict.fromkeys((WAIT, 0x800008D4, 0x800008DC, 0x80015FD8, 0x8001D7F0,
                           0x80064C18, 0x80080A88, 0x80080D40), 0)
    stubs[0x80064FA4] = 23
    if not head:
        # Synthetic exhaustion. Stop just before sh v0, 0x9C(a0).
        p.run(INTRO, end=0x802EDAE0, stubs=stubs)
        require(not p.reg(ARGS[0]) and not p.get(PARENT + 0x6E0), "empty selector")
        return
    p.run(INTRO, end=EXIT, stubs=stubs, count=200000)
    require(waits == [60] + [2] * 125, "90 ticks, phase waits, fade, final gate")
    require(lines == ([(31, 0x41 + line)] if line in (0, 1) else []), "line switch")
    advanced = (line + 1) & 0xFFFF
    require(p.get(LINE, 2) == (0 if 2 <= advanced < 0x8000 else advanced), "line advance")
    require(p.get(OTHER, 2) == 1 - (line & 1), "signed displacement")
    require(tracks == [(0x43, 3, 23, SOUND)], "tagged playback")
    initial = p.get(0x800A1730 + 0x43 * 10 + 3, 1)
    require(updates == [(initial - 3 * (i + 1)) & 255 for i in range(30)], "fade")
    require(final == 2 and releases == [0x140], "cleanup")
    require(p.get(WINDOW) == 1024 and p.get(WINDOW + 4) == 64, "window restored")
    require(not p.get(LOCK) and not p.get(FLAG, 2), "unlock")
    require(p.get(CURSOR) == p.get(MARKER) - 8, "rewind")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    stock = read_rom(parser.parse_args().rom)
    normal = stage_data(stock)
    for slots, value in [(normal, 0), (normal, 1), (79, 2), (79, 0x7FFF), (80, 0)]:
        play(stock, slots, value)
    print("Temple scene, pickups, gate masks and intro process passed (5 traces)")
