"""Compare production stage C on a 32-bit host with the ROM's machine code.

For each scenario the ROM code runs first, in Unicorn, against stock data.
The run records the width of every guest memory access outside the stack.
Those widths alone decide how the big-endian image is byte-swapped for the
host, so no type information or hand-written converter is involved. The host
program links the production objects with every N64 data symbol at its own
address, replays the same inputs and must produce the same service calls,
the same arguments and the same guest writes between waits.

A host has no counterpart for the saved registers and stack bytes that a few
N64 processes inherit. For each reviewed capture the build substitutes an
explicit input (see explicit_inputs). No other source line changes. Every
scenario runs with zero and with nonzero incoming state on both sides.

Both sides replace the services in SERVICES by one deterministic model.
Results therefore say nothing about sound, rendering, damage rules, real
random sequences or scheduling between processes. They cover the stage code
and the resident units listed in UNITS, on ILP32 only.

Use a compiler that evaluates call arguments left to right, as GCC 2.7.2
does here. GCC for i386 goes right to left and draws random numbers in
another order (see tools/argument_order.py), so it reports differences in
every scenario that reaches such a call.

    python3 tools/overlay_host.py ROM [--stage temple] [--scenario NAME] [--opt=-O2] [--cc clang]
    python3 tools/overlay_host.py ROM [--stage temple] --mutants

This file holds the method and the Fire stage. Each other stage has its own
module with a STAGE record, such as overlay_host_temple.py.
"""
import argparse
from collections import namedtuple
from importlib import import_module
import json
from multiprocessing import Pool
from pathlib import Path
import re
import struct
import subprocess
import tempfile

from unicorn import (UC_ARCH_MIPS, UC_HOOK_CODE, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32, Uc, UcError)
from unicorn.mips_const import (UC_MIPS_REG_0, UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2, UC_MIPS_REG_A3, UC_MIPS_REG_PC,
                                UC_MIPS_REG_RA, UC_MIPS_REG_S0, UC_MIPS_REG_SP, UC_MIPS_REG_V0)

from layout import read_rom, require, rows
from source_tree import source
from traces.audio.trace_geometry_sound import payload

FIXTURE = Path("experiments/sigma3")
SIZE, STACK_LOW, STACK, RETURN = 0x800000, 0x80700000, 0x807F0000, 0x807FF000
CURRENT_ADDRESS, ARENA_BASE, CLONE_BASE = 0x802ECE20, 0x80500000, 0x80600000
SELF, PLAYER, FIGHTER, OTHER, ENEMY, TARGET = (0x80600000 - 0x1000 * i for i in range(6, 0, -1))
CELLS = 0x805F9000
FOUND, PLAYING = CELLS, CELLS + 4
FLAGS = ["-m32", "-std=gnu89", "-fno-builtin", "-fwrapv", "-fno-strict-aliasing", "-fno-pic",
         "-ffreestanding", "-ftrivial-auto-var-init=zero", "-w", "-Isrc/n64/include"]
UNITS = ("fire fire_camera fire_contact fire_event fire_geometry fire_setup fire_bobbing fire_scan "
         "fire_scene_motion fire_flame_cycle fire_platforms fire_player_walls fire_sequence fire_trigger "
         "fire_wall_contact geometry_motion geometry_height segment_wp_8003abf8 scene_frames segment_wp_800627b0").split()
