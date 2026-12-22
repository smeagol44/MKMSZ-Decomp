"""Two stock fighters in the stock frame loop, without a console.

The cartridge's own scheduler, frame loop, retrace callback, input queue,
player and enemy processes, decision engine, strike contact, reactions,
floor contact, separation and movement run in one bounded Unicorn address
space. Nothing in the resident game code is replaced except the services in
STUBS: sound, image decoding, uploads and drawing. The harness supplies two
retraces per loop, one pad word per retrace, a spawn position for each
fighter and the first stage's collision file. It boots no operating system,
loads no stage through the game and models no CPU or drawing time, so
results describe what the code does at the nominal cadence. They are not a
recording of a running console.
"""
import struct

from unicorn import UC_ARCH_MIPS, UC_HOOK_CODE, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32, Uc, UcError
from unicorn.mips_const import (UC_MIPS_REG_A0, UC_MIPS_REG_PC, UC_MIPS_REG_RA,
                                UC_MIPS_REG_SP, UC_MIPS_REG_V0)

from layout import require, rows
from packages import decode

SIZE = 0x800000
BANKS, SCENE, LISTS = 0x80400000, 0x80700000, 0x80780000
STACK, CALL_STACK, CALLBACK_STACK, RETURN = 0x807C0000, 0x807D0000, 0x807E0000, 0x807FF000
CELLS = 0x807F0000

LOOP_ENTRY, LOOP, LOOP_BACK, SPIN = 0x80012E04, 0x80012F70, 0x800142CC, 0x80014280
RETRACE, RAW_PAD, DISPATCH = 0x80015950, 0x800707B4, 0x80028610
CURRENT, SENTINEL, EXTRA, DISPLAY_LIST = 0x802ECE20, 0x80111EAC, 0x802ECD44, 0x802C18F0
PLAYER, PLAYER_ACTOR = 0x802C1AC0, 0x802E73DC
STRIKE, INSTALL, DAMAGE = 0x8002BA04, 0x80032CD4, 0x8002E1FC
DECODE = 0x8000322C
CLONE, SPAWN_PLAYER, SPAWN_ENEMY = 0x8002830C, 0x8002EC78, 0x80071B20
SEPARATION, NEAREST = 0x8004DBF0, 0x8006363C
STRIKES, REACTIONS = 0x800AF340, 0x800A1190
RIGHT, LEFT, UP, DOWN = 0x2000, 0x8000, 0x1000, 0x4000
TURN, RUN, BLOCK, HP, HK, LK, LP = 1, 4, 8, 16, 32, 64, 128
# input_setup.c maps controller bits to these action bits. Invert it for the pad.
WIRES = {4: 2, 2: 4, 0x20: 0x10, 0x40: 0x20, 0x80: 0x40, 0x10: 0x80}

# Entry ranges that return zero: sound requests, the sound driver, drawing
# and uploads. Each is outside the gameplay code under study.
STUBS = ((0x800649F8, 0x80065388), (0x8007DCE0, 0x80088CB8))
SERVICES = {0x8001B928: 0, 0x8001CA68: 0, 0x8001D1BC: 0, 0x8001B57C: 0, 0x80000A48: 0,
            0x8001D7F0: 0, 0x8001B53C: 0, 0x8001D6EC: 0, 0x8001DC00: 0,
            0x8001A8E0: 0, 0x8001AAE8: 0, 0x8001EC20: 0, 0x80064930: 0, 0x8007077C: 0,
            0x80070784: 0, 0x800707C4: 0, 0x800707DC: 0, 0x8001C98C: 0, 0x80066390: 0,
            0x80066410: 0, 0x800663A8: 0, 0x8008E910: 0x1234, 0x800008D4: 0, 0x800008DC: 0,
            0x800019C8: 0, 0x800019F0: 0, 0x8001C424: 0}


def wires(pad):
    return sum(WIRES.get(1 << i, 1 << i) for i in range(16) if pad >> i & 1)


def file_rows():
    return {r["id"]: (int(r["start"], 16), int(r["end"], 16), r["flag"]) for r in rows("config/files.tsv")}


def package(rom, name):
    start, end, flag = file_rows()[name]
    return bytes(decode(rom[start:end])[0]) if flag == "1" else rom[start:end]


