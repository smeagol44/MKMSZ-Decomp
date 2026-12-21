"""Bounded pickup action and selected-item reach probe. Private inputs, RAM edits only."""

import argparse
from dataclasses import dataclass
import struct
import zipfile

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (
    UC_MIPS_REG_GP, UC_MIPS_REG_PC, UC_MIPS_REG_RA, UC_MIPS_REG_S3,
    UC_MIPS_REG_S4, UC_MIPS_REG_S7, UC_MIPS_REG_S8, UC_MIPS_REG_SP, UC_MIPS_REG_V0,
)

from behavior import Machine, RETURN
from layout import digest, read_rom, require, rows
from ports import load_ps
from traces.inventory.trace_pickups import ACTOR, BANK, CTRL, HERO, INPUT, PLAYER, RECORD


@dataclass(frozen=True)
class Sites:
    current: int
    player: int
    hero: int
    state: int
    action_offset: int
    dispatch: int
    forward_return: int
    reverse_return: int
    switch: int
    after_cleanup: int
    reach: int
    edge_return: int
    miss: int
    full_sound: int
    after_clear: int


N64 = Sites(0x802ECE20, 0x802C1AC0, 0x802E73DC, 0x800C2558, 0x6AA,
            0x80028F3C, 0x80029D8C, 0x80029DD8, 0x8007CAF8, 0x80032938,
            0x800391CC, 0x800391EC, 0x80039224, 0x8007EF30, 0x80039354)
PS1 = Sites(0x800D8118, 0x800D7F88, 0x800D7E04, 0x800D7FA8, 0x3AA,
            0x8003A674, 0x8003B688, 0x8003B6DC, 0x80038224, 0x80045070,
            0x800550A8, 0x800550D0, 0x80055118, 0x800AB8D8, 0x80055270)


def images(rom, ps1):
    if rom:
        data = read_rom(rom)
        row = next(r for r in rows("config/files.tsv") if r["id"] == "87")
        yield N64, data[0x1000:0xB4FC0], data[int(row["start"], 16):int(row["end"], 16)]
    if ps1:
        code, _ = load_ps(ps1)
        with zipfile.ZipFile(ps1) as media:
            bank = media.read("CHARS2/MKSZ.BIN")
        require(digest(bank) == "c4a398df4d0d8e737a0b1f81a60705122436442a30389a6627e47bc4ad4afc94",
                "unexpected PS1 character bank")
        yield PS1, code, bank


@dataclass(frozen=True)
class Probe:
    name: str
    x: int | None = None  # None isolates the action, without manager observations.
    repeat: bool = False
    length: int = 5
    cleanup: int = 1


CASES = (
    Probe("uninterrupted"), Probe("repeat", repeat=True), Probe("short", length=3),
    Probe("first", 0x37FF), Probe("below", 0x3FFF), Probe("equal", 0x4000),
    Probe("above", 0x4001), Probe("last", 0x77FF), Probe("outside", 0x7800),
    Probe("repeat-equal", 0x4000, repeat=True), Probe("cleanup-off", cleanup=0),
)


