"""Check unmasked SDK bytes using references from other translation units only."""

from collections import defaultdict
from io import BytesIO
import json
import struct
import argparse
from elftools.elf.elffile import ELFFile
from layout import OUT, DELTA, read_rom, require, digest, rows
from frontier import write
from sdk import unambiguous
from native import GCC, FLAGS, run


def pair(upper, lower):
    return ((upper & 65535) << 16) + ((lower & 32767) - (lower & 32768))


def relocate(w, kind, base, addend):
    value = (base + addend) & 0xFFFFFFFF
    if kind == 4:
        require(value % 4 == 0 and value >> 28 == 8, "invalid jump")
        return w & 0xFC000000 | (value >> 2) & 0x3FFFFFF
    require(kind in (5, 6), "unknown relocation")
    low = value if kind == 6 else (value + 0x8000) >> 16
    return (w & 0xFFFF0000) | (low & 65535)


def independent(refs, unit):
    values = {v for origin, v in refs if origin != unit}
    return values.pop() if len(values) == 1 else None


def clear_variant(text):
    """Apply the observed PIF clear to a local preprocessed I profile only."""
    decl = "u8* ptr = (u8*)&__osPfsPifRam;"
    status = "__osPfsPifRam.pifstatus = 1;"
    require(text.count(decl) == text.count(status) == 1, "review PFS source revision")
    return text.replace(decl, "u8* ptr;").replace(
        status,
        "for (i = 0; i < 16; i++) ((u32 *)&__osPfsPifRam)[i] = 0;\n"
        + status
        + "\n    ptr = (u8*)&__osPfsPifRam;",
    )


def pfs_object():
    stem = OUT / "sdk" / "clear_pfsisplug"
    pp, asm, obj = [stem.with_suffix(ext) for ext in (".i", ".s", ".o")]
    pp.write_text(clear_variant((OUT / "sdk" / "I_pfsisplug.i").read_text()))
    args = [
        GCC / "cc1",
        "-quiet",
        "-w",
        *FLAGS,
        "-O3",
        "-funsigned-char",
        pp,
        "-o",
        asm,
    ]
    try:
        run(*args)
    except OSError as e:
        if e.errno != 8:
            raise
        run("qemu-i386", *args)
    run(GCC / "as", "-G", "0", "-mips3", "-o", obj, asm)
    return obj


