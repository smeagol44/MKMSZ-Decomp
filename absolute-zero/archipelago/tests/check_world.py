#!/usr/bin/env python3
"""Tests of the world that need an Archipelago checkout with its requirements installed:

  check_world.py <archipelago> [--seeds N] [--first N] [--skip-pack]

It links the world into <archipelago>/worlds, runs its unit tests, compares pack.py with Archipelago's own packer, and fills N
multiworlds with random options: alone, with others of the same game and with other games. Every one has to be beatable, and
every location reachable where the options promise it."""
import argparse
import json
from pathlib import Path
import os
import random
import subprocess
import sys
import tempfile
import zipfile

HERE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(HERE))
import pack  # noqa: E402

# Small ones that need no file of their own.
OTHERS = ['APQuest', 'Clique', 'Hollow Knight', 'VVVVVV', 'Yacht Dice', 'ChecksFinder']


def link(source):
    target = source / 'worlds' / 'mkmsz'
    if target.is_symlink() and target.resolve() == pack.WORLD:
        return
    if target.exists() or target.is_symlink():
        sys.exit(f'{target} is in the way')
    target.symlink_to(pack.WORLD, target_is_directory=True)


def contents(path):
    with zipfile.ZipFile(path) as archive:
        found = {name: archive.read(name).replace(b'\r\n', b'\n') for name in archive.namelist() if not name.endswith('/')}
    return {name: json.loads(data) if name.endswith('archipelago.json') else data for name, data in found.items()}


def compare_packers(source):
    game = pack.manifest()['game']
    subprocess.run([sys.executable, 'Launcher.py', 'Build APWorlds', '--', game, '--skip_open_folder'], cwd=source, check=True,
                   stdout=subprocess.DEVNULL, stdin=subprocess.DEVNULL)
    with tempfile.TemporaryDirectory() as folder:
        mine = Path(folder) / 'mkmsz.apworld'
        pack.pack(mine)
        theirs = contents(source / 'build' / 'apworlds' / 'mkmsz.apworld')
        if contents(mine) != theirs:
            sys.exit(f'the packers differ: {sorted(contents(mine).keys() ^ theirs.keys())}')
    print(f'ok: pack.py and Archipelago\'s packer agree about {len(theirs)} files')


def draw_options(rng, world_type):
    """One YAML's worth of options, each from its whole range."""
    from Options import Choice, OptionCounter, Range
    options = {}
    for name, option in world_type.options_dataclass.type_hints.items():
        if name in {'progression_balancing', 'accessibility'} or world_type.game != pack.manifest()['game']:
            continue
        if issubclass(option, OptionCounter):
            options[name] = {key: rng.randrange(3) for key in option.valid_keys}
        elif issubclass(option, Range):
            options[name] = rng.randint(option.range_start, option.range_end)
        elif issubclass(option, Choice) or set(option.name_lookup) == {0, 1}:
            options[name] = rng.choice(sorted(option.name_lookup))
    options['accessibility'] = rng.choice(['full', 'minimal'])
    return options


def fill(seeds, first):
    from argparse import Namespace
    import worlds  # noqa: F401  first, since the worlds import Fill themselves
    from BaseClasses import CollectionState, MultiWorld, PlandoOptions
    from Fill import distribute_items_restrictive
    from worlds.AutoWorld import AutoWorldRegister, call_all
    game = pack.manifest()['game']
    others = [name for name in OTHERS if name in AutoWorldRegister.world_types]
    counted = {}
    for seed in range(first, first + seeds):
        rng = random.Random(seed)
        party = [game] + [game] * rng.choice([0, 0, 1, 2]) + rng.sample(others, rng.choice([0, 0, 1, 2]))
        multiworld = MultiWorld(len(party))
        multiworld.game = dict(enumerate(party, 1))
        multiworld.player_name = {player: f'Tester{player}' for player in multiworld.game}
        multiworld.set_seed(seed)
        chosen = {player: draw_options(rng, AutoWorldRegister.world_types[name]) for player, name in multiworld.game.items()}
        args = Namespace()
        for name in {name for worlds in party for name in AutoWorldRegister.world_types[worlds].options_dataclass.type_hints}:
            values = {}
            for player, world in multiworld.game.items():
                option = AutoWorldRegister.world_types[world].options_dataclass.type_hints.get(name)
                if option is None:
                    continue
                value = option.from_any(chosen[player].get(name, option.default))
                value.verify(AutoWorldRegister.world_types[world], f'Tester{player}', PlandoOptions.items)
                values[player] = value
            setattr(args, name, values)
        multiworld.set_options(args)
        multiworld.state = CollectionState(multiworld)
        multiworld.plando_options = PlandoOptions.items
        multiworld.precollected_items = {player: [] for player in multiworld.game}
        try:
            for step in ('generate_early', 'create_regions', 'create_items', 'set_rules', 'connect_entrances', 'generate_basic', 'pre_fill'):
                call_all(multiworld, step)
            distribute_items_restrictive(multiworld)
            call_all(multiworld, 'post_fill')
            assert multiworld.can_beat_game(), 'not beatable'
            assert multiworld.fulfills_accessibility(), 'locations out of reach'
            assert not multiworld.get_unfilled_locations(), 'empty places'
            for player, world in multiworld.game.items():
                if world == game:
                    json.dumps(multiworld.worlds[player].fill_slot_data())
        except Exception as problem:
            print(f'seed {seed}: {party} {chosen}', file=sys.stderr)
            raise SystemExit(f'seed {seed} failed: {type(problem).__name__}: {problem}')
        counted[len(party)] = counted.get(len(party), 0) + 1
    print('ok: filled', ', '.join(f'{count} multiworlds of {size}' for size, count in sorted(counted.items())))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('archipelago', type=Path)
    parser.add_argument('--seeds', type=int, default=200)
    parser.add_argument('--first', type=int, default=0)
    parser.add_argument('--skip-pack', action='store_true')
    args = parser.parse_args()
    source = args.archipelago.resolve()
    os.environ['SKIP_REQUIREMENTS_UPDATE'] = '1'
    link(source)
    subprocess.run([sys.executable, '-m', 'pytest', '-q', 'worlds/mkmsz'], cwd=source, check=True)
    if not args.skip_pack:
        compare_packers(source)
    os.chdir(source)
    sys.path.insert(0, str(source))
    sys.argv = sys.argv[:1]
    fill(args.seeds, args.first)


if __name__ == '__main__':
    main()
