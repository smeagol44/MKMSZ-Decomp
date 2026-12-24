"""Independent AZP1 vectors, optionally compared with a local MKMSZR checkout."""
import argparse
import hashlib
from pathlib import Path
import struct
import subprocess
import sys

# Synthetic graph only. Locations and item copies have distinct indices.
VECTORS = [
    ("0000000000000000", 85, 1, 0,
     "b998e38a1f000d8b97339fa78ab376b94c1215b807d200c5a1d9a017efd0dba1"),
    ("0000000000000001", 85, 2, 7,
     "cc0bed2d7da7f4be89d050e7bcccadb5972e55926925317c5985d5c08867d8bb"),
    ("FEDCBA9876543210", 92, 3, 9,
     "a6dac28639777a4b854ece50c4784aa3bae5f4f5ebb59229c64cd78880267a86"),
    ("FFFFFFFFFFFFFFFF", 92, 0, 0,
     "4bf902884179df49174e6fb9a8053904a8a25f42eb283418da5a7757af52cb1e"),
]


def sample(n, powers):
    needs = [0 if i < 40 else (1 << (1 + i % 5)) - 1 for i in range(n)]
    rewards = [(i+1, 1 << i, 0) if i < 5 else
               (6, 0, 1) if powers and i < 14 else (7, 0, 0) for i in range(n)]
    return needs, rewards, 31


def reference(gg, n, powers):
    locations = gg.GLOBAL_LOCATIONS if n == 85 else gg.LOCATIONS_WITH_COMPLETIONS
    pool = gg.build_global_logical_pool(powers_as_pickups=powers, stage_completions=n == 92)
    tokens = sorted(gg.ALL_PROGRESSION_TOKENS)
    keys = sorted({item.key for item in pool})
    needs = [sum(1 << tokens.index(t) for t in loc.requirements) for loc in locations]
    rewards = [(keys.index(i.key), (1 << tokens.index(i.progression_token)) if i.progression_token else 0,
                int(i.key == "power-upgrade")) for i in pool]
    return needs, rewards, (1 << len(tokens)) - 1


def candidate(seed, n, attempt):
    order = list(range(n))
    prefix = (b"MKMSZR:PICKUPS:GLOBAL:V2\0" if n == 85 else b"MKMSZR:PICKUPS:GLOBAL:V3\0")
    for counter, i in enumerate(reversed(range(1, n))):
        block = prefix + seed.encode() + b"\0" + struct.pack(">II", attempt, counter)
        j = int.from_bytes(hashlib.sha256(block).digest()[:8], "big") % (i+1)
        order[i], order[j] = order[j], order[i]
    return order


def check(exe, vector, gg):
    seed, n, flags, required, golden = vector
    powers = bool(flags & 2)
    needs, items, mask = reference(gg, n, powers) if gg else sample(n, powers)
    goal = 0 if flags & 1 else mask
    for attempt in range(10000):
        order = candidate(seed, n, attempt)
        missing = set(range(n))
        have = upgrades = passes = 0
        while sphere := {i for i in missing if needs[i] & ~have == 0}:
            passes += 1
            missing -= sphere
            for i in sphere:
                _, token, power = items[order[i]]
                have |= token
                upgrades += power
        accept = (not (flags & 1 and missing) and upgrades >= required and not goal & ~have)
        if gg:
            ref = gg.candidate_permutation(seed, attempt, stage_completions=n == 92)
            result = gg.solve_reachability(ref, powers_as_pickups=powers)
            policy = gg.build_completion_policy(f"all_{n}" if flags & 1 else "game_beatable", required)
            if (tuple(order) != ref or result.reached_locations != set(range(n)) - missing or
                    result.passes != passes or upgrades != result.power_upgrades or
                    gg.completion_satisfied(result, policy) != accept):
                raise ValueError("reference graph disagrees")
        if accept:
            break
    else:
        raise ValueError("retry ceiling")

    data = struct.pack(">4s4BII16sH", b"AZP1", 2 if n == 85 else 3, flags, required,
                       0, goal, attempt, seed.encode(), n)
    data += b"".join(struct.pack(">HIHHIB", i, needs[i], j, *items[j]) for i, j in enumerate(order))
    digest = hashlib.sha256(data).hexdigest()
    source = f"{n} {flags} {required} {goal} {seed}\n"
    source += "".join(f"{a} {b} {c} {d}\n" for a, (b,c,d) in zip(needs, items))
    run = subprocess.run([exe], input=source, text=True, capture_output=True, timeout=20)
    expected = [digest, str(attempt), str(passes), str(n - len(missing)), str(upgrades),
                str(have), *map(str, order)]
    if run.returncode or run.stdout.split() != expected:
        raise ValueError(f"{seed} C mismatch: {run.stderr} {run.stdout[:100]}")
    print(seed, n, attempt, digest)
    if not gg and digest != golden:
        raise ValueError("golden placement changed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--randomizer", type=Path, help="trusted local reference checkout")
    args = parser.parse_args()
    module = None
    if args.randomizer:
        sys.path.insert(0, str(args.randomizer / "src"))
        import mkmszr.global_generation as module
    for case in VECTORS:
        check(args.executable.resolve(), case, module)
