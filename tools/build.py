"""Assemble CPU code, relocate C, and reconstruct a clean USA Rev. 0 ROM."""
import argparse
import json
import re
import struct
from collections import Counter
from pathlib import Path

import rabbitizer as rz

from layout import OUT, SHA, audit_audio, audit_code, digest, layout, read_rom, require
from contexts import build_contexts
from rsp_data import graphics
from native import CROSS, compile_all, records, run

rz.config.regNames_namedRegisters = False
rz.config.pseudos_enablePseudos = False


def compare(actual, expected, start):
    if actual != expected:
        delta = next((i for i, (x, y) in enumerate(zip(actual, expected)) if x != y),
                     min(len(actual), len(expected)))
        raise ValueError(f"first difference at ROM {start+delta:08X}, "
                         f"got {actual[delta:delta+8].hex()} expected {expected[delta:delta+8].hex()} "
                         f"(lengths {len(actual)}/{len(expected)})")


def c_report(rom, opt="-O2", strict=True, vectors=None, *, jobs=1):
    matched, report = {}, []
    failed = []
    regions = {r.name: r for r in layout()[0]}
    for r, code in compile_all(opt, vectors=vectors, jobs=jobs):
        region = regions[r["scope"]]
        a, e = (int(r[k], 16) - region.vma + region.start for k in ("start", "end"))
        original = rom[a:e]
        same = original == code and r.get("linked_start", r["start"]) == r["start"]
        first = next((i for i in range(0, max(len(code), len(original)), 4)
                      if original[i:i+4] != code[i:i+4]), None)
        report.append(dict(r, expected=e-a, emitted=len(code), exact=same,
                           first_difference=first, sha256=digest(code)))
        if same != (r["status"] == "match"):
            failed.append(r["name"])
        if same and r["status"] == "match":
            dest = OUT / "c" / (r["name"] + ".bin")
            dest.write_bytes(code)
            matched[r["scope"], int(r["start"], 16)] = (len(code), dest)
    (OUT / f"functions{opt}.json").write_text(json.dumps(report, indent=2) + "\n")
    print(opt, sum(x["exact"] for x in report), "/", len(report), "C functions exact")
    require(not strict or not failed, f"update C status after review: {failed}")
    return matched


def generate(r, data, matched, names):
    words = [w for w, in struct.iter_unpack(">I", data)]
    base, end = r.vma, r.vma + len(data)
    targets = {}
    compiled = {pc for a, (size, _) in matched.items() for pc in range(a, a+size, 4)}
    labels = {}
    for i, w in enumerate(words):
        pc = base + 4 * i
        if pc in compiled:
            continue
        ins = rz.Instruction(w, pc)
        require(ins.isValid(), f"unrecognized instruction in {r.name} {pc:X}")
        if ins.isBranch():
            to = pc + 4 + 4 * ((w & 65535) - ((w & 32768) << 1))
        elif w >> 26 in (2, 3):
            to = 0x80000000 | ((w & 0x3FFFFFF) << 2)
        else:
            continue
        if base <= to < end:
            labels[to] = f"L_{r.name}_{to:08X}"
            targets[pc] = labels[to]
        else:
            require(not ins.isBranch(), f"out-of-range branch {pc:X} -> {to:X}")
            targets[pc] = f"0x{to:X}"
    lines = [".set gp=64", ".set noreorder", ".set noat", ".set nomacro", f'.section .{r.name},"ax"']
    skip = base
    for i, word in enumerate(words):
        pc = base + i * 4
        if pc < skip:
            require(pc not in labels, f"external jump into matched C at {pc:X}")
            continue
        if pc in names:
            name = names[pc]
            require(re.fullmatch(r"[a-zA-Z_][a-zA-Z_0-9]*", name), (pc, name))
            lines.append(f"{r.name}_{name}:")
        if pc in labels:
            lines.append(labels[pc] + ":")
        if pc in matched:
            size, source = matched[pc]
            skip = pc + size
            lines.append(f'    .incbin "{source}"')
            continue
        ins = rz.Instruction(word, pc)
        op = ins.disassemble(targets[pc]) if pc in targets else ins.disassemble()
        require(".word" not in op, f"raw instruction at {pc:X}")
        lines.append(f"    {op:<42} # {pc:08X}")
    path = OUT / (r.name + ".s")
    path.write_text("\n".join(lines) + "\n")
    return path


