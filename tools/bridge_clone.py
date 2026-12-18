"""Review-only Bridge clone pilot. No build, manifest or ROM edits."""
import argparse
from hashlib import sha256
from pathlib import Path

from unicorn import (UC_ERR_WRITE_PROT, UC_HOOK_MEM_WRITE, UC_PROT_EXEC,
                     UC_PROT_READ, UcError)
from unicorn.mips_const import (UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2,
                                UC_MIPS_REG_PC, UC_MIPS_REG_V0)

from engine_contracts import (CONTROLLER_COUNT, CURRENT, FREE_CONTROLLER,
                              OBJECT, PARENT, POOL, STRIDE, Probe, phys)
from layout import read_rom, require
import native
from workbench import goal

SCOPE = "overlay_bridge"
START, END = 0x802EE638, 0x802EEAE0
CLONE, STORE, WAIT = 0x802EEA78, 0x802EEA90, 0x80028794
NAME = "func_802EE638"


def compile_pilot():
    native.OUT = Path("build/bridge-clone")
    native.OUT.mkdir(parents=True, exist_ok=True)
    units = list(native.compile_unit("bridge_pilot", "-O2", Path("tests/bridge_clone.c")))
    require(len(units) == 1 and units[0][0] == NAME, "expected one complete GCC function")
    rows = native.records()
    require(not any(r["scope"] == SCOPE and int(r["start"], 16) < END and
                    int(r["end"], 16) > START for r in rows), "production overlap")
    symbols = native.symbols_for({"scope": SCOPE}, rows)
    # These two table addresses are local to the Bridge bank.
    symbols += "field_802F20EC = 0x802F20EC;\nfield_802F20F4 = 0x802F20F4;\n"
    return native.link(NAME, units[0][1], START, symbols, "-O2")


def exercise(rom, code, head, protected):
    p = Probe(rom, SCOPE)
    if code is not None:
        p.cpu.mem_write(phys(START), code)
    p.put(CURRENT, PARENT)
    p.put(CONTROLLER_COUNT, 1, 2)
    p.put(PARENT, 0)
    p.put(PARENT + 0x6E0, 0)
    p.put(0x802E73DC, OBJECT)
    p.put(FREE_CONTROLLER, head)
    p.put(POOL, 0)
    p.fill(POOL + 4, STRIDE - 4, 0xA5)
    # Enter at the JAL, after argument preparation and before its delay slot.
    p.reg(UC_MIPS_REG_A0, 0x15)
    p.reg(UC_MIPS_REG_A1, 0x800604CC)
    p.reg(UC_MIPS_REG_A2, PARENT)
    p.reg(UC_MIPS_REG_V0, 0x12345678)
    if protected:
        p.cpu.mem_protect(0, 0x1000, UC_PROT_READ | UC_PROT_EXEC)
    writes = []

    def watch(cpu, access, address, width, value, data):
        pc = p.reg(UC_MIPS_REG_PC)
        if CLONE + 8 <= pc <= STORE:
            writes.append((pc, p.reg(UC_MIPS_REG_V0), address, width, value & 0xFFFFFFFF))

    p.cpu.hook_add(UC_HOOK_MEM_WRITE, watch)
    before = p.get(0x6E0)
    error = None
    try:
        p.run(CLONE, WAIT)
    except UcError as exc:
        if not protected or exc.errno != UC_ERR_WRITE_PROT:
            raise
        error = exc.errno
    require(bool(error) == protected, "synthetic write protection")
    require(writes == [(STORE, head, phys(head + 0x6E0), 4, OBJECT)], writes)
    require(p.get(PARENT + 0x700) == 0x12345678, "clone delay slot")
    require(p.get(CURRENT) == PARENT and p.get(PARENT) == head, "controller links")
    require(p.get(FREE_CONTROLLER) == 0 and
            p.get(CONTROLLER_COUNT, 2) == 1 + bool(head), "free list/count")
    require(p.get(0x6E0) == (before if head or protected else OBJECT), "low word")
    if head:
        require(p.get(head + 0x6E0) == OBJECT, "new child's actor")
    if not error:
        require(p.reg(UC_MIPS_REG_A0) == 60, "wait argument")
    return (writes, error, p.get(0x6E0), bytes(p.cpu.mem_read(phys(POOL), STRIDE)),
            bytes(p.cpu.mem_read(phys(PARENT), STRIDE)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    rom = read_rom(parser.parse_args().rom)
    code = compile_pilot()
    require(len(code) == END - START and code == goal(rom, SCOPE, START, END),
            "complete linked text differs")
    print(f"{SCOPE} {NAME} {len(code)} bytes {sha256(code).hexdigest()}")
    for label, head, protected in (("one free", POOL, False), ("empty", 0, False),
                                   ("empty, low page protected", 0, True)):
        original = exercise(rom, None, head, protected)
        trial = exercise(rom, code, head, protected)
        require(trial == original, label)
        print(f"{label} passed, issued at {STORE:08X}, target {head + 0x6E0:08X}")


if __name__ == "__main__":
    main()
