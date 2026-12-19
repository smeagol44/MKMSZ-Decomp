"""Study 800155C0 dispatch in the stock N64 image using synthetic process state."""
import argparse

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_SP, UC_MIPS_REG_V0

from engine_contracts import ARGS, CURRENT, Probe, STACK
from layout import read_rom, require, rows

DISPATCH = 0x800155C0
REMOVE = 0x80028564
HISTORY_PROCESS = 0x80300000
SIDES = (0x80302000, 0x80303000)
ACTORS = (0x80304000, 0x80305000)
BUTTONS = (0x80306000, 0x80306100)
REQUESTS = (0x80307000, 0x80307100)
# The only populated slots in the first seven mode-1 rows are at field78 == 4.
MODE_ONE = (0x8003C870, 0x8003C9B4, 0x8003C984, 0x8003C848,
            0x8003C94C, 0x8003C7E8, 0x8003C7F0)
MODE_ZERO = 0x8003C7E0
TIME = 0x13572468


def wrapper_arguments(p):
    """Run each matched caller up to its transfer to the dispatcher."""
    found = {}
    for r in rows("config/functions.tsv"):
        if r["unit"] not in {"menu_calls", "segment_wp_80014da8", "segment_wp_80014e18",
                             "segment_wp_80014ee0", "segment_wp_80014f50"}:
            continue
        p.reg(UC_MIPS_REG_SP, STACK)
        p.run(int(r["start"], 16), DISPATCH)
        event, history, side, mode = (p.reg(x) for x in ARGS)
        require(history % 4 == 0 and (event, side, mode) not in found, r)
        found[event, side, mode] = history
    expected = {(i, s, m) for s in range(2) for m in range(2)
                for i in range((12 - 2*s) if m else 6)}
    require(set(found) == expected, "unexpected history call domain")
    return found


def verify(rom):
    p = Probe(rom)
    p.put(0x802ECE18, 2, 2)
    wrappers = wrapper_arguments(p)
    p.put(CURRENT, HISTORY_PROCESS)
    p.put(0x802C1AC0, SIDES[0])
    p.put(0x802ECD90, SIDES[1])
    p.put(0x802E73DC, ACTORS[0])
    p.put(0x802E83DC, ACTORS[1])
    p.put(0x802C0CE8, TIME)
    p.put(0x802E7DFC, REQUESTS[0])
    p.put(0x80291C08, REQUESTS[1])

    # Reaching removal alone cannot distinguish a skipped callback from
    # calling a no-op and then removing the process. Record the transfer.
    calls = []

    def indirect_call(*_):
        calls.append(p.reg(UC_MIPS_REG_V0))

    p.cpu.hook_add(UC_HOOK_CODE, indirect_call, begin=0x80015864, end=0x80015864)

    # With the side-one gate closed, even the FFFF initialization in
    # 8002EE60 never reaches the callback lookup in this slice.
    p.put(ACTORS[1] + 0x78, 0xFFFF, 2)
    p.put(0x801AF410, 0, 2)
    p.put(wrappers[0, 1, 1], 22)
    p.reg(UC_MIPS_REG_SP, STACK)
    p.run(DISPATCH, REMOVE, args=(0, wrappers[0, 1, 1], 1, 1))
    require(not calls and p.get(wrappers[0, 1, 1]) == 22, "unexpected dispatch or history write")
    p.put(0x802C100A, 1, 2)
    p.put(0x801AF410, 1, 2)

    reached = set()
    for (event, side, mode), buf in wrappers.items():
        source = SIDES[side]
        p.put(source + 0x638, BUTTONS[side])
        for kind in range(30):
            p.reg(UC_MIPS_REG_SP, STACK)
            p.fill(HISTORY_PROCESS, 0x720, 0)
            p.put(ACTORS[side] + 0x78, kind, 2)
            p.put(buf, 22)
            p.put(source + 8, 0)
            p.put(source + 0x6DC, 0, 2)
            p.put(REQUESTS[side] + 2*event, 0x1234, 2)
            stamps = [p.get(0x8009AF94 + event*8 + k) + 2*side for k in (0, 4)]
            for stamp in stamps:
                p.put(stamp, 0, 2)
            dest = REMOVE
            if mode and event < len(MODE_ONE) and kind == 4:
                dest = MODE_ONE[event]
            if not mode and event == 5:
                dest = MODE_ZERO
            p.run(DISPATCH, dest, args=(event, buf, side, mode))
            require(calls == ([] if dest == REMOVE else [dest]), "indirect call")
            calls.clear()
            reached.add(dest)
            require(p.get(buf) == 1 and p.get(buf + 88) == (event << 16 | (TIME & 65535)),
                    "history wrap")
            require(p.get(HISTORY_PROCESS + 0x68C) == source and
                    p.get(HISTORY_PROCESS + 0x6E0) == ACTORS[side] and
                    p.get(HISTORY_PROCESS + 0x638) == BUTTONS[side], "source binding")
            require(p.get(source + 0x6DC, 2) == (0x1234 if mode else 0), "request forwarding")
            require(p.get(source + 8) == (0x80028F3C if mode else 0), "action installation")
            require(all(p.get(a, 2) == (TIME & 65535 if mode else 0) for a in stamps), "stamp")
    require(reached == {REMOVE, MODE_ZERO, *MODE_ONE}, "dispatch destinations")
    print(f"{len(wrappers)} matched callers, 30 synthetic kinds each, 8 callback targets and one closed gate")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    verify(read_rom(parser.parse_args().rom))