def trace(sites, code, bank, probe):
    ps = sites == PS1
    machine = Machine(code, ps)
    cpu = machine.cpu
    events = []

    def put(address, value, kind="I"):
        cpu.mem_write(address & 0x3FFFFF, struct.pack(machine.fmt + kind, value))

    def get(address, kind="I"):
        return struct.unpack(machine.fmt + kind,
                             cpu.mem_read(address & 0x3FFFFF, struct.calcsize(kind)))[0]

    # Private zero-filled guest, no overlays. GP and stacks lie beyond both banks.
    cpu.mem_write(BANK & 0x3FFFFF, bank)
    start = BANK + get(BANK + 0x110)
    require(BANK + 4 <= start <= BANK + len(bank) - 24 and
            get(start - 4) == get(start + 20) == 0, "script boundaries")
    frames = [get(start + 4 * i) for i in range(5)]
    require(len(set(frames)) == 5 and all(32 < f < len(bank) for f in frames),
            "expected five distinct references")
    if probe.repeat:
        for i in range(1, 5):
            put(start + 4 * i, frames[0])
    if probe.length != 5:
        put(start + 4 * probe.length, 0)

    # Relative to the action field, both independently observed layouts put
    # actor at +36, sleep at +30 and request at +32 (hex).
    action = PLAYER + sites.action_offset
    put(sites.current, PLAYER)
    put(sites.player, PLAYER)
    put(sites.hero, HERO)
    put(action + 0x36, HERO)
    put(action - 0x72, INPUT)
    put(HERO + 0x98, BANK)
    put(HERO + 0x7C, HERO + 0x108)
    put(HERO + 0x8C, 0x40, "H")  # right-facing
    put(HERO + 0x9C, 0x20, "H")
    put(sites.state, 0x30C, "H")
    put(action, 0x303, "H")
    put(action + 0x32, 0x16, "H")
    put(action - 0x56, probe.cleanup, "H")
    cpu.reg_write(UC_MIPS_REG_SP, 0x801C0000)
    cpu.reg_write(UC_MIPS_REG_GP, 0x801A0000)
    cpu.reg_write(UC_MIPS_REG_RA, RETURN)

    # One already chosen, ordinary record with a full inventory. Sample at most
    # once per forward pose. Only the guest manager may acknowledge contact.
    batch, stack = 0x80136000, 0x801B0000
    machine.write(machine.live, [7] * 10)
    put(batch, ACTOR)
    put(ACTOR + 0x2C, probe.x or 0)
    put(stack + 0x1A4, batch)

    def observe(c, pc, size, user):
        if pc in (sites.forward_return, sites.reverse_return):
            direction = "forward" if pc == sites.forward_return else "reverse"
            result = c.reg_read(UC_MIPS_REG_V0)
            require(result in (0x4001, 0x4002), "unexpected advance result")
            pose = 0 if result == 0x4002 else 1 + frames.index(get(HERO + 0x74) - BANK)
            events.append((direction, pose))
        elif pc == sites.switch:
            events.append(("wait", get(action + 0x30, "H")))
            c.emu_stop()
        elif pc == sites.edge_return:
            events.append(("edge", c.reg_read(UC_MIPS_REG_V0)))
        elif pc == sites.full_sound:
            events.append(("full",))
            c.reg_write(UC_MIPS_REG_PC, c.reg_read(UC_MIPS_REG_RA))
        elif pc in (sites.miss, sites.after_clear):
            point = "miss" if pc == sites.miss else "release"
            events.append((point, get(sites.state, "H")))
            c.emu_stop()

    cpu.hook_add(UC_HOOK_CODE, observe)
    pc = sites.dispatch
    for _ in range(16):
        # A previous 6 must never stand in for a fresh sleep store.
        put(action + 0x30, 0, "H")
        cpu.emu_start(pc, sites.after_cleanup, count=12000)
        stop = cpu.reg_read(UC_MIPS_REG_PC)
        require(get(action + 0x32, "H") == 0, "request was not consumed")
        if stop == sites.after_cleanup:
            events.append(("cleanup", get(action, "H"), get(sites.state, "H")))
            return events
        require(stop == sites.switch and get(action, "H") == 0x30C, "unexpected yield")
        pc = cpu.reg_read(UC_MIPS_REG_RA)
        require(len(events) >= 2, "yield before advance")
        if probe.x is None or events[-2][0] != "forward" or not events[-2][1]:
            continue
        saved = cpu.context_save()
        put(sites.current, CTRL)
        cpu.reg_write(UC_MIPS_REG_SP, stack)
        cpu.reg_write(UC_MIPS_REG_S3, batch + 4)
        cpu.reg_write(UC_MIPS_REG_S4, 1)
        cpu.reg_write(UC_MIPS_REG_S7, batch if ps else RECORD)
        if ps:
            cpu.reg_write(UC_MIPS_REG_S8, RECORD)
        cpu.emu_start(sites.reach, RETURN, count=1000)
        require(cpu.reg_read(UC_MIPS_REG_PC) in (sites.miss, sites.after_clear),
                "manager escaped reach probe")
        cpu.context_restore(saved)
        put(sites.current, PLAYER)
    raise ValueError("pickup action failed to reach cleanup")


def expected(probe):
    """Predict events from pose geometry, including the strict contact boundary."""
    edges = (0x3800, 0x4000, 0x6800, 0x7000, 0x7800)
    wait = ("wait", 6)
    seen = []
    out = []
    for ordinal in range(probe.length):
        pose = 1 if probe.repeat else ordinal + 1
        seen.append(pose)
        out.extend([("forward", pose), wait])
        if probe.x is not None:
            edge = edges[pose - 1]
            out.append(("edge", edge))
            if edge > probe.x:
                out.extend([("full",), ("release", 0)])
                # Reverse starts one word before the last one consumed.
                seen.pop()
                break
            out.append(("miss", 0x30C))
    else:
        out.append(("forward", 0))  # The consumed terminator has no image.
    out.append(wait)
    for pose in reversed(seen):
        out.extend([("reverse", pose), wait])
    out.append(("reverse", 0))
    last = 0 if ("release", 0) in out else 0x30C
    out.append(("cleanup", 0, 0) if probe.cleanup else ("cleanup", 0x30C, last))
    return out


def check(probe, events):
    want = expected(probe)
    require(events == want, f"{probe.name}: expected {want}, got {events}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", help="clean USA Rev. 0 z64")
    parser.add_argument("--ps1", help="unpacked SLUS-00476 ZIP")
    parser.add_argument("--events", action="store_true")
    args = parser.parse_args()
    if not (args.rom or args.ps1):
        parser.error("provide --rom or --ps1 or both")
    for sites, code, bank in images(args.rom, args.ps1):
        for probe in CASES:
            events = trace(sites, code, bank, probe)
            check(probe, events)
            outcome = "contact" if ("full",) in events else "miss"
            print("PS1" if sites == PS1 else "N64", probe.name,
                  "action only" if probe.x is None else outcome,
                  events.count(("wait", 6)), "wait(6) requests", events[-1])
            if args.events:
                print(events)


if __name__ == "__main__":
    main()
