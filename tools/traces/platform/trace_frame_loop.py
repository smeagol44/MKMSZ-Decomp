"""Run bounded, synthetic single-frame checks on the verified N64 ROM."""
import argparse
from struct import iter_unpack

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_SP

from engine_contracts import ARGS, FREE_CONTROLLER, OBJECT, PARENT, POOL, Probe, STACK, STRIDE
from layout import DELTA, read_rom, require
from workpkg import MAX_TAIL, closing_jump_target, epilogue_word, tail_references


ENTRY, FRAME, BACK, END = 0x80012E04, 0x80012F70, 0x800142CC, 0x80014308
SP = STACK - 0x130
CAM, VIEW = 0x80111DF0, 0x8009A930
INPUT, TOP, MODE = 0x800C1310, 0x800C11D4, 0x802ECE2C
PATH = 0x80310000
CLONE, CONTACT, SOLVE = 0x8002830C, 0x80024BA8, 0x80027878
DRAW, SUBMIT, DRAIN, PAD = 0x80017F80, 0x8001B53C, 0x8001D7F0, 0x800019F0

# Startup, context save, controller dispatch, stage contacts and device calls.
# Leave the real pool, clone, controller lookup, camera math and installs live.
STUBS = dict.fromkeys((
    0x800145D8, 0x80066390, 0x80066410, 0x800663A8, 0x8007CA64, 0x8001C98C,
    0x80028610, 0x8001C6D0, 0x8001B928, 0x8001CA68, 0x8001D1BC, 0x800019C8,
    CONTACT, 0x8001B57C, DRAW, 0x80000A48, DRAIN, SUBMIT, PAD,
), 0)


def boundaries(rom):
    tail = BACK + 8
    require(closing_jump_target(rom[ENTRY-DELTA:tail-DELTA], ENTRY) == FRAME, "back edge")
    words = [w for w, in iter_unpack(">I", rom[tail-DELTA:END-DELTA])]
    require(len(words) == 13 <= MAX_TAIL and all(map(epilogue_word, words)), "epilogue")
    require([i for i, w in enumerate(words) if w == 0x03E00008] == [11], "return")
    refs = tail_references(rom, "global", tail-4, END, set(range(tail-DELTA, END-DELTA, 4)))
    require(not refs, refs)
    refs = tail_references(rom, "global", ENTRY, END, set(range(ENTRY-DELTA, END-DELTA, 4)))
    require(refs == ["global 80002570 (ROM 003170): transfer to 80012E04"], refs)
    for address, callers in [(0x80070784, [0x80013D54]), (0x800707C4, [0x80012E44]),
                             (0x800707DC, [0x80012EF4, 0x80012EFC])]:
        refs = tail_references(rom, "global", address, address + 8)
        require(refs == [f"global {c:08X} (ROM {c-DELTA:06X}): transfer to {address:08X}"
                         for c in callers], refs)


def start(rom):
    p = Probe(rom)
    calls = []
    tracked = set(STUBS) | {CLONE, SOLVE, 0x80070784, 0x800707C4, 0x800707DC}

    def trace(uc, pc, *_):
        if pc in tracked:
            calls.append((pc, *(p.reg(r) for r in ARGS)))

    p.cpu.hook_add(UC_HOOK_CODE, trace)
    p.put(0x802E7204, 0x80320000)
    p.run(ENTRY, FRAME, stubs=STUBS)
    require(p.reg(UC_MIPS_REG_SP) == SP, "frame stack")
    require(calls[0][:3] == (0x800707C4, 14, 0), "first stub")
    require([v for a, v, *_ in calls if a == 0x800707DC] == [SP+0x50, SP+0x78], "scratch slots")
    require(p.get(POOL+8) == 0x8001459C and p.get(POOL+0x6D8, 2) == 0x15, "initial process")
    require(p.get(FREE_CONTROLLER) == POOL+STRIDE, "initial pool")
    calls.clear()
    p.put(TOP, INPUT)
    p.put(0x802E73DC, OBJECT)
    p.put(0x802C1AC0, PARENT)
    p.put(PARENT+0x6E0, OBJECT)
    p.put(0x8009A9D0, 0)
    p.put(0x8009A8E2, 0, 2)
    p.put(0x8009A8E4, 0)
    p.put(0x8009A900, 0x7FFFFFFF)
    p.put(0x8009A914, 0)
    p.put(0x8009A928, 40)
    p.put(0x8009A92C, 50)
    p.put(0x802C1BB4, 32)
    p.put(0x802ECD44, 2, 2)
    p.put(CAM+0x2C, 0x80000000)
    p.put(CAM+0x30, 0x7FFFFFFF)
    return p, calls


