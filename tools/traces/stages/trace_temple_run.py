"""Play the stock Temple stage with a recorded pad tape and list what happens.

The tape is input only: one row per held button set, with the number of frame
steps. It was found by an automatic player on this lab, not recorded from a
person or a console. The checked table is the reference: when each gate,
retry point, fight, lock and stage change happens on the original code.

    python3 tools/run_trace.py temple_run ROM [--check | --write]

About 60 s for the whole stage.
"""
import argparse
from pathlib import Path

from layout import read_rom, require
from traces.stages.temple_lab import Temple

FOLDER = Path("docs/campaigns/sigma/sigma5")
TAPE, EVENTS = FOLDER / "temple-tape.tsv", FOLDER / "temple-run.tsv"
BUTTONS = ((0x2000, "right"), (0x8000, "left"), (0x1000, "up"), (0x4000, "down"), (1, "turn"), (2, "use"), (4, "run"),
           (8, "block"), (0x10, "high punch"), (0x20, "high kick"), (0x40, "low kick"), (0x80, "low punch"))
COLUMNS = {0x137: "column 1", 0x138: "column 2", 0x139: "column 3", 0x13A: "column 4"}
CAPTION = {"selector": "retry point", "lock": "input lock", "gates": "gates opened, bit mask", "finish": "finish state",
           "lives": "lives", "stage": "stage"}


def encode(pads):
    lines, last = ["steps\tpad\theld"], None
    runs = []
    for pad in pads:
        if pad == last:
            runs[-1][0] += 1
        else:
            runs.append([1, pad])
            last = pad
    lines += [f"{n}\t{pad:04X}\t{'+'.join(b for bit, b in BUTTONS if pad & bit) or '-'}" for n, pad in runs]
    return "\n".join(lines) + "\n"


def decode_tape(text):
    return [int(pad, 16) for line in text.splitlines()[1:] for n, pad, _ in [line.split("\t")] for _ in range(int(n))]


class Recorder:
    """Compare the stage before and after every frame step."""

    def __init__(self, stage):
        self.stage, self.rows = stage, []
        self.state = stage.stage_state()
        self.fighters, self.columns, self.action = {}, {}, None

    def add(self, what, detail, player):
        where = (player["x"], player["y"], player["health"]) if player else ("-",) * 3
        self.rows.append((self.stage.steps, what, detail, *where))

    def step(self, pad):
        stage = self.stage
        stage.step(pad)
        player, state = stage.player_state(), stage.stage_state()
        for key, value in state.items():
            if value != self.state[key]:
                self.add(CAPTION[key], f"{self.state[key]} to {value}", player)
        self.state = state
        seen = {}
        for slot, kind, x, y, health, action in stage.enemies():
            seen[slot] = kind, health
            before = self.fighters.get(slot)
            if before and before[0] != kind:
                self.add("enemy changes kind", f"slot {slot - 2}, {before[0]:X} to {kind:X}, {health} health", player)
            elif before is None:
                self.add("enemy appears", f"slot {slot - 2}, kind {kind:X}, {health} health at {x}, {y}", player)
            elif before[1] > 0 >= health:
                self.add("enemy defeated", f"slot {slot - 2}, kind {kind:X}, at {x}, {y}", player)
        self.fighters = seen
        if player:
            for index, name in COLUMNS.items():
                y = stage.object_y(index)
                last, falling = self.columns.get(index, (y, False))
                if y - last >= 16 and not falling:
                    self.add(f"{name} falls", f"object {index:X}", player)
                self.columns[index] = y, y > last or falling and y == last
            if player["action"] != self.action and player["action"] in (0x502, 0x30D, 0x30C, 0x310, 0x311, 0x312):
                self.add("player action", f"{player['action']:X}", player)
            self.action = player["action"]


def play(rom, pads, **options):
    stage = Temple(rom, **options)
    record = Recorder(stage)
    for pad in pads:
        record.step(pad)
    return stage, record


def table(record):
    return "\n".join(["step\tevent\tdetail\tplayer_x\tplayer_y\thealth"] +
                     ["\t".join(map(str, row)) for row in record.rows]) + "\n"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    lab, log = play(read_rom(args.rom), decode_tape(TAPE.read_text()))
    text = table(log)
    if args.write:
        EVENTS.write_text(text)
    elif args.check:
        require(text == EVENTS.read_text(), "the run differs from temple-run.tsv")
        print(f"The stock stage repeats all {len(log.rows)} events in {lab.steps} frame steps.")
    else:
        print(text, end="")
