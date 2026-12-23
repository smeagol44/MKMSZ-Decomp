"""Play the stock campaign from a new game with one pad tape and list what happens.

The run starts with the Temple tape of temple_run. The later stages continue
in the same machine: the original transition, the menu between stages, the
stage loaders and the player's own experience, items and lives. After the
lab's setup the tape is input alone. A tape row is one held button set and
its number of frame steps. An automatic player found the tapes, so they show
one route each and not how a person plays.

    python3 tools/run_trace.py campaign_run ROM [--stages N] [--check | --write]

Writes one event table per stage, the files each stage loads, and the matched
functions that the translated-block probe sees per stage. A translated block
is not proof that each instruction in it ran. About 20 s per 1,000 steps.
"""
import argparse
from pathlib import Path

import unicorn

from layout import read_rom, require, rows
from traces.combat.fight_lab import PLAYER, STUBS
from traces.stages import temple_lab, trace_temple_run
from traces.stages.stage_lab import EXPERIENCE, MENU, STAGES, Stage, TEXTURE_GROUPS

FOLDER = Path("docs/campaigns/sigma/sigma6")
FILES, FUNCTIONS = FOLDER / "campaign-files.tsv", FOLDER / "campaign-functions.tsv"
AWARDS, INVENTORY, INVENTORY_SLOTS = 0x802C0D54, 0x800A600C, 10
EARTH_BOSS_ACTIVE, EARTH_BOSS = 0x8009A8D8, 0x800C11CC
BUTTONS = (*trace_temple_run.BUTTONS, (0x100, "inventory"))
CAPTION = {"selector": "retry point", "lock": "input lock", "awards": "stage awards, bit mask",
           "finish": "finish state", "lives": "lives", "stage": "stage"}
POSES = {0x502: "defeated", 0x50A: "falls into a pit", 0x610: "frozen"}


def tape_path(stage):
    return trace_temple_run.TAPE if stage == 0 else FOLDER / f"{STAGES[stage]}-tape.tsv"


def encode(pads):
    lines, runs = ["steps\tpad\theld"], []
    for pad in pads:
        if runs and runs[-1][1] == pad:
            runs[-1][0] += 1
        else:
            runs.append([1, pad])
    lines += [f"{n}\t{pad:04X}\t{'+'.join(b for bit, b in BUTTONS if pad & bit) or '-'}" for n, pad in runs]
    return "\n".join(lines) + "\n"


class Recorder:
    """Compare the machine before and after every frame step. Rows are kept by stage."""

    def __init__(self, stage):
        self.stage, self.events, self.files, self.blocks = stage, {0: []}, {0: []}, {0: set()}
        self.current, self.fighters, self.action, self.boss = 0, {}, None, None
        self.state, self.items, self.loaded = self.read_state(), self.read_items(), len(stage.files)
        for step, name, address in stage.files:
            self.files[0].append((step, name, address))
        stage.cpu.hook_add(unicorn.UC_HOOK_EDGE_GENERATED, self._block)

    def _block(self, _cpu, block, _before, _):
        self.blocks[self.current].add((block.pc & 0xFFFFFFFF, block.size))

    def read_state(self):
        stage, state = self.stage, self.stage.stage_state()
        del state["gates"]                                       # a Temple word
        return state | {"awards": stage.get(AWARDS)}

    def read_items(self):
        slots = (self.stage.get(INVENTORY + 4 * i, signed=True) for i in range(INVENTORY_SLOTS))
        return tuple(item for item in slots if item != -1)

    def add(self, what, detail, player):
        where = (player["x"], player["y"], player["health"]) if player else ("-",) * 3
        self.events[self.current].append((self.stage.steps, what, detail, *where, self.stage.get(EXPERIENCE)))

    def step(self, pad):
        stage = self.stage
        stage.step(pad)
        player, state, items = stage.player_state(), self.read_state(), self.read_items()
        for key, value in state.items():
            if value != self.state[key]:
                self.add(CAPTION[key], f"{self.state[key]} to {value}", player)
        if items != self.items:
            self.add("items", f"{list(self.items)} to {list(items)}".replace(",", ""), player)
        seen = {}
        for slot, kind, x, y, health, action in stage.enemies():
            seen[slot] = kind, health
            before = self.fighters.get(slot)
            if before is None:
                self.add("enemy appears", f"slot {slot - 2}, kind {kind:X}, {health} health at {x}, {y}", player)
            elif before[0] != kind:
                self.add("enemy changes kind", f"slot {slot - 2}, {before[0]:X} to {kind:X}, {health} health", player)
            elif before[1] > 0 >= health:
                self.add("enemy defeated", f"slot {slot - 2}, kind {kind:X}, at {x}, {y}", player)
        boss = None
        if state["stage"] == 3 and stage.get(EARTH_BOSS_ACTIVE) == 1:
            boss = stage.get(stage.get(EARTH_BOSS) + 0x654, 2, True)
        if (boss is None) != (self.boss is None):
            self.add("Earth encounter", "ends" if boss is None else f"starts, {boss} health", player)
        self.boss, self.fighters, self.state, self.items = boss, seen, state, items
        action = player["action"] if player else None
        if action != self.action and action in POSES:
            self.add("player", POSES[action], player)
        self.action = action
        for step, name, address in stage.files[self.loaded:]:
            self.files[self.current].append((step, name, address))
        self.loaded = len(stage.files)
        if state["stage"] != self.current:
            self.current = state["stage"]
            for table, empty in ((self.events, []), (self.files, []), (self.blocks, set())):
                table.setdefault(self.current, empty)
            stage.cpu.ctl_flush_tb()                             # translate again, so blocks count per stage


