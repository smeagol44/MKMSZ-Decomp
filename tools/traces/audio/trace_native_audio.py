"""Compare the native WESS sequencer with the stock driver running from the image.

The stock boot routine 800012EC and the event loader 800014B8 run unmodified
in private memory. Only cartridge DMA (8007CC04), the AI rate call (8008A3D0),
the cache invalidation (8008E980) and the interrupt mask (8008EB50) are
modeled. The eight synthesizer entry points the driver calls are replaced by
recorders, so every call and argument of the original sequencer is observed
at its player tick. The native sequencer must print the same lines through
`wess_render --trace`. No audio is produced and no output is kept.

    python3 tools/run_trace.py native_audio "$ROM" --native build/.../wess_render
"""
import argparse
import struct
import subprocess
import sys

from unicorn import UC_HOOK_CODE, UcError
from unicorn.mips_const import UC_MIPS_REG_PC, UC_MIPS_REG_RA, UC_MIPS_REG_SP, UC_MIPS_REG_V0

from engine_contracts import ARGS, RETURN, STACK, Probe, phys
from layout import read_rom, require

BOOT, LOAD_EVENTS, ENABLE, PLAY, TICK = 0x800012EC, 0x800014B8, 0x80083C2C, 0x8007EF30, 0x80083D38
PLAY_SFX, SPREAD, SFX_COUNT = 0x80064C18, 0x80015FD8, 564
VOICES, WAVES = 0x800BA460, 0x800BCA94
SYNTH = {0x800895D0: "alloc", 0x80089830: "start", 0x80089930: "rate", 0x800899C0: "ramp",
         0x800897B0: "stop", 0x80089530: "release", 0x80089B10: "prio", 0x80089A80: "ctl"}


class Stock:
    def __init__(self, rom):
        self.rom = rom
        self.p = Probe(rom)
        self.cpu = self.p.cpu
        self.tick = 0
        self.lines = []
        # random_spread returns zero so that the native caller can pass zero.
        self.hooks = {0x8007CC04: self.dma, 0x8008A3D0: lambda: self.ret(22047),
                      0x8008E980: lambda: self.ret(0), 0x8008EB50: lambda: self.ret(0),
                      SPREAD: lambda: self.ret(0)}
        for address, name in SYNTH.items():
            self.hooks[address] = (lambda n: lambda: self.record(n))(name)
        self.cpu.hook_add(UC_HOOK_CODE, self.code)
        self.call(BOOT)
        require(self.call(0x8007DD88) == 1, "bank loaded")
        self.call(LOAD_EVENTS)
        self.call(ENABLE)
        self.memory = bytes(self.cpu.mem_read(0, 0x400000))

    def ret(self, value=None):
        if value is not None:
            self.cpu.reg_write(UC_MIPS_REG_V0, value & 0xFFFFFFFF)
        self.cpu.reg_write(UC_MIPS_REG_PC, self.cpu.reg_read(UC_MIPS_REG_RA))

    def dma(self):
        address, dest, size = (self.cpu.reg_read(r) for r in ARGS[:3])
        require(address + size <= len(self.rom), "DMA past image")
        self.cpu.mem_write(phys(dest), self.rom[address:address + size])
        self.ret(size)

    def record(self, name):
        a = [self.cpu.reg_read(r) for r in ARGS]
        sp = self.cpu.reg_read(UC_MIPS_REG_SP)
        voice = (a[1] - self.p.get(VOICES)) // 28
        line = f"{self.tick} {name} {voice}"
        if name == "alloc":
            line += f" {self.p.get(a[2], 2)}"
        elif name == "start":
            stack = [self.p.get(sp + 16 + 4 * i) for i in range(4)]
            wave = (a[2] - self.p.get(WAVES)) // 24
            line += f" {wave} {a[3]:08X} {stack[0] & 0xFFFF} {stack[1] & 0xFF} {stack[2] & 0xFF} {stack[3]}"
        elif name == "rate":
            line += f" {a[2]:08X}"
        elif name == "ramp":
            level = a[2] & 0xFFFF
            line += f" {level - 65536 if level & 0x8000 else level} {struct.unpack('>i', a[3].to_bytes(4, 'big'))[0]}"
        elif name in ("prio", "ctl"):
            line += f" {a[2] & (0xFF if name == 'ctl' else 0xFFFFFFFF)}"
        self.lines.append(line)
        self.ret(1)

    def code(self, uc, pc, size, user):
        hook = self.hooks.get(pc)
        if hook:
            hook()

    def call(self, entry, *args, count=50_000_000):
        self.cpu.reg_write(UC_MIPS_REG_SP, STACK)
        self.cpu.reg_write(UC_MIPS_REG_RA, RETURN)
        for register, value in zip(ARGS, args):
            self.cpu.reg_write(register, value)
        try:
            self.cpu.emu_start(entry, RETURN, count=count)
        except UcError as error:
            raise SystemExit(f"stock execution stopped at {self.cpu.reg_read(UC_MIPS_REG_PC):08X}: {error}")
        require(self.cpu.reg_read(UC_MIPS_REG_PC) == RETURN, ("slice limit", hex(entry)))
        return self.cpu.reg_read(UC_MIPS_REG_V0)

    def run(self, events, ticks, sfx=False, pan=0):
        """Play events, or gameplay sound descriptors through sfx_play_panned."""
        self.cpu.mem_write(0, self.memory)
        self.lines = []
        for event in events:
            if sfx:
                self.call(PLAY_SFX, event, 0, pan)
            else:
                self.call(PLAY, event)
        for self.tick in range(ticks):
            self.call(TICK)
        return self.lines