def run_frame(p, calls, stubs=STUBS):
    calls.clear()
    p.run(FRAME, BACK, stubs=stubs, count=50000)
    require(calls[-1][0] == PAD and p.reg(UC_MIPS_REG_SP) == SP, "frame exit")
    return [c[0] for c in calls]


def dispatch(rom):
    p, calls = start(rom)
    # Use the game's two mask bases. ID 9 has no entry.
    p.run(0x80015D90, args=(1 | (1 << 9), 0))
    p.run(0x80015D90, args=(1 << 18, 32))
    require(p.get(TOP) == INPUT+6, "input stack")
    p.put(0x8009A9D0, 1)
    p.put(0x8009A9C8, 1)
    events = run_frame(p, calls)
    require([c[1:3] for c in calls if c[0] == CLONE] ==
            [(0x301, 0x80014F50), (0x300, 0x80015594)], "input order")
    require(p.get(TOP) == INPUT and p.get(0x8009A9C8) == 0, "input and submit countdown")
    require(events.index(DRAW) < events.index(DRAIN) and SUBMIT not in events, "submit suppressed")
    p.put(TOP, INPUT+2)
    p.put(MODE, 3, 2)
    events = run_frame(p, calls)
    require(p.get(TOP) == INPUT and CLONE not in events and CONTACT not in events, "mode 3")
    require(events[-3:] == [DRAIN, SUBMIT, PAD], "submit enabled")
    p.put(MODE, 5, 2)
    p.put(TOP, INPUT+2)
    p.put(FREE_CONTROLLER, 0)
    run_frame(p, calls)
    require(p.get(TOP) == INPUT+2, "empty pool preserves pending ID")
    require([c[1:4] for c in calls if c[0] == CONTACT] ==
            [(OBJECT, 0xFFFFF000, 0x1000)], "mode 5 contacts")
    p.put(0x802ECE18, 22, 2)
    require(CONTACT not in run_frame(p, calls), "contact suppression")


def camera(rom):
    p, calls = start(rom)
    p.put(0x8009A8E2, 1, 2)
    p.put(CAM, 124)
    p.put(CAM+8, 47000)
    p.put(OBJECT+0x8C, 16, 2)
    p.put(PARENT+0x6AA, 0x30E, 2)
    p.put(0x800BF298, 15 << 8)
    p.put(0x800BF29C, 25 << 8)
    p.put(OBJECT+0x34, 60 << 8)
    run_frame(p, calls)
    require((p.get(CAM), p.get(CAM+8)) == (128, 48000), "pan cap")
    require([p.get(VIEW+i) for i in (20, 24, 28)] == [25, 185, 452], "mode zero translation")
    p.put(PARENT+0x6AA, 0, 2)
    p.put(CAM+8, 2048)
    p.put(CAM+12, 0)
    p.put(0x8009A914, 2)
    p.put(OBJECT+0x2C, 200 << 8)
    p.put(OBJECT+0x30, 300 << 8)
    p.put(CAM+0x18, 448)
    run_frame(p, calls)
    require(p.get(CAM+8) == 0 and p.get(CAM+0x18) == 512, "pan return and interpolation")
    require([p.get(CAM+i) >> 8 for i in (0x54, 0x58, 0x5C)] == [68, 118, 14], "half-weight follow")
    p.put(OBJECT+0x64, 128)
    p.put(CAM+0x18, 1024)
    run_frame(p, calls)
    require(p.get(CAM+0x58) == 118 << 8, "hold Y")
    p.put(OBJECT+0xB0, 4096, 2)
    run_frame(p, calls)
    require(p.get(CAM) == 0 and p.get(CAM+8) == 0, "rotated view")
    p.put(0x802E73DC, 0)
    require(CONTACT not in run_frame(p, calls), "no player")


