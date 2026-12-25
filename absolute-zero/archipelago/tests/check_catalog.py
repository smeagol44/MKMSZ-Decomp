#!/usr/bin/env python3
"""Compare the world's tables with the application's: every place, what lies there, what it needs, and every number that
goes over the network. Needs neither Archipelago nor a compiler."""
import importlib.util
from pathlib import Path
import re
import sys

HERE = Path(__file__).resolve().parents[1]
APP = HERE.parent

spec = importlib.util.spec_from_file_location('mkmsz_data', HERE / 'world/mkmsz/data.py')
data = importlib.util.module_from_spec(spec)
sys.modules[spec.name] = data
spec.loader.exec_module(data)

ORDER = ('POTION FORMULA EYE HERBS HEALTH_URN SHIELD EXTRA_LIFE MANA STRENGTH_URN POWER WIND_CIRCLE WIND_THREE_BARS WIND_TRIANGLE '
         'EARTH_SQUARE EARTH_FOUR_SQUARE EARTH_TRIANGLE WATER_THREE_BARS WATER_TRIANGLE WATER_MOON FIRE_TRIANGLE_DOWN FIRE_TWO_BARS '
         'FIRE_TRIANGLE_UP PRISON_L1 PRISON_L2 PRISON_L3 BRIDGE_OMEGA BRIDGE_RINGS BRIDGE_ARROW CRYSTAL_JATAAKA CRYSTAL_KIA '
         'CRYSTAL_SAREENA').split()


def plain(text):
    """Both sides' names without what only looks different."""
    words = re.findall(r'[a-z0-9]+', text.lower().replace('power upgrade', 'progressive power').replace('squares', 'square'))
    return sorted(w for w in words)


def check(condition, *what):
    if not condition:
        sys.exit('catalog differs: ' + ' '.join(map(str, what)))


def main():
    world = (APP / 'randomizer/world.c').read_text(encoding='utf-8')
    header = (APP / 'randomizer/world.h').read_text(encoding='utf-8')
    enum = re.search(r'typedef enum \{(.*?)REWARDS', header, re.S).group(1)
    enum = re.sub(r'/\*.*?\*/', '', enum, flags=re.S)
    check(re.findall(r'\w+', enum) == ORDER, 'the order of the rewards')

    names = dict(re.findall(r'\[(\w+)\] = \{"[^"]*", "([^"]*)"', world))
    keys = [key for stage in data.KEYS.values() for key in stage]
    items = [data.POTION, data.FORMULA, data.EYE, data.HERBS, data.HEALTH_URN, data.SHIELD, data.EXTRA_LIFE, data.MANA_SPARK,
             data.STRENGTH_URN, data.PROGRESSIVE_POWER, *keys]
    check(len(items) == len(ORDER), 'the number of rewards')
    reward = dict(zip(ORDER, items))
    for symbol, name in reward.items():
        check(plain(names[symbol]) == plain(name), symbol, names[symbol], name)

    stages = re.findall(r'^    \{(\d+), "(\w+)", 0x\w+, 0x\w+, 0x\w+, (\d+), (\d+)\}', world, re.M)
    check([s[1] for s in stages] == list(data.STAGES), 'the stages')
    number = {name: int(n) for n, name, _, _ in stages}
    for _, name, _, count in stages:
        check(int(count) == len(data.STAGES[name]), 'pickups of', name)

    table = re.search(r'places\[PLACES_WITH_CLEARS\] = \{(.*?)\n\};', world, re.S).group(1)
    rows = re.findall(r'\{(\d+), (0x\w+|0), (\w+), ([^}]*)\}', table)
    want = [(stage, spot.stock, spot.needs) for stage, spots in data.STAGES.items() for spot in spots]
    want.append(('Temple', data.HERBS, ()))
    want += [(stage, data.HERBS, data.KEYS.get(stage, ())) for stage in data.CLEARS]
    check(len(rows) == len(want) == 92, 'the number of places')
    for at, ((stage, _, stock, needs), (name, item, keys_needed)) in enumerate(zip(rows, want)):
        check(int(stage) == number[name], 'the stage of place', at)
        check(reward[stock] == item, 'what lies at place', at)
        check({reward[key] for key in re.findall(r'KEY\((\w+)\)', needs)} == set(keys_needed), 'the needs of place', at)

    powers = re.search(r'power_names\[POWERS\] = \{(.*?)\};', (APP / 'randomizer/plan.c').read_text(encoding='utf-8'), re.S).group(1)
    check(tuple(re.findall(r'"([^"]*)"', powers)) == data.POWERS, 'the powers')
    print('ok: 92 places,', len(items), 'rewards and 9 powers are the same in the world and in the application')


if __name__ == '__main__':
    main()