# name: (kind, argument shape, constant). w is a word, h its low halfword and
# p a pointer into the caller's stack. Everything else reached by the units is
# logged with the default shape.
SERVICES = {
    "controller_wait": ("WAIT", "w"), "controller_exit_current": ("EXIT", ""),
    "random_uniform": ("RANDOM", "w"), "random_spread": ("SPREAD", "w"),
    "sfx_pan_at_world_x": ("PAN", "w"), "sfx_pan_at_fixed_x": ("PAN", "w"),
    "actor_top_fixed": ("TOP", "w"), "actor_bottom_fixed": ("BOTTOM", "w"),
    "controller_find_masked": ("CELL", "hh", FOUND), "sfx_descriptor_status": ("CELL", "w", PLAYING),
    "controller_clone_alloc": ("CLONE", "ww"), "controller_apply_damage": ("DAMAGE", "wp"),
    "sfx_play_tagged": ("PLAY", "wwwp"), "wess_queue_tag_update": ("UPDATE", "wp"),
    "arena_bump_alloc": ("ARENA", "w"), "file_unpacked_size": ("CONSTANT", "w", 0x2000),
    "embedded_image_decode_dispatch": ("CONSTANT", "w", 5), "palette_acquire": ("CONSTANT", "whh", 0x140),
    "raw_file_load": ("LOG", "ww"),
    "func_8005EF5C": ("LOG", "wwwwww"), "sfx_play_panned": ("LOG", "www"), "gameplay_sfx_wrapper": ("LOG", "www"),
    "wess_play_tagged_event_with_params": ("LOG", "www"), "install_action": ("LOG", "ww"),
    "actor_install_reaction": ("LOG", "ww"), "actor_set_input_map": ("LOG", "ww"),
    "animation_play_phase": ("LOG", "h"), "init_texture_8bpp": ("LOG", "wwww"),
    "palette_upload": ("LOG", "wwww"), "launch_texture_groups": ("LOG", "w"), "stage_begin_scene_change": ("LOG", "w"),
    "fire_trigger_stub": ("LOG", ""), "fire_reset_pickups": ("LOG", ""), "stage_reload_with_fade": ("LOG", ""),
}
# Plausible misreadings that the comparison has to notice.
# Reviewed target captures of incoming machine state (docs/register-constraints.md).
# A host has no such register or stack word, so the build replaces exactly these
# forms with an explicit input. Everything else in the sources stays as it is.
REGISTER = re.compile(r'\bregister (\w+) (\*?\w+) __asm__\("\$(\d+)"\)')
TAKE = re.compile(r'__asm__\("" : "=r"\((\w+)\)\);')
TAKE_STACK = re.compile(r'__asm__ __volatile__\("" : "=m"\((\w+)\)\);')
KEEP = re.compile(r'__asm__\("" : : (?:"[rm]"\(\w+\)(?:, )?)+\);')
# (s0 to s7, every byte of the unused stack)
ZERO = (0,) * 8, 0
SEEDED = tuple(0x01230005 + i for i in range(8)), 0x5A
# Scenarios whose result has to change when the host is given ZERO instead.
SENSITIVE = {"flames against the player", "flames against an opponent", "geometry", "sound already active"}
MUTANTS = [
    ("fire_bobbing", "*offset < -0x500", "*offset < -0x4F0", "bobbing"),
    ("fire_sequence", "distance >> 3", "distance >> 4", "nine groups"),
    ("fire_flame_cycle", "++ticks >= 9", "++ticks >= 8", "flame cycle"),
    ("fire_platforms", "MOVE(1, 0, 800, 3,", "MOVE(1, 0, 800, 4,", "switch platforms"),
    ("fire_scan", ">= scene_trigger[i].y - scene_trigger[i].height", "> scene_trigger[i].y - scene_trigger[i].height",
     "trigger scan"),
    ("fire_contact", "centerDamage = 14", "centerDamage = 15", "flames against the player"),
    ("fire_player_walls", "nearest = 28000", "nearest = 100", "rods against the player"),
    ("geometry_height", "d >>= 6", "d >>= 5", "motion"),
]
KINDS = "LOG WAIT EXIT RANDOM SPREAD PAN TOP BOTTOM LEFT RIGHT CELL ARENA CONSTANT PLAY UPDATE DAMAGE CLONE".split()
# image(rom, names) builds the memory that every scenario starts from and
# scenarios(guest, names) the inputs. halves lists source forms that read one
# half of a word: (unit, original, form for a little-endian host).
Stage = namedtuple("Stage", "scope units services mutants sensitive image scenarios halves", defaults=((),))


def phys(address):
    return address & 0x1FFFFFFF


def symbols(scope):
    """Data and code labels visible to one bank, with their N64 addresses."""
    table = {}
    for path in ("config/symbols.ld", f"config/{scope}.ld"):
        for name, value in re.findall(r"^(\w+) = (0x[0-9A-Fa-f]+);", Path(path).read_text(), re.M):
            table[name] = int(value, 16)
    code = {}
    for r in rows("config/functions.tsv"):
        if r["scope"] in ("global", scope):
            table[r["name"]] = int(r["start"], 16)
            code[int(r["start"], 16)] = r["name"]
    return table, code


class Guest:
    """The ROM side. Address space, stock tables and service models."""

    def __init__(self, rom=None, image=None):
        self.cpu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
        self.cpu.mem_map(0, SIZE)
        if image is None:
            self.cpu.mem_write(0x400, rom[0x1000:0xB4FC0])
        else:
            self.cpu.mem_write(0, image)

    def image(self):
        return bytes(self.cpu.mem_read(0, SIZE))

    def get(self, address, size=4):
        return int.from_bytes(self.cpu.mem_read(phys(address), size), "big")

    def put(self, address, value, size=4):
        self.cpu.mem_write(phys(address), (value & (1 << 8 * size) - 1).to_bytes(size, "big"))

    def reg(self, register, value=None):
        if value is not None:
            self.cpu.reg_write(register, value & 0xFFFFFFFF)
        return self.cpu.reg_read(register) & 0xFFFFFFFF


