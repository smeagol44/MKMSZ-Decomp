"""Catalog of the external SDK and its producer for the third ROM build.

Without a local ultralib checkout nothing here compiles. The assembly and
mixed builds then keep the SDK ranges as assembly generated from the ROM.

    python3 tools/external_sdk.py    # game code and SDK as two measurements, no ROM needed
"""

import json
from pathlib import Path

from layout import layout, require, rows

# One linker input section after another, from the first library object to the last.
LIBRARY = 0x80088D00, 0x80097EA0


def catalog():
    """Routines outside recovered C that the SDK owns, plus the local queue function."""
    combined = {r["start"]: r for r in rows("config/sdk.tsv")}
    for r in rows("config/sdk_external.tsv"):
        old = combined.get(r["start"], r)
        require(all(old[k] == r[k] for k in ("size", "name")), r)
        combined[r["start"]] = r
    return list(combined.values())


def measure():
    """Game code and library as separate partitions of the mapped CPU bytes.

    A routine that is local C and also reproduced from the SDK sources stays
    matching C in the project total. It belongs to the library here.
    """
    low, high = LIBRARY
    size = lambda found: sum(int(r["size"]) for r in found)
    inside = lambda r: low <= int(r["start"], 16) < high
    mapped = sum(r.end - r.start for r in layout()[0] if r.role in ("cpu", "asm"))
    matching = [dict(r, size=int(r["end"], 16) - int(r["start"], 16))
                for r in rows("config/functions.tsv") if r["status"] == "match"]
    local = {r["start"]: r["size"] for r in matching if r["scope"] == "global" and inside(r)}
    external, overlap = rows("config/sdk_external.tsv"), rows("config/sdk_overlap.tsv")
    require({r["start"]: int(r["size"]) for r in overlap} == local, "local library C without an SDK counterpart")
    identified = [r for r in catalog() if r["start"] not in local]
    require(all(map(inside, external)), "SDK routine outside the library")
    library = json.loads(Path("config/sdk_library.json").read_text())
    require((library["external_bytes"], library["overlap_bytes"]) == (size(external), size(overlap))
            and library["linked_text_bytes"] == high - low, "stale SDK summary")
    assembly = size(r for r in rows("config/context.tsv") if not inside(r))
    require(assembly == size(rows("config/context.tsv")), "maintained assembly inside the library")
    game = mapped - (high - low)
    game_c = sum(r["size"] for r in matching) - size(overlap)
    startup = sum(r.end - r.start for r in layout()[0] if r.role == "asm")
    return dict(game=dict(bytes=game, matching_c=game_c, functions=len(matching) - len(overlap),
                          assembly=assembly + startup, zeros=game - game_c - assembly - startup),
                sdk=dict(bytes=high - low, routines=size(external) + size(overlap),
                         functions=len(external) + len(overlap), identified=size(identified),
                         reproduced=size(external), overlap=size(overlap), overlap_functions=len(overlap),
                         padding=high - low - size(external) - size(overlap),
                         data=library["linked_data_bytes"] + library["linked_rodata_bytes"],
                         objects=library["objects"], revised=library["revised_units"], commit=library["commit"]))


def compile_sdk(rom, root):
    """Link the whole library and return its routines and its initialized data.

    The library then also supplies the routines this repository has as C, so
    the external ROM joins recovered game code to an independent library.
    """
    from sdk_library import FOLDER, build
    library, external, overlap = build(rom, root)
    base, text = library.sections[".text"]
    routines = {}
    for r in external + overlap:
        start, size = int(r["start"], 16), int(r["size"])
        path = FOLDER / (r["start"] + ".bin")
        path.write_bytes(text[start - base:start - base + size])
        routines["global", start] = size, path
    data = [library.sections[n] for n in (".data", ".rodata")]
    print("SDK", len(external), "external routines,", len(overlap), "also held as local C,",
          sum(len(d) for _, d in data), "data bytes")
    return routines, data


if __name__ == "__main__":
    print(json.dumps(measure(), indent=2))