def native(path, rom, events, ticks, sfx=False, pan=0):
    args = [path, "--rom", rom, "--trace", "--ticks", str(ticks), "--pan", str(pan)]
    for event in events:
        args += ["--sfx" if sfx else "--event", str(event)]
    return subprocess.run(args, check=True, capture_output=True, text=True).stdout.splitlines()


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    parser.add_argument("--native", help="wess_render executable to compare")
    parser.add_argument("--event", type=int, action="append", help="event ids, default a fixed sample")
    parser.add_argument("--all", action="store_true", help="every event with tracks")
    parser.add_argument("--sfx", action="store_true", help="treat ids as gameplay sound descriptors")
    parser.add_argument("--pan", type=int, default=40, help="pan passed with --sfx")
    parser.add_argument("--ticks", type=int, default=720)
    parser.add_argument("--show", action="store_true", help="print the stock lines")
    args = parser.parse_args()
    rom = read_rom(args.rom)
    stock = Stock(rom)
    count = struct.unpack_from(">H", rom, 0x976D4E)[0]
    if args.all and args.sfx:
        cases = [[d] for d in range(SFX_COUNT)]
    elif args.all:
        cases = [[e] for e in range(count) if struct.unpack_from(">H", rom, 0x976D60 + 16 * e)[0]]
    elif args.event:
        cases = [args.event]
    else:
        # Sound effects, a music event, and two overlapping events.
        cases = [[1], [7], [42], [200], [555], [570], [1, 7, 42]]
    lines = mismatched = 0
    for events in cases:
        expected = stock.run(events, args.ticks, args.sfx, args.pan)
        lines += len(expected)
        if args.show:
            print("\n".join(expected))
        if args.native:
            actual = native(args.native, args.rom, events, args.ticks, args.sfx, args.pan)
            if actual != expected:
                mismatched += 1
                first = next((i for i, (a, b) in enumerate(zip(actual, expected)) if a != b),
                             min(len(actual), len(expected)))
                print(f"events {events}: first difference at line {first}")
                print("  stock :", expected[first] if first < len(expected) else "<end>")
                print("  native:", actual[first] if first < len(actual) else "<end>")
    summary = f"{len(cases)} cases, {lines} stock synthesizer calls over {args.ticks} ticks each"
    if args.native:
        summary += f", {len(cases) - mismatched} identical to native"
    print(summary)
    sys.exit(1 if mismatched else 0)


if __name__ == "__main__":
    main()
