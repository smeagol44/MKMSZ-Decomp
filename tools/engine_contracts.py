"""Bounded stock N64 contract tests. No game boot or production C changes.

Run from repository root with the local verified ROM and research dependencies.
All synthetic memory and report output stays local; no original bytes are exported.
"""
import argparse
from collections import Counter, defaultdict
import csv
import json
from pathlib import Path
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.mips_const import (
    UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2, UC_MIPS_REG_A3,
    UC_MIPS_REG_PC, UC_MIPS_REG_RA, UC_MIPS_REG_SP, UC_MIPS_REG_V0,
    UC_MIPS_REG_S4, UC_MIPS_REG_S5,
)

from behavior import Machine
from census import census
from layout import DELTA, layout, read_rom, require, rows

RETURN = 0x803FFFE0
STACK = 0x803E0000
CURRENT = 0x802ECE20
FREE_CONTROLLER = 0x80111DC8
CONTROLLER_COUNT = 0x802C1A86
SENTINEL = 0x80111EAC
POOL = 0x800EED80
STRIDE = 0x720
FREE_ACTOR = 0x802D0E34
PARENT = 0x80300000
OBJECT = 0x80301000
MESSAGE = 0x80310000
STATE = 0x80311000
DESCRIPTOR = 0x80312000
ROW = 0x80313000
DRIVER = 0x80314000
STUB = 0x80315000
QUEUE_PAYLOAD = 0x800BA7A0
QUEUE_OPCODES = 0x800BC7A0
QUEUE_COUNT = 0x800A808C
QUEUE_FULL = 0x800A8090
QUEUE_CURSOR = 0x800A8094

ARGS = (UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2, UC_MIPS_REG_A3)


def phys(address):
    return address & 0x1FFFFFFF


class Probe:
    def __init__(self, rom, scope="global"):
        self.m = Machine(rom[0x1000:0xB4FC0], False)
        self.cpu = self.m.cpu
        if scope != "global":
            region = next(r for r in layout()[0] if r.name == scope)
            self.cpu.mem_write(phys(region.vma), rom[region.start:region.end])
        self.reg(UC_MIPS_REG_SP, STACK)

    def reg(self, register, value=None):
        if value is not None:
            self.cpu.reg_write(register, value)
        return self.cpu.reg_read(register)

    def put(self, addr, value, size=4):
        self.cpu.mem_write(phys(addr), value.to_bytes(size, "big"))

    def get(self, addr, size=4):
        return int.from_bytes(self.cpu.mem_read(phys(addr), size), "big")

    def fill(self, addr, count, byte):
        self.cpu.mem_write(phys(addr), bytes([byte])*count)

    def run(self, start, end=RETURN, args=(), stubs=None, count=10000, watch=None):
        """Execute a bounded instruction slice. Stubs model explicitly named dependencies."""
        self.reg(UC_MIPS_REG_RA, RETURN)
        for r, v in zip(ARGS, args):
            self.reg(r, v)
        reads, writes = set(), set()
        stubs = stubs or {}

        def intercept(uc, pc, *_):
            if pc == end:
                uc.emu_stop()
            elif pc in stubs:
                self.reg(UC_MIPS_REG_V0, stubs[pc])
                self.reg(UC_MIPS_REG_PC, self.reg(UC_MIPS_REG_RA))

        def observe(target):
            def cb(uc, access, address, size, value, user):
                if watch:
                    lo, hi = map(phys, watch)
                    target.update(range(max(lo, phys(address)), min(hi, phys(address)+size)))
            return cb

        hooks = [self.cpu.hook_add(UC_HOOK_CODE, intercept)]
        if watch:
            lo, hi = map(phys, watch)
            hooks += [self.cpu.hook_add(UC_HOOK_MEM_READ, observe(reads), begin=lo, end=hi-1),
                      self.cpu.hook_add(UC_HOOK_MEM_WRITE, observe(writes), begin=lo, end=hi-1)]
        try:
            self.cpu.emu_start(start, 0x803FFFFC, count=count)
            require(self.reg(UC_MIPS_REG_PC) == end, ("slice limit", hex(start), hex(self.reg(UC_MIPS_REG_PC))))
        finally:
            for hook in hooks:
                self.cpu.hook_del(hook)
        base = phys(watch[0]) if watch else 0
        return self.reg(UC_MIPS_REG_V0), sorted(p-base for p in reads), sorted(p-base for p in writes)


