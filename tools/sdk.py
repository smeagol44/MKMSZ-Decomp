"""Compare local ultralib reconstructions without redistributing their code or archives."""
import argparse
import json
import struct
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from io import BytesIO
from pathlib import Path

from elftools.elf.elffile import ELFFile

from layout import DELTA, OUT, read_rom, require, rows
from native import FLAGS, GCC, run

PROBES = ("io/aigetlen io/aisetfreq io/aisetnextbuf io/contreaddata os/createmesgqueue io/pimgr "
          "io/visetmode io/sptask os/initialize os/createthread os/startthread "
          "os/sendmesg os/recvmesg os/setthreadpri os/virtualtophysical "
          "io/contquery io/controller io/contpfs io/contramread "
          "io/contramwrite io/siacs os/getthreadpri os/gettime "
          "os/destroythread os/settimer os/yieldthread os/seteventmesg "
          "os/jammesg os/timerintr io/vi io/vimgr "
          "io/viswapbuf io/viswapcontext io/viblack io/visetevent "
          "io/visetspecial io/vigetcurrframebuf io/vigetnextframebuf io/sptaskyield "
          "io/sptaskyielded io/spgetstat io/spsetstat io/spsetpc "
          "io/piacs io/pigetcmdq io/pidma io/pirawdma "
          "io/epirawdma io/pfsallocatefile io/pfschecker io/pfsdeletefile "
          "io/pfsfilestate io/pfsfreeblocks io/pfsisplug io/pfsrepairid "
          "io/pfssearchfile").split()


def locate(rom, code, masks):
    # Locate by the longest unrelocated run, then compare every unmasked bit.
    anchors = [-4, *sorted(masks), len(code)]
    start, end = max(zip(anchors, anchors[1:]), key=lambda x: x[1]-x[0])
    start += 4
    if end-start < 8 or len(code) < 16:
        return []
    matches = []
    pos = 0x1000
    while (pos := rom.find(code[start:end], pos, 0x98E70)) != -1:
        a = pos-start
        pos += 1
        if a % 4 or a < 0x1000 or a+len(code) > 0x98E70:
            continue
        if all(((struct.unpack_from(">I", rom, a+i)[0] ^ struct.unpack_from(">I", code, i)[0])
                & ~masks.get(i, 0)) == 0 for i in range(0, len(code), 4)):
            matches.append(f"{a+DELTA:08X}")
    return matches


def probe(rom, root, version, unit):
    stem = OUT/"sdk"/(version+"_"+unit.split("/")[1])
    pp, asm, obj = [stem.with_suffix(s) for s in (".i", ".s", ".o")]
    include = root/"include"
    run("cpp", "-undef", "-P", "-nostdinc", "-D__GNUC__=2", "-D_LANGUAGE_C",
        "-D__mips=3", "-D__mips__", "-D_MIPS_SZLONG=32", "-D__USE_ISOC99", "-DF3DEX_GBI",
        "-DBUILD_VERSION=VERSION_"+version, f'-DBUILD_VERSION_STRING="2.0{version}"',
        "-DNDEBUG", "-D_FINALROM", "-I", include, "-I", include/"compiler/gcc",
        "-I", include/"PR", root/"src"/(unit+".c"), "-o", pp)
    flags = ["-funsigned-char"] if version in "HIJ" else []
    args = [GCC/"cc1", "-quiet", "-w", *FLAGS, "-O3", *flags, pp, "-o", asm]
    try:
        run(*args)
    except OSError as e:
        if e.errno != 8:
            raise
        run("qemu-i386", *args)
    run(GCC/"as", "-G", "0", "-mips3", "-o", obj, asm)
    elf = ELFFile(BytesIO(obj.read_bytes()))
    text = elf.get_section_by_name(".text").data()
    rel = elf.get_section_by_name(".rel.text")
    masks = {}
    for r in rel.iter_relocations() if rel else ():
        masks[r["r_offset"]] = {4: 0x3FFFFFF, 5: 65535, 6: 65535}[r["r_info_type"]]
    result = []
    for s in elf.get_section_by_name(".symtab").iter_symbols():
        if s["st_shndx"] != elf.get_section_index(".text") or s["st_info"]["type"] != "STT_FUNC":
            continue
        a = s["st_value"]
        e = a+s["st_size"]
        offsets = {k-a: v for k,v in masks.items() if a <= k < e}
        result.append(dict(version=version, unit=unit, name=s.name, size=e-a,
                           masked=len(offsets), addresses=locate(rom, text[a:e], offsets)))
    return result


def unambiguous(data):
    """A masked hit must be unique in both directions within this probe set."""
    single = [r for r in data if len(r["addresses"]) == 1]
    # Count even a competing probe with multiple possible addresses.
    counts = Counter(a for r in data for a in r["addresses"])
    return {(r["addresses"][0], r["size"], r["name"]) for r in single
            if counts[r["addresses"][0]] == 1}


def scan(rom, root):
    (OUT/"sdk").mkdir(parents=True, exist_ok=True)
    report = []
    for v in "HIJKL":
        with ThreadPoolExecutor(4) as pool:
            results = list(pool.map(lambda unit: probe(rom, root, v, unit), PROBES))
        data = [x for group in results for x in group]
        report.extend(data)
        print(v, len(data), "probes,", len(unambiguous(data)), "unique in both directions")
    catalog = {(r["start"],int(r["size"]),r["name"]) for r in rows("config/sdk.tsv")}
    # Masking relocation addends can collapse different functions at the
    # same address (for example current vs next framebuffer). Reject both.
    observed = unambiguous([r for r in report if r["version"] == "I"])
    require(catalog==observed, "SDK census mismatch")
    (OUT/"sdk.json").write_text(json.dumps(report, indent=2)+"\n")


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    p.add_argument("ultralib", type=Path)
    args = p.parse_args()
    scan(read_rom(args.rom), args.ultralib)