def check(rom, version, variant=None, *, inventory=None, accepted=None):
    if inventory is None:
        inventory = json.loads((OUT / "sdk.json").read_text())
    units = [r for r in inventory if r["version"] == version]
    eligible = unambiguous(units)
    if variant:
        # Fix the entire layout from the unique parent and compiler offsets.
        # The last helper has two masked hits in isolation.
        unit = "io/pfsisplug"
        (anchor,) = [a for a, size, n in eligible if n == "osPfsIsPlug"]
        elf = ELFFile(BytesIO(variant.read_bytes()))
        table = elf.get_section_by_name(".symtab")
        (parent,) = table.get_symbol_by_name("osPfsIsPlug")
        start = int(anchor, 16) - parent["st_value"]
        relocs = [
            r["r_offset"]
            for r in elf.get_section_by_name(".rel.text").iter_relocations()
        ]
        units = [r for r in units if r["unit"] != unit]
        for fn in table.iter_symbols():
            if fn["st_info"]["type"] != "STT_FUNC":
                continue
            offset, size = fn["st_value"], fn["st_size"]
            pc = f"{start+offset:08X}"
            count = sum(offset <= r < offset + size for r in relocs)
            units.append(
                dict(unit=unit, name=fn.name, size=size, addresses=[pc], masked=count)
            )
            eligible.add((pc, size, fn.name))
    records = []
    refs = defaultdict(set)
    for hit in units:
        unit, name, size = hit["unit"], hit["name"], hit["size"]
        if len(hit["addresses"]) != 1:
            continue
        pc = hit["addresses"][0]
        if (pc, size, name) not in eligible:
            continue
        start = int(pc, 16)
        obj = OUT / "sdk" / (version + "_" + unit.split("/")[1] + ".o")
        if variant and unit == "io/pfsisplug":
            obj = variant
        elf = ELFFile(BytesIO(obj.read_bytes()))
        sym = elf.get_section_by_name(".symtab")
        (fn,) = sym.get_symbol_by_name(name)
        offset = fn["st_value"]
        require(fn["st_size"] == size and size % 4 == 0, name)
        code = elf.get_section_by_name(".text").data()[offset : offset + size]
        goal = rom[start - DELTA : start - DELTA + size]

        def word(blob, i):
            return struct.unpack_from(">I", blob, i)[0]

        rel = elf.get_section_by_name(".rel.text")
        pending = defaultdict(list)
        fixups = []
        for x in rel.iter_relocations() if rel else ():
            i = x["r_offset"] - offset
            if not 0 <= i < size:
                continue
            k = x["r_info_type"]
            dest = sym.get_symbol(x["r_info_sym"])
            if dest["st_shndx"] == elf.get_section_index(".text"):
                target = ".text"
            elif dest["st_shndx"] in ("SHN_UNDEF", "SHN_COMMON") and dest.name:
                target = dest.name
            else:
                target = None
            if k == 4:
                addend = (word(code, i) & 0x3FFFFFF) << 2
                value = 0x80000000 | ((word(goal, i) & 0x3FFFFFF) << 2)
                fixups.append((i, k, target, addend))
            elif k == 5:
                pending[x["r_info_sym"]].append(i)
                continue
            elif k == 6:
                highs = pending.pop(x["r_info_sym"], [])
                if len(highs) != 1:
                    fixups.append((i, k, None, 0))
                    continue
                h = highs[0]
                addend = pair(word(code, h), word(code, i))
                value = pair(word(goal, h), word(goal, i))
                fixups.extend([(h, 5, target, addend), (i, k, target, addend)])
            else:
                raise ValueError(k)
            if target and target != ".text":
                refs[target].add((unit, (value - addend) & 0xFFFFFFFF))
        if pending or len(fixups) != hit["masked"]:
            fixups.append((0, 0, None, 0))
        records.append((unit, pc, name, start - offset, code, goal, fixups))
        refs[name].add((unit, start))
    # os/thread.c initializes both queues to the same {NULL, -1} tail.
    # Derive this data symbol without using the create-queue routine itself.
    pointers = [
        independent(refs[k], "os/createmesgqueue")
        for k in ("__osRunQueue", "__osActiveQueue")
    ]
    if (
        all(p and 0x80098270 <= p < 0x800B43C0 for p in pointers)
        and pointers[0] != pointers[1]
    ):
        a, b = (struct.unpack_from(">I", rom, p - DELTA)[0] for p in pointers)
        if (
            a == b
            and 0x80098270 <= a <= 0x800B43B8
            and struct.unpack_from(">Ii", rom, a - DELTA) == (0, -1)
        ):
            refs["__osThreadTail"].add(("thread_data", a))
    results = []
    for unit, pc, name, text, code, goal, fixups in records:
        trial = bytearray(code)
        missing = set()
        for i, k, target, addend in fixups:
            base = text if target == ".text" else independent(refs[target], unit)
            if base is None:
                missing.add(target or "local_or_unpaired")
                continue
            w = struct.unpack_from(">I", code, i)[0]
            struct.pack_into(">I", trial, i, relocate(w, k, base, addend))
        status = "unresolved" if missing else "exact" if goal == trial else "different"
        if status == "exact" and accepted is not None:
            require(pc not in accepted, "duplicate SDK start")
            accepted[pc] = (name, unit, bytes(trial))
        results.append(
            (
                version,
                unit,
                pc,
                name,
                len(code),
                len(fixups),
                status,
                ",".join(sorted(missing)),
                ",".join(
                    f"{i:X}"
                    for i in range(0, len(code), 4)
                    if not missing and trial[i : i + 4] != goal[i : i + 4]
                ),
            )
        )
    return results


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    rom = read_rom(p.parse_args().rom)
    report = []
    for v in "HIJKL":
        result = check(rom, v)
        report.extend(result)
        matched = [r for r in result if r[6] == "exact"]
        print(
            v,
            len(matched),
            sum(r[4] for r in matched),
            "bytes",
            sum(r[6] == "different" for r in result),
            "conflicts",
        )
    amended = [
        ("I+clear", *r[1:])
        for r in check(rom, "I", pfs_object())
        if r[1] == "io/pfsisplug"
    ]
    report.extend(amended)
    print("PFS clear trial", [(r[3], r[6], r[7]) for r in amended])
    write(
        OUT / "sdk_exact.tsv",
        "version unit pc name bytes relocations status missing differing_offsets",
        report,
    )

    verified = []
    for v, _, pc, name, size, _, status, _, _ in report:
        if v in ("I", "I+clear") and status == "exact":
            offset = int(pc, 16) - DELTA
            verified.append(
                dict(
                    start=pc,
                    size=str(size),
                    name=name,
                    profile=v,
                    sha256=digest(rom[offset : offset + size]),
                )
            )
    require(
        sorted(verified, key=lambda r: r["start"]) == rows("config/sdk_verified.tsv"),
        "review SDK verification drift",
    )
