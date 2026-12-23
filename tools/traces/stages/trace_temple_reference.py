"""Measure Temple's retry points, columns, enemy waves, boss finish and difficulty on the original code.

Each scenario starts the stage from its loader at one retry point. Where a
scenario changes state by hand, its name says so: `placed` moves the player,
`forced` changes a fighter's health or removes a fighter. Those rows show what
the code does from that state, not that play reaches it.

    python3 tools/run_trace.py temple_reference ROM [--check | --write]

About 40 s on four cores.
"""
import argparse
from multiprocessing import Pool
from pathlib import Path

from layout import read_rom, require
from traces.combat.fight_lab import PLAYER, PLAYER_ACTOR
from traces.stages.temple_lab import TRIGGERS, Temple
from traces.stages.trace_temple_run import TAPE, Recorder, decode_tape

TABLE = Path("docs/campaigns/sigma/sigma5/temple-reference.tsv")
COUNT = 4                                                       # halfword in a SLOTS row, fighters alive
RIGHT, LEFT, UP, DOWN, USE, RUN, HIGH_PUNCH, HIGH_KICK = 0x2000, 0x8000, 0x1000, 0x4000, 2, 4, 0x10, 0x20
INVENTORY, ACTORS = 0x800A600C, 0x80111C98
SLOTS, FLOOR_ON, BLOCK_ON, BLOCKS, PICKUPS = 0x801AE720, 0x801AE580, 0x800C2458, 0x802E729C, 0x802F188C


def place(stage, x, y):
    """Move the standing player, with the saved position the contact code compares."""
    actor = stage.get(PLAYER_ACTOR)
    for offset, value in ((0x2C, x), (0x38, x), (0x30, y), (0x3C, y)):
        stage.put(actor + offset, value << 8)


def settle(stage, steps):
    for _ in range(steps):
        stage.step()


def off(stage, base, count):
    return ",".join(str(i) for i in range(count) if not stage.get(base + i, 1)) or "none"


def retry(rom, selector):
    stage, rows, last = Temple(rom, selector), [], None
    for _ in range(300 if selector == 0 else 60):
        stage.step()
        player, state = stage.player_state(), stage.stage_state()
        lock = state["lock"]
        if player and lock != last:
            rows.append((stage.steps, "control taken" if lock else "control given", player["x"], player["y"],
                         f"facing {'left' if player['left'] else 'right'}, retry point {state['selector']}, gate mask {state['gates']}"))
            last = lock
    player = stage.player_state()
    slots = [stage.get(SLOTS + 8 * i, 2, True) for i in range(9)]
    rows.append((stage.steps, "enemy slots", player["x"], player["y"],
                 "used up: " + (",".join(str(i) for i, n in enumerate(slots) if n == 0) or "none")))
    rows.append((stage.steps, "collision off", player["x"], player["y"],
                 f"floors {off(stage, FLOOR_ON, 10)}; walls {off(stage, BLOCK_ON, 26)}"))
    return rows


def death(rom):
    """No hand-made state: a new game, hold right and run into column 3, then wait for the retry."""
    stage = Temple(rom)
    record = Recorder(stage)
    for i in range(640):
        record.step(RIGHT | RUN if 246 <= i < 500 else 0)
    return [(step, what, x, y, f"{detail}, health {health}") for step, what, detail, x, y, health in record.rows
            if what != "input lock"] + [(stage.files[-1][0], "scene files loaded again", "-", "-",
                                         " ".join(name for step, name, _ in stage.files if step == stage.files[-1][0]))]


def column(rom, difficulty):
    stage, rows = Temple(rom, 1, difficulty), []
    settle(stage, 60)
    health = stage.player_state()["health"]
    records = {stage.get(c + 0x6F4) for c in stage.controllers() if stage.get(c + 0x6F8) == PICKUPS}
    place(stage, -2570, 0)
    heights, start = [], stage.steps
    for i in range(240):
        stage.step()
        y = stage.object_y(0x139)
        heights.append((stage.steps - start, y))
        if i == 40:
            place(stage, -3000, 0)
    loss = health - stage.player_state()["health"]
    rows.append((0, "edge damage", -2570, 0, f"{loss} health"))
    rows.append((0, "pickup records", "-", "-", ",".join(map(str, sorted(records))) or "none"))
    if difficulty == 2:
        # One row for every change of speed.
        rows += [(step, "column 3 height", "-", y, f"{after - y:+} each step") for i, (step, y) in enumerate(heights[:-1])
                 for after in [heights[i + 1][1]] if not i or after - y != y - heights[i - 1][1]]
    return rows


def waves(rom):
    """Stand still in the upper lane. Remove each fighter 30 steps after it appears, as a column does."""
    stage, rows = Temple(rom, 1), []
    settle(stage, 60)
    stage.put(0x802C1140, 1, 2)                                  # as if gate 1 were open
    place(stage, -5400, 0)
    seen, ages = set(), {}
    for _ in range(1000):
        stage.step()
        present = {c for c in stage.controllers() if 2 <= stage.get(c + 0x6D8, 2) <= 5}
        for controller in sorted(present - seen):
            actor = stage.get(controller + 0x6E0)
            rows.append((stage.steps - 60, "enemy appears", stage.get(actor + 0x2C, signed=True) >> 8,
                         stage.get(actor + 0x30, signed=True) >> 8, f"command slot {stage.get(actor + 0xF8, 2)}"))
            ages[controller] = stage.steps
        seen = present
        for controller in present:
            if stage.steps - ages[controller] == 30:
                counter = SLOTS + 8 * stage.get(stage.get(controller + 0x6E0) + 0xF8, 2) + COUNT
                stage.put(counter, stage.get(counter, 2) - 1, 2)
                stage.call(0x80063B74, controller)
                rows.append((stage.steps - 60, "enemy removed", "-", "-", "-"))
                seen = seen - {controller}
    return rows