def fire_image(rom, names):
    """Link stock files 36 and 3A the way the resident parser does, without rendering data."""
    g = Guest(rom)
    g.cpu.mem_write(phys(0x802ECE30), payload(rom, "9D"))
    scene, data = 0x80420000, payload(rom, "3A")
    g.cpu.mem_write(phys(scene), data)
    offset, base = 4, []
    for stride in (60, 184, 184, 60):
        count, = struct.unpack_from(">I", data, offset)
        base.append((count, scene + offset + 4))
        offset += 4 + count * stride
    require([c for c, _ in base] == [56, 36, 3, 102], "Fire scene counts")
    for name, (_, address) in zip(("scene_blocks", "scene_floors", "moving_records", "scene_trigger"), base):
        g.put(names[name], address)
    g.put(names["scene_trigger_count"], 102)
    g.put(names["moving_record_count"], 3)
    objects, data = 0x80440000, payload(rom, "36")
    g.cpu.mem_write(phys(objects), data)
    count, = struct.unpack_from(">I", data, 4)
    g.put(names["scene_objects"], objects + 0x18)
    frames, index = objects + 0x18 + count * 0x48, 0
    for i in range(count):
        record = objects + 0x18 + i * 0x48
        frame_count = g.get(record + 0x3A, 2)
        if frame_count:
            g.put(record + 0x3C, frames + 32 * index)
            index += frame_count
    require(index == 62, "Fire scene frames")
    g.put(CURRENT_ADDRESS, SELF)
    g.put(names["g_player_controller"], PLAYER)
    g.put(names["player_actor"], FIGHTER)
    g.put(PLAYER + 0x654, 120, 2)
    return g.image()


def script(*events):
    """Flatten nested lists of (tick, address, size, value) and put them in tick order."""
    def flat(event):
        return [part for item in event for part in flat(item)] if isinstance(event, list) else [event]

    return sorted(flat(list(events)), key=lambda p: p[0])


