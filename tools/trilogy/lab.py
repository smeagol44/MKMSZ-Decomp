"""Run the owner's Mortal Kombat Trilogy image (N64, USA, Rev. 2) without a
window and look into it at every tick.

The game steps its fighters once per vertical interrupt, 60 times a second. A
scenario is a generator: it gets the lab, sets pads, reads memory and yields
once per tick. Fights between any two fighters are kept as states of the
emulator, so that a scenario starts in a few milliseconds.

    lab = Lab(image, work)              # work: a private folder for states
    lab.play(1, 5, scenario)            # Sonya against fighter 5

At the entry of the functions in HOOKS a few instructions in the memory that
the game doesn't use note the arguments. The game itself runs unchanged.

Needs Debian's libmupen64plus2, mupen64plus-rsp-hle, mupen64plus-data and
libmupen64plus-dev, and a C compiler for shim.c. Nothing of the image is
stored outside `work`.
"""

import ctypes as C
import hashlib
import os
import struct
import subprocess
import tempfile
import time
from pathlib import Path

LIBS = Path("/usr/lib/x86_64-linux-gnu")
SHA256 = "30efdbe266dda8b8b12652a8d0a71b3b4bfec88bdf11ed12c219f5c4e1eaf7bb"
VIDEO, RSP, INPUT = 2, 1, 4
OPEN, EXECUTE, STOP, LOAD, SAVE, SET = 1, 5, 6, 10, 11, 17
SPEED_LIMITER, LOADED, SAVED = 5, 10, 11

# What the game keeps where. Words are read as the console has them.
PROCESS, PROCESSES, OBJECTS = 0x8014C31C, 0x8014C324, 0x80156A70
PADS, CLOCK, BLOCKED = 0x8014C374, 0x8012C6A4, 0x8014C3B8
PLAYER = (0x8016994C, 0x80169BF4)
FIGHTER = (0x8016997C, 0x80169C20)
HEALTH = (0x8016998C, 0x80169C60)
FULL = 0xA6
O_XV, O_YV, O_X, O_Y, O_Z, O_PULL, O_FLAGS, O_SIZE, O_SIDE, O_FRAME, O_WHO, O_FLIP, O_FILE = (
    0x0C, 0x10, 0x14, 0x18, 0x1C, 0x20, 0x24, 0x28, 0x30, 0x34, 0x38, 0x50, 0x58)
P_ENEMY, P_ENEMY_PROCESS, P_ACTION, P_STATE, P_GROUND, P_ID, P_OBJECT, P_CURSOR = (
    0x3BC, 0x3C0, 0x3F6, 0x3FA, 0x3F8, 0x40C, 0x418, 0x41C)

O_COLORS, COLORS = 0x40, 0x8015D9F8  # which palette, and for each where it came from

HOOKS = {
    "strike": 0x8003E620,   # record, no reaction; scaled by the donor to 80 % and 85 %
    "box": 0x8003E2A0,      # object, index, x, y, w, h
    "damage": 0x8003EB54,   # side, where the amount is
    "react": 0x8006D3B4,    # process, routine
    "sound": 0x8008AB8C,
    "sound2": 0x8008AA50,
    "effect": 0x8002A820,
    "process": 0x8005A380,  # id, routine
    "jump": 0x8006EC50,     # object, x, y, pull
    "ani": 0x8000F910,      # table, slot
    "shake": 0x8002A750,    # by, count
    "palette": 0x8006D5DC,  # palette, object
    "special": 0x80076F70,
    "propel": 0x80045050,
    "quick": 0x80072020,
}
RING, STUBS, ENTRIES = 0x80400000, 0x80400100, 0x80410000
EVENTS, EACH = 1024, 64

BUTTON = {"high-punch": 0x40, "low-punch": 0x80, "high-kick": 0x800, "low-kick": 0x100, "block": 0x200, "run": 0x400}
WAY = {"right": 1, "left": 2, "down": 4, "up": 8}
START, CHOOSE = 0x10, 0x80


def signed(v, bits=32):
    return (v ^ 1 << bits - 1) - (1 << bits - 1)


def real(v):
    return signed(v) / 65536


