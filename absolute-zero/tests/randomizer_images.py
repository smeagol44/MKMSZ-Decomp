#!/usr/bin/env python3
"""Private: compare the images that seeds make of the owner's ROM with the ones
that the MKMSZ-Randomizer builds, where both change the same bytes.

  randomizer_images.py CHECKOUT/src randomizer_test ROM [SEEDS]
"""
import hashlib
import pathlib
import subprocess
import sys
import tempfile

sys.path.insert(0, sys.argv[1])
from mkmszr.config import RandomizerConfig  # noqa: E402
from mkmszr.data.enemies import STAGE_ENEMIES  # noqa: E402
from mkmszr.data.pickups import STAGE_PICKUPS  # noqa: E402
from mkmszr.minimap import render  # noqa: E402
from mkmszr.patcher import patch_bytes  # noqa: E402

rom = pathlib.Path(sys.argv[3]).read_bytes()
CASES = (1 | 8 | 16, 16, 1 | 16 | 32 * 11, 1 | 8 | 16 | 32 * 6)
WORDS = [0x3d62c, 0x4b084, 0x4b0f4, 0x4afbc, 0x4aea8, 0x515a0, 0x535c4, 0x3d728, 0x5b5dc, 0x4b2b4,
         *range(0x4b018, 0x4b034, 4), *range(0xa6bb0, 0xa6bd4, 4), *range(0xa78a0, 0xa78c4, 4),
         *range(0xa6ffc, 0xa7010, 4), 0x2eda8, 0x54ce8, 0x57d60, 0x57e2c, 0x63704, 0x63724, 0xc299c, 0xb9330,
         *range(0xb58b8, 0xb58fc, 4), *range(0x1123c, 0x1125c, 4), *range(0xc4e20, 0xc4e40, 4),
         *range(0xb2020, 0xb2030, 4), *range(0xb2098, 0xb20a8, 4), *range(0xb2188, 0xb2198, 4), *range(0xa1c14, 0xa1c20, 4),
         *(r.type_word_rom for s in STAGE_ENEMIES for r in s.records),
         0xcc368, 0xcc36c, 0xcc378, 0xcc37c, 0xcc384, 0xcc3a8, 0xcc428]
# A pickup's own award and its number are ours. Everything else is the same.
for s in STAGE_PICKUPS:
    for r in s.records:
        WORDS += [r.rom_base + 4 * i for i in (0, 1, 2, 3, 4, 7, 8, 9, 10, 11)]
SPANS = [(at, at + 4) for at in WORDS]
SPANS += [(0xa5010 + 12 * f, 0xa5010 + 12 * f + 12) for f in (0x60, 0x81, 0x75, 0x30, 0x49, 0x3c, 0x27, 0x43, *range(0x8e, 0x92))]
SPANS += [(0x78e300, 0x7f8f10), (0x1000000, 0x1800000)]

maps = subprocess.run([sys.argv[2], "--maps", sys.argv[3]], check=True, capture_output=True, text=True).stdout.splitlines()
for ours, stage in zip(maps, sorted(render.STAGES, key=lambda s: [int(m.split()[0]) for m in maps].index(s.stage))):
    want = render.render(rom, stage)
    if ours.split() != [*map(str, (stage.stage, want.ox, want.oy, want.w, want.h)), "".join("%x" % c for c in want.image)]:
        sys.exit(f"the map of {stage.name} differs")
print("maps: the same", flush=True)

for number in range(int(sys.argv[4]) if len(sys.argv) > 4 else 12):
    options = CASES[number % len(CASES)]
    seed = hashlib.sha256(b"seed %d" % number).hexdigest()[:16].upper()
    want = (options >> 5) - 1
    config = RandomizerConfig(
        seed=seed, powers_as_pickups=bool(options & 1), shuffle_power_progression=bool(options & 8),
        enemy_randomization=bool(options & 16), required_powers_mode="vanilla" if want < 0 else "seed" if want == 10 else "custom",
        custom_required_powers=want if 0 <= want < 10 else None)
    theirs = patch_bytes(rom, config).data
    with tempfile.TemporaryDirectory() as folder:
        out = pathlib.Path(folder) / "image"
        subprocess.run([sys.argv[2], "--image", sys.argv[3], str(options), str(number), str(out)], check=True)
        mine = out.read_bytes()
    for a, b in SPANS:
        if mine[a:b] != theirs[a:b]:
            at = next(i for i in range(a, b) if mine[i] != theirs[i])
            sys.exit(f"seed {number} options {options}: {at:x}: {mine[at & ~3:(at & ~3) + 4].hex()} "
                     f"and {theirs[at & ~3:(at & ~3) + 4].hex()}")
    print(f"seed {number}, options {options}: the same", flush=True)
