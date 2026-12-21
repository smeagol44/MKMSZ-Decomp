"""Instrument private cached-interpreter builds and replay stock controller routes.

Use a clean local libretro/mupen64plus-libretro-nx checkout at
8623e490a8773fcb6c10f424cebbdb0ac44e88ea. No downloads, save states,
RAM edits, ROM changes, source-tree changes or retained memory images.
"""
import argparse
from collections import Counter
from hashlib import sha256
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from engine_contracts import POOL, STRIDE, Probe, phys
from layout import require, read_rom
from selector_contract import (direct, COUNT, ENTRY, MAP_LEN, MAPS, MAP_POST,
                               MAP_A, MAP_B, PLAYER, OTHER, REQUEST, VECTOR)
from traces.stages.trace_stage_lifetime import route, password, FIRE, EAST, A, NORTH, SOUTH, C_LEFT, C_RIGHT

TOOLS = Path(__file__).resolve().parent


def insert(path, anchor, extra, before=False):
    src = path.read_text()
    require(src.count(anchor) == 1, (path, "anchor", anchor))
    path.write_text(src.replace(anchor, extra + anchor if before else anchor + extra))


def instrument(core):
    device = core / "mupen64plus-core/src/device"
    cpu = device / "r4300/r4300_core.c"
    require(sha256(cpu.read_bytes()).hexdigest() ==
            "9c93c1db00545cad1d6be7c356d15c4f6c86fa207641f89eede27585b7e367e9",
            "check the emulator revision")
    insert(cpu, "#include <time.h>", '\n#include "trace_selector.h"')
    shutil.copy(TOOLS / "trace_selector.h", cpu.parent)
    insert(cpu, "address & ~UINT32_C(3), value);", "\n    az_read(r4300, address, *value);")
    insert(cpu, "address & ~UINT32_C(3), value, mask);", "\n    az_store(r4300, address, mask);")
    insert(cpu, "address + 4, (uint32_t) value, (uint32_t) mask      );",
           "\n    az_store(r4300, address, mask >> 32);\n    az_store(r4300, address + 4, mask);")
    for name, anchor, args in (
        ("pi/pi_controller.c", "post_framebuffer_write(", "1, dram_addr, length"),
        ("si/si_controller.c", "else if (si->dma_dir == SI_DMA_READ) {", "2, dram_addr, 64"),
        ("rsp/rsp_core.c", "if (dramaddr <= 0x800000)", "3, dramaddr - length, length"),
    ):
        path = device / "rcp" / name
        extra = f"{{extern void az_dma(unsigned,unsigned,unsigned); az_dma({args});}}\n    "
        insert(path, anchor, extra, before=not name.startswith("si/"))


def compile_core(core, jobs):
    subprocess.run(["make", f"-j{jobs}", "GIT_VERSION=local", "HAVE_THR_AL=1", "HAVE_PARALLEL_RSP=1"],
                   cwd=core, check=True, stdout=subprocess.DEVNULL)
    harness = core / "selector.cpp"
    shutil.copy(TOOLS / "trace_stage_lifetime.cpp", harness)
    insert(harness, 'options{', '\n    {"mupen64plus-cpucore", "cached_interpreter"},')
    exe = core / "selector"
    subprocess.run(["g++", "-std=c++17", "-O2", "-I", core / "libretro-common/include",
                    harness, core / "mupen64plus_next_libretro.so", "-o", exe], check=True)
    return exe


# Stage IDs and passwords from src/n64/resident/ui/password_screen.c. Use ordinary title inputs.
PASSWORDS = {"wind": "THWMSB", "prison": "RGTKCS", "bridge": "QFTLWN", "fortress": "XJKNZT",
             "fire": FIRE}
CASES = ("temple", "water", "earth", *PASSWORDS)
STAGES = {0: "temple", 1: "wind", 2: "water", 3: "earth", 4: "prison",
          5: "fire", 8: "bridge", 9: "fortress"}


def inputs(case):
    if case in PASSWORDS:
        yield 1000, 0
        yield from password(PASSWORDS[case])
    else:
        for n, buttons, *_ in route(case):
            yield n, buttons
    if case in ("water", "earth"):
        return
    if case == "fire":
        yield 2700, EAST
        return
    for key in (A, 2, 0x800, 0x400, C_LEFT, C_RIGHT, NORTH | EAST, SOUTH, EAST,
                NORTH | EAST, 0x800, 0x400, C_LEFT, *([EAST] * 7)):
        yield 20, key
        yield 20, 0


