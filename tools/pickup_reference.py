"""Read-only ROM input. Run a continuous stock manager in isolated Unicorn RAM."""

import argparse
from hashlib import sha256
from pathlib import Path
import struct
import tempfile

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import (
    UC_MIPS_REG_A0, UC_MIPS_REG_GP, UC_MIPS_REG_PC, UC_MIPS_REG_RA, UC_MIPS_REG_SP,
    UC_MIPS_REG_V0,
)

from behavior import EMPTY, Machine, RETURN
from layout import BASE, DELTA, layout, read_rom, require, rows
from pickup_replay import ROOT, difference, encode, forecast, key, save
from pickups import locations
from traces.inventory.trace_pickups import ACTOR, BANK, CTRL, GP, HERO, INPUT, PLAYER, RECORD

ACTORS = (ACTOR, ACTOR + 0x118)
# Scope, first zero-based ordinal and expected family. The two guest function
# pointers themselves always come from the stock records, via the manager.
FAMILIES = {
    "bridge": (0, "bridge_icon_award"),
    "wind": (6, "wind_type8_award"),
    "temple": (4, "temple_type8_award"),
}


def select(rom, stage):
    first, name = FAMILIES[stage]
    scope = "overlay_" + stage
    items = [r for r in locations(rom)
             if r["scope"] == scope and r["index"] in (first, first + 1)]
    require([r["index"] for r in items] == [first, first + 1], "missing records")
    for r in items:
        r["words"] = struct.unpack_from(">iii9I", rom, r["offset"])
        require(r["owner"] == scope and r["name"] == name and r["status"] == "match",
                "callback owner or status")
        require(r["words"][7:9] == (32, 32), "fixture dimensions")
        if stage == "bridge":
            require(r["kind"] == 0 and r["category"] == "ordinary"
                    and r["parameter"] & 0x8000, "hidden icon")
        else:
            require(r["kind"] == 8 and r["category"] == "conditional"
                    and r["parameter"] < 3, "extended-count path")
    a, b = (r["words"] for r in items)
    require(abs(a[0] - b[0]) > 0x10000 and a[3] == b[3] and a[1] > b[1],
            "expected isolated contacts and equal-layer sort")
    require(a[6] == b[6], "unexpected callback family")
    require(items[0]["stage"] == {"bridge": 8, "wind": 1, "temple": 0}[stage],
            "stage identity")
    require(len({a[5] & ~0x8000, b[5] & ~0x8000}) == 2, "ambiguous pair")
    return items


