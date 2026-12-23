"""Derive the object order of the library from the linker's archive search.

A linker reads an archive's symbol index from front to back and takes every
member that defines something still undefined. It repeats that until a pass
adds nothing. The order of the members, and the names the game itself uses,
therefore fix the order of the objects in the ROM.
"""
from elftools.elf.elffile import ELFFile

from layout import layout, require

# Order of the directories in the game's archive. Within one directory the
# members keep the order of the published 2.0I archive listing.
DIRECTORIES = ("audio", "gu", "io vimodes", "libc", "os", "debug")
# Library data the game's code names. Routines it calls come from the ROM.
GAME_DATA = {"osViModeTable": "thread_start.c", "osTvType": "thread_start.c, display_setup.c"}
LISTING = "base/I/libgultra_rom.txt"


def members(listing, units):
    """Archive members the game uses, in archive order."""
    named = {u.split("/")[1]: u for u in units}
    require(len(named) == len(units), "two SDK objects share a member name")
    group = {d: i for i, names in enumerate(DIRECTORIES) for d in names.split()}
    found = [named[n[:-2]] for n in listing.split() if n[:-2] in named]
    require(sorted(found) == sorted(units), "SDK object missing from the archive listing")
    return sorted(found, key=lambda u: group[u.split("/")[0]])


def search(archive, symbols, needed):
    """Order in which members join. symbols is {unit: (defined, undefined)}."""
    wanted, defined, order = set(needed), set(), []
    grew = True
    while grew:
        grew = False
        for unit in archive:
            if unit not in order and (symbols[unit][0] & wanted) - defined:
                order.append(unit)
                defined |= symbols[unit][0]
                wanted |= symbols[unit][1]
                grew = True
    return order


def object_symbols(path):
    defined, undefined = set(), set()
    with path.open("rb") as f:
        for s in ELFFile(f).get_section_by_name(".symtab").iter_symbols():
            if s["st_info"]["bind"] == "STB_GLOBAL":
                (undefined if s["st_shndx"] == "SHN_UNDEF" else defined).add(s.name)
    return defined, undefined


def called(rom, routines, low, high):
    """Library routines that code outside [low, high) calls directly."""
    names = {int(r["start"], 16): r["name"] for r in routines}
    result = set()
    for region in layout()[0]:
        if region.role not in ("cpu", "asm"):
            continue
        for i in range(region.start, region.end, 4):
            word = int.from_bytes(rom[i:i + 4], "big")
            pc = region.vma + i - region.start
            if word >> 26 in (2, 3) and not (region.name == "global" and low <= pc < high):
                result.add(names.get(0x80000000 | (word & 0x3FFFFFF) << 2))
    return result - {None}


def check(rom, root, library, routines):
    base, text = library.sections[".text"]
    archive = members((root / LISTING).read_text(), list(library.built))
    symbols = {u: object_symbols(p) for u, p in library.built.items()}
    order = search(archive, symbols, called(rom, routines, base, base + len(text)) | set(GAME_DATA))
    require(order == list(library.built), "object order is not the one the archive search gives")
