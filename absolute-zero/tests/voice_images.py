#!/usr/bin/env python3
"""Private: the clean image with "Toasty!" and each voice of Temple's opening as
the MKMSZ-Randomizer makes them, for voice_compare. The files hold both games,
so keep them to yourself.

  voice_images.py CHECKOUT/src MKMSZ.z64 MKT.z64 FOLDER
"""
import pathlib
import sys

sys.path.insert(0, sys.argv[1])
from mkmszr.donors import extract_temple_intro_audio_assets, extract_toasty_assets  # noqa: E402
from mkmszr.patches import toasty_constants as t  # noqa: E402
from mkmszr.patches.base import PatchContext  # noqa: E402
from mkmszr.patches.temple_intro_audio import (AUDIO1_POOL, AUDIO2_POOL, TempleIntroAudioPatch,  # noqa: E402
                                               select_temple_intro_audio)
from mkmszr.rom import RomImage  # noqa: E402

clean, mkt = (pathlib.Path(p).read_bytes() for p in sys.argv[2:4])
heard, opening = extract_toasty_assets(mkt), extract_temple_intro_audio_assets(mkt)
pool, left, number = AUDIO1_POOL + AUDIO2_POOL, set(range(11)), 0
while left:
    seed = f"{number:016X}"
    number += 1
    voice = pool.index(select_temple_intro_audio(seed)[1])
    if voice not in left:
        continue
    left.remove(voice)
    rom = RomImage.from_bytes(clean)
    part, wave = bytearray(heard.audio_subpatch), bytearray(heard.audio_wave)
    part[10:12] = (533).to_bytes(2, "big")
    wave[:4] = (t.TOASTY_AUDIO_ROM - 0x9B0650).to_bytes(4, "big")
    for at, data in ((t.SUBPATCH_608_ROM, part), (t.WAVE_533_ROM, wave), (t.PRED_533_ROM, heard.audio_predictor),
                     (t.EVENT_52_PATCH_ROM, t.TOASTY_EVENT_52_PATCH), (t.TOASTY_AUDIO_ROM, heard.audio_sample)):
        rom.write_bytes(at, bytes(data))
    TempleIntroAudioPatch(opening).apply(rom, PatchContext(seed))
    (pathlib.Path(sys.argv[4]) / f"voice-{voice}.z64").write_bytes(bytes(rom.data))
    print(f"voice {voice}: seed {seed}")
