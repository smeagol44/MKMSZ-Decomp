"""Private comparisons against the continuous Sigma VI route and a live-RNG prefix."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

# LF-separated campaign.c rows, including all ten inventory slots and each
# active enemy. Recompute independently with --oracle when changing the lab.
TRACES = {
    False: (37376, "24c4b8c0bc901b3f3e9eafca87a7a80b9e64ae64b0797b655aa2db728b999f57"),
    True: (1300, "e02cb545df8098c649fe641c866ff7d8bf1ea42c0fed61931ee5774b0b76d376"),
}


def compare(rom, rows, shared):
    from layout import read_rom
    from traces.stages import trace_campaign_run as lab

    game = lab.Stage(read_rom(rom), 0, skip_menu=False, stock_sound=shared)
    log = lab.Recorder(game)
    for number in lab.STAGES:
        path = ROOT / lab.tape_path(number)
        if not path.exists():
            continue
        for pad in lab.trace_temple_run.decode_tape(path.read_text()):
            log.step(pad)
            player = game.player_state() or {}
            expected = [game.steps, *log.state.values(), game.get(lab.EXPERIENCE)]
            expected.extend(game.get(lab.INVENTORY + 4*i, signed=True) for i in range(10))
            expected.extend(player.get(k, 0) for k in ("action", "x", "y", "health"))
            for enemy in game.enemies():
                expected.extend(enemy)
            actual = rows[game.steps-1]
            if actual != " ".join(map(str, expected)):
                raise SystemExit(f"step {game.steps} expected {expected}, got {actual}")
            if shared and game.steps == len(rows):
                return
        if not shared:
            print(f"{lab.STAGES[number]} through {game.steps}", flush=True)
    if game.steps != len(rows):
        raise SystemExit("incomplete comparison")
    for number, name in lab.STAGES.items():
        path = ROOT / lab.FOLDER / f"{name}-run.tsv"
        if path.exists() and lab.events(log, number) != path.read_text():
            raise SystemExit(f"event table changed for {name}")
    if lab.files(log) != (ROOT / lab.FILES).read_text() or lab.functions(game, log) != (ROOT / lab.FUNCTIONS).read_text():
        raise SystemExit("Sigma VI file or function evidence changed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native")
    parser.add_argument("rom")
    parser.add_argument("--oracle", action="store_true", help="also run Unicorn per step from repository root")
    args = parser.parse_args()
    for shared, (steps, digest) in TRACES.items():
        command = [args.native, args.rom] + (["--shared"] if shared else [])
        text = subprocess.check_output(command, text=True)
        rows = text.splitlines()
        if len(rows) != steps:
            raise SystemExit(f"expected {steps} rows")
        if args.oracle:
            compare(args.rom, rows, shared)
        if hashlib.sha256(text.encode()).hexdigest() != digest:
            raise SystemExit(f"{steps}-step state mismatch, rerun with --oracle")
        print(f"PASS {steps} steps, shared sound RNG {shared}")


if __name__ == "__main__":
    main()