def walk(path, ticks):
    """Piecewise linear player movement through (x, y) points in world units."""
    out, legs = [], len(path) - 1
    for t in range(ticks):
        k = min(t * legs // ticks, legs - 1)
        part, span = t * legs - k * ticks, ticks
        for offset, a, b in ((0x2C, path[k][0], path[k + 1][0]), (0x30, path[k][1], path[k + 1][1])):
            out.append((t, FIGHTER + offset, 4, (a * 256 * (span - part) + b * 256 * part) // span))
    return out


def fire_scenarios(g, names):
    n = names
    arg = lambda i: SELF + 0x6F4 + 4 * i  # noqa: E731
    out = {}

    def add(name, entry, ticks, *events):
        out[name] = n[entry], ticks, script(*events)

    for i, (floor, step) in enumerate(((15, -4), (31, 4), (16, -4))):
        words = (floor, n[f"fire_bob_offset_{i}"], n[f"fire_bobbing_objects_{i}"], step, 0x24 + i, i)
        start = (-0x4FE, -0x1FE, -0x4FE)[i]
        add(f"bobbing platform {i}", "fire_run_bobbing_platform", 420,
            [(0, arg(k), 4, w) for k, w in enumerate(words)], (0, n[f"fire_bob_offset_{i}"], 4, start),
            walk([(26000, 0), (29000, 0)], 420))
    route = [(-642, -124), (9474, -484), (13000, -124), (20421, 852), (26000, 900), (34049, -124),
             (42474, -120), (44099, -612), (48464, -400)]
    objects = controller_actor(n)
    add("trigger scan, player route", "fire_scan_scene_triggers", 900, objects, walk(route, 900))
    # Visit the middle of every stock trigger, which reaches each event and window subtype.
    visits, awards = [], n["stage_awards"]
    for i in range(102):
        t = g.get(n["scene_trigger"]) + 60 * i
        x, y, z, width, height = (struct.unpack(">i", g.cpu.mem_read(phys(t) + 4 * k, 4))[0] for k in range(5))
        for k in range(3):
            visits += [(3 * i + k, FIGHTER + 0x2C, 4, x * 256), (3 * i + k, FIGHTER + 0x30, 4, (y - height // 2) * 256),
                       (3 * i + k, FIGHTER + 0x34, 4, z * 256)]
    add("trigger scan, every trigger", "fire_scan_scene_triggers", 306, objects, visits, (0, awards, 4, 7))
    add("jet and rod objects", "fire_animate_jets_and_rods", 200)
    jets = []
    for t, trigger in enumerate((13, 14, 23, 27, 30, 32, 35, 39, 42)):
        row = g.get(n["scene_trigger"]) + 60 * trigger
        jets += [(400 * t, n["fire_jet_count"], 2, g.get(row + 0x1C))]
        jets += [(400 * t, n["fire_jet_triggers"] + 2 * k, 2, g.get(row + 0x20 + 4 * k)) for k in range(4)]
        jets += [(400 * t + 340, n["fire_jet_count"], 2, 0)]
    # The sequence clears the count on entry, so the first group starts at tick 1.
    jets = [(max(t, 1), *rest) for t, *rest in jets]
    add("flame jets, all nine groups", "fire_run_paired_effect_sequence", 3600, jets, walk(route, 3600))
    add("four-row flame cycle", "fire_cycle_trigger_effects", 600,
        (3, n["fire_flame_cycle_enabled"], 2, 1), (400, n["fire_flame_cycle_enabled"], 2, 0),
        (450, n["fire_flame_cycle_enabled"], 2, 1))
    requests = [n[f"fire_switch_request_{i}"] for i in range(3)]
    add("switch platforms", "fire_run_switch_platforms", 60, (0, arg(0), 4, n["fire_platform_lists"]),
        lists(g, n, "fire_platform_lists", 3),
        [(t, requests[i], 4, v) for t, i, v in ((2, 0, 1), (8, 0, 0), (12, 1, 1), (18, 1, 0), (22, 2, 1), (30, 2, 0))])
    add("switch platforms, boss route", "fire_run_switch_platforms", 60, (0, arg(0), 4, n["fire_platform_lists"]),
        lists(g, n, "fire_platform_lists", 3), (0, n["fire_boss_route"], 4, 1))
    add("exit gate", "fire_launch_award_motion", 20, (0, arg(0), 4, n["fire_gate_lists"]),
        lists(g, n, "fire_gate_lists", 1), (5, n["fire_gate_request"], 4, 1))
    for i in range(3):
        row = n["fire_platform_lists"] + 12 * i
        add(f"platform {i} geometry", "geometry_group_follow_offset", 120,
            [(0, arg(3 + k), 4, g.get(row + 4 * k)) for k in range(3)],
            [(t, arg(1), 4, 5 * min(t, 120 - t)) for t in range(120)])
        motion = "geometry_offset_decrease_increase" if i == 2 else "geometry_offset_increase_decrease"
        low, high, step = ((0, 640, 5), (0, 800, 4), (-400, 0, 1))[i]
        add(f"platform {i} motion", motion, 1000, (0, arg(0), 4, TARGET), (0, arg(1), 4, low), (0, arg(2), 4, high),
            (0, arg(3), 4, step), (0, arg(4), 4, requests[i]), (0, requests[i], 4, 2), (0, n["stage_id"], 4, 5),
            (0, TARGET + 0x704, 4, g.get(row + 4)), walk([(9000, -484), (46000, -129)], 1000))
        add(f"switch lever {i}", f"fire_script_{i}", 40, (0, arg(0), 4, i),
            (12, requests[i], 4, 0), (25, requests[i], 4, 0))
    add("camera hold", "fire_hold_camera_window", 60, (0, arg(0), 4, 30), (0, arg(1), 4, 2433792),
        (0, arg(2), 4, -123904), (0, arg(3), 4, 1), (0, n["view_scale"], 4, 600))
    rods = [(x, -124) for x in (11800, 13700, 33500, 35000)]
    add("spiked rods against the player", "fire_scan_player_walls", 1200, objects, walk(rods, 1200),
        (600, PLAYER + 0x654, 2, 90), (900, PLAYING, 4, 3))
    add("spiked rods, sound already active", "fire_scan_player_walls", 200, objects, walk(rods, 200),
        (0, PLAYING, 4, 3))
    add("spiked rods against an opponent", "fire_scan_opponent_walls", 1200, objects, opponent(walk(rods, 1200)),
        (20, FOUND, 4, OTHER))
    row = g.get(n["scene_trigger"]) + 60 * 39
    group = [(0, n["fire_jet_count"], 2, 3), (0, n["fire_active_jets"], 2, 7),
             (0, n["fire_flame_cycle_enabled"], 2, 1)]
    group += [(0, n["fire_jet_triggers"] + 2 * k, 2, g.get(row + 0x20 + 4 * k)) for k in range(4)]
    group += [(100 * k, n["fire_flame_row"], 2, k % 4) for k in range(12)]
    near = []
    for index in [g.get(row + 0x20 + 4 * k) for k in range(3)] + [g.get(n["fire_flame_rows"] + 6 * k + 2, 2) for k in range(4)]:
        t = g.get(n["scene_trigger"]) + 60 * index
        near += [tuple(struct.unpack(">2i", g.cpu.mem_read(phys(t), 8)))] * 2
    health = [(t, PLAYER + 0x654, 2, 120) for t in range(0, 1200, 90)]
    add("jets and flames against the player", "fire_scan_player_jets", 1200, objects, group, walk(near, 1200), health)
    add("jets and flames against an opponent", "fire_scan_opponent_jets", 1200, objects, group,
        opponent(walk(near, 1200)), (10, FOUND, 4, OTHER), (300, OTHER + 0x6AA, 2, 0x610))
    add("stage setup", "fire_setup_stage_processes", 1, (0, n["player_package"], 4, 0x80460000),
        (0, n["stage_texture_package"], 4, CELLS + 16), (0, CELLS + 16, 4, 1), (0, 0x80460F88, 4, 0x1000),
        (0, 0x80461000, 4, 0x20), (0, 0x80461004, 2, 61), (0, 0x80461006, 2, 32), (0, 0x8046100C, 4, 0x2000),
        (0, 0x80462000, 4, 256))
    return out


def controller_actor(n):
    """Fields the scans read through the player and opponent controllers."""
    return [(0, PLAYER + CONTROLLER_ACTOR, 4, FIGHTER), (0, OTHER + CONTROLLER_ACTOR, 4, ENEMY),
            (0, PLAYER + 0x654, 2, 120), (0, OTHER + 0x654, 2, 120), (0, FIGHTER + 0xD8, 4, 0), (0, ENEMY + 0xD8, 4, 0)]


CONTROLLER_ACTOR = 0x6E0


def opponent(events):
    return [(t, a - FIGHTER + ENEMY, size, value) for t, a, size, value in events]


def lists(g, n, table, count):
    """The parents only read the first floor index of each child."""
    return [(0, CLONE_BASE + 0x800 * i + 0x704, 4, g.get(n[table] + 12 * i + 4)) for i in range(count)]


def accesses(g, stage):
    """Locate each load and store of the compared units.

    Memory hooks are not usable here. In Unicorn 2.1 one that fires in a
    branch delay slot leaves the delay state set, and the first instruction
    at the branch target then executes twice.
    """
    sizes = {0x20: 1, 0x21: 2, 0x23: 4, 0x24: 1, 0x25: 2, 0x28: 1, 0x29: 2, 0x2B: 4, 0x31: 4, 0x39: 4}
    other = {0x1A, 0x1B, 0x22, 0x26, 0x2A, 0x2C, 0x2D, 0x2E, 0x35, 0x37, 0x3D, 0x3F}
    for r in rows("config/functions.tsv"):
        if r["unit"] not in stage.units or r["scope"] not in ("global", stage.scope):
            continue
        for pc in range(int(r["start"], 16), int(r["end"], 16), 4):
            word = g.get(pc)
            opcode = word >> 26
            require(opcode not in other, f"unmodeled access at {pc:08X}")
            if opcode in sizes:
                offset = (word & 0xFFFF) - ((word & 0x8000) << 1)
                yield pc, (word >> 21 & 31, offset, sizes[opcode], opcode in (0x28, 0x29, 0x2B, 0x39))


def clusters(sites, gap=0x1000):
    """Split the site addresses where a hook range would cover other code."""
    parts = [[]]
    for pc in sorted(sites):
        if parts[-1] and pc - parts[-1][-1] > gap:
            parts.append([])
        parts[-1].append(pc)
    return parts


def rom_run(g, stage, entry, limit, pokes, service_by_address, incoming):
    """Execute one entry. Return events, watched writes and access widths."""
    events, widths, writes, mixed = [], {}, {}, set()
    state = {"tick": 0, "poke": 0, "rng": 1, "clones": 0, "arena": ARENA_BASE, "last": {}, "done": False}

    def width(address, size):
        for i in range(size):
            prior = widths.setdefault(address + i, (address, size))
            if prior != (address, size):
                mixed.add((min(prior[0], address), prior[1], size))

    def outside(address):
        return not phys(STACK_LOW) <= address < phys(RETURN) + 16

    def read(address, size):
        address = phys(address)
        if outside(address) and not state["done"]:
            width(address, size)

    def write(address, size):
        address = phys(address)
        if outside(address) and not state["done"]:
            width(address, size)
            writes.setdefault((address, size), None)
            state["last"].setdefault((address, size), g.get(address, size))

    def access(cpu, pc, *_):
        site = sites.get(pc | 0x80000000)
        if site is None:
            return
        base, offset, size, store = site
        (write if store else read)(g.reg(UC_MIPS_REG_0 + base) + offset, size)

    def model_write(address, value, size):
        if outside(phys(address)):
            write(address, size)
        g.put(address, value, size)

    def model_read(address, size=4):
        read(address, size)
        return g.get(address, size)

    def report():
        for key in writes:
            value = g.get(*key)
            if value != state["last"][key]:
                events.append(f"w {key[0] | 0x80000000:08X} {key[1]} {value:X}")
                state["last"][key] = value

    def apply():
        while state["poke"] < len(pokes) and pokes[state["poke"]][0] == state["tick"]:
            _, address, size, value = pokes[state["poke"]]
            width(phys(address), size)
            g.put(address, value, size)
            for (a, s) in writes:
                if a < phys(address) + size and phys(address) < a + s:
                    state["last"][a, s] = g.get(a, s)
            state["poke"] += 1

    def stop(why):
        report()
        events.append(why)
        state["done"] = True
        g.cpu.emu_stop()

    def draw(bound):
        state["rng"] = (state["rng"] * 1103515245 + 12345) & 0xFFFFFFFF
        return (state["rng"] >> 16 & 0x7FFF) % bound if bound else 0

    def service(cpu, pc, *_):
        if state["done"]:
            return
        address = pc | 0x80000000
        kind, shape, constant = service_by_address[address]
        a = [g.reg(r) for r in (UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2, UC_MIPS_REG_A3)]
        a += [g.get(g.reg(UC_MIPS_REG_SP) + 16), g.get(g.reg(UC_MIPS_REG_SP) + 20)]
        line = f"c {address:08X}" + "".join(
            f" {v & 0xFFFF if s == 'h' else v:X}" for s, v in zip(shape, a) if s != "p")
        signed = a[0] - (1 << 32) if a[0] >> 31 else a[0]
        result = 0
        if kind == "RANDOM":
            result = draw(a[0])
        elif kind == "SPREAD":
            result = draw(2 * a[0] + 1) - a[0]
        elif kind == "PAN":
            result = signed >> 4 & 127
        elif kind in ("TOP", "BOTTOM"):
            result = model_read(a[0] + 0x30) + (0x100 if kind == "BOTTOM" else -0x6000)
        elif kind in ("LEFT", "RIGHT"):
            result = model_read(a[0] + 0x2C) + (0x1400 if kind == "RIGHT" else -0x1400)
        elif kind == "CELL":
            result = model_read(constant)
        elif kind == "ARENA":
            result = state["arena"]
            state["arena"] += 0x4000
        elif kind == "CONSTANT":
            result = constant
        elif kind == "PLAY":
            for offset, size, value in ((0, 4, 11), (4, 1, 100), (5, 1, a[2])):
                model_write(a[3] + offset, value, size)
        elif kind == "UPDATE":
            line += " : " + " ".join(f"{model_read(a[1] + o, s):X}" for o, s in ((0, 4), (4, 1), (5, 1)))
        elif kind == "DAMAGE":
            amount, health = model_read(a[1], 2), model_read(a[0] + 0x654, 2)
            line += f" : {amount:X}"
            health = max(0, health - amount)
            model_write(a[0] + 0x654, health, 2)
            result = 0 if health else 0x8000
        elif kind == "CLONE":
            current = model_read(CURRENT_ADDRESS)
            line += "".join(f" {model_read(current + 0x6F4 + 4 * i):X}" for i in range(10))
            result = CLONE_BASE + 0x800 * state["clones"]
            state["clones"] += 1
        events.append(line)
        if kind == "EXIT":
            return stop("exit")
        if kind == "WAIT":
            report()
            state["tick"] += 1
            if state["tick"] >= limit:
                return stop("limit")
            apply()
        g.reg(UC_MIPS_REG_V0, result)

    # Each modeled entry becomes jr ra. The hook on it supplies the result.
    # The image for the host was taken before this change.
    for address in service_by_address:
        g.put(address, 0x03E00008)
        g.put(address + 4, 0)
    sites = dict(accesses(g, stage))
    hooks = [g.cpu.hook_add(UC_HOOK_CODE, access, begin=min(part), end=max(part)) for part in clusters(sites)]
    hooks += [g.cpu.hook_add(UC_HOOK_CODE, service, begin=a, end=a) for a in service_by_address]
    hooks.append(g.cpu.hook_add(UC_HOOK_CODE, lambda *_: stop("return"), begin=RETURN, end=RETURN))
    apply()
    g.reg(UC_MIPS_REG_SP, STACK)
    g.reg(UC_MIPS_REG_RA, RETURN)
    for i, value in enumerate(incoming[0]):
        g.reg(UC_MIPS_REG_S0 + i, value)
    g.cpu.mem_write(phys(STACK_LOW), bytes([incoming[1]]) * (STACK - STACK_LOW))
    try:
        g.cpu.emu_start(entry, 0xFFFFFFFF, count=30_000_000)
    except UcError as error:
        # Unicorn may finish the current block after a stop request.
        if not state["done"]:
            raise SystemExit(f"ROM fault at {g.reg(UC_MIPS_REG_PC):08X} after {events[-3:]}: {error}") from error
    for hook in hooks:
        g.cpu.hook_del(hook)
    require(events[-1] in ("exit", "limit", "return"), "ROM instruction limit")
    return events, writes, widths, mixed


def explicit_inputs(text):
    """Replace the reviewed captures by calls that supply the incoming state once."""
    def number(name, before):
        """Two functions of one unit may bind the same name. Use the nearest declaration above."""
        return [int(m[3]) for m in REGISTER.finditer(text, 0, before) if m[2] == name][-1]

    def once(statement):
        return "{ static int taken; if (!taken) { taken = 1; " + statement + " } }"

    text = TAKE.sub(lambda m: once(f"{m[1]} = overlay_host_register({number(m[1], m.start()) - 16});"), text)
    text = REGISTER.sub(r"\1 \2", text)
    text = TAKE_STACK.sub(lambda m: once(f"overlay_host_stack(&{m[1]}, sizeof({m[1]}));"), text)
    text = KEEP.sub("", text)
    require("__asm__" not in text, "unreviewed assembly")
    return ("extern unsigned overlay_host_register(int);\nextern void overlay_host_stack(void *, unsigned);\n" + text
            if "overlay_host_" in text else text)


def host_build(stage, names, code, folder, cc, opt, mutant=None):
    """Compile production units and link their data references at N64 addresses."""
    objects, wanted, defined = [], set(), set()
    for unit in stage.units:
        path, text = folder / f"{unit}.o", source(unit)
        original = changed = text.read_text()
        if mutant and mutant[0] == unit and mutant[2]:
            require(changed.count(mutant[1]) == 1, ("mutant site", mutant))
            changed = changed.replace(mutant[1], mutant[2])
        for where, old, new in stage.halves:
            if where == unit and mutant != (unit, old, None):
                require(changed.count(old) == 1, ("half-word site", old))
                changed = changed.replace(old, new)
        changed = explicit_inputs(changed)
        if changed != original:
            text = folder / f"{unit}.c"
            text.write_text(changed)
        subprocess.run([cc, *FLAGS, opt, "-c", str(text), "-o", str(path)], check=True)
        for line in subprocess.run(["nm", str(path)], check=True, capture_output=True, text=True).stdout.splitlines():
            (wanted if line.split()[-2] == "U" else defined).add(line.split()[-1])
        objects.append(str(path))
    missing = sorted(wanted - defined - {"overlay_host_register", "overlay_host_stack", "memset"})
    # A unit shared by several stages refers to names of banks that are not loaded here.
    other = [name for name in missing if name not in names]
    missing = [name for name in missing if name in names]
    # Two names of one routine: link the extra name to the listed one.
    alias = {name: code[names[name]] for name in missing if names[name] in code and code[names[name]] != name}
    data = [name for name in missing if names[name] not in code and name not in stage.services]
    stubs = sorted({alias.get(name, name) for name in missing} - defined - set(data))
    model = {name: stage.services.get(name, ("LOG", "")) for name in stubs}
    lines = ["#ifndef OVERLAY_HOST_H", "#define OVERLAY_HOST_H",
             "enum { " + ", ".join(KINDS) + " };",
             "typedef struct { unsigned address; int kind; const char *shape; unsigned argument; } Service;",
             "typedef struct { unsigned address; void (*host)(void); } Function;",
             "extern int overlay_host_call(int, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned);",
             f"#define CURRENT_ADDRESS {CURRENT_ADDRESS:#x}u", f"#define ARENA_BASE {ARENA_BASE:#x}u",
             f"#define CLONE_BASE {CLONE_BASE:#x}u", "static const Service services[] = {"]
    for name, spec in model.items():
        constant = spec[2] if len(spec) > 2 else 0
        lines.append(f'    {{ {names[name]:#x}u, {spec[0]}, "{spec[1]}", {constant:#x}u }}, /* {name} */')
    lines.append("};")
    for i, name in enumerate(model):
        lines.append(f"int {name}(unsigned a, unsigned b, unsigned c, unsigned d, unsigned e, unsigned f)"
                     f" {{ return overlay_host_call({i}, a, b, c, d, e, f); }}")
    functions = [name for name in [*sorted(defined), *model] if name in names]
    lines += [f"extern void {name}(void);" for name in sorted(defined) if name in names]
    lines.append("static const Function functions[] = {")
    lines += [f"    {{ {names[name]:#x}u, (void (*)(void)){name} }}," for name in functions]
    lines += ["};", f"#define FUNCTION_COUNT {len(functions)}", "#endif", ""]
    (folder / "overlay_host.h").write_text("\n".join(lines))
    program = folder / "overlay_host"
    subprocess.run([cc, "-m32", "-O1", "-w", "-no-pie", "-fno-pic", "-fwrapv", "-fno-strict-aliasing",
                    f"-I{folder}", str(FIXTURE / "overlay_host.c"), *objects, "-o", str(program),
                    *[f"-Wl,--defsym={name}={names[name]:#x}" for name in data],
                    *[f"-Wl,--defsym={name}={target}" for name, target in alias.items()],
                    *[f"-Wl,--defsym={name}=0" for name in other]], check=True)
    services = {names[name]: (*spec, 0)[:3] for name, spec in model.items()}
    return program, services, len(data)


def host_run(program, folder, image, entry, limit, pokes, writes, widths, incoming):
    swapped = bytearray(image)
    for address, size in set(widths.values()):
        swapped[address:address + size] = image[address:address + size][::-1]
    (folder / "image").write_bytes(swapped)
    words = [entry, limit, len(writes), len(pokes), *incoming[0], incoming[1]]
    for address, size in writes:
        words += [address | 0x80000000, size]
    for tick, address, size, value in pokes:
        words += [tick, address, size, value & 0xFFFFFFFF]
    (folder / "script").write_bytes(struct.pack(f"<{len(words)}I", *words))
    done = subprocess.run([str(program), str(folder / "image"), str(folder / "script")],
                          capture_output=True, text=True, timeout=120)
    return done.returncode, done.stdout.splitlines()


def run_scenario(job):
    label, name, folder, services, incoming, host_incoming = job
    stage = stage_record(label)
    image = (Path(folder) / "stock").read_bytes()
    folder = Path(tempfile.mkdtemp(dir=folder))
    program = folder.parent / "overlay_host"
    names, _ = symbols(stage.scope)
    g = Guest(image=image)
    entry, limit, pokes = stage.scenarios(g, names)[name]
    events, writes, widths, mixed = rom_run(g, stage, entry, limit, pokes, services, incoming)
    status, got = host_run(program, folder, image, entry, limit, pokes, writes, widths, host_incoming)
    a, b = normalized(events), normalized(got)
    at = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
    return dict(scenario=name, entry=f"{entry:08X}", end=events[-1], equal=status == 0 and a == b, status=status,
                waits=sum(line.startswith("c 80028794") for line in events),
                calls=sum(line[0] == "c" for line in events), writes=sum(line[0] == "w" for line in events),
                mixed=sorted(f"{m[0] | 0x80000000:08X}:{m[1]}/{m[2]}" for m in mixed),
                difference=None if a == b else [a[max(0, at - 3):at + 3], b[max(0, at - 3):at + 3]])


def stage_record(label):
    return FIRE if label == "fire" else import_module(f"overlay_host_{label}").STAGE


def compare(rom_path, only=None, cc="clang", opt="-O1", mutant=None, incoming=ZERO, host_incoming=None, label="fire"):
    rom = read_rom(rom_path)
    stage = stage_record(label)
    names, code = symbols(stage.scope)
    with tempfile.TemporaryDirectory() as tmp, Pool() as pool:
        image = stage.image(rom, names)
        (Path(tmp) / "stock").write_bytes(image)
        _, services, data = host_build(stage, names, code, Path(tmp), cc, opt, mutant)
        cases = [name for name in stage.scenarios(Guest(image=image), names) if not only or only in name]
        return pool.map(run_scenario, [(label, name, tmp, services, incoming, host_incoming or incoming)
                                       for name in cases], chunksize=1), data


def normalized(lines):
    """Writes between two calls have no order in a state comparison."""
    result, group = [], []
    for line in lines:
        if line.startswith("w "):
            group.append(line)
        else:
            result += sorted(group) + [line]
            group = []
    return result + sorted(group)


FIRE = Stage("overlay_fire", UNITS, SERVICES, MUTANTS, SENSITIVE, fire_image, fire_scenarios)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    parser.add_argument("--stage", default="fire", choices=["fire", "temple"])
    parser.add_argument("--scenario")
    parser.add_argument("--cc", default="clang")
    parser.add_argument("--opt", default="-O1")
    parser.add_argument("--json", type=Path)
    parser.add_argument("--mutants", action="store_true")
    args = parser.parse_args()
    current = stage_record(args.stage)
    if args.mutants:
        for unit, old, new, where in current.mutants:
            found, _ = compare(args.rom, where, args.cc, args.opt, (unit, old, new), label=args.stage)
            require(any(not r["equal"] for r in found), ("mutant not noticed", unit, new))
            print(f"noticed {unit}: {new or old}")
        found, _ = compare(args.rom, None, args.cc, args.opt, incoming=SEEDED, host_incoming=ZERO,
                           label=args.stage)
        lost = {r["scenario"] for r in found if not r["equal"]}
        wanted = {r["scenario"] for r in found if any(part in r["scenario"] for part in current.sensitive)}
        require(lost == wanted, ("incoming state", lost ^ wanted))
        print(f"noticed zero instead of the incoming state in {len(lost)} scenarios")
        raise SystemExit
    report = []
    for label, incoming in (("zero", ZERO), ("seeded", SEEDED)):
        part, linked = compare(args.rom, args.scenario, args.cc, args.opt, incoming=incoming, label=args.stage)
        report += [dict(r, incoming=label) for r in part]
    for r in report:
        print(f"{'same' if r['equal'] else 'DIFF'}  {r['scenario']:38} {r['incoming']:6} waits {r['waits']:5} calls {r['calls']:6} "
              f"writes {r['writes']:7} {r['end']}")
        if r["mixed"]:
            print("      mixed widths", " ".join(r["mixed"]))
        if r["difference"]:
            print("      rom ", *r["difference"][0], sep="\n        ")
            print("      host", *r["difference"][1], sep="\n        ")
    if args.json:
        args.json.write_text(json.dumps(report, indent=1) + "\n")
    require(all(r["equal"] for r in report), "host and ROM differ")
    print(f"{len(report) // 2} scenarios agree with zero and with seeded incoming state. "
          f"{len(current.units)} production units, {linked} data symbols at N64 addresses.")