def play(rom, stages):
    lab = Stage(rom, 0, skip_menu=False)
    record = Recorder(lab)
    for stage in stages:
        for pad in trace_temple_run.decode_tape(tape_path(stage).read_text()):
            record.step(pad)
    return lab, record


def events(record, stage):
    return "\n".join(["step\tevent\tdetail\tplayer_x\tplayer_y\thealth\texperience"] +
                     ["\t".join(map(str, row)) for row in record.events[stage]]) + "\n"


def files(record):
    return "\n".join(["stage\tstep\tfile\taddress"] +
                     [f"{STAGES.get(stage, stage)}\t{step}\t{name}\t{address:08X}"
                      for stage, table in record.files.items() for step, name, address in table]) + "\n"


def functions(lab, record):
    words = {stage: {a for start, size in blocks for a in range(start, start + size, 4)}
             for stage, blocks in record.blocks.items()}
    replaced = set(lab.actions) - {temple_lab.DISPATCH, *temple_lab.STOCK, TEXTURE_GROUPS} | set(MENU)
    replaced |= {address for first, last in STUBS for address in range(first, last, 4)}
    stages = list(record.blocks)
    lines = ["scope\tstart\tname\tbytes\t" + "\t".join(STAGES.get(s, str(s)) for s in stages) + "\tlab"]
    for row in sorted(rows("config/functions.tsv"), key=lambda r: (r["scope"], r["start"])):
        scope, start = row["scope"], int(row["start"], 16)
        if row["status"] != "match" or scope != "global" and not scope.startswith("overlay_"):
            continue
        own = set(range(start, int(row["end"], 16), 4))
        seen = [4 * len(own & words[s]) if scope in ("global", f"overlay_{STAGES.get(s)}") else 0 for s in stages]
        if any(seen):
            lines.append("\t".join(map(str, (scope, row["start"], row["name"], 4 * len(own), *seen,
                                             "replaced" if start in replaced else "stock"))))
    return "\n".join(lines) + "\n"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    parser.add_argument("--stages", type=int, help="play only this many stages")
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    order = [stage for stage in STAGES if tape_path(stage).exists()][:args.stages]
    machine, log = play(read_rom(args.rom), order)
    tables = {FOLDER / f"{STAGES[stage]}-run.tsv": events(log, stage) for stage in order}
    if args.stages is None:
        tables |= {FILES: files(log), FUNCTIONS: functions(machine, log)}
    if args.write:
        for path, text in tables.items():
            path.write_text(text)
    elif args.check:
        for path, text in tables.items():
            require(text == path.read_text(), f"the run differs from {path.name}")
        print(f"The stock campaign repeats {sum(map(len, log.events.values()))} events in {machine.steps} frame steps.")
    else:
        print("\n".join(tables.values()), end="")
