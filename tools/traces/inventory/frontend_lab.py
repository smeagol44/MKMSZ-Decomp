"""Run one stock front-end process at a time in Unicorn, with a pad tape.

Menus, panels, their save records and all text and table lookups are the
original code on the original data. Each `controller_wait` ends one frame:
the lab records what the frame asked to draw, supplies the next pad word and
returns to the process. No other process runs in between, so a cloned
process is recorded and never dispatched. Drawing, sound, file transfers and
the Controller Pak library calls are replaced as listed below.

The accessory is a model with sixteen note slots. It answers the library
calls with the documented status codes. It is not a real Controller Pak.

This module is the shared harness. Run `tools/run_trace.py frontend_menus`.
"""
from unicorn import UcError
from unicorn.mips_const import (UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2, UC_MIPS_REG_A3, UC_MIPS_REG_PC,
                                UC_MIPS_REG_RA, UC_MIPS_REG_SP)

from layout import require
from traces.combat.fight_lab import CALL_STACK, CLONE, CURRENT, RETURN, SENTINEL, Fight, package

PAD, WAIT, EXIT, RESTART = 0x800BF2EE, 0x80028794, 0x80028564, 0x8007CB84
START, A, B = 0x800, 2, 1
UP, DOWN, LEFT, RIGHT = 0x1000, 0x4000, 0x8000, 0x2000
SAVE, SAVE_SIZE = 0x800B9BE0, 0x800
NODES = 0x80790000
WIDTH = 8                                                      # width the lab reports for each drawn character
SERVICES = {0x80064930: 0, 0x8001B928: 0, 0x8001D7F0: 0, 0x8001D6EC: 0, 0x80002DC8: 0, 0x8001B57C: 0,
            0x80000A48: 0, 0x80001F0C: 0, 0x8001DC00: 0, 0x800014B8: 0}

# fight_lab.py replaces these. The front end needs the stock arena and image slots.
STOCK = (0x80066390, 0x80066410, 0x800663A8, 0x8001C2B4, 0x8001C424, 0x8001C98C)


class Pak:
    """Sixteen note slots and one save image."""

    def __init__(self, notes=(), image=None, free=0x7B00, status=0, motor=False):
        self.notes = {i: list(n) for i, n in enumerate(notes) if n}
        self.image, self.free, self.status, self.motor = image, free, status, motor
        self.log = []


