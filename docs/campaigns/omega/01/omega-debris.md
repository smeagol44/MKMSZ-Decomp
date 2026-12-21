# Resident effect at 8005EAD4

[The C implementation](../../../../src/n64/resident/unclassified/8005/debris_motion.c) covers 692 bytes
at ROM 0005F6D4, up to 8005ED88 exclusive. The two existing
[launch wrappers](../../../../src/n64/resident/mixed/process_launch.c) call it at 8005EDBC
and 8005EDDC. The first wrapper sets the +6F8 word to 0x50000
and +6FC to -0x1000 and checks the count before dispatch.
The second calls directly. The baseline census reaches the entire
function without shared bytes, open edges or a detached tail.

The controller's +6E4 word starts as a selector or signed velocity.
0x8000 retains the negated +6F8 word and 0x4000 uses its positive
counterpart and sets the render bit. Other values supply the
velocity directly. Zero sets the bit as well. The negation uses
unsigned 32-bit arithmetic. The word then holds the animation
stream from package offset 0xF8C.

The failure branch at 8005EBBC is essential. On failure
[actor_from_selector](../../../../src/n64/resident/mixed/actors.c) clears the current actor.
The branch skips all actor accesses in that case and retains the
two-tick wait, resource releases and decrement. The original
palette and texture failure calls also remain intact. The C makes
no assumption about free-list capacity.

The stack has an unused interval at +10..+1F hex. Selecting the
color record first and adding four at the call preserves both
address loads. Keeping the selector address and its loaded
offset in one word recovers the saved-register allocation.

Reproduce with the clean USA input.

```sh
make census
grep 8005EAD4 build/flow.tsv
python3 tools/workbench.py check global 8005EAD4 8005ED88 src/n64/resident/unclassified/8005/debris_motion.c
```

Static and implementation evidence. The default GCC comparison
matched 692/692 bytes in two fresh work directories.