def boss(rom, finish):
    stage = Temple(rom, 3)
    settle(stage, 60)
    fighter = next(c for c in stage.controllers() if stage.get(c + 0x6D8, 2) == 2)
    stage.put(fighter + 0x654, 1, 2)
    blocks, rows, last = stage.get(BLOCKS), [], None

    def step(pad=0):
        nonlocal last
        stage.step(pad)
        state, player = stage.stage_state(), stage.player_state()
        key = (state["finish"], state["selector"], stage.get(BLOCK_ON + 5, 1), player["action"] == 0x10E)
        if key != last:
            wall = [stage.get(blocks + 300 + 4 * i, signed=True) for i in (0, 1, 3, 4)]
            rows.append((stage.steps - 60, "boss state", player["x"], player["y"],
                         f"finish {key[0]}, retry point {key[1]}, wall 5 {'on' if key[2] else 'off'} at {wall}, "
                         f"wall 21 height {stage.get(blocks + 21 * 60 + 16)}, boss at {next(stage.enemies())[2]}"
                         + (", scripted uppercut" if key[3] else "")))
            last = key

    for pad in [LEFT | RUN] * 14 + [HIGH_KICK] + [0] * 30:
        step(pad)
    if finish:
        while abs(stage.player_state()["x"] - next(stage.enemies())[2]) < 150:
            step(RIGHT)
        for pad in [0] * 8 + [LEFT, 0, DOWN, 0, LEFT, 0, HIGH_PUNCH]:
            step(pad)
    for _ in range(330):
        step()
    return rows


def awards(rom):
    """Pick up the three records that only difficulty 0 enables."""
    stage, rows = Temple(rom, 1, 0), []
    settle(stage, 60)
    for x, y in ((-2822, 0), (1340, 0), (-7589, 1806)):
        place(stage, x - 50, y)
        before = [stage.get(INVENTORY + 4 * i) for i in range(10)]
        for pad in [0] * 3 + [USE] * 3 + [0] * 40:
            stage.step(pad)
        after = [stage.get(INVENTORY + 4 * i) for i in range(10)]
        rows.append((stage.steps - 60, "item taken", x, y, "item " + (",".join(str(b) for a, b in zip(before, after) if a != b) or "none")))
    return rows


def leave_bar(rom):
    """No hand-made state: the tape up to the bar, then up and left instead of right."""
    stage = Temple(rom)
    for pad in decode_tape(TAPE.read_text())[:1412]:
        stage.step(pad)
    rows, active = [], None
    trigger = stage.get(TRIGGERS) + 60 * 13 + 0x14
    for i in range(60):
        stage.step(UP | LEFT if i < 3 else 0)
        player, state = stage.player_state(), (stage.get(trigger), stage.player_state()["action"])
        if state != active:
            rows.append((stage.steps - 1412, "bar state", player["x"], player["y"],
                         f"action {state[1]:X}, bar trigger {'on' if state[0] else 'off'}, retry point {stage.stage_state()['selector']}"))
            active = state
    return rows


def exit_view(rom):
    """Put the player in the open shaft and back on the lower floor. Follow the actor that marks the exit."""
    stage, rows, last = Temple(rom, 5), [], None
    settle(stage, 60)
    for i in range(240):
        if i in (5, 125):
            place(stage, *((-3456, -800) if i == 5 else (-5377, 1923)))
        stage.step()
        node, shown = stage.get(ACTORS), False
        while node:
            shown |= stage.get(node + 0x2C, signed=True) == -0xD8000 and stage.get(node + 0x30, signed=True) == -0xE6F50
            node = stage.get(node)
        if shown != last:
            player = stage.player_state()
            rows.append((stage.steps - 60, "exit actor", player["x"], player["y"], "shown" if shown else "absent"))
            last = shown
    return rows


SCENARIOS = {**{f"retry point {i}": (retry, i) for i in range(6)}, "crushed and retried": (death,),
             **{f"placed at column 3, difficulty {i}": (column, i) for i in (2, 0, 1, 3, 4)},
             "placed at slot 1, forced removals": (waves,),
             "placed at the difficulty 0 items": (awards,), "leaves the bar": (leave_bar,), "placed in the shaft": (exit_view,),
             "forced boss defeat": (boss, False), "forced boss defeat, scripted uppercut": (boss, True)}


def run(job):
    name, rom = job
    call, *args = SCENARIOS[name]
    return name, call(rom, *args)


def measure(rom, names=tuple(SCENARIOS)):
    with Pool(min(4, len(names))) as pool:
        return dict(pool.map(run, [(name, rom) for name in names], chunksize=1))


def table(results):
    return "\n".join(["scenario\tstep\tevent\tx\ty\tdetail"] +
                     ["\t".join(map(str, (name, *row))) for name, rows in results.items() for row in rows]) + "\n"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    text = table(measure(read_rom(args.rom)))
    if args.write:
        TABLE.write_text(text)
    elif args.check:
        require(text == TABLE.read_text(), "the measurements differ from temple-reference.tsv")
        print(f"All {len(SCENARIOS)} scenarios repeat temple-reference.tsv.")
    else:
        print(text, end="")
