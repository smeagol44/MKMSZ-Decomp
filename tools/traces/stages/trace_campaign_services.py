"""Return each service that the stage lab replaces to the original code, one at a time.

The Temple tape is played for a number of steps with one service in its
original form and compared with the usual lab after every step: the player,
the experience, the retry point, every opponent and the random state. A
service that leaves all of them alone does not decide anything on this route.
A service that stops the machine needs hardware the lab does not have.

    tools/run_trace.py campaign_services ROM [--steps N] [--check | --write]
"""
import argparse
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

from layout import read_rom, require, rows
from traces.combat.fight_lab import SERVICES
from traces.stages import trace_temple_run
from traces.stages.stage_lab import EXPERIENCE, SOUND_REQUESTS, TEXTURE_GROUPS, Stage
from traces.stages.temple_lab import SELECTOR, SILENT, STOCK

TABLE = Path("docs/campaigns/sigma/sigma6/campaign-services.tsv")
RANDOM = (0x802E823A, 2), (0x800B7574, 4), (0x800C11A4, 4)
STEPS = 1000


def state(stage):
    """What a player could notice, then the random state."""
    return (stage.player_state(), stage.get(EXPERIENCE), stage.get(SELECTOR, 2), tuple(stage.enemies())), \
        tuple(stage.get(address, size) for address, size in RANDOM)


def play(rom, steps, stock=None):
    """`stock` is an address to run in its original form, or "sound" for all sound requests."""
    stage, seen = Stage(rom, 0, stock_sound=stock == "sound"), []
    if isinstance(stock, int):
        stage.on(stock, lambda: None)
    for pad in trace_temple_run.decode_tape(trace_temple_run.TAPE.read_text())[:steps]:
        try:
            stage.step(pad)
        except ValueError as error:
            return seen, str(error)
        seen.append(state(stage))
    return seen, None


def job(arguments):
    return play(*arguments)


def table(rom, steps):
    names = {int(r["start"], 16): r["name"] for r in rows("config/functions.tsv") if r["scope"] == "global"}
    single = sorted((set(SERVICES) | set(SILENT)) - set(STOCK) - {TEXTURE_GROUPS})
    with ProcessPoolExecutor(4) as pool:
        (base, stopped), *results = pool.map(job, [(rom, steps, stock) for stock in (None, "sound", *single)])
    require(stopped is None and len(base) == steps, "the usual lab must play every step")
    lines = [f"service\tname\tsteps\tfirst_game_change\tfirst_random_change\tstop"]
    for stock, (seen, stopped) in zip(("sound", *single), results):
        game, draws = (next((str(i + 1) for i, pair in enumerate(zip(base, seen)) if pair[0][part] != pair[1][part]),
                            "-") for part in (0, 1))
        title = (f"{SOUND_REQUESTS[0]:08X}", "all sound requests") if stock == "sound" else (f"{stock:08X}", names.get(stock, "outside the C sources"))
        lines.append("\t".join((*title, str(len(seen)), game, draws, stopped or "-")))
    return "\n".join(lines) + "\n"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    parser.add_argument("--steps", type=int, default=STEPS)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    text = table(read_rom(args.rom), args.steps)
    if args.write:
        TABLE.write_text(text)
    elif args.check:
        require(text == TABLE.read_text(), f"the services differ from {TABLE.name}")
        print(f"The replaced services repeat {len(text.splitlines()) - 1} rows.")
    else:
        print(text, end="")
