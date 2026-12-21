"""Prism II: motion, camera, pacing and input timing on both executables.

Private inputs, RAM edits only. Executes the stock frame-loop body, actor
draw pass, contact pass and retrace callback of N64 USA Rev. 0 and PS1
SLUS-00476 in bounded Unicorn runs on synthetic actors, cameras and pads.
Dependencies that touch devices, stages or drawing are stubbed by address.
The PS1 geometry unit is the software model in gte_model.py. Nothing here
boots a console, and no claim follows about the cadence of real gameplay.
"""

import argparse
import math
import random
import struct

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (UC_MIPS_REG_0, UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_GP,
                                UC_MIPS_REG_PC, UC_MIPS_REG_RA, UC_MIPS_REG_SP, UC_MIPS_REG_V0)

import gte_model
from behavior import Machine, RETURN
from layout import read_rom, require
from prism_timing import model_dispatch, s16

STACK = 0x801C0000

# Paired addresses. Actor fields share offsets; controller fields differ by 0x300.
N64 = dict(
    name="N64", ps=False, base=0x80000400, ctrl=0x600, loop=0x80012F70, back=0x800142CC,
    entry=0x80012E04, end=0x80014308, draw=0x80017F80, contacts=0x80024BA8, callback=0x80015950,
    dispatch=0x80028610, switch=0x8007CAF8, spin=0x80014280, sync=(0x80000A48,),
    submit=0x8001B53C, drain=0x8001D7F0, pad=0x800019F0, raw_pad=0x800707B4,
    actors=0x80111C98, origin=0x802C1968, extra=0x802ECD44, mode=0x802ECE2C, state=0x802ECE18,
    clock=0x802C0CE8, clock_raw=0x800B7580, total=0x802E7DC0, freeze=0x802909C8,
    player=0x802E73DC, player_ctrl=0x802C1AC0, current=0x802ECE20, sentinel=0x80111EAC,
    camera=0x80111DF0, view=0x8009A930, view_mode=0x8009A914, view_scale=0x802C1BB4,
    look_y=0x8009A8E4, pan=0x8009A8E2, focal=0x8009A8E8, center=0x8009A928, y_cap=0x8009A900,
    hold_z=0x80111FB8, y_bias=0x80111E64, origin0=0x800BF298, draw_flag=0x8009A9D0,
    skip_submit=0x8009A9C8, shadow_x=0x8009A918, angles=0x8009A604,
    path_array=0x802C0FA8, path_count=0x801AE6F0, path_actor=0x800C2728, path_free=0x8009A8F0,
    queue_top=0x800C11D4, queue=0x800C1310, pads=0x800BF2EC, history=(0x801AF40C, 0x802C0CF0),
    remaps=(0x801114C8, 0x800C1250, 0x800BF338), rng=0x802E823A, demo=0x8009AFF6,
    demo_play=0x8009AFF4, demo_index=0x8009AFF8, demo_mask=0x8009AFFC, demo_data=0x802909AC,
    full_tilt=0x802909D8, free=0x80111DC8,
    math=(0x80003158, 0x80027878, 0x80028510, 0x80070804, 0x80070934, 0x80070C44, 0x80070ECC,
          0x80071088, 0x800710F0, 0x8007133C),
    contact_helpers=(0x80025498, 0x800258FC, 0x80025ED4, 0x80026D40, 0x80027D50, 0x80032CD4),
    install=(0x80071088, 0x800710F0), project=0x80070FD0,
    sine=0x8007133C, heading=0x80003158, rotation=0x80070C44,
    find=0x80028510, gate=0x80014238, begin=0x8001B928, path_eval=0x80027878,
)
PS1 = dict(
    name="PS1", ps=True, base=0x80010000, ctrl=0x300, loop=0x8002FDFC, back=0x80031100,
    entry=0x8002FC84, end=0x80031148, draw=0x8002178C, contacts=0x80034850, callback=0x80032760,
    dispatch=0x800387A8, switch=0x80038224, spin=0x800310C8, sync=(0x8009C6F8, 0x800945E4),
    submit=0x80026CB8, drain=0x80026F94, pad=None, raw_pad=0x80033E98,
    actors=0x800F9310, origin=0x800D7E00, extra=0x800D82CE, mode=0x800D804A, state=0x800D7EEA,
    clock=0x800D8284, clock_raw=0x800D7B68, total=0x800D7D44, freeze=0x800D8064,
    player=0x800D7E04, player_ctrl=0x800D7F88, current=0x800D8118, sentinel=0x800D7E94,
    camera=0x800F8FD8, view=0x800AC178, view_mode=0x800D76AC, view_scale=0x800D7E70,
    look_y=0x800D767C, pan=0x800D767A, focal=0x800D7680, center=0x800D76C0, y_cap=0x800D7698,
    hold_z=0x800D830A, y_bias=0x800F904C, origin0=0x80130FD8, draw_flag=0x800D76D4,
    skip_submit=0x800D76CC, shadow_x=0x800D76B0, angles=0x800D75F4,
    path_array=0x800D80AC, path_count=0x800D810C, path_actor=0x80128A28, path_free=0x800D7688,
    queue_top=0x800D80B8, queue=0x80108C28, pads=0x800D7F6C, history=(0x800D8008, 0x800D8018),
    remaps=(0x80108BE8, 0x80108C08, 0x80128908), rng=0x800D80DC, demo=0x800D77F2,
    demo_play=0x800D77F0, demo_index=0x800D77F4, demo_mask=0x800D77F8, demo_data=0x800D80E8,
    full_tilt=None, free=0x800D823C,
    math=(0x80020E68, 0x800376A0, 0x80038694, 0x80099A6C, 0x80099F58, 0x8009A418, 0x8009A478,
          0x8009A608, 0x8009A648, 0x8009A678),
    contact_helpers=(0x800351B4, 0x80035634, 0x80035C4C, 0x80036AF4, 0x80037B8C, 0x80045454),
    install=(0x8009A478, 0x8009A418), project=0x8009A618,
    sine=0x80099A6C, heading=0x80020E68, rotation=0x8009A678,
    find=0x80038694, gate=0x8003108C, begin=0x80027668, path_eval=0x800376A0,
)
GP = 0x800D75AC
GET_COUNTER = 0x8009FE30   # PsyQ 4.0 GetRCnt (signature match)
CODE = {True: (0x80015EC0, 0x800A4000), False: (0x80000450, 0x80098270)}


