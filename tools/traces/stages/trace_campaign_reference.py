"""Record how each stock campaign stage starts, retries and hands over.

Every scenario places a state in the lab and then lets the original code run.
The rows show what the code does from that state, not that a player reaches it.

- `entry` starts each stage as the menu between stages does, then sends it to
  each retry point through the original reload process. It lists the files, the
  processes and the player's position at first control.
- `handoff` starts the original transition process in each stage with a chosen
  record of experience, items, lives and awards, declines the save menu and
  compares the record before and after. `next_id` is the stage number with
  which the stage loader is entered. `sampled_id` is the number left at the end
  of that step. They differ for the ending, which gives up its number at once.
  `entries` lists step, routine and number at the dispatcher, the loader and,
  for the ending, the lost-life process that it continues into.
- `retry` starts the original process for a lost life in each stage with two
  lives left. The question to continue after the last life was not run.

    python3 tools/run_trace.py campaign_reference ROM [--check | --write]

About 2 minutes on four cores.
"""
import argparse
from multiprocessing import Pool
from pathlib import Path

from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_A1

from layout import read_rom, require, rows
from traces.combat.fight_lab import CLONE, CURRENT, SENTINEL
from traces.stages.stage_lab import DISPATCH_STAGE, EXPERIENCE, SKIP_MENU, STAGES, Stage
from traces.stages.temple_lab import LIVES, SELECTOR, STAGE
from traces.stages.trace_campaign_run import AWARDS, INVENTORY, INVENTORY_SLOTS

FOLDER = Path("docs/campaigns/sigma/sigma6")
TRANSITION, RELOAD, LIFE_LOST, ARGUMENT = 0x80035FC0, 0x80035F38, 0x80035578, 0x6F4
# The last retry point that each loader and overlay tests for.
SELECTORS = {0: 5, 1: 9, 3: 8, 2: 6, 5: 5, 4: 10, 8: 10, 9: 9}
# What dispatch_stage_loader starts for each stage number.
LOADERS = {0: 0x8000E0E0, 1: 0x8000F004, 3: 0x8000E800, 2: 0x8000F7D0, 5: 0x800108FC, 4: 0x8000FF28, 8: 0x80011780,
           9: 0x8001205C, 11: 0x8000E06C}
RECORD = {"experience": 1234, "lives": 3, "items": (4, 1, 14, 17, 20, 23, 26, 29, 32), "awards": 7}
# Two presses of Down reach "no", and two of Use leave the menu between stages.
DECLINE = [0x4000] * 2 + [0] * 30 + [2] * 2 + [0] * 30 + [2] * 2
FIRST_CONTROL = 400                                              # steps to wait for the player to stand


class Watched(Stage):
    """A stage that lists each process the original code starts."""

    def _start(self, *_):
        self.started = []
        super()._start()
        self.on(CLONE, lambda: self.started.append((self.reg(UC_MIPS_REG_A0) & 0xFFFF, self.reg(UC_MIPS_REG_A1))))

    def until(self, test, limit, pads=()):
        pads = iter(pads)
        for _ in range(limit):
            self.step(next(pads, 0))
            if test():
                return True
        return False


def names(stage):
    scopes = {"global", f"overlay_{STAGES.get(stage)}"}
    return {int(r["start"], 16): r["name"] for r in rows("config/functions.tsv") if r["scope"] in scopes}


def items(lab):
    slots = (lab.get(INVENTORY + 4 * i, signed=True) for i in range(INVENTORY_SLOTS))
    return " ".join(str(item) for item in slots if item != -1) or "-"


def record(lab):
    return {"stage": lab.get(STAGE, signed=True), "selector": lab.get(SELECTOR, 2), "lives": lab.get(LIVES, signed=True),
            "experience": lab.get(EXPERIENCE), "awards": lab.get(AWARDS), "items": items(lab)}


def standing(lab):
    player = lab.player_state()
    return bool(player) and player["action"] == 0x303 and not lab.stage_state()["lock"]


def begin(rom, stage, **options):
    lab = Watched(rom, stage, 0, **options)
    require(lab.until(lambda: standing(lab), FIRST_CONTROL), f"{STAGES[stage]} does not start")
    return lab


def launch(lab, process, slot=0x15, argument=0):
    lab.put(CURRENT, SENTINEL)
    lab.put(SENTINEL + ARGUMENT, argument)
    lab.call(CLONE, slot, process)


def reloaded(lab):
    """The reload removes the player before it creates them again."""
    return lab.until(lambda: not lab.player_state(), FIRST_CONTROL) and lab.until(lambda: standing(lab), FIRST_CONTROL)