def stub(number, at, displaced):
    """Notes who called with what, then goes on."""

    lui, ori, lw, sw = (lambda r, i: 0x3C000000 | r << 16 | i), (lambda t, s, i: 0x34000000 | s << 21 | t << 16 | i), (
        lambda t, o, b: 0x8C000000 | b << 21 | t << 16 | o & 0xFFFF), (lambda t, o, b: 0xAC000000 | b << 21 | t << 16 | o & 0xFFFF)
    t5, t6, t7, t8, t9, sp, ra = 13, 14, 15, 24, 25, 29, 31
    code = [
        lui(t9, RING >> 16), lw(t8, 0, t9),
        0x30000000 | t8 << 21 | t7 << 16 | EVENTS - 1,  # andi t7, t8
        t7 << 16 | t7 << 11 | 6 << 6,                    # sll t7, t7, 6
        lui(t6, ENTRIES >> 16), t6 << 21 | t7 << 16 | t7 << 11 | 0x21,
        ori(t6, 0, number), sw(t6, 0, t7),
        sw(4, 4, t7), sw(5, 8, t7), sw(6, 12, t7), sw(7, 16, t7),
        lw(t6, 16, sp), sw(t6, 20, t7), lw(t6, 20, sp), sw(t6, 24, t7), sw(ra, 28, t7),
        lui(t6, 0x8015), lw(t6, PROCESS & 0xFFFF, t6), sw(t6, 32, t7),
        0x24000000 | t8 << 21 | t8 << 16 | 1, sw(t8, 0, t9),
        *displaced, 0x08000000 | (at + 8 & 0xFFFFFFF) >> 2, 0]
    return code