def run(rom, items, used, limit=100000):
    item = items[0]
    stage, callback = item["stage"], item["callback"]
    machine = Machine(rom[0x1000:0xB4FC0], False)
    cpu = machine.cpu
    text = next(r for r in layout()[0] if r.name == item["scope"])
    require(text.vma == BASE and BASE <= callback < BASE + text.end - text.start,
            "wrong overlay")
    cpu.mem_write(BASE & 0x3FFFFF, rom[text.start:text.end])

    def put(addr, value, width=4):
        mask = (1 << (8 * width)) - 1
        cpu.mem_write(addr & 0x3FFFFF, (value & mask).to_bytes(width, "big"))

    def get(addr, width=4):
        return int.from_bytes(cpu.mem_read(addr & 0x3FFFFF, width), "big")

    def members(head):
        mask = order = 0
        p = get(head)
        while p:
            bit = 1 << ACTORS.index(p)
            require(not mask & bit, "actor list cycle")
            mask |= bit
            order = order * 10 + bit
            p = get(p)
        return order

    cpu.reg_write(UC_MIPS_REG_GP, GP)
    cpu.reg_write(UC_MIPS_REG_SP, 0x801C0000)
    cpu.reg_write(UC_MIPS_REG_RA, RETURN)
    for addr, val in (
        (0x802ECE20, CTRL), (0x802C1AC0, PLAYER), (0x802E73DC, HERO),
        (0x802E82B8, BANK), (0x8009A910, stage), (0x80111FC8, -0x6000),
        (0x802C1004, 0x6000), (CTRL + 0x6F4, 2), (CTRL + 0x6F8, RECORD),
        (PLAYER + 0x6E0, HERO), (PLAYER + 0x638, INPUT), (HERO + 0x7C, HERO + 0x108),
        (0x80111C98, 0), (0x802D0E34, 0),
    ):
        put(addr, val)
    put(HERO + 0x10C, 50, 2)
    put(HERO + 0x114, 25, 2)
    put(0x802C18F8, 0, 2)
    put(0x800C2558, 0, 2)
    machine.write(machine.live, [7] * used + [EMPTY] * (10 - used))
    for i, r in enumerate(items):
        cpu.mem_write((RECORD & 0x3FFFFF) + i * 48, rom[r["offset"]:r["offset"] + 48])
        put(BANK + r["selector"] * 4, r["descriptor"] - r["bank"])

    trace = []
    step = 0

    def observe(event, a=0, b=0, c=0):
        def hidden(i):
            return int(bool(get(ACTORS[i] + 0x64) & 0x20))

        snapshot = dict(event=event, step=step, a=a, b=b, c=c,
                        state=get(0x800C2558, 2), action=get(PLAYER + 0x6AA, 2),
                        request=get(PLAYER + 0x6DC, 2), collected_A=get(RECORD + 44),
                        collected_B=get(RECORD + 92), active=members(0x80111C98),
                        free=members(0x802D0E34), hidden_A=hidden(0), hidden_B=hidden(1),
                        phase_A=get(ACTORS[0] + 0x18), phase_B=get(ACTORS[1] + 0x18),
                        script=get(0x800EEB78), selector=get(0x802C18F8, 2))
        for i, value in enumerate(machine.read(machine.live, 10)):
            snapshot[f"slot{i}"] = -1 if value == EMPTY else value
        trace.append(snapshot)

    def external_input():
        # Model just the player process handshake, independent of the native fixture.
        entry = get(PLAYER + 8)
        if entry:
            require(entry == 0x80028F3C and get(PLAYER + 0x6DC, 2) == 0x16, "action")
            put(PLAYER + 8, 0)
        put(PLAYER + 0x6AA, 0x30C if entry else 0x303, 2)
        if step in (0, 6, 9, 12):
            x, y = (items[0]["words"][0] - 0x20000, items[0]["words"][1])
        else:
            x, y = items[int(step < 10)]["words"][:2]
        put(HERO + 0x2C, x)
        put(HERO + 0x30, y)
        put(INPUT, 0 if step == 1 and stage != 8 else 2, 2)
        if step == 2:
            for i in range(2):
                addr = RECORD + i * 48 + 20
                put(addr, get(addr) & ~0x8000)

    created = textures = palettes = 0
    # Each service is intercepted only at its entry. All other executed
    # instructions must belong to one of the declared resident/overlay spans.
    allowed = set()
    real = {"pickup_manager", "actor_list_insert", "actor_list_remove", "actor_right_fixed",
            "actor_left_fixed", "install_action", "inventory_item_count", "inventory_insert",
            "animation_rate_init"}
    for row in rows("config/functions.tsv"):
        if ((row["scope"] == "global" and row["name"] in real) or
                (row["scope"] == item["scope"] and row["name"] == item["name"])):
            allowed.update(range(int(row["start"], 16), int(row["end"], 16), 4))

    def intercept(uc, pc, size, _):
        nonlocal step, created, textures, palettes
        if pc in allowed and pc not in (callback, 0x80075448, 0x80032CD4):
            return
        a, b, c = (uc.reg_read(UC_MIPS_REG_A0 + i) for i in range(3))
        result = 0
        if pc == callback:
            require(uc.reg_read(UC_MIPS_REG_RA) == 0x800393D4, "indirect call site")
            observe(item["name"], ACTORS.index(get(CTRL + 0x6E0)), a, b)
            return
        if pc == 0x80075448:
            observe("insert", a)
            return
        if pc == 0x80032CD4:
            require(a == PLAYER and b == 0x80028F3C and not get(PLAYER + 8), "post")
            observe("install")
            return
        if pc == 0x8001C2B4:
            require((a, b) == (32, 32) and textures < 2, "texture request")
            result = 0x205 + textures
            textures += 1
        elif pc == 0x8001C528:
            require(palettes < 2 and (a, b, c) == (items[palettes]["presentation"] + 4, 256, 0),
                    "palette request")
            result = 0x89 + palettes
            palettes += 1
        elif pc == 0x800281A0:
            require(created < 2 and (a, b, c) == (BANK + 4*items[created]["selector"], 0, BANK)
                    and uc.reg_read(UC_MIPS_REG_A0 + 3) == 1, "actor request")
            result = ACTORS[created]
            put(CTRL + 0x6E0, result)
            created += 1
        elif pc == 0x80035260:
            observe("scan", ACTORS.index(a))
        elif pc == 0x8003174C:
            pass  # animation outside boundary
        elif pc == 0x8001C424:
            observe("texture", a - 0x205)
        elif pc == 0x8001C64C:
            observe("palette", a - 0x89)
        elif pc == 0x8007EF30:
            sound, = struct.unpack_from(">h", rom, 0x800A6CF4 - DELTA + stage * 2)
            require(a == sound, "wrong stage sound")
            observe("full", stage)
        elif pc == 0x80064C18:
            observe("sound", a, b, c)
        elif pc == 0x80028794:
            require(a == 2 and created == palettes == textures == 2, "manager wait")
            observe("wait", a)
            step += 1
            if step == 13:
                uc.emu_stop()
                return
            external_input()
        else:
            raise ValueError(f"outside replay boundary at {pc:08X}")
        uc.reg_write(UC_MIPS_REG_V0, result)
        uc.reg_write(UC_MIPS_REG_PC, uc.reg_read(UC_MIPS_REG_RA))

    external_input()
    cpu.hook_add(UC_HOOK_CODE, intercept)
    cpu.emu_start(0x80038ACC, RETURN, count=limit)
    require(step == 13, f"reference stopped early at step {step}")
    return trace


