#!/usr/bin/env python3
"""Make the letter shapes of the enhanced text from fonts under the SIL Open
Font License. Each one is a single weight of its source, cut to Latin text and
renamed, as the license asks of changed versions. Needs fontTools and network
access. The build takes the results as committed.

  make.py    write <name>.ttf and <name>-OFL.txt next to this file
"""
from fontTools import subset
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer
from pathlib import Path
from urllib.request import urlopen
import hashlib
import io

HERE = Path(__file__).resolve().parent
SOURCE = "https://raw.githubusercontent.com/google/fonts/main/ofl/"
# name: folder, file, SHA-256 of the file, axes
FONTS = {
    "Roman": ("cinzel", "Cinzel%5Bwght%5D.ttf",
              "f4d83d34d1f6c741193e4acf4b3dff9531e5a67b6aa65228d00a7db72a4e0f34", {"wght": 600}),
    "Italic": ("opensans", "OpenSans-Italic%5Bwdth,wght%5D.ttf",
               "fe269381e992f32e135801740998544d6235061e37c93ec067ad2be3edd5b17b", {"wght": 800, "wdth": 100}),
    "Block": ("chakrapetch", "ChakraPetch-Bold.ttf",
              "65fbf76d95651697275e19db4d717c0e95a789ddd3476478b05292104db278a0", None),
    "Plain": ("chakrapetch", "ChakraPetch-SemiBold.ttf",
              "45264de3204ddbd5fb3e14a2402acd5c630d16650ae5fc221d2c52da46a6734b", None),
    "Story": ("kreon", "Kreon%5Bwght%5D.ttf",
              "3fdb29ba16fe1907747c40b4706d3b8f91a9e95171609194bc10cbd16d982943", {"wght": 600}),
    "Clear": ("atkinsonhyperlegiblenext", "AtkinsonHyperlegibleNext%5Bwght%5D.ttf",
              "5a455d1cfa099b601ab70751bb9673e8fe1854dc4500c80e1a220d0d75e31745", {"wght": 700}),
}
# Basic Latin to Latin Extended-A, and punctuation, currency and signs.
LETTERS = [*range(0x20, 0x17F + 1), *range(0x2010, 0x2027), 0x2030, 0x2039, 0x203A, 0x20AC, 0x2116, 0x2122]

for name, (folder, file, digest, axes) in FONTS.items():
    data = urlopen(SOURCE + folder + "/" + file).read()
    if hashlib.sha256(data).hexdigest() != digest:
        raise SystemExit(f"{file} has changed at its source")
    font = TTFont(io.BytesIO(data), recalcTimestamp=False)
    if axes:
        font = instancer.instantiateVariableFont(font, axes)
    options = subset.Options(hinting=False, layout_features=["kern"], name_IDs=[0, 1, 2, 3, 4, 5, 6, 13, 14], notdef_outline=True)
    cut = subset.Subsetter(options)
    cut.populate(unicodes=LETTERS)
    cut.subset(font)
    family = f"Absolute Zero {name}"
    for record in font["name"].names:
        names = {1: family, 2: "Regular", 3: family, 4: family, 6: family.replace(" ", "")}
        if record.nameID in names:
            record.string = names[record.nameID]
    font.save(HERE / f"{name}.ttf")
    (HERE / f"{name}-OFL.txt").write_bytes(urlopen(SOURCE + folder + "/OFL.txt").read())
    print(name, (HERE / f"{name}.ttf").stat().st_size)