def path(rom):
    p, calls = start(rom)
    p.put(0x8009A914, 1)
    p.put(CAM+0x40, 1)
    p.put(CAM+0x28, 1)
    p.put(CAM+0x20, 100)
    p.put(CAM+0x24, 1000)
    p.put(CAM+0x2C, 300)
    p.put(CAM+0x54, 200)
    p.put(CAM+0x58, 0xB400)
    p.put(SP+0xCC, 0xB47F)
    require(SOLVE not in run_frame(p, calls), "locked path")
    require(p.get(CAM+0x58) == 0xB47F and p.get(CAM+0x54) == 100, "retained Y and low X")
    require(p.get(CAM+0x40) == 1, "X bound locks path")
    p.put(CAM+0x28, 0)
    p.put(CAM+0x40, 0)
    p.put(CAM+0x44, 1)
    p.put(0x802C0FA8, PATH)
    p.put(0x801AE6F0, 2)
    p.put(PATH+0x270+0x24C, 0x4000)
    p.put(PATH+0x270+0x250, 2)
    p.put(SP+0xCC, 0)
    # Real solver exits on inactive path before writing any coordinates.
    run_frame(p, calls)
    require([c[1] for c in calls if c[0] == 0x80070784] == [0xFFFFFFFF], "path stub")
    require([c[4] for c in calls if c[0] == SOLVE] == [CAM+0x50], "position output")
    require((p.get(CAM+0x44), p.get(CAM+0x48), p.get(CAM+0x4C)) ==
            (2, 1, PATH+0x270), "forward selection")
    require(p.get(SP+0xCC) == 0xFFFF4C00 and p.get(CAM+0x58) == 0x947F, "Y replacement and cap")
    run_frame(p, calls)
    require((p.get(CAM+0x44), p.get(CAM+0x48), p.get(CAM+0x4C)) ==
            (3, 2, PATH+0x270), "missing path still advances order and index")
    # Synthetic response only. No negative return is known for the real solver.
    run_frame(p, calls, {**STUBS, SOLVE: 0xFFFFFFFF})
    require((p.get(CAM+0x44), p.get(CAM+0x48)) == (2, 1), "reverse selection")


def active_path(rom):
    p, calls = start(rom)
    p.put(0x8009A914, 1)
    p.put(0x8009A8F0, 1)  # keep the parameter at zero
    p.put(0x802C0FA8, PATH)
    p.put(0x801AE6F0, 1)
    p.put(PATH+4, 1)
    p.put(PATH+0x248, 1)
    p.put(CAM+0x58, 0xB400)
    for i in range(4):
        for j, value in enumerate((15+5*i, 170+10*i, 50+4*i)):
            p.put(PATH+0x14+8*i+2*j, value, 2)
    for flags, status in [(0xC000, 2), (0x4000, 1)]:
        p.put(PATH+0x24C, flags)
        p.put(SP+0xCC, 0)
        run_frame(p, calls)
        require(p.get(SP+0xB8) == status, "active path status")
        require(p.get(SP+0xCC) == 0xB400, "path Y was written")
        require([p.get(CAM+i) >> 8 for i in (0x54, 0x58, 0x5C)] == [20, 180, 54], "path point")
        require([p.get(CAM+i, 2) for i in (0x84, 0x86, 0x88)] == [4, 10, 4], "path tangent")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    dispatch(rom)
    camera(rom)
    path(rom)
    active_path(rom)
    boundaries(rom)
    print("Passed 15 frames, frame-loop extent and no-op call checks")


if __name__ == "__main__":
    main()