class Side:
    """One loaded executable with address-keyed stubs.

    No memory-write hook is installed: with one, this Unicorn build runs the
    first instruction of a callee twice when the call's delay slot is a store.
    """

    def __init__(self, table, code):
        self.t = table
        self.m = Machine(code, table["ps"])
        self.cpu, self.fmt = self.m.cpu, self.m.fmt
        self.gte = gte_model.install(self.cpu, *CODE[True]) if table["ps"] else None
        self.actions = {}
        self.cpu.hook_add(UC_HOOK_CODE, self.hook)
        self.initial = bytes(self.cpu.mem_read(0, 0x400000))
        self.ctrl, self.actor = 0x80180000, 0x80182000
        self.enemy_ctrl, self.enemy = 0x80184000, 0x80186000

    def __getitem__(self, name):
        return self.t[name]

    def reset(self):
        """Restore the loaded image, except the coprocessor words the model replaced."""
        self.cpu.mem_write(0, self.initial)
        self.actions = {}

    def reg(self, register, value=None):
        if value is not None:
            self.cpu.reg_write(register, value & 0xFFFFFFFF)
        return self.cpu.reg_read(register) & 0xFFFFFFFF

    def put(self, address, value, size=4):
        self.cpu.mem_write(address & 0x3FFFFF, (value & (1 << 8 * size) - 1).to_bytes(
            size, "little" if self["ps"] else "big"))

    def get(self, address, size=4, signed=False):
        return int.from_bytes(self.cpu.mem_read(address & 0x3FFFFF, size),
                              "little" if self["ps"] else "big", signed=signed)

    def hook(self, _uc, pc, _size, _data):
        action = self.actions.get(pc)
        if action is None:
            return
        value = action(self) if callable(action) else action
        if value is not None:
            self.reg(UC_MIPS_REG_V0, value)
            self.reg(UC_MIPS_REG_PC, self.reg(UC_MIPS_REG_RA))

    def run(self, entry, args=(), until=RETURN, limit=60000):
        if self["ps"]:
            self.reg(UC_MIPS_REG_GP, GP)
        self.reg(UC_MIPS_REG_SP, STACK)
        self.reg(UC_MIPS_REG_RA, RETURN)
        for i, value in enumerate(args):
            self.reg(UC_MIPS_REG_A0 + i, value)
        self.cpu.emu_start(entry, until or RETURN, count=limit)
        pc = self.reg(UC_MIPS_REG_PC)
        require(pc == until or not until, f"{self['name']} {entry:08X} stopped at {pc:08X}")
        return self.reg(UC_MIPS_REG_V0)

    def calls(self, start, end):
        """Direct call targets in a code range."""
        words = struct.unpack(f"{self.fmt}{(end - start) // 4}I",
                              self.cpu.mem_read(start & 0x3FFFFF, end - start))
        return {0x80000000 | (w & 0x3FFFFFF) << 2 for w in words if w >> 26 == 3}

    # Actor and controller setup. The field offsets are used by both stock
    # executables; prism_timing.py and docs/campaigns/prism/prism1.md give their provenance.
    def actor_put(self, actor, **fields):
        layout = dict(step=0x10, vx=0x14, vy=0x18, rx=0x20, ry=0x24, rz=0x28, x=0x2C, y=0x30,
                      z=0x34, sx=0x38, sy=0x3C, sz=0x40, ax=0x44, ay=0x48, az=0x4C, path=0xDC,
                      flags=0x64, hold=0xF4)
        halves = dict(render=0x8C, yaw0=0xAC, yaw1=0xAE, yaw2=0xB0)
        for name, value in fields.items():
            if name in layout:
                self.put(actor + layout[name], value)
            else:
                self.put(actor + halves[name], value, 2)

    def triple(self, address):
        return tuple(self.get(address + i, signed=True) for i in (0, 4, 8))


