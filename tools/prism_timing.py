"""Prism I: simulation cadence and wait arithmetic on both executables.

Private inputs, RAM edits only. Executes the stock scheduler dispatchers,
phase players and rate advancers of N64 USA Rev. 0 and PS1 SLUS-00476
in bounded Unicorn runs and compares them with one pure model. No BIOS,
OS, device, video or audio behavior is reproduced, and no claim follows
about how often a real console reaches each dispatch rate.
"""

import argparse
from collections import Counter
from dataclasses import dataclass
import struct

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (UC_MIPS_REG_A0, UC_MIPS_REG_GP, UC_MIPS_REG_PC, UC_MIPS_REG_RA,
                                UC_MIPS_REG_SP, UC_MIPS_REG_V0)

from behavior import Machine, RETURN
from layout import read_rom, require

STACK = 0x801C0000


@dataclass(frozen=True)
class Platform:
    name: str
    ps: bool
    current: int        # current controller pointer
    sentinel: int       # list head sentinel
    mode: int           # scheduler mode halfword
    extra: int          # retraces since the last dispatch
    cycle: int          # 56-step counter advanced by extra
    dispatch: int
    switch: int
    wait: int           # controller_wait(ticks)
    phase: int          # play one phase, waiting `ticks` per shown frame
    interpreter: int    # animation script interpreter
    bounds: int         # alternate bounds-stream interpreter
    rate_init: int
    rate_advance: int
    wait_off: int       # signed countdown halfword
    class_off: int      # class halfword
    period_off: int     # animation period; timer follows it
    actor_off: int
    stream_off: int
    callback: int       # retrace callback
    gp: int = 0
    stubs: tuple = ()   # functions returning zero immediately


N64 = Platform("N64", False, 0x802ECE20, 0x80111EAC, 0x802ECE2C, 0x802ECD44, 0x80111EA2,
               0x80028610, 0x8007CAF8, 0x80028794, 0x80031070, 0x800304C0, 0x800317C8,
               0x80031724, 0x8003174C, 0x6DA, 0x6D8, 0x6A6, 0x6E0, 0x6E4, 0x80015950)
PS1 = Platform("PS1", True, 0x800D8118, 0x800D7E94, 0x800D804A, 0x800D82CE, 0x800D808E,
               0x800387A8, 0x80038224, 0x800389B8, 0x80043250, 0x8004253C, 0x80043A04,
               0x80043958, 0x80043980, 0x3DA, 0x3D8, 0x3A6, 0x3E0, 0x3E4, 0x80032760,
               gp=0x800D75AC, stubs=(0x8009FE30,))  # PsyQ 4.0 GetRCnt (signature match)

# Instruction words read from the digest-checked images. Each row names the
# evidence it pins; the probe below exercises the dispatch arithmetic itself.
PINS = {
    "N64": (
        (0x80000758, 0x24050003, "osViSetEvent message 3"),
        (0x80000760, 0x24060001, "... once per retrace (delay slot a2 = 1)"),
        (0x80015954, 0x9442CD44, "retrace callback reads the extra counter"),
        (0x80015968, 0xA422CD44, "... and stores it incremented"),
        (0x80014238, 0x10400022, "frame loop skips drawing and the spin when the draw flag is clear"),
        (0x80014284, 0x9442CD44, "frame loop rereads the counter"),
        (0x8002866C, 0x9463CD44, "dispatcher reads it for the wait decrement"),
        (0x80028774, 0xA420CD44, "dispatcher clears it"),
        (0x80028840, 0x9463CD44, "56-step counter adds it"),
        (0x800147F8, 0x0C005791, "random_seed from two counter samples"),
        (0x80015CCC, 0x9463823A, "retrace input reads random x"),
        (0x80015D18, 0xA423823A, "... and stores it plus a pad halfword"),
    ),
    "PS1": (
        (0x800315A0, 0x3C048003, "VSyncCallback argument, high half"),
        (0x800315A4, 0x24842760, "... retrace callback 80032760"),
        (0x800315A8, 0x0C025216, "jal VSyncCallback (PsyQ 4.0 signature)"),
        (0x80032764, 0x944282CE, "retrace callback reads the extra counter"),
        (0x80032778, 0xA42282CE, "... and stores it incremented"),
        (0x8003108C, 0x1040FB5B, "frame loop skips drawing and the spin when the draw flag is clear"),
        (0x800310C0, 0x0C025179, "frame loop calls VSync(0) (PsyQ 4.0 signature)"),
        (0x800310D4, 0x2C420002, "... then spins until the counter reaches 2"),
        (0x80038814, 0x946382CE, "dispatcher reads it for the wait decrement"),
        (0x8003881C, 0x24630001, "... adds one"),
        (0x80038994, 0xA42082CE, "dispatcher clears it"),
        (0x80038A74, 0x946382CE, "56-step counter adds it"),
        (0x8003883C, 0x0C027F8C, "per-controller GetRCnt sample (PS1 only)"),
        (0x800315F8, 0x34840001, "GetRCnt(RCntCNT1) seed sample"),
        (0x80031618, 0x0C00CADE, "random_seed from two counter samples"),
        (0x800329F8, 0x97820B30, "retrace callback reads random x"),
        (0x80032A38, 0xA7820B30, "... and stores it plus the halfword at 800D7F6C"),
    ),
}