def claim_data(claims, region, offset, size, what):
    """Every rebuilt data interval must be owned by exactly one rule."""
    require(size > 0 and offset >= 0, f"empty or negative claim for {what} in {region}")
    for lo, hi, other in claims.setdefault(region, []):
        require(offset + size <= lo or hi <= offset, f"{what} overlaps {other} in {region}")
    claims[region].append((offset, offset + size, what))


def assemble(regions, rom, matched, metadata):
    objects = []
    script = ["ENTRY(entry)", "bss_start = 0x800B43C0;", "bss_size = 0x802ECE30 - bss_start;",
              "resident_entry = 0x80000450;", "initial_sp = 0x802E83C0;", "SECTIONS {"]
    tracked = records()
    for r in regions:
        if r.role not in ("cpu", "asm"):
            continue
        names = metadata.get(r.name, {})
        names.update({int(x["start"], 16): x["name"] for x in tracked if x["scope"] == r.name})
        replacements = {pc: data for (scope, pc), data in matched.items() if scope == r.name}
        src = (Path("asm/startup.s") if r.role == "asm" else
               generate(r, rom[r.start:r.end], replacements, names))
        obj = OUT / (r.name + ".o")
        run(CROSS+"as", "-EB", "-32", "-mips3", "-G0", "--fatal-warnings", "-o", obj, src)
        objects.append(obj)
        script += [f"  .{r.name} 0x{r.vma:X} : AT(0x{r.start:X}) {{ *(.{r.name}) }}",
                   f'  ASSERT(SIZEOF(.{r.name}) == 0x{r.end-r.start:X}, "{r.name} length")']
    script += ["  /DISCARD/ : { *(.reginfo .MIPS.abiflags .pdr .gnu.attributes) }", "}"]
    ld = OUT / "cpu.ld"
    ld.write_text("\n".join(script) + "\n")
    # Overlay VMAs intentionally coincide. ROM load addresses are separately partitioned.
    run(CROSS+"ld", "-m", "elf32btsmip", "--no-check-sections", "-T", ld,
        "-Map", OUT / "cpu.map", "-o", OUT / "cpu.elf", *objects)
    for r in regions:
        if r.role in ("cpu", "asm"):
            run(CROSS+"objcopy", "-O", "binary", "-j", "."+r.name, OUT/"cpu.elf", OUT/(r.name+".bin"))