def sides(rom, exe):
    return Side(N64, rom[0x1000:0xB4FC0]), Side(PS1, exe)


def quiet_draw(side):
    """Leave integration and transforms live. Stub sampling and drawing tails."""
    if side["ps"]:
        side.actions[GET_COUNTER] = 0
    else:
        side.actions[0x8001EC20] = 0       # draw_emit_buckets
        side.put(0x802C18F0, 0x80330000)   # display-list cursor


def model_step(velocity, slow=False):
    """World units (1/256) added by one draw pass to an unrotated actor axis."""
    v = s16(velocity >> 8)
    if slow:
        v >>= 1
    v <<= 8
    return (v >> 7) + (v >> 8)


def integration(pair, cases=400, seed=1):
    """Draw pass alone: one position step, independent of the retrace counter."""
    rng, rotated, worst = random.Random(seed), 0, 0
    for n in range(cases):
        fields = dict(x=rng.randrange(-1 << 20, 1 << 20), y=rng.randrange(-1 << 20, 1 << 20),
                      z=rng.randrange(-1 << 20, 1 << 20), vx=rng.randrange(-0x60000, 0x60000),
                      vy=rng.randrange(-0x60000, 0x60000), rx=rng.randrange(-999, 999),
                      ry=rng.randrange(-999, 999), rz=rng.randrange(-999, 999),
                      ax=1 << 16, ay=2 << 16, az=3 << 16, render=rng.choice((0, 0x800)))
        yaw = n % 2 and rng.randrange(-2048, 2048)
        extra, mode = rng.randrange(8), rng.choice((0, 1, 2, 5, 6))
        got = []
        for side in pair:
            side.reset()
            quiet_draw(side)
            side.put(side["actors"], side.actor)
            side.put(side["extra"], extra, 2)
            side.put(side["mode"], mode, 2)
            side.actor_put(side.actor, yaw1=yaw, **fields)
            side.run(side["draw"], (side["origin"], side["actors"]))
            old = tuple(fields[k] for k in "xyz")
            require(side.triple(side.actor + 0x38) == old, "saved previous position")
            require(side.triple(side.actor + 0x44) ==
                    tuple((i + 1 << 16) + fields[k] for i, k in enumerate(("rx", "ry", "rz"))),
                    "angular rate added once")
            require(side.get(side["extra"], 2) == extra, "draw pass wrote the retrace counter")
            new = side.triple(side.actor + 0x2C)
            got.append(tuple(a - b for a, b in zip(new, old)))
        slow = fields["render"] == 0x800
        want = model_step(fields["vx"], slow), model_step(fields["vy"], slow), 0
        if not yaw:
            require(got == [want, want], (fields, got, want))
        else:
            rotated += 1
            worst = max(worst, max(abs(a - b) for a, b in zip(*got)))
    # Modes 3 and 4 and the freeze flag stop integration on both platforms.
    for mode, freeze in ((3, 0), (4, 0), (0, 1)):
        for side in pair:
            side.reset()
            quiet_draw(side)
            side.put(side["actors"], side.actor)
            side.put(side["mode"], mode, 2)
            side.put(side["freeze"], freeze, 2)
            side.actor_put(side.actor, vx=0x10000, vy=0x10000, x=256, rx=5)
            side.run(side["draw"], (side["origin"], side["actors"]))
            require(side.triple(side.actor + 0x2C) == (256, 0, 0) and
                    side.triple(side.actor + 0x44) == (0, 0, 0), "suspended integration")
    return cases, rotated, worst