def allocator_tests(rom):
    p = Probe(rom)
    # Stop before context_save: no scheduler context, CP0 or gameplay is modeled.
    p.run(0x80028280, 0x800282F4)
    chain = []
    node = p.get(FREE_CONTROLLER)
    while node:
        require(node not in chain and len(chain) < 70, "unexpected free list")
        chain.append(node)
        node = p.get(node)
    require(chain == [POOL + i*STRIDE for i in range(65)], "initial free links")
    require(p.get(CURRENT) == SENTINEL and p.get(CONTROLLER_COUNT, 2) == 0, "init state")
    # Count linked nodes, not claimed physical pool ownership. The 65th entry
    # is at base + 64*stride; this alone does not establish backing ownership.
    p.reg(UC_MIPS_REG_SP, STACK)
    for i, addr in enumerate(chain):
        got, _, _ = p.run(0x8002830C, args=(0x35, RETURN))
        require(got == addr and p.get(CONTROLLER_COUNT, 2) == i+1, "allocation order/count")
    require(p.get(FREE_CONTROLLER) == 0, "depleted free head")
    before = (p.get(SENTINEL), p.get(CONTROLLER_COUNT, 2), p.get(CURRENT))
    got, _, _ = p.run(0x8002830C, args=(0x35, RETURN))
    require(got == 0 and before == (p.get(SENTINEL), p.get(CONTROLLER_COUNT, 2), p.get(CURRENT)), "exhaustion")
    p.run(0x80028408, args=(chain[-1],))
    require(p.get(FREE_CONTROLLER) == chain[-1] and p.get(CONTROLLER_COUNT, 2) == 64, "remove/recycle")
    got, _, _ = p.run(0x8002830C, args=(0x35, RETURN))
    require(got == chain[-1] and p.get(FREE_CONTROLLER) == 0, "reallocate")

    # Canary-filled reused child and distinct current parent: exact inherited
    # fields and explicit writes, not a full clone or a zeroed controller.
    p = Probe(rom)
    child = PARENT + STRIDE
    p.fill(PARENT, STRIDE, 0x5A)
    p.fill(child, STRIDE, 0xA5)
    p.put(CURRENT, PARENT)
    p.put(FREE_CONTROLLER, child)
    p.put(child, 0)
    p.put(PARENT, 0)
    p.put(CONTROLLER_COUNT, 1, 2)
    for off in (0x6E0, 0x6E4, *range(0x6F4, 0x71C, 4)):
        p.put(PARENT+off, 0x12340000+off)
    got, _, writes = p.run(0x8002830C, args=(0x35, RETURN), watch=(child, child+STRIDE))
    require(got == child and p.get(PARENT) == child and p.get(CURRENT) == PARENT, "insert/current")
    inherited = (0x6E0, 0x6E4, *range(0x6F4, 0x71C, 4))
    require(all(p.get(child+off) == p.get(PARENT+off) for off in inherited), "inherited fields")
    require(p.get(child+0x6B2, 2) == 0xA5A5 and p.get(child+0x680) == 0xA5A5A5A5,
            "unwritten reused fields")
    require(p.get(child+8) == RETURN and p.get(child+0xC) == child+0x628 and
            p.get(child+0x10) == child+0x628 and p.get(child+0x6D8, 2) == 0x35 and
            p.get(child+0x6DA, 2) == 1, "child startup")

    p.put(FREE_ACTOR, OBJECT)
    p.fill(OBJECT, 0x118, 0xA5)
    p.put(OBJECT, 0)
    got, _, actor_writes = p.run(0x800245A4, watch=(OBJECT, OBJECT+0x118))
    require(got == OBJECT and p.get(FREE_ACTOR) == 0, "actor allocate")
    expected = bytearray(0x118)
    struct.pack_into(">I", expected, 0x88, 0x01000100)
    struct.pack_into(">H", expected, 0x90, 0xFFFF)
    require(bytes(p.cpu.mem_read(phys(OBJECT), 0x118)) == expected and len(actor_writes) == 0x118, "actor defaults")
    require(p.run(0x800245A4)[0] == 0, "actor exhausted")
    source = bytes(i % 251 for i in range(0x118))
    p.cpu.mem_write(phys(OBJECT), source)
    dest = OBJECT + 0x118
    p.fill(dest, 0x118, 0xA5)
    _, _, clone_writes = p.run(0x80024604, args=(dest, OBJECT), watch=(dest, dest+0x118))
    require(len(clone_writes) == 0x118 and bytes(p.cpu.mem_read(phys(dest),0x118)) == source,
            "actor copy transfers complete object including link word")
    p.put(PARENT+0x6E0, OBJECT)
    require(p.run(0x80028128, args=(0,0,0))[0] == 0 and p.get(PARENT+0x6E0) == 0, "prepare overwrites parent field")
    p.put(PARENT+0x6E0, OBJECT)
    p.put(ROW, 0)
    require(p.run(0x800281A0, args=(ROW,0,0,0))[0] == 0 and p.get(PARENT+0x6E0) == 0, "selector propagates null")
    return dict(initial_linked_nodes=len(chain), first=hex(chain[0]), last=hex(chain[-1]),
                allocation_returns_before_null=len(chain), remove_reallocate=True,
                inherited_word_offsets=[hex(x) for x in inherited], child_written_bytes=len(writes),
                actor_written_bytes=len(actor_writes), actor_copy_bytes=len(clone_writes),
                prepare_and_selector_clear_current_actor_on_failure=True)


