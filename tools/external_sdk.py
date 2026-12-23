"""Catalog of the external SDK and its producer for the third ROM build.

Without a local ultralib checkout nothing here compiles. The assembly and
mixed builds then keep the SDK ranges as assembly generated from the ROM.
"""

from layout import OUT, require, rows


def catalog():
    """Routines outside recovered C that the SDK owns, plus the local queue function."""
    combined = {r["start"]: r for r in rows("config/sdk.tsv")}
    for r in rows("config/sdk_external.tsv"):
        old = combined.get(r["start"], r)
        require(all(old[k] == r[k] for k in ("size", "name")), r)
        combined[r["start"]] = r
    return list(combined.values())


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