def s16(value):
    value &= 0xFFFF
    return value - 0x10000 if value & 0x8000 else value


def model_dispatch(waits, classes, extra, mode, reload):
    """Pure model of one dispatch. Returns the woken indices and new waits.

    Normal modes subtract extra + 1 and wake on a result <= 0, saturating at
    zero before the switch. Restricted modes (>= 3) decrement only class 0x4xx
    controllers by one and wake on the exact transition to zero.
    """
    waits = list(waits)
    woken = []
    for i, wait in enumerate(waits):
        if mode < 3:
            wait = s16(wait - (extra + 1))
            if wait <= 0:
                waits[i] = 0
                woken.append(i)
                waits[i] = s16(reload[i])
            else:
                waits[i] = wait
        elif classes[i] & 0xFF00 == 0x400:
            wait = s16(wait - 1)
            waits[i] = wait
            if wait == 0:
                woken.append(i)
                waits[i] = s16(reload[i])
    return woken, waits


def model_phase_ticks(ticks):
    """animation_play_phase rounds an odd request above one down to even."""
    ticks &= 0xFFFF
    return ticks - 1 if ticks & 1 and ticks > 1 else ticks


def model_rate_advances(period, calls):
    """Timer starts at one, counts calls, reloads the period on reaching zero."""
    timer, advances = (0xFFF if period == 0xFFF else 1), 0
    for _ in range(calls):
        timer = (timer - 1) & 0xFFFF
        if timer == 0:
            timer = period
            advances += 1
    return advances


class Guest:
    def __init__(self, platform, code):
        self.p = platform
        self.m = Machine(code, platform.ps)
        self.cpu = self.m.cpu
        self.fmt = self.m.fmt
        self.events = []
        self.reload = {}
        self.script = []
        self.cpu.hook_add(UC_HOOK_CODE, self.hook)

    def put(self, address, value, kind="I"):
        self.cpu.mem_write(address & 0x3FFFFF, struct.pack(self.fmt + kind, value & (
            0xFFFF if kind in "Hh" else 0xFFFFFFFF)))

    def get(self, address, kind="I"):
        return struct.unpack(self.fmt + kind, self.cpu.mem_read(
            address & 0x3FFFFF, struct.calcsize(kind)))[0]

    def leave(self, c, value=0):
        c.reg_write(UC_MIPS_REG_V0, value)
        c.reg_write(UC_MIPS_REG_PC, c.reg_read(UC_MIPS_REG_RA))

    def hook(self, c, pc, size, user):
        p = self.p
        if pc == p.switch:
            node = c.reg_read(UC_MIPS_REG_A0) - 8
            self.events.append(("wake", node))
            if node in self.reload:
                self.put(node + p.wait_off, self.reload[node], "H")
            self.leave(c)
        elif pc in p.stubs:
            self.leave(c)
        elif pc == p.wait:
            self.events.append(("wait", c.reg_read(UC_MIPS_REG_A0) & 0xFFFF))
            self.leave(c)
        elif pc in (p.interpreter, p.bounds):
            self.events.append(("advance", pc == p.interpreter))
            self.leave(c, self.script.pop(0) if self.script else 0x4002)

    def call(self, entry, limit=20000, a0=0):
        self.cpu.reg_write(UC_MIPS_REG_SP, STACK)
        self.cpu.reg_write(UC_MIPS_REG_RA, RETURN)
        self.cpu.reg_write(UC_MIPS_REG_A0, a0)
        if self.p.gp:
            self.cpu.reg_write(UC_MIPS_REG_GP, self.p.gp)
        self.cpu.emu_start(entry, RETURN, count=limit)
        require(self.cpu.reg_read(UC_MIPS_REG_PC) == RETURN, f"{self.p.name} {entry:08X} escaped")


def nodes(platform, count):
    base = 0x80380000 if not platform.ps else 0x80180000
    return [base + i * 0x800 for i in range(count)]


