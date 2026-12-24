"""Compare the native WESS sequencer with the stock driver running from the image.

The stock boot routine 800012EC and the event loader 800014B8 run unmodified
in private memory. Only cartridge DMA (8007CC04), the AI rate call (8008A3D0),
the cache invalidation (8008E980) and the interrupt mask (8008EB50) are
modeled. The eight synthesizer entry points the driver calls are replaced by
recorders, so every call and argument of the original sequencer is observed
at its player tick. The native sequencer must print the same lines through
`wess_render --trace`. No audio is produced and no output is kept.

    python3 tools/run_trace.py native_audio "$ROM" --native build/.../wess_render

--scripts N instead sends N random but repeatable sequences of plays, stops,
pauses, level changes and status questions to both drivers, and compares the
answers along with the synthesizer calls.
"""
import argparse
import random
import struct
import subprocess
import sys
import tempfile

from unicorn import UC_HOOK_CODE, UcError
from unicorn.mips_const import UC_MIPS_REG_PC, UC_MIPS_REG_RA, UC_MIPS_REG_SP, UC_MIPS_REG_V0

from engine_contracts import ARGS, RETURN, STACK, Probe, phys
from layout import read_rom, require

BOOT, LOAD_EVENTS, ENABLE, PLAY, TICK = 0x800012EC, 0x800014B8, 0x80083C2C, 0x8007EF30, 0x80083D38
PLAY_SFX, SPREAD, SFX_COUNT = 0x80064C18, 0x80015FD8, 564
VOICES, WAVES = 0x800BA460, 0x800BCA94
SYNTH = {0x800895D0: "alloc", 0x80089830: "start", 0x80089930: "rate", 0x800899C0: "ramp",
         0x800897B0: "stop", 0x80089530: "release", 0x80089B10: "prio", 0x80089A80: "ctl"}


# The driver's public requests, by the names that wess_render --script reads.
REQUESTS = {"play": 0x80080A40, "stop": 0x8007F19C, "stoptag": 0x80081148, "stopall": 0x8007F548,
            "pause": 0x8007FFD0, "resume": 0x800802A4, "pauseall": 0x800804F4, "resumeall": 0x800807D4,
            "effects": 0x8007FA70, "music": 0x8007FCBC, "stereo": 0x8007FF14, "update": 0x80080D40}
STATUS, TAG_STATUS = 0x8007EFA0, 0x80080F4C
RECORD = STACK - 0x8000  # parameters of an update, in untouched memory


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
        require(not any(self.memory[phys(RECORD):phys(RECORD) + 32]), "free memory")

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

    def script(self, lines):
        self.cpu.mem_write(0, self.memory)
        self.lines, self.tick = [], 0
        for line in lines:
            name, *v = line.split()
            v = [int(x) for x in v]
            if name == "tick":
                for _ in range(v[0]):
                    self.call(TICK)
                    self.tick += 1
            elif name == "status":
                self.lines.append(f"event {v[0]} {self.call(STATUS, v[0])}")
            elif name == "tagged":
                self.lines.append(f"tag {v[0]} {self.call(TAG_STATUS, v[0])}")
            elif name == "update":
                tag, flags, level, pan, bend = v
                self.cpu.mem_write(phys(RECORD), struct.pack(">IBBhhBBHxxI", flags, level, pan, 0, bend, 0, 0, 0, 0))
                self.call(REQUESTS[name], tag, RECORD)
            elif name == "pause":
                self.call(REQUESTS[name], v[0], 1)
            elif name == "pauseall":
                self.call(REQUESTS[name], 1, 3)
            elif name == "resumeall":
                self.call(REQUESTS[name], 1)
            else:
                self.call(REQUESTS[name], *v)
        return self.lines


def random_script(seed, events):
    """Requests as gameplay makes them: a few loops and one-shots under a few
    tags, touched again while they start, play, fade out or wait."""
    r = random.Random(seed)
    pool = r.sample(events, 6)
    tags = [0, 1, 7, 33]
    lines = []
    for _ in range(60):
        for _ in range(r.choice([1, 1, 2, 3])):
            kind = r.choices(["play", "stop", "stoptag", "stopall", "pause", "resume", "pauseall", "resumeall", "effects",
                              "music", "stereo", "update", "status", "tagged"],
                             [30, 9, 6, 1, 2, 3, 3, 5, 2, 2, 1, 12, 14, 10])[0]
            if kind == "play":
                lines.append(f"play {r.choice(pool)} {r.choice(tags)}")
            elif kind in ("stop", "pause", "resume", "status"):
                lines.append(f"{kind} {r.choice(pool)}")
            elif kind in ("stoptag", "tagged"):
                lines.append(f"{kind} {r.choice(tags)}")
            elif kind in ("effects", "music"):
                lines.append(f"{kind} {r.randrange(128)}")
            elif kind == "stereo":
                lines.append(f"stereo {r.randrange(2)}")
            elif kind == "update":
                lines.append(f"update {r.choice(tags)} {r.choice([1, 2, 3, 8, 11])} {r.randrange(128)} "
                             f"{r.randrange(128)} {r.randrange(-8192, 8192)}")
            else:
                lines.append(kind)
        lines.append(f"tick {r.choice([1, 2, 4, 4, 4, 8, 40])}")
    lines += [f"status {e}" for e in pool] + [f"tagged {t}" for t in tags]
    return lines


def native_script(path, rom, lines):
    with tempfile.NamedTemporaryFile("w", suffix=".txt") as f:
        f.write("\n".join(lines) + "\n")
        f.flush()
        return subprocess.run([path, "--rom", rom, "--script", f.name], check=True, capture_output=True,
                              text=True).stdout.splitlines()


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
    parser.add_argument("--scripts", type=int, help="compare this many random request scripts instead")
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
    if args.scripts:
        playable = [e for e in range(count) if struct.unpack_from(">H", rom, 0x976D60 + 16 * e)[0]]
        cases = list(range(args.scripts))
    lines = answers = mismatched = 0
    for case in cases:
        if args.scripts:
            script = random_script(case, playable)
            expected = stock.script(script)
            answers += sum(1 for line in expected if line[0] in "et")
        else:
            expected = stock.run(case, args.ticks, args.sfx, args.pan)
        lines += len(expected)
        if args.show:
            print("\n".join(expected))
        if args.native:
            actual = (native_script(args.native, args.rom, script) if args.scripts else
                      native(args.native, args.rom, case, args.ticks, args.sfx, args.pan))
            if actual != expected:
                mismatched += 1
                first = next((i for i, (a, b) in enumerate(zip(actual, expected)) if a != b),
                             min(len(actual), len(expected)))
                print(f"case {case}: first difference at line {first}")
                print("  stock :", expected[first] if first < len(expected) else "<end>")
                print("  native:", actual[first] if first < len(actual) else "<end>")
    summary = (f"{len(cases)} scripts, {lines - answers} stock synthesizer calls and {answers} status answers"
               if args.scripts else f"{len(cases)} cases, {lines} stock synthesizer calls over {args.ticks} ticks each")
    if args.native:
        summary += f", {len(cases) - mismatched} identical to native"
    print(summary)
    sys.exit(1 if mismatched else 0)


if __name__ == "__main__":
    main()
