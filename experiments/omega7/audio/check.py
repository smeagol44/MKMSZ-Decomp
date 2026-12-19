"""Link isolated IDO trials in temporary storage. No manifest or report edits."""
import argparse
from contextlib import chdir
from difflib import SequenceMatcher
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

import ido_bss
import native
from layout import read_rom, layout
from trial import disasm

# Entry, exclusive end, proposed BSS section origin, access layout.
CASES = (
    (0x80084C44, 0x80084D68, "800BC9C8", "pad2,2:1,3:1,4:4"),
    (0x80084D68, 0x80084E48, "800BC9D0", "0:2,4:4,8:4"),
    (0x80084E48, 0x80084F34, "800BC9DC", "0:2,4:4,8:4"),
    (0x800850CC, 0x8008510C, "800BC9F8", "0:4"),
    (0x80086B34, 0x80086CD8, "800BCD30", "0:4,4:4,8:4,C:4"),
    (0x80087E94, 0x80087F9C, "800BCDD0", "0:4,4:4"),
)


def check(rom):
    root = Path.cwd()
    resident = next(r for r in layout()[0] if r.name == "global")
    delta = resident.start - resident.vma
    script = Path("config/symbols.ld").read_text()
    symbols = native.symbols_for({"scope": "global"}, native.records())
    for entry, end, origin, fields in CASES:
        name = f"func_{entry:X}"
        source = Path(__file__).resolve().with_name(f"{entry:X}.c")
        blocks = ido_bss.parse(["name\tstart\tlayout", f"{name}\t{origin}\t{fields}"])
        with TemporaryDirectory() as directory, chdir(directory):
            Path(".toolchain").symlink_to(root / ".toolchain", target_is_directory=True)
            Path("config").mkdir()
            # Defer just this body's absolute call label to its ELF definition.
            Path("config/symbols.ld").write_text(script.replace(f"{name} = 0x{entry:X};", ""))
            unit = Path("probe.c")
            unit.write_text(source.read_text().replace('#include "', f'#include "{root}/src/'))
            with patch.object(native, "OUT", Path(directory)), patch.dict(native.IDO_BSS, blocks):
                got = native.link(name, unit.resolve(), entry, symbols, "-O2")
        target = disasm(rom[entry + delta:end + delta], entry)
        result = disasm(got, entry)
        ops = SequenceMatcher(None, target, result, autojunk=False)
        edits = sum(max(b-a, d-c) for op, a, b, c, d in ops.get_opcodes() if op != "equal")
        print(f"{entry:X} compiled {len(got)}/{end-entry} bytes, edits {edits}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    check(read_rom(parser.parse_args().rom))