def forced_null_callers(rom):
    """Stock call-to-next-callee slices; mapped low memory records the address, not hardware fault behavior."""
    out = []
    for scope, entry, site, expected in (
        ("global", 0x80044CB4, 0x80044D2C, [0x680]),
        ("global", 0x80047E10, 0x80047F4C, [0x680,0x684,0x688]),
        ("overlay_fire", 0x802EEF98, 0x802EF43C, [0x6E0]),
    ):
        p = Probe(rom, scope)
        p.put(CURRENT, PARENT)
        p.put(FREE_CONTROLLER, 0)
        p.put(0x802E73DC, OBJECT)
        p.reg(UC_MIPS_REG_A2, PARENT)  # Fire's call delay slot writes the parent.
        p.reg(UC_MIPS_REG_S4, 0x11223344)
        p.reg(UC_MIPS_REG_S5, 0x55667788)
        _, _, writes = p.run(site, 0x80028794, watch=(0, 0x1000))
        want = sorted(i for off in expected for i in range(off, off+4))
        require(writes == want, (scope, hex(site), writes))
        require(p.get(FREE_CONTROLLER) == 0, "allocator changed exhausted list")
        out.append(dict(scope=scope, entry=f"{entry:08X}", call=f"{site:08X}",
                        synthetic_low_word_stores=[hex(x) for x in expected]))
    return out


def needed(mask, setup=False):
    result = set(range(4))
    for bit, offsets in ((1,[4]),(2,[5]),(4,[6,7]),(8,[8,9]),(16,[10]),(32,[12,13]),(64,[16,17,18,19])):
        if mask & bit:
            result.update(offsets)
    if setup and mask & 0x100:
        result.add(11)
    return sorted(result)