class Lab:
    def __init__(self, image, work, stage=None):
        self.image, self.work, self.stage = Path(image), Path(work), stage
        self.work.mkdir(parents=True, exist_ok=True)
        data = self.image.read_bytes()
        if hashlib.sha256(data).hexdigest() != SHA256:
            raise SystemExit("not the image of the Trilogy that this knows (N64, USA, Rev. 2)")
        self.core = C.CDLL(str(LIBS / "libmupen64plus.so.2"), mode=C.RTLD_GLOBAL)
        here, made = Path(__file__).parent, self.work / f"shim-{os.getpid()}.so"
        subprocess.run(["cc", "-O2", "-shared", "-fPIC", "-I/usr/include/mupen64plus", here / "shim.c", "-o", made], check=True)
        self.shim, rsp = C.CDLL(str(made)), C.CDLL(str(LIBS / "mupen64plus/mupen64plus-rsp-hle.so"))
        made.unlink()
        said = C.CFUNCTYPE(None, C.c_void_p, C.c_int, C.c_char_p)
        self.quiet = said(lambda *_: None)
        self.do("startup", self.core.CoreStartup(0x020001, tempfile.mkdtemp(dir=self.work).encode(), None, None, self.quiet, None, None))
        section = C.c_void_p()
        self.core.ConfigOpenSection(b"Core", C.byref(section))
        for name, kind, value in ((b"R4300Emulator", 1, 2), (b"RandomizeInterrupt", 3, 0), (b"DisableExtraMem", 3, 0)):
            self.core.ConfigSetParameter(section, name, kind, C.byref(C.c_int(value)))
        self.do("open", self.core.CoreDoCommand(OPEN, len(data), data))
        for kind, library in ((VIDEO, self.shim), (INPUT, self.shim), (RSP, rsp)):
            if library is self.shim:
                C.c_int.in_dll(self.shim, "lab_kind").value = kind
            else:
                rsp.PluginStartup(C.c_void_p(self.core._handle), None, self.quiet)
            self.do("attach", self.core.CoreAttachPlugin(kind, C.c_void_p(library._handle)))
        self.core.CoreDoCommand(SET, SPEED_LIMITER, C.byref(C.c_int(0)))
        self.pad = (C.c_uint * 2).in_dll(self.shim, "lab_pad")
        self.words, self.error, self.jobs = None, None, None
        self.step = C.CFUNCTYPE(None)(self._step)
        C.c_void_p.in_dll(self.shim, "lab_step").value = C.cast(self.step, C.c_void_p).value

    @staticmethod
    def do(what, result):
        if result:
            raise RuntimeError(f"{what}: {result}")

    def _step(self):
        if self.words is None:
            ram = (C.c_ubyte * 0x800000).from_address(C.c_void_p.in_dll(self.shim, "lab_ram").value)
            self.words = memoryview(ram).cast("B").cast("I")
        try:
            next(self.jobs)
        except StopIteration:
            self.core.CoreDoCommand(STOP, 0, None)
        except BaseException as e:
            self.error = self.error or e
            self.core.CoreDoCommand(STOP, 0, None)

    def run(self, jobs):
        """One run of the emulator, from power on, until the generator ends."""

        self.jobs = jobs
        self.core.CoreDoCommand(EXECUTE, 0, None)
        if self.error:
            raise self.error

    # ---- Memory ------------------------------------------------------------
    def word(self, at):
        return self.words[(at & 0x7FFFFF) >> 2]

    def half(self, at):
        return self.word(at) >> (0 if at & 2 else 16) & 0xFFFF

    def put(self, at, v):
        self.words[(at & 0x7FFFFF) >> 2] = v & 0xFFFFFFFF

    def put_half(self, at, v):
        old, v = self.word(at), v & 0xFFFF
        self.put(at, old & 0xFFFF0000 | v if at & 2 else old & 0xFFFF | v << 16)

    def chain(self, head, most=128):
        at = self.word(head)
        while at >> 24 == 0x80 and most:
            yield at
            at, most = self.word(at), most - 1

    # ---- Fights --------------------------------------------------------------
    def hook(self):
        at = STUBS
        for number, entry in enumerate(HOOKS.values()):
            code = stub(number, entry, [self.word(entry), self.word(entry + 4)])
            for i, w in enumerate(code):
                self.put(at + 4 * i, w)
            self.put(entry, 0x08000000 | (at & 0xFFFFFFF) >> 2)
            self.put(entry + 4, 0)
            at += 4 * len(code)
        self.put(RING, 0)

    def events(self):
        """What the hooks noted since the last call: (name, arguments, caller, process)."""

        now, names, out = self.word(RING), list(HOOKS), []
        for i in range(max(self.seen, now - EVENTS), now):
            at = ENTRIES + (i % EVENTS) * EACH
            row = [self.word(at + 4 * k) for k in range(9)]
            out.append((names[row[0]], row[1:7], row[7], row[8]))
        self.seen = now
        return out

    def state(self, one, two):
        return self.work / f"{one:02}-{two:02}.state"

    def _saved(self, path):
        """Wait until the core has written a state."""

        size = -1
        self.core.CoreDoCommand(SAVE, 1, str(path).encode())
        while True:
            for _ in range(20):
                yield
            time.sleep(0.05)
            now = path.stat().st_size if path.exists() else -1
            if now > 0 and now == size:
                return
            size = now

    def make(self, one, two):
        """From power on to a fight of two players, as a state."""

        for _ in range(600):
            yield
        for tick in range(3000):
            self.put_half(FIGHTER[0], one)
            self.put_half(FIGHTER[1], two)
            self.pad[0] = self.pad[1] = {0: START, 4: CHOOSE}.get(tick // 8 % 8, 0)
            yield
            if self.word(PLAYER[0]) and self.word(PLAYER[1]):
                break
        else:
            raise RuntimeError(f"no fight between {one} and {two}")
        self.pad[0] = self.pad[1] = 0
        for _ in range(400):
            yield
        self.hook()
        yield from self._saved(self.state(one, two))

    def load(self, one, two):
        self.pad[0] = self.pad[1] = 0
        self.put(PLAYER[0], 0)
        self.core.CoreDoCommand(LOAD, 0, str(self.state(one, two)).encode())
        for _ in range(30):
            yield
            if self.word(PLAYER[0]) and self.word(RING) < 1 << 30:
                break
        else:
            raise RuntimeError("the state didn't load")
        self.seen = self.word(RING)

    # ---- What is on the screen -------------------------------------------------
    def shown(self, at, file=0):
        """An object: place, speed, picture."""

        w = self.word
        frame = w(at + O_FRAME)
        if frame >> 24 == 0x80 and not (file and 0 <= frame - file < 0x80000) and w(frame + 4) == 0:
            frame = w(frame)  # a frame of one part, as import.json names it
        return {"x": real(w(at + O_X)), "y": real(w(at + O_Y)), "xv": real(w(at + O_XV)), "yv": real(w(at + O_YV)),
                "frame": frame - file if file and 0 <= frame - file < 0x80000 else frame, "left": bool(self.half(at + O_FLIP) & 0x10),
                "flags": w(at + O_FLAGS), "size": w(at + O_SIZE), "z": signed(self.half(at + O_Z), 16), "colors": w(COLORS + 8 * (self.half(at + O_COLORS) & 0x7F))}

    def fighter(self, n):
        at = self.word(PLAYER[n])
        me = self.shown(at, self.word(at + O_FILE))
        me["health"] = self.half(HEALTH[n])
        for p in self.chain(PROCESSES):
            if self.word(p + P_OBJECT) == at and self.half(p + P_ID) == n + 1:
                me |= {"action": self.half(p + P_ACTION), "ground": signed(self.half(p + P_GROUND), 16), "state": self.half(p + P_STATE), "process": p}
        return me

    def others(self):
        """Everything else that a process moves: projectiles and effects."""

        both, out = {self.word(p) for p in PLAYER}, {}
        files = {n: self.word(self.word(PLAYER[n]) + O_FILE) for n in (0, 1)}
        for p in self.chain(PROCESSES):
            o = self.word(p + P_OBJECT)
            if o >> 24 != 0x80 or o in both or o in out:
                continue
            out[o] = self.shown(o, files[0]) | {"id": self.half(p + P_ID), "object": o}
        return list(out.values())


def ready(image, work, pairs):
    """Make the states that are missing, each in a run of its own."""

    lab = None
    for one, two in pairs:
        if (Path(work) / f"{one:02}-{two:02}.state").exists():
            continue
        lab = Lab(image, work)
        lab.run(lab.make(one, two))
    return lab