def check(case, output, stock, writers):
    """Compare the last observed store with the operand on each actual load."""
    events, stores, slots = Counter(), Counter(), Counter()
    pending, maps, sides = {}, {}, {}
    stages, players = [], []
    posted = slot = None
    depth = 0
    for line in output.splitlines():
        if not line.startswith(b"az "):
            continue
        _, name, *fields = line.decode().split()
        args = [int(v, 16) for v in fields]
        events[name] += 1
        if name == "init":
            require(args == [1, 0, 0], ("need cached interpreter, empty maps", args))
        elif name == "action502":
            record, hp = args
            require((record | 0x80000000) == sides[0], line)
            if not hp:
                events["zero_hp_502"] += 1
        elif name == "transfer":
            events[{1: "pi", 2: "si", 3: "sp"}[args[0]]] += 1
        elif name == "depth":
            depth = args[0]
            require(depth < 0x628, line)
        elif name == "w":
            pc, addr, mask, value, stage, ra = args
            addr |= 0x80000000
            if addr in (MAP_A, MAP_B):
                side = int(addr == MAP_B)
                require(pc == (0x8002B070, 0x8002B080)[side] and value in MAPS and
                        mask == 0xFFFFFFFF, line)
                maps[side] = value
                events[f"set{side}"] += 1
            elif addr in (PLAYER, OTHER):
                side = int(addr == OTHER)
                require(mask == 0xFFFFFFFF and (not value or value in pending), line)
                sides[side] = value
                if not side and value:
                    stages.append(STAGES[stage])
                    players.append(value)
            else:
                # Fail if any table byte was written, including through a copy.
                require(POOL <= addr < POOL + 65*STRIDE, line)
                off = (addr - POOL) % STRIDE
                c = addr - off
                if off == 8:
                    require(c in pending and value == ENTRY, line)
                    if pc == 0x80032CE8:
                        events[f"install_{stage}_{ra-8:08X}"] += 1
                    elif pc >= 0x802ECE30:
                        events[f"restart_{stage}_{pc:08X}"] += 1
                    continue
                require(off == REQUEST and mask == 0xFFFF0000, line)
                scope = "global" if pc < 0x802ECE30 else "overlay_" + STAGES[stage]
                allowed = writers[scope, pc]
                value >>= 16
                require(value < COUNT and (pc == 0x80028378 or c in pending), line)
                if pc == MAP_POST:
                    require((c, value) == posted and value != 0, line)
                    posted = None
                else:
                    require(value in allowed, line)
                stores[scope, pc] += 1
                pending[c] = value
        elif name == "map":
            side, key, src, c, physical, value = args
            require(key < MAP_LEN and src == maps[side] + key*2 and c == sides[side]
                    and physical == (phys(src) & ~3) and value == stock.get(src, 2), line)
            posted = c, value
            events[f"history_side_{side}"] += 1
        elif name == "entry":
            addr, value, gate, held = args
            c = (addr | 0x80000000) - REQUEST
            require(slot is None and value == pending[c] and c == sides[0], line)
            if gate or held:
                events["gate" if gate else "held"] += 1
                events["nonzero_bypass"] += int(value != 0)
            else:
                slot = c, value
        elif name == "slot":
            addr, dest = args
            require(slot is not None, line)
            c, key = slot
            require(addr == phys(VECTOR) + 4*key and dest == stock.get(VECTOR + 4*key)
                    and pending[c] == 0, line)
            slots[key] += 1
            slot = None
        else:
            raise ValueError(line)  # Includes overlapping DMA and invalid restored SP.
    expected = {"water": ["water", "water"], "earth": ["earth", "fire"],
                "fire": ["fire", "fire"]}.get(case, [case])
    if case == "fire":
        require(events["zero_hp_502"], "Fire reload after zero HP")
    require(len(players) == len(set(players)), "expected distinct player records after reload")
    require(stages == expected and events["init"] == 1 and events["pi"] and depth and
            events["map"] and events["slot"] and slot is None and
            events["slot"] == stores["global", 0x80028F94], (case, stages, events))
    print(case, stages, [hex(c) for c in players], f"depth {depth:#x}", "slots", dict(slots), flush=True)
    return events, stores, slots


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("source", type=Path, help="local Mupen64Plus-Next source tree")
    parser.add_argument("--case", action="append", choices=CASES)
    parser.add_argument("-j", type=int, default=2)
    args = parser.parse_args()
    path = args.rom.resolve()
    rom = read_rom(path)
    stock = Probe(rom)
    writers = direct(rom)
    totals = Counter(), Counter(), Counter()
    with TemporaryDirectory() as tmp:
        core = shutil.copytree(args.source, Path(tmp) / "core",
                               ignore=shutil.ignore_patterns(".git", "*.o", "*.so"))
        instrument(core)
        exe = compile_core(core, args.j)
        for case in args.case or CASES:
            commands = "".join(f"{n} {buttons} 0\n" for n, buttons in inputs(case))
            with TemporaryDirectory() as cwd:
                result = subprocess.run([exe, path, "1", "stock"], input=commands.encode(), cwd=cwd,
                                        stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, check=True)
            for total, count in zip(totals, check(case, result.stderr, stock, writers)):
                total.update(count)
    events, stores, slots = totals
    print("events", dict(events))
    print("writers", {f"{scope} {pc:08X}": n for (scope, pc), n in stores.items()})
    print("slots", dict(slots))


if __name__ == "__main__":
    main()