def sound_tests(rom):
    p = Probe(rom)
    # No external audio driver. A synthetic no-op target stands in for the
    # driver dispatch; 80083CBC/80083CC4 (rate helpers) are modeled returns.
    p.put(0x800A7FD0, DRIVER)
    for off in (0x24, 0x30, 0x34):
        p.put(DRIVER+off, STUB)
    p.put(STUB, 0x03E00008)  # synthetic jr ra
    p.put(STUB+4, 0)
    p.put(DESCRIPTOR, ROW)
    cases = 0
    for mask in (*range(0x200), 0x80000000, 0x8000010B):
        for start, args, setup in ((0x80080ADC, (STATE,MESSAGE), False),
                                  (0x8007E90C, (STATE,DESCRIPTOR,MESSAGE), True)):
            p.fill(STATE, 0x80, 0)
            p.fill(MESSAGE, 20, 0xA5)
            p.put(MESSAGE, mask)
            try:
                _, read, written = p.run(start, args=args, stubs={0x80083CBC:120,0x80083CC4:0}, watch=(MESSAGE,MESSAGE+20))
            except Exception as e:
                raise RuntimeError((hex(start),hex(mask),hex(p.reg(UC_MIPS_REG_PC)),hex(p.reg(UC_MIPS_REG_RA)),hex(p.reg(UC_MIPS_REG_SP)))) from e
            require(read == needed(mask, setup) and not written, (hex(start),hex(mask),read,written))
            cases += 1
    # Null record is permitted by both consumers; not by a successful transport.
    for start, args in ((0x80080ADC,(STATE,0)), (0x8007E90C,(STATE,DESCRIPTOR,0))):
        p.fill(STATE, 0x80, 0)
        _, read, written = p.run(start, args=args, stubs={0x80083CBC:120,0x80083CC4:0}, watch=(MESSAGE,MESSAGE+20))
        require(not read and not written, "null consumer")
    # Actual submission, actual byte copy, synthetic queue state and modeled
    # synchronization only. Transport copies ALL 20 bytes, even with mask 0x0B.
    p.fill(MESSAGE, 20, 0xA5)
    p.put(MESSAGE, 0x0B)
    p.put(QUEUE_COUNT, 0)
    p.put(QUEUE_FULL, 0)
    p.put(QUEUE_CURSOR, QUEUE_PAYLOAD)
    _, read, written = p.run(0x80080D40, args=(0x11,MESSAGE),
                             stubs={0x80083C3C:0,0x80083C7C:0}, watch=(MESSAGE,MESSAGE+20))
    require(read == list(range(20)) and not written, "all payload bytes copied")
    require(p.get(QUEUE_COUNT)==1 and p.get(QUEUE_OPCODES,1)==11 and
            p.get(QUEUE_CURSOR)==QUEUE_PAYLOAD+24 and p.get(QUEUE_PAYLOAD)==0x11 and
            bytes(p.cpu.mem_read(phys(QUEUE_PAYLOAD+4),20)) == bytes(p.cpu.mem_read(phys(MESSAGE),20)), "queue contents")
    p.put(QUEUE_FULL, 1)
    _, blocked_reads, blocked_writes = p.run(0x80080D40, args=(0x11,MESSAGE),
                                            stubs={0x80083C3C:0,0x80083C7C:0}, watch=(MESSAGE,MESSAGE+20))
    require(not blocked_reads and not blocked_writes and p.get(QUEUE_CURSOR)==QUEUE_PAYLOAD+24,
            "full queue skips payload reads")
    return dict(consumer_mask_cases=cases, null_consumer_cases=2, queue_full_payload_reads=blocked_reads,
                mask_0B_reads=needed(0x0B), mask_100_setup_reads=needed(0x100,True),
                mask_100_update_reads=needed(0x100), transport_reads=read)


def fire_setup_slice(rom):
    out = []
    for status in (0,3):
        changed = set()
        for canary in (0xA5, 0x5A):
            p = Probe(rom, "overlay_fire")
            buf = STACK + 0x40
            p.fill(buf,20,canary)
            p.put(STACK+0x38,24)
            p.reg(UC_MIPS_REG_V0,24)
            # Actual branch, initializer and delay-slot store; split from
            # playback. Two poison patterns distinguish preserved bytes
            # from deterministic overwrites without a delay-slot write hook.
            p.run(0x802EF4AC, 0x80080D40,
                  stubs={0x80064E90:status,0x80015FD8:0,0x80080A88:0,
                         0x800008D4:0,0x800008DC:0})
            data = bytes(p.cpu.mem_read(phys(buf),20))
            changed.update(i for i,v in enumerate(data) if v != canary)
            require(p.get(buf)==(0x0B if status != 3 else int.from_bytes(bytes([canary])*4,"big")), "Fire mask")
        require(sorted(changed) == (needed(0x0B) if status != 3 else [4]), ("Fire changes", status, changed))
        out.append(dict(modeled_audio_status=status, changed_bytes_two_canaries=sorted(changed),
                        mask_initialized=status != 3))
    return out