def run_dispatch(guest, waits, classes, reload, extras, mode):
    """Run the stock dispatcher once per extra value on a fresh list."""
    p = guest.p
    ns = nodes(p, len(waits))
    guest.put(p.sentinel, ns[0] if ns else 0)
    for i, node in enumerate(ns):
        guest.put(node, ns[i + 1] if i + 1 < len(ns) else 0)
        guest.put(node + p.class_off, classes[i], "H")
        guest.put(node + p.wait_off, waits[i], "H")
        guest.reload[node] = reload[i]
    guest.put(p.mode, mode, "H")
    guest.put(p.cycle, 0, "H")
    trace = []
    cycle = 0
    for extra in extras:
        guest.events.clear()
        guest.put(p.extra, extra, "H")
        guest.call(p.dispatch)
        require(guest.get(p.extra, "H") == 0, "extra counter not cleared")
        require(guest.get(p.current) == 0, "current controller not cleared")
        woken = [ns.index(n) for kind, n in guest.events if kind == "wake"]
        after = [s16(guest.get(n + p.wait_off, "H")) for n in ns]
        cycle = (cycle + extra) & 0xFFFF
        cycle = 0 if cycle >= 56 else cycle
        require(guest.get(p.cycle, "H") == cycle, "56-step counter")
        trace.append((woken, after))
    for node in ns:
        guest.reload.pop(node, None)
    return trace


def expected_dispatch(waits, classes, reload, extras, mode):
    trace = []
    for extra in extras:
        woken, waits = model_dispatch(waits, classes, extra, mode, reload)
        trace.append((woken, list(waits)))
    return trace


SCENARIOS = (
    # name, initial waits, classes, reload, extras, mode
    ("steady 30 Hz", [1, 2, 3, 4, 5, 6, 8, 12, 30], [0x200] * 9, [1, 2, 3, 4, 5, 6, 8, 12, 30],
     [2] * 12, 0),
    ("sustained 20 Hz", [1, 2, 3, 4, 5, 6, 8, 12, 30], [0x200] * 9, [1, 2, 3, 4, 5, 6, 8, 12, 30],
     [3] * 12, 0),
    ("sustained 15 Hz", [1, 2, 3, 4, 5, 6, 8, 12, 30], [0x200] * 9, [1, 2, 3, 4, 5, 6, 8, 12, 30],
     [4] * 12, 0),
    ("mixed slowdown", [1, 4, 6, 10, 60, 120], [0x200] * 6, [1, 4, 6, 10, 60, 120],
     [2, 3, 2, 4, 2, 2, 6, 2, 3, 2, 2, 9, 2, 2], 1),
    ("undrawn loop", [1, 2, 3, 6], [0x100] * 4, [1, 2, 3, 6], [0, 0, 1, 0, 0, 0, 1], 2),
    ("wrap and negative", [0x7FFF, -5, 0, -0x8000], [0x200] * 4, [0x7FFF, 3, 1, 2], [2, 2, 5], 0),
    ("restricted class", [3, 1, 0, 2, 5], [0x400, 0x4FF, 0x400, 0x200, 0x480], [2, 1, 3, 1, 2],
     [2, 7, 0, 2, 2, 2], 3),
    ("restricted wrap", [1, -1], [0x400, 0x400], [0, 0], [2, 2, 2], 4),
    ("restricted mode 5", [2, 3], [0x400, 0x200], [2, 3], [2, 2, 2], 5),
)


def dispatch_checks(guests):
    executions = 0
    for name, waits, classes, reload, extras, mode in SCENARIOS:
        want = expected_dispatch(waits, classes, reload, extras, mode)
        for g in guests:
            got = run_dispatch(g, waits, classes, reload, extras, mode)
            require(got == want, (g.p.name, name, got, want))
        executions += len(extras)  # per platform; each guest ran every dispatch
        print(f"  {name}: {len(extras)} dispatches, {sum(len(w) for w, _ in want)} wakes agree")
    return executions


def phase_checks(guests):
    checked = 0
    for ticks in [*range(0, 21), 0x7FFF, 0x8000, 0xFFFF]:
        for g in guests:
            g.events.clear()
            g.script = [0x4001, 0x8001, 0x4001, 0x4002]
            g.put(g.p.current, 0x80390000)
            g.put(0x80390000 + g.p.actor_off, 0x80391000)
            g.call(g.p.phase, a0=ticks)
            waits = [v for k, v in g.events if k == "wait"]
            # A shown frame (low bits 1, high 4000) waits; 8001 and 4002 do not.
            require(waits == [model_phase_ticks(ticks)] * 2, (g.p.name, ticks, g.events))
        checked += 1  # one case, run on every guest
    return checked


