# Earth 802EDF50 · nonmatching research

No production credit. Run from the repository root with the clean USA
ROM and period GCC toolchain.

```sh
python3 tools/workbench.py check overlay_earth 802EDF50 802EECAC \
    experiments/omega7-earth/earth_802edf50.c \
    --ld experiments/omega7-earth/earth_802edf50.ld \
    --dir build/earth_motion_research --diff
```

Expected mismatch on the Omega VII stage branch, 3,412 compiled bytes
versus 3,420 stock, 92 edits. A first direct C translation had 203.
The current diagnostic constraints on texture, stream offsets, the
selector pointer and the sound counter are register-allocation trials.
The 0xA8 stack frame still differs from 0xB0. Stock first carries the
selector in s0 across 800281A0, then consumes the first stream word in
s0. GCC still reloads the pointer through the stack. The stock s2
motion word spills at sp+0x74 at 802EE218 and is reloaded at 802EE6BC.
The register order for the loop constants 70000, 80000 and 0xC800
remains different.

Earth launches the process from the matched 802F029C and 802F2038.
The count and input coordinates differ between launches. Controller
+0x6F8 is a raw fixed-point X word and +0x700 supplies the range.
The two input variants choose either 15 or 16 for the first animation
count, doubled before the loop. Under both inputs dx is assigned
before the loop exit. The final 52 bytes from 802EEC78 restore the
same frame and contain the return before matched 802EECAC.
workpkg.tail_references finds no references there.

Unresolved review items include the complete 802EDCB8 argument
contract, the ordering of actor and 802E83D8 writes, and the lifetime
of controller +0x70C across waits. The latter is copied from the
linked list after a clone attempt. Its nonzero test does not establish
the identity of the process. No allocator holds are released.