def caller_report(rom):
    """Direct call-site inventory only: no proof of runtime reachability or ownership."""
    census(rom)
    targets = {"8002830C":"controller_clone", "800245A4":"actor_alloc",
               "800281A0":"actor_selector", "80080D40":"sound_update"}
    maintained = {(r["scope"],r["start"]) for r in rows("config/functions.tsv")}
    # SDK/context extents remain outside this unmaintained-caller inventory.
    for path in ("config/sdk.tsv", "config/sdk_external.tsv", "config/context.tsv"):
        maintained.update(("global", r["start"]) for r in rows(path))
    entries = {(r["scope"],r["entry"]):r for r in rows("build/entries.tsv")}
    sites = defaultdict(set)
    for r in rows("build/flow.tsv"):
        if r["kind"] == "call" and r["target"] in targets:
            sites[r["scope"],r["site"],r["target"]].add(r["entry"])
    counts = Counter(targets[t] for _,_,t in sites)
    unresolved = defaultdict(set)
    for (s,site,t), owners in sites.items():
        for a in owners:
            if (s,a) not in maintained:
                unresolved[s,a].add(targets[t])
    rows_out = []
    for (s,a), names in sorted(unresolved.items()):
        e = entries[s,a]
        rows_out.append(dict(scope=s,entry=a,bytes=int(e["bytes"]),extent_class=e["class"],
                             contracts=",".join(sorted(names))))
    rows_out.sort(key=lambda r:(-r["bytes"],r["scope"],r["entry"]))
    # Information only: not a promotion or ownership queue.
    for r in rows_out:
        r["ownership_note"] = ("Opus reservation #35" if (r["scope"],r["entry"]) == ("global","80056A8C")
                               else "unreviewed")
    out = Path("build/engine-contract-callers.tsv")
    with out.open("w",newline="") as f:
        w = csv.DictWriter(f,fieldnames=list(rows_out[0]),delimiter="\t",lineterminator="\n")
        w.writeheader(); w.writerows(rows_out)
    # Canonical Sounds-and-Music.md documents 564 ten-byte descriptors.
    # Search a small literal window only: no computed argument or lifetime proof.
    seq = struct.unpack_from(">H", rom, 0x800A1730 + 10*0x17A - DELTA)[0]
    aliases = [i for i in range(564)
               if struct.unpack_from(">H", rom, 0x800A1730 + 10*i - DELTA)[0] == seq]
    regions = {r.name:r for r in layout()[0] if r.role == "cpu"}
    literal_sites = []
    for r in rows("build/flow.tsv"):
        if r["kind"] != "call" or r["target"] not in (
                "80064C18","80064EC8","80064E90","80064D78","80080A40","80080A88"):
            continue
        region = regions[r["scope"]]
        pc = int(r["site"],16)
        values = [seq] if r["target"] in ("80080A40","80080A88") else aliases
        for rel in (4,-4,-8,-12,-16):
            offset = region.start + pc + rel - region.vma
            if not region.start <= offset < region.end:
                continue
            word = struct.unpack_from(">I", rom, offset)[0]
            if word >> 16 in (0x2404,0x3404) and word & 65535 in values:
                literal_sites.append(dict(scope=r["scope"],site=r["site"],target=r["target"],
                                          literal=hex(word & 65535),relative=rel))
                break
    return dict(direct_sites=dict(sorted(counts.items())), nonmaintained_caller_entries=len(rows_out),
                nonmaintained_by_contract=dict(Counter(n for r in rows_out for n in r["contracts"].split(","))),
                fire_sound_sequence=hex(seq), fire_sound_descriptor_aliases=[hex(i) for i in aliases],
                fire_sound_literal_window_hits=literal_sites, report=str(out))


def main():
    ap = argparse.ArgumentParser(__doc__)
    ap.add_argument("rom")
    ap.add_argument("--skip-census",action="store_true",help="run only the bounded stock-slice probes")
    args=ap.parse_args()
    rom=read_rom(args.rom)
    report=dict(allocator=allocator_tests(rom), forced_null=forced_null_callers(rom),
                sound=sound_tests(rom), fire=fire_setup_slice(rom))
    if not args.skip_census:
        report["callers"]=caller_report(rom)
    print(json.dumps(report,indent=2))


if __name__ == "__main__":
    main()
