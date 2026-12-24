#!/usr/bin/env python3
"""Compare the Randomizer's seeds with the MKMSZ-Randomizer, line by line, and
write the digests that the media-free test keeps.

  randomizer_reference.py CHECKOUT/src randomizer_test [--write]
"""
import hashlib
import pathlib
import subprocess
import sys

sys.path.insert(0, sys.argv[1])
from mkmszr.enemy_planner import build_enemy_plan  # noqa: E402
from mkmszr.data.enemies import STAGE_ENEMIES  # noqa: E402
from mkmszr.global_generation import build_completion_policy, build_global_run_plan, solve_reachability  # noqa: E402
from mkmszr.patcher import _pickup_mode_required_count  # noqa: E402
from mkmszr.patches.enemy_randomization import MATERIALIZABLE_PROFILE_KEYS  # noqa: E402
from mkmszr.patches.power_order import POWER_NAMES, build_power_order  # noqa: E402
from mkmszr.patches.required_powers import resolve_required_powers  # noqa: E402

# powers 1, clears 2, beatable 4, shuffled powers 8, enemies 16, then the
# required powers plus one: stock, 0 to 9, by seed.
CASES = [(options, 40) for options in (
    0, 1, 3, 5, 7, 2, 4, 1 | 8 | 16, 31, 1 | 16 | 32 * 1, 1 | 32 * 4, 3 | 32 * 10, 7 | 32 * 6, 1 | 8 | 32 * 11)]


def text(options, number):
    seed = hashlib.sha256(b"seed %d" % number).hexdigest()[:16].upper()
    want = (options >> 5) - 1
    mode = "vanilla" if want < 0 else "seed" if want == 10 else "custom"
    count, xp = resolve_required_powers(mode, want if mode == "custom" else None, seed)
    powers, clears = bool(options & 1), bool(options & 2)
    policy = build_completion_policy(
        "game_beatable" if options & 4 else "all_92" if clears else "all_85",
        _pickup_mode_required_count(count, xp) if powers else 0)
    run = build_global_run_plan(seed, powers_as_pickups=powers, policy=policy, max_attempts=10000,
                                stage_completions=clears)
    order = build_power_order(seed)[0] if options & 8 else POWER_NAMES
    if options & 16:
        plan = build_enemy_plan(seed, allowed_profile_keys=MATERIALIZABLE_PROFILE_KEYS)
        kinds = [a.generated_type for a in plan.assignments]
    else:
        kinds = [r.stock_type for stage in STAGE_ENEMIES for r in stage.records]
    reached = solve_reachability(run.candidate.assignment, powers_as_pickups=powers).reached_locations
    return " ".join(map(str, [
        seed, run.candidate.attempt_index, xp, *(run.rewards[i].key for i in run.candidate.assignment),
        *(int(i in reached) for i in range(len(run.rewards))), *(POWER_NAMES.index(name) for name in order), *kinds])) + "\n"


rows = []
for options, count in CASES:
    mine = subprocess.run([sys.argv[2], "--print", str(options), "0", str(count)], capture_output=True, text=True, check=True).stdout
    theirs = "".join(text(options, i) for i in range(count))
    if mine != theirs:
        for a, b in zip(mine.splitlines(), theirs.splitlines()):
            if a != b:
                sys.exit(f"options {options}\n  here      {a}\n  reference {b}")
    rows.append(f'    {{{options}, 0, {count}, "{hashlib.sha256(theirs.encode()).hexdigest()}"}},\n')
print(f"{sum(c for _, c in CASES)} seeds agree")
if "--write" in sys.argv:
    (pathlib.Path(__file__).parent / "randomizer_known.inc").write_text("".join(rows))