def rate_checks(guests):
    """The rate advancer counts calls. It never reads the retrace counter."""
    checked = 0
    for period in (1, 2, 3, 4, 6, 8):
        for extra in (0, 2, 3, 6):
            for g in guests:
                ctrl, actor, stream = 0x80390000, 0x80391000, 0x80392000
                g.put(g.p.current, ctrl)
                g.put(ctrl + g.p.actor_off, actor)
                g.put(ctrl + g.p.stream_off, stream)
                g.put(stream, 0x1234)
                g.put(actor + 0x64, 2)  # scripted animation flag
                g.put(g.p.extra, extra, "H")
                g.call(g.p.rate_init, a0=period)
                g.events.clear()
                g.script = [0x4001] * 64
                for _ in range(24):
                    g.call(g.p.rate_advance)
                advances = sum(1 for k, _ in g.events if k == "advance")
                require(advances == model_rate_advances(period, 24) and
                        all(v for k, v in g.events if k == "advance"), (g.p.name, period, extra))
            checked += 1  # one case, run on every guest
    return checked


def pins(images):
    count = 0
    for name, code in images:
        base = 0x80010000 if name == "PS1" else 0x80000400
        fmt = "<I" if name == "PS1" else ">I"
        for address, word, meaning in PINS[name]:
            got = struct.unpack_from(fmt, code, address - base)[0]
            require(got == word, f"{name} {address:08X}: {meaning}")
            count += 1
    return count


def wait_census(images):
    """Constant a0 arguments at direct calls of controller_wait and the phase player."""
    out = {}
    for name, code in images:
        p = PS1 if name == "PS1" else N64
        base = 0x80010000 if p.ps else 0x80000400
        fmt = "<I" if p.ps else ">I"
        lo, hi = (0x80015EC0, 0x800A4000) if p.ps else (0x80000450, 0x80098270)

        def word(a):
            return struct.unpack_from(fmt, code, a - base)[0]

        def argument(site):
            w = word(site + 4)  # delay slot
            if w >> 26 in (9, 13) and (w >> 16) & 31 == 4 and (w >> 21) & 31 == 0:
                return w & 0xFFFF if w >> 26 == 13 else s16(w)
            for a in range(site - 4, site - 24, -4):
                w = word(a)
                op = w >> 26
                if op in (1, 2, 3, 4, 5, 6, 7) or (op == 0 and w & 0x3E == 8):
                    return None
                if op in (9, 13) and (w >> 16) & 31 == 4:
                    return (w & 0xFFFF if op == 13 else s16(w)) if (w >> 21) & 31 == 0 else None
                if (op == 0 and (w >> 11) & 31 == 4) or (op in (0x0F, 0x20, 0x21, 0x23, 0x24, 0x25)
                                                         and (w >> 16) & 31 == 4):
                    return None
            return None

        for target in (p.wait, p.phase):
            jal = 0x0C000000 | (target >> 2 & 0x3FFFFFF)
            sites = [a for a in range(lo, hi, 4) if word(a) == jal]
            out[(name, "wait" if target == p.wait else "phase")] = Counter(argument(s) for s in sites)
    return out


def latency_table(extras_per_dispatch, waits=range(1, 13)):
    """Retraces from a wait(n) call to the dispatch that wakes it, at a fixed dispatch spacing."""
    rows = []
    for n in waits:
        row = []
        for vi in extras_per_dispatch:
            remaining, retraces = n, 0
            while True:
                retraces += vi
                remaining -= vi + 1
                if remaining <= 0:
                    break
            row.append(retraces)
        rows.append((n, row))
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", required=True, help="clean N64 USA Rev. 0 image")
    parser.add_argument("--ps1", required=True, help="unpacked SLUS-00476 ZIP")
    args = parser.parse_args()
    from ports import load_ps
    rom = read_rom(args.rom)
    exe = load_ps(args.ps1)[0]
    images = (("N64", rom[0x1000:0xB4FC0]), ("PS1", exe))
    print("pinned words:", pins(images))
    guests = [Guest(N64, images[0][1]), Guest(PS1, images[1][1])]
    print("dispatch scenarios (both platforms equal the model):")
    executions = dispatch_checks(guests)
    print(f"dispatches per platform: {executions} ({executions * len(guests)} executions in all)")
    print(f"phase tick cases, each agreeing on all {len(guests)} platforms:", phase_checks(guests))
    print(f"rate advance cases, each agreeing on all {len(guests)} platforms:", rate_checks(guests))
    census = wait_census(images)
    for kind in ("wait", "phase"):
        n, p = census[("N64", kind)], census[("PS1", kind)]
        keys = sorted(set(n) | set(p), key=lambda k: (k is None, k or 0))
        print(f"{kind} call sites: N64 {sum(n.values())}, PS1 {sum(p.values())}; "
              f"constant-argument counts differ at {[k for k in keys if n[k] != p[k]]}")
    print("retraces until wake at a fixed spacing of 1/2/3/4 retraces per dispatch:")
    for n, row in latency_table((1, 2, 3, 4)):
        print(f"  wait({n:2d}): {row}")


if __name__ == "__main__":
    main()