class FrontEnd(Fight):
    def __init__(self, rom, pak=None):
        self.rom, self.pak = rom, pak or Pak()
        super().__init__(rom)

    def _start(self, *_):
        self.armed, self.live = False, False
        self.reg(UC_MIPS_REG_SP, CALL_STACK)
        self.call(0x80028280)                                  # controller_pool_init
        self.call(0x80024520)                                  # actor_pool_reset
        self.call(0x800663E0)                                  # arena_hard_reset
        self.put(CURRENT, self.call(CLONE, 0x15, RETURN))
        self.put(0x802C1BB8, NODES)
        self.on(WAIT, self._wait)
        self.on(EXIT, lambda: self._stop("exit"))
        self.on(RESTART, lambda: self._stop(("restart", self.get(self.reg(UC_MIPS_REG_A0)))))
        self.on(CLONE, lambda: self.clones.append((self.reg(UC_MIPS_REG_A0) & 0xFFFF, self.reg(UC_MIPS_REG_A1))))
        for address in SERVICES:
            self.on(address, self.leave)
        for address in STOCK:
            self.on(address, lambda: None)
        self.on(0x8001CA88, self._text)
        self.on(0x8001D1BC, self._fixed)
        self.on(0x8001CA68, self._cursor)
        self.on(0x8001D520, lambda: self._draw("glyph", self.reg(UC_MIPS_REG_A0)))
        self.on(0x80073CEC, lambda: self._draw("image", self.reg(UC_MIPS_REG_A1), self.signed(UC_MIPS_REG_A2),
                                              self.signed(UC_MIPS_REG_A3)))
        for address in (0x8001EBB8, 0x8001EAE4):               # one coloured quad
            self.on(address, self._quad)
        self.on(0x80064C18, lambda: self._sound(self.reg(UC_MIPS_REG_A0)))
        self.on(0x800649F8, lambda: self._sound(self.reg(UC_MIPS_REG_A0)))
        self.on(0x80080A88, lambda: self._sound(self.reg(UC_MIPS_REG_A0)))
        self.on(0x800615D8, lambda: self._draw("brightness", self.reg(UC_MIPS_REG_A0)))
        self.on(0x80065CE0, lambda: self.leave(len(package(self.rom, f"{self.reg(UC_MIPS_REG_A0):02X}")) + 15 & ~15))
        self.on(0x80065D64, self._file)
        self._accessory()
        self.reset()

    def reset(self):
        self.frame, self.frames, self.clones, self.sounds, self.files, self.at = [], [], [], [], [], (0, 0)

    def signed(self, register, bits=32):
        value = self.reg(register) & (1 << bits) - 1
        return value - (1 << bits) if value >> bits - 1 else value

    def string(self, address):
        out = bytearray()
        while (value := self.get(address, 1)):
            out.append(value)
            address += 1
        return out.decode("latin1")

    def stacked(self, index):
        return self.get(self.reg(UC_MIPS_REG_SP) + 4 * index, signed=True)

    # What a frame draws.
    def _draw(self, *item):
        self.frame.append(item)
        self.leave()

    def _text(self):
        text = self.string(self.reg(UC_MIPS_REG_A0))
        style = self.stacked(4)
        self.frame.append(("text", text, self.signed(UC_MIPS_REG_A1), self.signed(UC_MIPS_REG_A2), style & 0xFFFFFFFF))
        self.leave(WIDTH * len(text))

    def _cursor(self):
        self.at = self.signed(UC_MIPS_REG_A0), self.signed(UC_MIPS_REG_A1)
        self.leave()

    def _fixed(self):
        self._draw("text", self.string(self.reg(UC_MIPS_REG_A0)), *self.at, 0)

    def _quad(self):
        node = self.get(0x802C1BB8)
        x, y = (self.get(node + 8, 2, True) + 160, self.get(node + 10, 2, True) + 120)
        x1, y1 = (self.get(node + 8 + 32, 2, True) + 160, self.get(node + 10 + 32, 2, True) + 120)
        color = self.get(node + 8 + 12, 4) >> 8
        self._draw("quad", x, y, x1 - x, y1 - y, color)

    def _sound(self, number):
        self.sounds.append(number & 0xFFFF)
        self.leave()

    def _file(self):
        name = f"{self.reg(UC_MIPS_REG_A0) & 0xFFFF:02X}"
        self.files.append(name)
        self.write(self.reg(UC_MIPS_REG_A1), package(self.rom, name))
        self.leave(1)

    # The replaced library calls.
    def _accessory(self):
        def on(address, action):
            self.on(address, lambda: self.leave(action()))

        def check():
            self.pak.log.append("check")
            return self.pak.status

        def find():
            self.pak.log.append("find")
            return self.pak.status or (0 if self.pak.image is not None else 5)

        def allocate():
            self.pak.log.append("allocate")
            if self.pak.free < SAVE_SIZE:
                return 7
            self.pak.free -= SAVE_SIZE
            self.pak.image = bytes(SAVE_SIZE)
            return 0

        def state():
            index = self.reg(UC_MIPS_REG_A1)
            note = self.pak.notes.get(index)
            if note is None:
                return self.pak.status or 5
            size, game, company, name, extension = note
            out = self.reg(UC_MIPS_REG_A2)
            self.put(out, size)
            self.put(out + 4, game)
            self.put(out + 8, company, 2)
            self.write(out + 10, extension.ljust(4, b"\0"))
            self.write(out + 14, name.ljust(16, b"\0"))
            return 0

        def delete():
            company, game = self.reg(UC_MIPS_REG_A1) & 0xFFFF, self.reg(UC_MIPS_REG_A2)
            for index, note in list(self.pak.notes.items()):
                if note[1:3] == [game, company]:
                    self.pak.log.append(("delete", index))
                    self.pak.free += note[0]
                    del self.pak.notes[index]
                    return 0
            return 5

        def free():
            self.put(self.reg(UC_MIPS_REG_A1), self.pak.free)
            return self.pak.status

        def transfer(write):
            data = self.reg(UC_MIPS_REG_A2)
            self.pak.log.append("write" if write else "read")
            if write:
                self.pak.image = self.read(data, SAVE_SIZE)
            else:
                self.write(data, self.pak.image)
            return self.pak.status

        def repair():
            self.pak.log.append("repair")
            return self.pak.status

        on(0x80001C90, check)                                  # pad_check_pak
        on(0x80001BA0, lambda: 0 if self.pak.status != 1 else 1)   # pad_query_card_flag_clear
        on(0x80001CBC, lambda: 0 if self.pak.motor else 1)     # pad_initialize_pulse_device
        on(0x8000196C, lambda: 1)                              # pad_query_first_port_ok
        on(0x8008C8C0, find)                                   # osPfsFindFile
        on(0x8008B7D0, allocate)                               # osPfsAllocateFile
        on(0x8008C680, state)                                  # osPfsFileState
        on(0x8008BDC0, delete)                                 # osPfsDeleteFile
        on(0x8008CA50, free)                                   # osPfsFreeBlocks
        on(0x8008CD10, repair)                                 # osPfsRepairId
        on(0x80001D08, lambda: transfer(False))                # pak_read_save_image
        on(0x80001ED8, lambda: transfer(True))                 # pak_write_save_image

    # Running a process.
    def _stop(self, reason):
        self.reason = reason
        self.cpu.emu_stop()

    def _wait(self):
        self.frames.append(self.frame)
        self.waits.append(self.reg(UC_MIPS_REG_A0))
        self.frame = []
        self.put(0x802C1BB8, NODES)
        self.put(0x802E8234, 0)
        index = len(self.frames)
        if index >= self.limit:
            self._stop("limit")
            return
        self.put(PAD, self.tape(index), 2)
        self.leave()

    def play(self, entry, *args, tape=(), limit=2000, registers=(), count=80_000_000):
        """Run to a return, an exit, a restart or `limit` frames. The first pad word is seen before any wait."""
        words = [] if callable(tape) else list(tape)
        self.tape = tape if callable(tape) else lambda i: words[i] if i < len(words) else 0
        self.reset()
        self.limit, self.waits = limit, []
        self.put(PAD, self.tape(0), 2)
        self.reg(UC_MIPS_REG_SP, CALL_STACK)
        self.reg(UC_MIPS_REG_RA, RETURN)
        for register, value in registers:
            self.reg(register, value)
        for i, value in enumerate(args):
            self.reg(UC_MIPS_REG_A0 + i, value)
        self.reason = None
        try:
            self.cpu.emu_start(entry, RETURN, count=count)
        except UcError as error:
            raise ValueError(f"{error} at {self.reg(UC_MIPS_REG_PC):08X}, "
                             f"ra {self.reg(UC_MIPS_REG_RA):08X}") from error
        pc = self.reg(UC_MIPS_REG_PC)
        if self.reason is None:
            require(pc == RETURN, f"{entry:08X} stopped at {pc:08X}")
            self.reason = "return"
        self.frame = []
        return self.reason

    def texts(self, index=-1):
        return [item[1] for item in self.frames[index] if item[0] == "text"]


def press(*buttons, gap=1, lead=1):
    """A tape that presses each button for one frame with `gap` empty frames after it."""
    out = [0] * lead
    for button in buttons:
        out += [button] + [0] * gap
    return out
