"""Private differential. Supply the original image and a built stage_trace."""
import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from layout import read_rom
from traces.stages.trace_temple_run import COLUMNS, EVENTS, TAPE, Recorder, Temple, decode_tape, table


def snapshot(m):
    p = m.player_state()
    sample = [m.steps, *m.stage_state().values()]
    sample.extend([p[key] for key in ("action", "x", "y", "health")] if p else [0] * 4)
    sample.extend(m.object_y(i) if p else 0 for i in COLUMNS)
    for enemy in m.enemies():
        sample.extend(enemy)
    return sample


def compare(native, rom, retry=0):
    args = [native, rom, str(retry)]
    actual = subprocess.check_output(args, text=True).splitlines()
    stage = Temple(read_rom(rom), selector=retry)
    record = Recorder(stage)
    pads = decode_tape((ROOT / TAPE).read_text())
    if retry:
        pads = [0] * 180 + [0x8004] * 120 + [0x1010] * 60 + [0] * 60
    if len(actual) != len(pads):
        raise ValueError(f"{len(actual)} native samples for {len(pads)} steps")
    for line, pad in zip(actual, pads):
        record.step(pad)
        expected = snapshot(stage)
        if [int(v) for v in line.split()] != expected:
            raise ValueError(f"step {stage.steps} expected {expected}, native {line}")
    if not retry and table(record) != (ROOT / EVENTS).read_text():
        raise ValueError("Reference event table changed")
    print(f"selector {retry}: {stage.steps} identical samples, {len(record.rows)} events")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native", type=Path)
    parser.add_argument("rom", type=Path)
    parser.add_argument("--retries", action="store_true")
    opts = parser.parse_args()
    for selector in range(6 if opts.retries else 1):
        compare(opts.native, opts.rom, selector)