class Fight:
    """Player kind 4 against one enemy kind on the first stage's lane."""

    def __init__(self, rom, kind=0, bank="88", x=(-155, 0), level=0, hp=None, separation=True,
                 enemy=True, extra=2, floor=5):
        self.cpu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
        self.cpu.mem_map(0, SIZE)
        self.write(0x80000400, rom[0x1000:0xB4FC0])
        self.write(0x802ECE30, package(rom, "A0"))
        self.retraces, self.steps, self.extra = 0, 0, extra
        self.pad, self.events, self.actions = 0, [], {}
        self.textures, self.live = 0x30, False
        self.cpu.hook_add(UC_HOOK_CODE, self._zero, begin=RETURN, end=RETURN)
        for start, end in STUBS:
            self.cpu.hook_add(UC_HOOK_CODE, self._stub, begin=start, end=end - 4)
        for address, value in SERVICES.items():
            self.on(address, lambda v=value: self.leave(v))
        self.on(DECODE, lambda: self.leave(self.reg(UC_MIPS_REG_A0)))  # keep the pose identity
        self.on(0x8001C2B4, self._texture)
        self.on(RAW_PAD, lambda: self.leave(self.pad))
        self.on(SPIN, self._spin)
        self.on(LOOP, self._edge)
        self.on(LOOP_BACK, self._edge)
        self._start(rom, kind, bank, floor, x, level, hp, separation, enemy)

    # Memory and registers.
    def write(self, address, data):
        self.cpu.mem_write(address & 0x1FFFFFFF, data)

    def read(self, address, size):
        return bytes(self.cpu.mem_read(address & 0x1FFFFFFF, size))

    def put(self, address, value, size=4):
        self.write(address, (value & (1 << 8 * size) - 1).to_bytes(size, "big"))

    def get(self, address, size=4, signed=False):
        return int.from_bytes(self.read(address, size), "big", signed=signed)

    def reg(self, register, value=None):
        if value is not None:
            self.cpu.reg_write(register, value & 0xFFFFFFFF)
        return self.cpu.reg_read(register) & 0xFFFFFFFF

    # Hooks.
    def on(self, address, action):
        """Run `action` before the instruction at `address`. One action per address."""
        if address not in self.actions:
            self.cpu.hook_add(UC_HOOK_CODE, lambda *_: self.actions[address](), begin=address, end=address)
        self.actions[address] = action

    def leave(self, value=0):
        self.reg(UC_MIPS_REG_V0, value)
        self.reg(UC_MIPS_REG_PC, self.reg(UC_MIPS_REG_RA))

    def _stub(self, *_):
        self.leave()

    def _zero(self, *_):
        self.cpu.emu_stop()

    def _texture(self):
        self.textures += 1
        self.leave(self.textures)

    def _spin(self):
        if self.get(EXTRA, 2) < self.extra:
            self.reason = "retrace"
            self.cpu.emu_stop()

    def _edge(self):
        if self.armed:
            self.reason = "loop"
            self.cpu.emu_stop()
        self.armed = True

    def _run(self, pc, limit):
        self.reason = None
        try:
            self.cpu.emu_start(pc, RETURN, count=limit)
        except UcError as error:
            raise ValueError(f"{error} at {self.reg(UC_MIPS_REG_PC):08X}, "
                             f"ra {self.reg(UC_MIPS_REG_RA):08X}") from error
        return self.reg(UC_MIPS_REG_PC)

    def call(self, entry, *args, stack=CALL_STACK, limit=2000000):
        """One complete stock call. The caller's registers are kept."""
        saved = self.cpu.context_save()
        self.reg(UC_MIPS_REG_SP, stack)
        self.reg(UC_MIPS_REG_RA, RETURN)
        for i, value in enumerate(args):
            self.reg(UC_MIPS_REG_A0 + i, value)
        pc = self._run(entry, limit)
        require(pc == RETURN, f"{entry:08X} stopped at {pc:08X}")
        result = self.reg(UC_MIPS_REG_V0)
        self.cpu.context_restore(saved)
        return result

    def _start(self, rom, kind, bank, floor, x, level, hp, separation, enemy):
        self.armed = True
        self.reg(UC_MIPS_REG_SP, STACK)
        self.reg(UC_MIPS_REG_RA, RETURN)
        self.on(DISPATCH, lambda: None if self.live else self.leave())
        self._run(LOOP_ENTRY, 4000000)                           # skips the title process
        require(self.reason == "loop", f"no frame loop, at {self.reg(UC_MIPS_REG_PC):08X}")
        self.loop = self.cpu.context_save()
        self.live = True
        self.call(0x80028280)                                    # controller_pool_init
        # The stage loader's own initializer, then the values that
        # stage_enable_gameplay (80017024) leaves behind.
        self.call(0x80016D1C)
        self.call(0x80024520)                                    # actor_pool_reset
        self.call(0x80015E44, 17, 31)                            # random_seed
        # Stage collision, linked as scene_parser.c does for the first five tables.
        data, offset = package(rom, "65"), 4
        self.write(SCENE, data)
        require(self.get(SCENE) == 0x112233, "collision file")
        for (count, table, stride) in ((0x802C0D58, 0x802E729C, 60), (0x80290998, 0x800C2568, 184),
                                       (0x80291C04, 0x80111EB4, 184)):
            number, = struct.unpack_from(">I", data, offset)
            if table != 0x80111EB4:
                self.put(count, number)
                self.put(table, SCENE + offset + 4)
            offset += 4 + number * stride
        self.put(0x80291C04, 0)
        self.put(0x801AE6F0, 0)
        self.write(0x801AE580, b"\1" * 64)
        self.write(0x800C2458, b"\1" * 64)
        self.floor = self.get(0x800C2568) + 184 * floor
        self.banks = {4: BANKS, kind: BANKS + 0x80000}
        self.write(BANKS, package(rom, "87"))
        self.write(BANKS + 0x80000, package(rom, bank))
        for address, value in ((0x80291C10, BANKS), (CELLS, BANKS + 0x80000),
                               (0x800B14C0 + 4 * kind, CELLS), (0x8009A910, 0), (0x8009A9D0, 1),
                               (0x80111C98, 0), (0x802E7DC8, level),
                               # Camera height of the first stage, camera on the player.
                               (0x8009A8E4, 0x8C00), (0x80111E44, x[0] << 8),
                               (0x80111E48, -0x8C00), (0x80111E4C, -0x20000)):
            self.put(address, value)
        for address, value in ((0x800EED78, 4), (0x802ECE2A, 4), (0x802ECE2C, 0), (0x802ECE18, 2),
                               (0x802C1A04, 1), (0x802C18F8, 1), (0x8009AFF6, 0)):
            self.put(address, value, 2)
        self.put(0x800BF2E4, 0, 1)
        self.put(0x800EEC1C, 0)
        self.clones = {}
        self.put(CURRENT, SENTINEL)
        self.call(SPAWN_PLAYER)
        self.player, self.hero = self.get(PLAYER), self.get(PLAYER_ACTOR)
        self.put(self.hero + 0x2C, x[0] << 8)
        self.put(self.hero + 0x38, x[0] << 8)
        for i in (0x30, 0x3C, 0x34, 0x40):
            self.put(self.hero + i, 0)
        if hp:
            self.put(self.player + 0x654, hp[0], 2)
        self.enemy = 0
        if enemy:
            # The spawn process reads its record from the inherited argument words.
            for offset, value in ((0x6E4, 0), (0x6E0, 0x21), (0x6F4, 0), (0x6F8, 0), (0x6FC, kind),
                                  (0x700, 2), (0x704, level), (0x714, x[1] << 8), (0x718, 0)):
                self.put(SENTINEL + offset, value)
            self.enemy = self.call(CLONE, 0x71, SPAWN_ENEMY)
        if separation:
            self.call(CLONE, 0x17, SEPARATION)
        self.call(CLONE, 0x15, NEAREST)

    def retrace(self):
        self.retraces += 1
        self.call(RETRACE, stack=CALLBACK_STACK)

    def step(self, pad=0):
        """One frame-loop pass with these action bits held. Retraces arrive while the loop tail waits."""
        self.pad = wires(pad)
        self.cpu.context_restore(self.loop)
        self.armed, pc = False, LOOP
        self.put(DISPLAY_LIST, LISTS)                            # draw_begin_frame is a stub
        while True:
            at = self._run(pc, 4000000)
            if self.reason == "loop":
                break
            require(self.reason == "retrace", f"loop stopped at {at:08X} by {self.reason}")
            self.retrace()
            pc = SPIN
        self.loop = self.cpu.context_save()
        self.steps += 1
