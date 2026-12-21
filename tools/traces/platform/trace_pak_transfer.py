"""Exercise stock Controller Pak save traversal, errors and publication with synthetic media."""
from argparse import ArgumentParser

from unicorn import UC_HOOK_CODE
from unicorn.mips_const import UC_MIPS_REG_SP

from engine_contracts import ARGS, STACK, Probe, phys
from layout import read_rom, require
from traces.platform.trace_pak_probe import DEVICE, QUEUE, READ, WRITE

TRANSFER, CHECK, SELECT, INODE = 0x8008C260, 0x80094300, 0x8009469C, 0x800943C4
BUFFER, NUMBER = 0x80304000, 0x80303000
CHAIN = [8, 9, 10, 0x101, 0x102, 11, 12, 13]


def exercise(p, mode, *, wrapper=False, flags=2, size=2048, offset=0, first=8, file=2,
             state=1, check=0, failure=None, chain=CHAIN):
    p.put(DEVICE, state)
    p.put(DEVICE + 4, QUEUE)
    p.put(DEVICE + 8, 0)
    p.put(DEVICE + 0x50, 16)
    p.put(DEVICE + 0x54, 8)
    p.put(DEVICE + 0x58, 24)
    p.put(DEVICE + 0x5C, 40)
    p.put(DEVICE + 0x60, 7)
    p.put(DEVICE + 0x64, 2, 1)
    p.put(DEVICE + 0x65, 1, 1)
    p.put(NUMBER, file & 0xFFFFFFFF)
    events = []
    stubs = {CHECK: check, SELECT: 0, INODE: 0, READ: 0, WRITE: 0}

    # The full transfers execute the resident inode loader too.
    if wrapper:
        del stubs[INODE]
    images = [bytearray(256), bytearray(256)]
    for page, link in zip(chain, chain[1:] + [1]):
        off = 2 * (page & 255)
        if off < 256 and page >> 8 < 2:
            images[page >> 8][off:off + 2] = link.to_bytes(2, "big")
    for bank, image in enumerate(images):
        image[1] = sum(image[2 if bank else 14:]) & 255

    def service(cpu, pc, *_):
        if pc not in stubs:
            return
        a, b, c, d = map(p.reg, ARGS)
        bank = p.get(DEVICE + 0x65, 1)
        if pc == CHECK:
            require(a == DEVICE, "ID device")
            events.append(("id",))
            return
        if pc == SELECT:
            require(a == DEVICE, "selection device")
            events.append(("select", bank))
        elif pc == INODE:
            require(a == DEVICE and c == 0 and d < 2, "read inode")
            events.append(("inode", d))
            cpu.mem_write(phys(b), bytes(images[d]))
        else:
            require((a, b) == (QUEUE, 0), "RAM queue")
            if pc == WRITE:
                require(p.get(p.reg(UC_MIPS_REG_SP) + 16) == 0, "RAM mode")
            if wrapper and bank == 0 and 8 <= c < 24:
                require(pc == READ, "valid inode must not need repair")
                index, offset = divmod(c - 8, 8)
                if not offset:
                    events.append(("inode", index))
                cpu.mem_write(phys(d), bytes(images[index][32*offset:32*(offset + 1)]))
            elif wrapper and bank == 0 and 24 <= c < 40:
                index, offset = divmod(c - 24, 8)
                require(pc == WRITE and cpu.mem_read(phys(d), 32) ==
                        images[index][32*offset:32*(offset + 1)], "mirror refresh")
                events.append(("mirror", index, offset))
            elif c == 40 + file and bank == 0:
                if pc == READ:
                    p.fill(d, 32, 0xA5)
                    p.put(d + 6, first, 2)
                    p.put(d + 8, flags, 1)
                    events.append(("directory",))
                else:
                    require(p.get(d + 6, 2) == first and p.get(d + 8, 1) == flags | 2,
                            "published directory")
                    events.append(("publish",))
            else:
                events.append(("write" if pc == WRITE else "read", bank, c, d))
        stubs[pc] = 9 if events[-1] == failure else 0

    hook = p.cpu.hook_add(UC_HOOK_CODE, service)
    try:
        if wrapper:
            entry = 0x80001ED8 if mode else 0x80001D08
            args = (DEVICE, NUMBER, BUFFER)
        else:
            entry = TRANSFER
            args = (DEVICE, file & 0xFFFFFFFF, mode, offset & 0xFFFFFFFF)
            p.put(STACK + 16, size & 0xFFFFFFFF)
            p.put(STACK + 20, BUFFER)
        code = p.run(entry, args=args, stubs=stubs, count=30000)[0]
    finally:
        p.cpu.hook_del(hook)
    return code, events


def check_transfer(rom):
    p = Probe(rom)
    for kwargs in ({"file": -1}, {"file": 16}, {"size": 0}, {"size": -32},
                   {"size": 33}, {"offset": -32}, {"offset": 1}, {"state": 0}):
        require(exercise(p, 0, **kwargs) == (5, []), "argument rejection")
    require(exercise(p, 0, check=2) == (2, [("id",)]), "changed ID")
    for page in (0, 1, 6, 128, 0x100, 0x201):
        require(exercise(p, 0, first=page)[0] == (5 if page == 1 else 3), "first page")
    require(exercise(p, 0, flags=0)[0] == 6, "read gate")
    for mode, flags in ((0, 2), (1, 2), (1, 0)):
        code, events = exercise(p, mode, flags=flags, wrapper=True, check=4)
        blocks = [("write" if mode else "read", page >> 8, (page & 255)*8 + i,
                   BUFFER + n*256 + i*32) for n, page in enumerate(CHAIN) for i in range(8)]
        require(code == 0 and [e for e in events if e[0] in ("read", "write")] == blocks,
                "64 ordered block calls")
        require([e[1] for e in events if e[0] == "inode"] == [0, 1, 0], "inode reuse")
        require([e for e in events if e[0] == "mirror"] ==
                [("mirror", bank, i) for bank in (0, 1, 0) for i in range(8)], "mirror copies")
        require([e[1] for e in events if e[0] == "select"] == [0, 1, 0, 1, 0] + ([] if flags else [0]),
                "device bank sequence")
        require((events[-1] == ("publish",)) == (flags == 0), "first write publication")
    code, events = exercise(p, 0, wrapper=True, failure=("mirror", 0, 1))
    require(code == 0 and events.count(("mirror", 0, 1)) == 2 and
            len([e for e in events if e[0] == "read"]) == 64, "ignored mirror write status")
    code, events = exercise(p, 0, size=64, offset=31*32)
    require(code == 0 and [e for e in events if e[0] == "read"] ==
            [("read", 1, 15, BUFFER), ("read", 1, 16, BUFFER + 32)], "nonzero offset")
    for link in (1, 0x200, 0x180):
        code, events = exercise(p, 1, flags=0, chain=[8, link])
        require(code == (5 if link == 1 else 3) and events[-1] == ("inode", 0),
                "bad continuation after first page")
    for failure in (("select", 0), ("directory",), ("inode", 1), ("select", 1),
                    ("write", 0, 67, BUFFER + 96), ("publish",)):
        code, events = exercise(p, 1, flags=0, failure=failure)
        require(code == 9 and events[-1] == failure, ("error boundary", failure))


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    check_transfer(read_rom(parser.parse_args().rom))
    print("Pak arguments, page validation, 4 save traversals, offset and failure boundaries passed")
