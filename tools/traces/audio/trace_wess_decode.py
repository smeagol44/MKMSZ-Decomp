"""Replay the optional decoder call and four data stubs on stock code."""
import argparse

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_SP

from engine_contracts import ARGS, Probe
from layout import read_rom, require


def check(rom):
    p = Probe(rom)
    require(p.get(0x800BA594) == 0, "initial decoder")
    require(p.get(0x800BA590) == 0, "initial error hook")
    for entry, words, expected in ((0x80083EA4, 1, 1), (0x80083EB0, 1, 0x800BA588),
                                   (0x80083EC0, 4, 0), (0x80083ED8, 1, None)):
        for arg in (0, 0xFFFFFFFF):
            sp = p.reg(UC_MIPS_REG_SP)
            result, _, writes = p.run(entry, args=(arg,) * words, watch=(sp, sp + 20))
            require((expected is None or result == expected) and writes == list(range(words * 4)),
                    ("stub result or argument spills", hex(entry)))

    # Intercept a synthetic callback only. Its response tests return forwarding.
    target = 0x80310000
    calls = []

    def observe(*_):
        sp = p.reg(UC_MIPS_REG_SP)
        calls.append((*map(p.reg, ARGS[:4]), p.get(sp + 16)))

    p.cpu.hook_add(UC_HOOK_CODE, observe, begin=target, end=target)
    for i, callback in enumerate((0, target, 0)):
        p.run(0x80083BA8, args=(callback,))
        require(p.get(0x800BA594) == callback and p.get(0x800BA590) == 0, "hook isolation")
        for encoding in (0, 1, 255, 0x12345678):
            calls.clear()
            args = (encoding, 0x80324000, 0x123456, 0x80330000)
            sp = p.reg(UC_MIPS_REG_SP)
            size = 0x1000 + i
            p.put(sp + 16, size)
            result = p.run(0x80083BB4, args=args, stubs={target: 0xFFFFFFF9})[0]
            expected = [(encoding & 255, *args[1:], size)] if callback else []
            require(calls == expected and result == (0xFFFFFFF9 if callback else 0xFFFFFFFF)
                    and p.reg(UC_MIPS_REG_SP) == sp, ("optional decoder", i, encoding))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    check(read_rom(parser.parse_args().rom))
    print("8 data stub cases and 12 decoder calls passed")
