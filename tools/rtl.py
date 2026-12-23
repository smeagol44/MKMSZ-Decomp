"""Inspect GCC 2.7.2 allocation and scheduling dumps alongside linked code."""

import argparse
import re
import struct
from pathlib import Path

from source_tree import source as unit_source

import native
from frontier import slice_at, write
from layout import OUT, layout, read_rom, require
from tune import frame_size, distance


def unpin(text, mask):
    # Source order in special.c is taken, player, ax, px.
    matches = list(re.finditer(r'\bregister ([^;\n]+?) __asm__\("\$(\d+)"\)', text))
    require(
        [m[2] for m in matches] == ["17", "6", "4", "5"], "review register bindings"
    )
    for bit, m in reversed(list(enumerate(matches))):
        if not mask & (1 << bit):
            text = text[: m.start()] + m[1] + text[m.end() :]
    return text


def section(path, name):
    return (
        path.read_text()
        .split(";; Function " + name + "\n", 1)[1]
        .split(";; Function ")[0]
    )


def measure(rom):
    root = OUT / "rtl"
    regions = {r.name: r for r in layout()[0]}
    rows = native.records()
    for r in rows:
        name = r["name"]
        length = int(r["end"], 16) - int(r["start"], 16)
        if r["compiler"] != "gcc" or (
            length <= 512
            and name
            not in (
                "controller_pool_init",
                "controller_clone_alloc",
                "texture_release",
                "text_width",
                "effect_play_at_copied_position",
            )
        ):
            continue
        goal = slice_at(rom, regions, dict(r, entry=r["start"], bytes=length))
        unit = r["unit"]
        source = unit_source(unit).read_text()
        trials = [(None, source)]
        if name == "shinnok_amulet":
            trials = [(i, unpin(source, i)) for i in range(16)]
        if name in ("controller_clone_alloc", "text_width", "effect_play_at_copied_position"):
            plain = re.sub(r'register ([^;\n]+?) __asm__\("\$\d+"\)', r"\1", source)
            require(plain != source, "review register binding")
            trials.append(("plain", plain))
            if name == "controller_clone_alloc":
                scalar = source.replace("field_802E7204[]", "field_802E7204").replace(
                    "*field_802E7204", "field_802E7204"
                )
                trials.append(("scalar", scalar))
        for mask, trial in trials:
            native.OUT = root / (name if mask is None else f"{name}-{mask}")
            native.OUT.mkdir(parents=True, exist_ok=True)
            src = native.OUT / "trial.c"
            src.write_text(trial)
            asm = dict(native.compile_unit(unit, "-O2", src, native.FLAGS + ["-da"]))[
                name
            ]
            code = native.link(
                name, asm, int(r["start"], 16), native.symbols_for(r, rows), "-O2"
            )
            greg = section(native.OUT / (unit + ".i.greg"), name)
            sched = section(native.OUT / (unit + ".i.sched2"), name)
            order = re.search(r";; (\d+) regs to allocate", greg)
            # Count stack references including saves and locals. A reference
            # alone does not establish that reload spilled a pseudo.
            refs = sum(
                (w >> 26) >= 32 and ((w >> 21) & 31) == 29
                for w, in struct.iter_unpack(">I", code)
            )
            times = re.findall(r";; total time = (\d+)", sched)
            if mask in (None, 15):
                require((code == goal) == (r["status"] == "match"), name)
            yield (
                name,
                mask,
                length,
                len(code),
                distance(goal, code),
                frame_size(code),
                refs,
                int(order[1]) if order else 0,
                len(times),
                sum(map(int, times)),
            )


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    write(
        OUT / "rtl.tsv",
        "name mask expected emitted edits frame stack_refs global_pseudos scheduled_blocks schedule_sum",
        measure(read_rom(p.parse_args().rom)),
    )
