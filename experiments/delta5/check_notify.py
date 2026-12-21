"""Link the 80084C44 experiment in isolation. No production manifest edits.

Preserved by Delta V from PR #122 (experiments/omega7b/check_notify.py at fea77b3d).
"""
import argparse
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

import ido_bss
import native
from layout import read_rom, require
from workbench import goal

NAME = "func_80084C44"
ENTRY = 0x80084C44
END = 0x80084D68


def compare(rom):
    blocks = ido_bss.parse(["name\tstart\tlayout", NAME + "\t800BC9C8\tpad2,2:1,3:1,4:4"])
    symbols = native.symbols_for({"scope": "global"}, native.records())
    with TemporaryDirectory() as directory:
        source = Path(__file__).with_name("wess_notify.c").resolve()
        with patch.object(native, "OUT", Path(directory)), patch.dict(native.IDO_BSS, blocks):
            code = native.link(NAME, source, ENTRY, symbols, "-O2")
    require(code == goal(rom, "global", ENTRY, END), "isolated link differs")
    print("80084C44 matches 292 bytes in isolation. No producer proof or coverage.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    compare(read_rom(parser.parse_args().rom))