class Clock:
    """Synthetic time in retraces. It only bumps the stock retrace counter."""

    def __init__(self, side):
        self.side, self.now, self.last = side, 0.0, 0

    def until(self, when):
        self.now = max(self.now, when)
        while self.last + 1 <= self.now:
            self.last += 1
            self.side.put(self.side["extra"], self.side.get(self.side["extra"], 2) + 1, 2)

    def next_retrace(self):
        self.until(self.last + 1)


class Loop:
    """The stock frame-loop body, entered through its own prologue."""

    def __init__(self, side, live=("dispatch", "contacts", "draw", "math")):
        self.side, t = side, side.t
        side.reset()
        quiet_draw(side)
        callees = side.calls(t["entry"], t["end"]) - {t["entry"]}
        side.actions.update(dict.fromkeys(callees, 0))
        arrived = []
        side.actions[t["loop"]] = lambda s: (arrived.append(1), s.cpu.emu_stop())[1]
        side.run(t["entry"], until=None)
        require(arrived, "prologue did not reach the loop")
        for name in live:
            for address in t[name] if isinstance(t[name], tuple) else (t[name],):
                side.actions.pop(address, None)
        side.actions.update(dict.fromkeys(t["contact_helpers"], 0))
        side.put(t["draw_flag"], 1)
        side.put(t["queue_top"], t["queue"])

    def step(self):
        """One iteration, from the loop entry to its unconditional back edge."""
        side, t, passed = self.side, self.side.t, []

        def edge(s):
            if passed or s.reg(UC_MIPS_REG_PC) != t["loop"]:
                passed.append("end")
                s.cpu.emu_stop()
            else:
                passed.append("start")

        side.actions[t["back"]] = side.actions[t["loop"]] = edge
        side.cpu.emu_start(t["loop"], RETURN, count=60000)
        require(passed == ["start", "end"], "loop iteration escaped")

    def spin(self, extra):
        """Let the tail find that `extra` retraces have passed since the dispatch."""
        def tick(s):
            s.put(s["extra"], extra, 2)
        self.side.actions[self.side["spin"]] = tick

    def player(self, script=(), **fields):
        """A player actor whose controller runs `script` instead of stock code."""
        side, t = self.side, self.side.t
        ctrl, actor, steps = side.ctrl, side.actor, list(script)
        side.put(t["player"], actor)
        side.put(t["player_ctrl"], ctrl)
        side.put(t["actors"], actor)
        side.put(t["sentinel"], ctrl)
        side.put(ctrl + t["ctrl"] + 0xD8, 0x100, 2)     # class
        side.put(ctrl + t["ctrl"] + 0xDA, 0, 2)         # wait
        side.put(ctrl + t["ctrl"] + 0xE0, actor)
        side.actor_put(actor, hold=1, **fields)
        self.wakes = []

        def switch(s):
            require(s.reg(UC_MIPS_REG_A0) == ctrl + 8, "unexpected controller")
            self.wakes.append(s.get(t["total"]))
            wait, change = steps.pop(0) if steps else (0x7000, {})
            s.actor_put(actor, **change)
            s.put(ctrl + t["ctrl"] + 0xDA, wait, 2)
            return 0

        side.actions[t["switch"]] = switch