def build(rom, mode, metadata, ultra=None, *, jobs=1):
    regions, table = layout()
    audit_audio(rom)
    audit_code(rom, regions)
    vectors = []
    matched = c_report(rom, vectors=vectors, jobs=jobs) if mode != "asm" else {}
    replacements = {}
    claims = {}

    def claim(region, offset, size, what):
        claim_data(claims, region, offset, size, what)

    sdk, sdk_data = {}, []
    if mode == "external":
        from external_sdk import compile_sdk
        sdk, sdk_data = compile_sdk(rom, ultra)
        for key in sdk:
            matched.pop(key, None)
        for address, data in sdk_data:
            region = next(r for r in regions if r.role == "binary" and
                          r.vma <= address and address + len(data) <= r.vma + r.end - r.start)
            claim(region.name, address - region.vma, len(data), "SDK data")
            replacements.setdefault(region.name, []).append((address - region.vma, data))

    for table_spec, data in vectors:
        name, offset = table_spec.location()
        if any(lo <= offset and offset + len(data) <= hi and what == "SDK data"
               for lo, hi, what in claims.get(name, ())):
            continue  # The library brings the constants of its own routines.
        claim(name, offset, len(data), f"{getattr(table_spec, 'kind', 'gcc data')} {table_spec.site:08X}")
        replacements.setdefault(name, []).append((offset, data))
    maintained = build_contexts()
    for row in records():
        if row["scope"] == "global":
            require(int(row["end"],16) <= 0x8007CA64 or int(row["start"],16) >= 0x8007CBBC,
                    "C overlaps maintained assembly")
    assemble(regions, rom, {**matched, **maintained, **sdk}, metadata)
    gfx = graphics(regions) if mode != "asm" else {}
    output = bytearray()
    counts = Counter()
    listing = ["start\tend\trole\tname\tsha256"]
    for r in regions:
        size = r.end - r.start
        if r.role in ("cpu", "asm"):
            block = (OUT / (r.name+".bin")).read_bytes()
        elif r.role == "table":
            block = table
        elif r.role == "fill":
            block = b"\xff" * size
        else:
            require(r.role in ("binary", "unknown"), r.name)
            block = rom[r.start:r.end]
            if r.name == "resident_data_1" and mode != "asm":
                from selector_data import BASE as SELECTOR, relocate
                block, size_data = relocate(r, block, next(t for t in regions if t.name == "global"))
                claim(r.name, SELECTOR - r.vma, size_data, "selector slots")
                counts["binary"] -= size_data
                counts["relocated_data"] += size_data
            for offset, data in replacements.get(r.name, ()):
                block = block[:offset] + data + block[offset + len(data):]
                counts["binary"] -= len(data)
                counts["relocated_data"] += len(data)
            if r.name in gfx:
                offset, generated = gfx[r.name]
                n = len(generated)
                claim(r.name, offset, n, "rsp data")
                require(offset + n <= len(block), "RSP data outside region")
                block = block[:offset] + generated + block[offset+n:]
                counts["binary"] -= n
                counts["relocated_data"] += n
        compare(block, rom[r.start:r.end], r.start)
        counts[r.role] += size
        output.extend(block)
        listing.append(f"{r.start:08X}\t{r.end:08X}\t{r.role}\t{r.name}\t{digest(block)}")
    compare(output, rom, 0)
    require(digest(output) == SHA, "SHA mismatch")
    counts["matching_c"] = sum(n for n, _ in matched.values())
    if sdk:
        counts["external_sdk"] = sum(n for n, _ in sdk.values())
        counts["external_sdk_data"] = sum(len(d) for _, d in sdk_data)
        counts["relocated_data"] -= counts["external_sdk_data"]
    context_size = sum(n for n, _ in maintained.values())
    counts["asm"] += context_size
    counts["cpu"] -= counts["matching_c"] + context_size + counts["external_sdk"]
    require(sum(counts.values()) == len(output), counts)
    from coverage_map import production
    from frontier import write
    write(OUT/f"{mode}_production.tsv", "source bytes",
          production(counts, matched, records(), mode))
    (OUT/"regions.tsv").write_text("\n".join(listing)+"\n")
    (OUT/f"{mode}.json").write_text(json.dumps(counts, indent=2)+"\n")
    (OUT/f"{mode}.z64").write_bytes(output)
    print(mode, dict(counts), digest(output))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("mode", choices=["asm", "mixed", "matrix", "external"])
    parser.add_argument("rom")
    parser.add_argument("--ghidra", type=Path)
    parser.add_argument("--ultra", type=Path, default=Path("../ultralib"))
    parser.add_argument("-j", "--jobs", type=int, default=1,
                        help="ordered C compile and link workers per build (default 1)")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    rom = read_rom(args.rom)
    require(not Path(args.rom).resolve().is_relative_to(OUT.resolve()),
            "keep the original outside build/")
    OUT.mkdir(exist_ok=True)
    names = {}
    if args.ghidra:
        from metadata import ingest
        names = ingest(rom, args.ghidra)
    if args.mode == "matrix":
        for opt in ("-O1", "-O2", "-O3"):
            c_report(rom, opt, strict=False, jobs=args.jobs)
    else:
        build(rom, args.mode, names, args.ultra, jobs=args.jobs)
