"""Build the external source profile. Never install a masked signature."""

import json
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from frontier import write
from layout import OUT, digest, require, rows
from sdk import probe
from sdk_asm import VARIANT, compile_asm
from sdk_exact import check, pfs_object


def catalog():
    combined = {r["start"]: r for r in rows("config/sdk.tsv")}
    for r in rows("config/sdk_external.tsv"):
        old = combined.get(r["start"], r)
        require(all(old[k] == r[k] for k in ("size", "name")), r)
        combined[r["start"]] = r
    return list(combined.values())


def compile_sdk(rom, root, maintained):
    folder = OUT / "sdk"
    folder.mkdir(exist_ok=True)
    units = [
        str(p.relative_to(root / "src").with_suffix(""))
        for group in ("os", "io")
        for p in sorted((root / "src" / group).glob("*.c"))
    ]
    require(
        len(units) == 159 and len(set(Path(u).name for u in units)) == len(units),
        "expected pinned ultralib os/io source tree",
    )
    with ThreadPoolExecutor(4) as pool:
        inventory = [
            hit
            for hits in pool.map(lambda u: probe(rom, root, "I", u), units)
            for hit in hits
        ]
    (OUT / "sdk_extended.json").write_text(json.dumps(inventory, indent=2))
    exact, variant = {}, {}
    report = check(rom, "I", inventory=inventory, accepted=exact)
    amended = check(rom, "I", pfs_object(), inventory=inventory, accepted=variant)
    report.extend(("I+clear", *r[1:]) for r in amended if r[1] == "io/pfsisplug")
    write(
        OUT / "sdk_extended.tsv",
        "version unit pc name bytes relocations status missing differing_offsets",
        report,
    )
    for pc, item in variant.items():
        if item[1] == "io/pfsisplug":
            require(pc not in exact, pc)
            exact[pc] = item
    assembled, addresses = compile_asm(rom, root)
    require(not exact.keys() & assembled.keys(), "SDK compiler and assembler overlap")
    write(OUT / "sdk_asm.tsv", "symbol address", sorted((k, f"{v:08X}") for k, v in addresses.items()))
    exact.update(assembled)
    observed = []
    replacements = {}
    end = 0
    for pc, (name, unit, code) in sorted(exact.items()):
        start = int(pc, 16)
        require(
            end <= start and 0x8007CBD0 <= start < start + len(code) <= 0x80098270, pc
        )
        end = start + len(code)
        profile = "I+clear" if unit == "io/pfsisplug" else "I"
        if pc in assembled:
            profile = "I+asm+signal" if unit == VARIANT else "I+asm"
        observed.append(
            dict(
                start=pc,
                size=str(len(code)),
                name=name,
                unit=unit,
                profile=profile,
                sha256=digest(code),
            )
        )
        path = folder / (pc + ".bin")
        path.write_bytes(code)
        replacements["global", start] = (len(code), path)
    require(
        observed == rows("config/sdk_external.tsv"), "external SDK verification drift"
    )
    # The queue implementation is already compiled from maintained C. Compare
    # both producers and let the external profile supply this range only once.
    for (scope, pc), (size, path) in maintained.items():
        if scope != "global":
            continue
        for (_, addr), (n, local) in replacements.items():
            if pc < addr + n and addr < pc + size:
                require(
                    pc == addr == 0x8008ECA0
                    and size == n
                    and path.read_bytes() == local.read_bytes(),
                    "SDK overlap",
                )
    return replacements
