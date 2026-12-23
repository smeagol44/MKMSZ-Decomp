"""Assemble the hand-written SDK routines from a local ultralib checkout.

The sources stay outside this repository. Every bit that no relocation
covers must equal the target. The target words under relocations then give
each external symbol an address, and all references in all units have to
agree on it. Nothing here is matching C.
"""
import struct
from collections import defaultdict
from io import BytesIO

from elftools.elf.elffile import ELFFile

from layout import DELTA, OUT, require
from native import GCC, run
from sdk import locate
from sdk_exact import pair, relocate

UNITS = ("gu/sqrtf libc/bcopy libc/bzero os/exceptasm os/getcount os/getintmask os/getsr "
         "os/interrupt os/invaldcache os/invalicache os/maptlbrdb os/probetlb os/setcompare "
         "os/setfpccsr os/setintmask os/setsr os/writebackdcache os/writebackdcacheall").split()
DEFINES = ("mips __GNUC__=2 _LANGUAGE_ASSEMBLY _MIPS_SIM=1 __mips=3 MIPSEB F3DEX_GBI NDEBUG "
           "_FINALROM BUILD_VERSION=VERSION_I").split()
VARIANT = "os/exceptasm"
# Labels inside one routine. The CPU-unusable path branches back into the
# exception handler and send_mesg returns through s2.
INNER = {"send_mesg", "handle_CpU"}
MASK = {4: 0x3FFFFFF, 5: 0xFFFF, 6: 0xFFFF}


def signal_variant(text):
    """The target's SP interrupt path clears the interrupt but not signal 3."""
    stock = "((1 << 3) | (1 << 15))"
    require(text.count(stock) == 1, "review exception source revision")
    return text.replace(stock, "(1 << 3)")


def assemble(root, unit):
    stem = OUT / "sdk" / ("A_" + unit.replace("/", "_"))
    pp, obj = stem.with_suffix(".i"), stem.with_suffix(".o")
    include = root / "include"
    run("cpp", "-undef", "-P", "-nostdinc", "-x", "assembler-with-cpp", *("-D" + d for d in DEFINES),
        "-I", include, "-I", include / "compiler/gcc", "-I", include / "PR",
        root / "src" / (unit + ".s"), "-o", pp)
    if unit == VARIANT:
        pp.write_text(signal_variant(pp.read_text()))
    run(GCC / "as", "-G", "0", "-mips3", "-o", obj, pp)
    return ELFFile(BytesIO(obj.read_bytes()))


def words(data):
    return list(struct.unpack(f">{len(data) // 4}I", data))


def extent(code, start, end):
    """Drop alignment, but keep the delay slot of the last jump.

    After a final call the alignment is still on the nominal return path,
    although osDestroyThread never comes back.
    """
    limit = end
    while end > start and code[end - 1] == 0:
        end -= 1
    require(end > start, "empty SDK routine")
    last = code[end - 1]
    if last >> 26 == 3:
        return limit
    return end + (last >> 26 == 2 or last & 0xFC00003F in (8, 9))


def references(elf, code):
    """Yield (word index, kind, symbol, addend) with paired HI16/LO16 addends."""
    table = elf.get_section_by_name(".symtab")
    rel = elf.get_section_by_name(".rel.text")
    pending = defaultdict(list)
    for r in rel.iter_relocations() if rel else ():
        i, kind = r["r_offset"] // 4, r["r_info_type"]
        symbol = table.get_symbol(r["r_info_sym"])
        name = symbol.name
        if symbol["st_info"]["type"] == "STT_SECTION":
            name = elf.get_section(symbol["st_shndx"]).name
        if kind == 4:
            yield i, kind, name, (code[i] & 0x3FFFFFF) << 2
        elif kind == 5:
            pending[name].append(i)
        else:
            require(kind == 6 and pending[name], "unpaired SDK relocation")
            for j in pending[name]:
                addend = pair(code[j], code[i])
            yield i, kind, name, addend
            for j in pending.pop(name):
                yield j, 5, name, addend
            pending[name] = []
    require(not any(pending.values()), "unpaired SDK relocation")


def compile_asm(rom, root):
    """Return {start: (name, unit, code)} for every routine, or raise."""
    (OUT / "sdk").mkdir(parents=True, exist_ok=True)
    routines, addresses = {}, defaultdict(set)
    for unit in UNITS:
        elf = assemble(root, unit)
        text = elf.get_section_by_name(".text")
        code = words(text.data())
        refs = list(references(elf, code))
        end = extent(code, 0, len(code))
        masks = {4 * i: MASK[kind] for i, kind, _, _ in refs}
        # Two-word sqrtf needs its alignment to be long enough to locate.
        hits = locate(rom, text.data()[:max(16, 4 * end)], masks)
        require(len(hits) == 1, f"{unit}: {len(hits)} target locations")
        base = int(hits[0], 16)
        target = words(rom[base - DELTA:base - DELTA + 4 * len(code)])
        addresses[".text", unit].add(base)
        high = {}
        for i, kind, name, addend in refs:
            key = (name, unit if name.startswith(".") else "")
            if kind == 4:
                addresses[key].add((0x80000000 | (target[i] & 0x3FFFFFF) << 2) - addend)
            elif kind == 6:
                high[name, addend] = i
            else:
                addresses[key].add(pair(target[i], target[high[name, addend]]) - addend)
        names = sorted((s["st_value"] // 4, s.name) for s in elf.get_section_by_name(".symtab").iter_symbols()
                       if s["st_shndx"] == elf.get_section_index(".text") and s["st_info"]["bind"] == "STB_GLOBAL"
                       and s.name not in INNER)
        require(names and names[0][0] == 0, f"{unit}: no entry")
        for (start, name), after in zip(names, [n for n, _ in names[1:]] + [len(code)]):
            routines[base + 4 * start] = name, unit, (start, extent(code, start, after)), code, refs
    require(all(len(v) == 1 for v in addresses.values()),
            f"inconsistent SDK symbols: {[(k, v) for k, v in addresses.items() if len(v) != 1]}")
    result = {}
    for pc, (name, unit, (start, end), code, refs) in sorted(routines.items()):
        require(addresses.get((name, ""), {pc}) == {pc}, f"{name}: symbol conflict")
        linked = list(code)
        for i, kind, symbol, addend in refs:
            value, = addresses[symbol, unit if symbol.startswith(".") else ""]
            linked[i] = relocate(code[i], kind, value, addend)
        data = struct.pack(f">{end - start}I", *linked[start:end])
        require(data == rom[pc - DELTA:pc - DELTA + len(data)], f"{name}: target mismatch")
        result[f"{pc:08X}"] = name, unit, data
    return result, {k[0] + ("@" + k[1] if k[1] else ""): v.pop() for k, v in addresses.items()}