def compare(rom, predictions, stages):
    """Choose from precommitted synthetic inputs by metadata only."""
    for stage in stages:
        items = select(rom, stage)
        args = tuple(r["parameter"] & ~0x8000 for r in items)
        for used in (8, 9, 10):
            label = key(stage, args, used)
            candidate = predictions[label]
            actual = run(rom, items, used)
            error = difference(candidate, actual)
            require(error is None, f"{label} {error}")
            print(label, len(actual), "observations", sha256(encode(actual)).hexdigest())


def sources():
    files = ("src/n64/resident/mixed/actors.c", "src/n64/resident/inventory/inventory.c", "src/n64/include/inventory.h", "src/n64/multi_scope/awards.c", "src/n64/resident/inventory/manager.c",
             "experiments/pickup/host.c", "tools/pickup_replay.py", "tools/pickup_reference.py",
             "tools/layout.py", "tools/pickups.py", "tools/behavior.py", "tools/traces/inventory/trace_pickups.py",
             "config/pickups.tsv", "config/functions.tsv")
    return sha256(encode({name: sha256((ROOT / name).read_bytes()).hexdigest()
                          for name in files})).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("--cc", default="gcc")
    parser.add_argument("--reserve", action="store_true", help="also compare the Temple pair")
    args = parser.parse_args()
    initial = sources()
    print("Replay inputs", initial, flush=True)
    with tempfile.TemporaryDirectory() as tmp:
        predictions = forecast(Path(tmp), args.cc)
    receipt = save(ROOT / "build/pickup-replay", predictions)
    require(initial == sources(), "replay sources changed during prediction")
    rom = read_rom(args.rom)
    stages = ["bridge", "wind"]
    if args.reserve:
        stages.append("temple")
    compare(rom, predictions, stages)
    require(initial == sources() and receipt.read_bytes() == encode(predictions),
            "inputs changed during verification")


if __name__ == "__main__":
    main()