def entry(rom, stage, selector):
    lab, start, count = begin(rom, stage), 0, 0
    if selector:
        start, count = lab.steps, len(lab.files)
        lab.started.clear()
        lab.put(SELECTOR, selector, 2)
        launch(lab, RELOAD)
        ready = reloaded(lab)
        lab.started.pop(0)
    else:
        ready = True
    player, state, label = lab.player_state(), record(lab), names(stage)
    where = (player["x"], player["y"]) if player else ("-", "-")
    processes = {}
    for _, address in lab.started:
        name = label.get(address, f"{address:08X}")
        processes[name] = processes.get(name, 0) + 1
    return (STAGES[stage], selector or "start", state["selector"], lab.steps - start if ready else "-", *where,
            state["awards"], " ".join(name for _, name, _ in lab.files[count:]) or "-",
            " ".join(name if n == 1 else f"{name}*{n}" for name, n in processes.items()))


def handoff(rom, stage):
    lab = begin(rom, stage)
    lab.put(SKIP_MENU, 0, 1)
    lab.put(EXPERIENCE, RECORD["experience"])
    lab.put(LIVES, RECORD["lives"])
    lab.put(AWARDS, RECORD["awards"])
    for i in range(INVENTORY_SLOTS):
        lab.put(INVENTORY + 4 * i, RECORD["items"][i] if i < len(RECORD["items"]) else -1)
    before, start, count = record(lab), lab.steps, len(lab.files)
    entries = []
    for address in (DISPATCH_STAGE, LIFE_LOST, *LOADERS.values()):
        lab.on(address, lambda address=address: entries.append(
            (lab.steps - start + 1, address, lab.get(STAGE, signed=True))))
    launch(lab, TRANSITION, argument=1)
    lab.until(lambda: lab.get(STAGE, signed=True) != stage, 200)
    changed = lab.steps - start
    sampled = record(lab)["stage"]
    following = next(number for _, address, number in entries if address in LOADERS.values())
    require(LOADERS[following] in [address for _, address, _ in entries], f"{STAGES[stage]} enters another loader")
    menu = lab.until(lambda: standing(lab) or following not in STAGES, 900, [0] * 40 + DECLINE)
    after = record(lab)
    return (STAGES[stage], stage, STAGES.get(following, "ending"), following, sampled, changed,
            " ".join(f"{step}:{address:08X}:{number}" for step, address, number in entries),
            lab.steps - start if menu and following in STAGES else "-", before["experience"], after["experience"],
            before["lives"], after["lives"], before["items"], after["items"], before["awards"], after["awards"],
            after["selector"], " ".join(name for _, name, _ in lab.files[count:]) or "-")


def retry(rom, stage):
    selector = min(2, SELECTORS[stage])
    lab = begin(rom, stage)
    lab.put(SELECTOR, selector, 2)
    lab.put(EXPERIENCE, RECORD["experience"])
    before, start, count = record(lab), lab.steps, len(lab.files)
    launch(lab, LIFE_LOST, slot=0)
    done = reloaded(lab)
    after, state = record(lab), lab.player_state()
    return (STAGES[stage], lab.steps - start if done else "-", before["lives"], after["lives"],
            before["selector"], after["selector"], before["experience"], after["experience"], before["items"],
            after["items"], state["health"] if state else "-",
            " ".join(name for _, name, _ in lab.files[count:]) or "-")


HEADS = {"entry": "stage\tplaced_selector\tselector\tcontrol_step\tx\ty\tawards\tfiles\tprocesses",
         "handoff": "stage\tid\tnext\tnext_id\tsampled_id\tchange_steps\tentries\tcontrol_steps\texperience"
                    "\tnext_experience\tlives\tnext_lives\titems\tnext_items\tawards\tnext_awards\tnext_selector\tfiles",
         "retry": "stage\tcontrol_steps\tlives\tnext_lives\tretry_point"
                  "\tnext_retry_point\texperience\tnext_experience\titems\tnext_items\thealth\tfiles"}
KINDS = {"entry": entry, "handoff": handoff, "retry": retry}


def job(item):
    kind, rom, *arguments = item
    return KINDS[kind](rom, *arguments)


def tables(rom):
    jobs = {"entry": [("entry", rom, s, n) for s in STAGES for n in range(SELECTORS[s] + 1)],
            "handoff": [("handoff", rom, s) for s in STAGES],
            "retry": [("retry", rom, s) for s in STAGES]}
    with Pool(4) as pool:
        found = {kind: pool.map_async(job, items, 1) for kind, items in jobs.items()}
        return {FOLDER / f"campaign-{kind}.tsv":
                "\n".join([HEADS[kind]] + ["\t".join(map(str, row)) for row in result.get()]) + "\n"
                for kind, result in found.items()}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    found = tables(read_rom(args.rom))
    for path, text in found.items():
        if args.write:
            path.write_text(text)
        elif args.check:
            require(text == path.read_text(), f"{path.name} differs")
        else:
            print(text, end="")
    if args.check:
        print(f"All {sum(text.count(chr(10)) - 1 for text in found.values())} placed scenarios repeat.")
