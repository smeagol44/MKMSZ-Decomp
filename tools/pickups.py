"""Derive the live callback census from stock stage records, never from patches."""

import struct
import argparse
from pathlib import Path
from collections import Counter
from layout import read_rom

from layout import BASE, DELTA, OUT, layout, require, rows
from native import records


def setup(rom, text):
    """Find the manager materialization. Validate the clone call and both count paths."""
    marker = struct.pack(">4I", 0x3C03802F, 0x8C63CE20, 0x3C058004, 0x24A58ACC)
    require(rom.count(marker, text.start, text.end) == 1, text.name)
    site = rom.index(marker, text.start, text.end)
    (arg,) = struct.unpack_from(">I", rom, site - 4)
    require(arg == (0x24040019 if text.name == "overlay_fire" else 0x24040015), text.name)
    pos = site + 16
    a, b = struct.unpack_from(">2I", rom, pos)
    if b == 0xAC6206F4:
        require(a >> 16 == 0x2402, text.name)
        normal = maximum = a & 65535
        pos += 8
    else:
        block = struct.unpack_from(">11I", rom, site - 48)
        normal, maximum = block[3] & 65535, block[7] & 65535
        jump = 0x08000000 | (((text.vma + site - 8 - text.start) >> 2) & 0x3FFFFFF)
        require(
            block
            == (
                0x3C02802E,
                0x84427DC8,
                0x1C400005,
                0x24020000 + normal,
                0x3C03802F,
                0x8C63CE20,
                jump,
                0x24020000 + maximum,
                0x3C03802F,
                0x8C63CE20,
                0xAC6206F4,
            ),
            text.name,
        )
    hi, lo, call, store = struct.unpack_from(">4I", rom, pos)
    require(
        hi == 0x3C02802F and lo >> 16 == 0x2442 and call == 0x0C00A0C3 and store == 0xAC6206F8,
        text.name,
    )
    ptr = ((hi & 65535) << 16) + (lo & 32767) - (lo & 32768)
    return text.vma + pos + 8 - text.start, text.start + ptr - text.vma, normal, maximum


def locations(rom):
    regions = {r.name: r for r in layout()[0]}
    entries = {(r["scope"], int(r["start"], 16)): r for r in records()}
    seen = set()
    for row in rows("config/pickups.tsv"):
        scope = row["scope"]
        require(scope not in seen, scope)
        seen.add(scope)
        text = regions[scope]
        (data,) = [r for r in regions.values() if r.start == text.end]
        first, resource = (int(row[k], 16) for k in ("first", "resource"))
        (bank,) = [r for r in regions.values() if r.start == resource]
        slots, count = int(row["slots"]), int(row["count"])
        site, base, normal, maximum = setup(rom, text)
        require(
            first == base
            and 0 < count <= normal <= maximum <= 24
            and data.start <= first <= data.end - 48 * maximum,
            row,
        )
        ordinary = 0
        for i in range(maximum):
            offset = first + i * 48
            values = struct.unpack_from(">12I", rom, offset)
            kind, arg, callback = values[4:7]
            selector, source, state = values[9:]
            where = scope if callback >= BASE else "global"
            entry = entries[where, callback]
            require(
                selector < slots and state == 0 and 0x9B140 <= source - DELTA < 0xB4FC0, hex(offset)
            )
            (relative,) = struct.unpack_from(">I", rom, resource + selector * 4)
            require(4 * slots <= relative < bank.end - resource and relative % 4 == 0, hex(offset))
            category = "conditional" if i >= normal else "script" if kind == 4 else "ordinary"
            ordinary += category == "ordinary"
            yield dict(
                scope=scope,
                category=category,
                clone_site=f"{site:X}",
                stage=int(row["stage"]),
                index=i,
                offset=offset,
                kind=kind,
                parameter=arg,
                callback=callback,
                owner=where,
                name=entry["name"],
                status=entry["status"],
                selector=selector,
                bank=resource,
                descriptor=resource + relative,
                presentation=source,
            )
        require(ordinary == count, row)
    require(seen == {r["scope"] for r in rows("config/overlays.tsv")}, seen)


def audit(rom):
    OUT.mkdir(exist_ok=True)
    items = list(locations(rom))
    require(len(items) == len({r["offset"] for r in items}) == 96, "stage catalogs")
    require(
        Counter(r["category"] for r in items) == dict(ordinary=84, conditional=9, script=3),
        "classes",
    )
    lines = ["\t".join(items[0])]
    for item in items:
        lines.append(
            "\t".join(
                (
                    f"{v:08X}"
                    if k in ("offset", "callback", "bank", "descriptor", "presentation")
                    else str(v)
                )
                for k, v in item.items()
            )
        )
    (OUT / "pickups.tsv").write_text("\n".join(lines) + "\n")
    functions = set(r["name"] for r in items)
    print(
        len(items),
        "stock records,",
        len(functions),
        "scoped callbacks,",
        sum(r["status"] == "match" and r["name"] in functions for r in records()),
        "matching",
    )
    return items


def wiki_check(rom, root):
    ordinary = {r["offset"] for r in audit(rom) if r["category"] == "ordinary"}
    checked = set()
    for row in rows("config/pickups.tsv"):
        stage = row["scope"].split("_")[1].title()
        page = (root / f"Stage-Catalog-{stage}.md").read_text()
        table = page.split("## Ordinary pickup records", 1)[1].strip().split("\n\n")[0]
        for line in table.splitlines()[2:]:
            fields = [x.strip().strip(chr(96)) for x in line.split("|")[1:]]
            addr = int(fields[2], 0)
            require(
                addr not in checked
                and tuple(int(x, 0) & 0xFFFFFFFF for x in fields[4:16])
                == struct.unpack_from(">12I", rom, addr),
                (stage, hex(addr)),
            )
            checked.add(addr)
    require(checked == ordinary, "Wiki locations differ")
    print(len(checked), "ordinary records agree with all 12 Wiki words")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("rom")
    parser.add_argument("wiki", type=Path)
    args = parser.parse_args()
    wiki_check(read_rom(args.rom), args.wiki)