def wait_dispatches(ticks, extra):
    """Dispatches from a wait to its wake at a fixed retrace count."""
    return max(1, -(-ticks // (extra + 1)))


def travel(pair, velocity=0x30000):
    """Distance covered while one controller waits, at several fixed cadences."""
    rows = []
    for ticks in (3, 6, 12, 30, 60):
        row = []
        for extra in (2, 3, 4, 6):
            got = []
            for side in pair:
                loop = Loop(side)
                loop.player([(ticks, dict(vx=velocity)), (0x7000, dict(vx=0))], x=0)
                loop.spin(extra)
                side.put(side["extra"], extra, 2)
                passes = 0
                while len(loop.wakes) < 2:
                    loop.step()
                    passes += 1
                loop.step()
                got.append((passes - 1, side.get(side.actor + 0x2C, signed=True)))
            n = wait_dispatches(ticks, extra)
            require(got == [(n, n * model_step(velocity))] * 2, (ticks, extra, got, n))
            row.append((n, n * extra, got[0][1] / 256))
        rows.append((ticks, row))
    return rows


def arc(pair, launch=-0x80000, gravity=0x2800):
    """A jump under stock gravity: height and airtime are counted in dispatches."""
    results = set()
    for slow in (False, True):
        for extra in (2, 3, 5):
            for side in pair:
                loop = Loop(side)
                loop.player(y=0, vy=launch, step=gravity, render=0x800 if slow else 0)
                loop.spin(extra)
                side.put(side["extra"], extra, 2)
                y, v, top, n = 0, launch, 0, 0
                while True:
                    loop.step()
                    n += 1
                    v += gravity >> 1 if slow else gravity * 2
                    y += model_step(v, slow)
                    top = min(top, y)
                    require(side.get(side.actor + 0x18, signed=True) == v and
                            side.get(side.actor + 0x30, signed=True) == y, "arc model")
                    if y >= 0:
                        break
                results.add((slow, n, top))
    require(len(results) == 2, "arc depends on cadence or platform")
    return sorted(results)


def undrawn(pair):
    """With the draw flag clear, gravity and dispatch still run but nothing moves."""
    for side in pair:
        loop = Loop(side)
        loop.player([(9, dict(vx=0x30000))], y=0, step=0x100)
        side.put(side["draw_flag"], 0)
        for n in range(4):
            loop.step()
        require(side.triple(side.actor + 0x2C) == (0, 0, 0), "undrawn loop moved the actor")
        require(side.get(side.actor + 0x18) == 4 * 0x200, "gravity did not run")
        require(side.get(side.ctrl + side["ctrl"] + 0xDA, 2) == 6, "wait decrement at extra 0")
    return True


def pacing(pair, work, gpu, frames=60):
    """Execute both stock loop tails under a synthetic clock.

    `work` is CPU time per iteration after the dispatch, `gpu` the drawing
    time after a submit, both in retraces. Device calls are replaced by their
    contracts: the N64 swap wait returns after the retrace that follows the
    end of drawing, DrawSync returns at the end of drawing, and VSync(0)
    returns at the next retrace.
    """
    out = []
    for side in pair:
        loop, clock = Loop(side, live=("dispatch",)), Clock(side)
        submits, extras, state = [0.0], [], {"swap": 0.0}

        def begin(s):
            extras.append(s.get(s["extra"], 2))
            return 0

        def submit(_s):
            submits.append(clock.now)
            return 0

        def swap(_s):
            done = submits[-1] + gpu
            clock.until(max(clock.now, float(int(done) + 1)))
            return 0

        def contacts(_s):
            clock.until(clock.now + work)
            return 0

        def draw_sync(_s):
            clock.until(submits[-1] + gpu)
            return 0

        def vsync(_s):
            clock.next_retrace()
            return 0

        def spin(_s):
            if side.get(side["extra"], 2) < 2:
                clock.next_retrace()

        side.put(side["player"], side.actor)
        side.put(side["player_ctrl"], 0)
        side.actions.update({side["begin"]: begin, side["submit"]: submit, side["spin"]: spin,
                             side["contacts"]: contacts})
        side.actions.update(zip(side["sync"], (draw_sync, vsync) if side["ps"] else (swap,)))
        for _ in range(frames):
            loop.step()
        # Pure model of the submit times.
        t, want = 0.0, []
        for _ in range(frames):
            if side["ps"]:
                t = max(float(int(max(t + work, t + gpu) + 1e-9) + 1), float(int(t + 1e-9) + 2))
            else:
                t = max(t + work, float(int(t + gpu + 1e-9) + 1), float(int(t + 1e-9) + 2))
            want.append(t)
        require(all(abs(a - b) < 1e-6 for a, b in zip(submits[1:], want)),
                (side["name"], work, gpu, submits[:6], want[:6]))
        tail = extras[frames // 2:]
        out.append(((submits[-1] - submits[frames // 2]) / (frames - frames // 2),
                    min(tail), max(tail), sum(tail) / len(tail)))
    return out


def angles(pair, seed=3):
    """Worst error of the paired angle helpers against exact trigonometry."""
    rng, out = random.Random(seed), {}
    points = [(rng.randrange(-3000, 3000) or 1, rng.randrange(-3000, 3000)) for _ in range(400)]
    for side in pair:
        sine = max(abs(gte_model.s32(side.run(side["sine"], (a,))) -
                       4096 * math.sin(math.tau * a / 4096)) for a in range(0, 4096, 7))
        heading = 0
        for x, y in points:
            got = gte_model.s32(side.run(side["heading"], (x, y)))
            want = math.atan2(-y, x) * 4096 / math.tau
            heading = max(heading, abs((got - want + 2048) % 4096 - 2048))
        rotation = 0
        for a in range(0, 4096, 37):
            for i, v in enumerate((0, a, 0)):
                side.put(0x80190000 + 2 * i, v, 2)
            side.run(side["rotation"], (0x80190000, 0x80190010))
            m = [side.get(0x80190010 + 2 * i, 2, signed=True) for i in range(9)]
            exact = [4096 * f(math.tau * a / 4096) for f in (math.cos, math.sin)]
            rotation = max(rotation, abs(m[0] - exact[0]), abs(m[2] - exact[1]))
        out[side["name"]] = tuple(round(v, 1) for v in (sine, heading, rotation))
    return out


def projection(pair, cases=2000, seed=5):
    """Screen points of the paired one-point projection routines, focal length 256."""
    rng, front, differ, worst, behind = random.Random(seed), 0, 0, 0, set()
    n64, ps1 = pair
    for side, focal in ((n64, 0x80070804), (ps1, 0x8009A608)):
        side.reset()
        side.run(focal, (256,))
    ps1.run(0x8009A5E8, (160, 120))
    for _ in range(cases):
        depth = rng.choice((rng.randrange(-200, 1), rng.randrange(200, 1500)))
        offset = [rng.randrange(-300, 300), rng.randrange(-200, 200), depth]
        points = []
        for side in pair:
            matrix, vector, out = 0x80190000, 0x80190020, 0x80190030
            for i in range(9):
                side.put(matrix + 2 * i, 4096 if i % 4 == 0 else 0, 2)
            for i, v in enumerate(offset):
                side.put(matrix + 0x14 + 4 * i, v)
                side.put(vector + 2 * i, 0, 2)
            for install in side["install"]:
                side.run(install, (matrix,))
            z = side.run(side["project"], (vector, out, out + 4, out + 8))
            word = side.get(out)
            points.append((s16(word), s16(word >> 16), z, side.get(out + 8)))
        a, b = points
        if depth > 0:
            require(a[2] == b[2] == depth >> 2, ("order key", points))
            gap = max(abs(a[0] - b[0]), abs(a[1] - b[1]))
            front, differ, worst = front + 1, differ + (gap > 0), max(worst, gap)
        else:
            behind.add((a[3], b[2], bool(b[3] >> 17 & 1)))
    return front, differ, worst, sorted(behind)


CAMERA_WORDS = dict(width=0x00, height=0x04, bias_x=0x08, bias_y=0x0C, fade=0x18, step=0x1C,
                    min_x=0x20, max_x=0x24, lock_x=0x28, min_y=0x2C, max_y=0x30,
                    x=0x54, y=0x58, z=0x5C, tx=0x74, ty=0x78, tz=0x7C)


def camera_state(side):
    camera = tuple(side.get(side["camera"] + i, signed=True) for i in range(0, 0x80, 4))
    matrix = tuple(side.get(side["view"] + i, 2, signed=True) for i in range(0, 18, 2))
    return camera, matrix, side.triple(side["view"] + 0x14)


def camera(pair, cases=120, seed=2):
    """Frame-loop camera modes 0 and 2 on random states, one iteration each."""
    rng, report = random.Random(seed), {}
    for kind in ("fixed", "follow", "turning", "turned"):
        worst = [0, 0, 0]
        for _ in range(cases):
            draw = lambda n: rng.randrange(-n, n) << 8
            words = dict(width=128, height=128, bias_x=draw(180), bias_y=-12000,
                         fade=1024 if kind == "turned" else rng.randrange(1025), step=64, min_x=draw(4000), max_x=draw(4000),
                         lock_x=rng.randrange(2), min_y=-1 << 24, max_y=1 << 24,
                         x=draw(4000), y=draw(1000), z=draw(900))
            player = dict(x=draw(4000), y=draw(1000), z=draw(600), flags=rng.choice((0, 0x80)),
                          render=rng.choice((0, 0x10)), yaw0=4096, yaw2=0)
            if kind.startswith("turn"):
                angle = rng.choice((-1, 1)) * rng.randrange(200, 3800)
                player.update(yaw0=angle, yaw2=rng.choice((-1, 1)) * rng.randrange(200, 3800))
            scale, look, center = rng.randrange(200, 600), draw(40), (160, 120)
            origin = draw(3000), draw(500)
            got = []
            for side in pair:
                loop = Loop(side, live=("math",))
                loop.player(**player)
                for name, value in words.items():
                    side.put(side["camera"] + CAMERA_WORDS[name], value)
                side.put(side["view_mode"], 0 if kind == "fixed" else 2)
                side.put(side["pan"], 1, 2)
                side.put(side["view_scale"], scale)
                side.put(side["look_y"], look)
                side.put(side["center"], center[0])
                side.put(side["center"] + 4, center[1])
                side.put(side["origin0"], origin[0])
                side.put(side["origin0"] + 4, origin[1])
                side.put(side["draw_flag"], 0)
                loop.step()
                got.append(camera_state(side))
            for i, (a, b) in enumerate(zip(*got)):
                worst[i] = max(worst[i], max(abs(u - v) for u, v in zip(a, b)))
        report[kind] = tuple(worst)
    return cases, report


def callback_reset(side):
    side.reset()
    side.put(side["queue_top"], side["queue"])
    for table in side["remaps"]:
        for bit in range(16):
            side.put(table + 2 * bit, 1 << bit, 2)


def retrace(side, pad):
    side.actions[side["raw_pad"]] = pad
    side.run(side["callback"])


def drain(side):
    """Queued button IDs. 0-31 are releases and 32-63 are presses."""
    top = side.get(side["queue_top"])
    ids = [side.get(a, 2) for a in range(side["queue"], top, 2)]
    side.put(side["queue_top"], side["queue"])
    return ids


def callback(pair, retraces=400, seed=6):
    """Stock retrace callback: clocks, edge queue and random-word feed."""
    rng, freeze = random.Random(seed), {}
    for mode in (0, 2, 3, 5):
        for state in (2, 5, 0x16):
            for side in pair:
                callback_reset(side)
                side.put(side["mode"], mode, 2)
                side.put(side["state"], state, 2)
                for _ in range(60):
                    retrace(side, 0)
                require(side.get(side["extra"], 2) == side.get(side["total"]) == 60, "raw counters")
                raw = side.get(side["clock_raw"])
                require(raw in (0, 60) and side.get(side["clock"]) == raw * 55 // 60, "game clock")
                freeze[(side["name"], mode, state)] = raw == 0
    frozen = {n: sorted((m, s) for (k, m, s), v in freeze.items() if k == n and v)
              for n in ("N64", "PS1")}
    require(set(frozen["N64"]) - set(frozen["PS1"]) == {(0, 0x16), (2, 0x16)}, "freeze states")
    require(set(frozen["PS1"]) <= set(frozen["N64"]), "freeze states")
    pads = [rng.choice((0, 0, rng.randrange(1 << 16), 1 << rng.randrange(16)))
            for _ in range(retraces)]
    logs = []
    for side in pair:
        callback_reset(side)
        side.put(side["state"], 5, 2)
        previous, older, word, log = 0, 0, 0, []
        for pad in pads:
            retrace(side, pad)
            changed = pad ^ previous
            pressed = changed & pad & ~(previous | older)
            released = ~pad & previous
            want = ([32 + i for i in range(16) if pressed >> i & 1] +
                    [i for i in range(16) if released >> i & 1])
            word = word + pad & 0xFFFF
            got = drain(side)
            require(got == want[:16], (side["name"], hex(pad), got, want))
            require(side.get(side["rng"], 2) == word, "random word feed")
            log.append(got)
            previous, older = pad, previous
        logs.append(log)
    require(logs[0] == logs[1], "edge logs")
    return frozen, sum(map(len, logs[0]))


def demo(pair, seed=7):
    """Attract playback consumes one recorded halfword per retrace on both sides."""
    rng, traces = random.Random(seed), []
    tape = b"".join(rng.choice((0, 1, 4, 0x20, 0x8000)).to_bytes(2, "little") for _ in range(1024))
    for side in pair:
        callback_reset(side)
        side.put(side["state"], 5, 2)
        side.cpu.mem_write(0x190000, tape)
        side.put(side["demo_data"], 0x80190000)
        side.put(side["demo_mask"], 0x7FF)
        side.put(side["demo_play"], 1, 2)
        side.put(side["demo"], -1, 2)
        trace = []
        while side.get(side["demo"], 2):
            retrace(side, 0)
            trace.append((side.get(side["pads"] + (0 if side["ps"] else 2), 2), tuple(drain(side))))
            require(len(trace) < 1100, "playback did not end")
        traces.append(trace)
    require(traces[0] == traces[1], "demo replay")
    want = [v for v, in struct.iter_unpack("<H", tape)][:len(traces[0]) - 1]
    require([v for v, _ in traces[0][:-1]] == want, "one sample per retrace")
    return len(want)


def late_retraces(pair):
    """Retraces that arrive while the dispatcher runs."""
    logs = []
    for side in pair:
        side.reset()
        quiet_draw(side)
        nodes = [0x80180000 + 0x800 * i for i in range(4)]
        side.put(side["sentinel"], nodes[0])
        for i, node in enumerate(nodes):
            side.put(node, nodes[i + 1] if i < 3 else 0)
            side.put(node + side["ctrl"] + 0xD8, 0x200, 2)
            side.put(node + side["ctrl"] + 0xDA, (1, 20, 1, 20)[i], 2)
        side.put(side["extra"], 2, 2)
        seen = []

        def switch(s):
            seen.append(nodes.index(s.reg(UC_MIPS_REG_A0) - 8))
            s.put(s["extra"], s.get(s["extra"], 2) + 1, 2)    # one retrace during this controller
            return 0

        side.actions[side["switch"]] = switch
        side.run(side["dispatch"])
        logs.append((seen, [s16(side.get(n + side["ctrl"] + 0xDA, 2)) for n in nodes],
                     side.get(side["extra"], 2)))
    require(logs[0] == logs[1], logs)
    return logs[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", required=True, help="clean N64 USA Rev. 0 image")
    parser.add_argument("--ps1", required=True, help="unpacked SLUS-00476 ZIP")
    args = parser.parse_args()
    from ports import load_ps
    pair = sides(read_rom(args.rom), load_ps(args.ps1)[0])
    print("integration cases, rotated cases, worst platform difference:", integration(pair))
    print("distance per wait (dispatches, retraces, pixels) at 2/3/4/6 retraces per dispatch:")
    for ticks, row in travel(pair):
        print(f"  wait({ticks:2d}):", row)
    print("jump arcs (slow bit, dispatches, apex units), equal at 2/3/5 retraces:", arc(pair))
    print("undrawn loops dispatch and accelerate without moving:", undrawn(pair))
    print("worst error of sine (1/4096), heading and rotation element:", angles(pair))
    print("projection: points in front, points that differ, worst pixels, (clip, PS1 key, overflow) at z <= 0:",
          projection(pair))
    print("camera cases per kind, worst difference in camera words, matrix, translation:",
          camera(pair))
    print("submit period and retrace counter (mean period, min, max, mean) N64 | PS1:")
    for work, gpu in ((0.5, 0.5), (1.6, 0.8), (2.3, 0.8), (2.7, 1.2), (1.0, 2.4), (3.4, 1.0)):
        print(f"  work {work} drawing {gpu}:", *(tuple(round(v, 3) for v in r)
                                                for r in pacing(pair, work, gpu)))
    frozen, edges = callback(pair)
    print("game clock frozen in (mode, state):", frozen)
    print("queued button edges, equal on both:", edges)
    print("demo samples consumed, one per retrace:", demo(pair))
    print("retraces during a dispatch (woken, waits after, counter after):", late_retraces(pair))


if __name__ == "__main__":
    main()
