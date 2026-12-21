# Omega · Combo window and recovery

Global 8004D4C0–8004D764 (exclusive) adds 676 bytes. The two calls at
8004D318 and 8004D474 supply a nonzero record address in a0. The baseline
census at b2a03e3 shows one unshared region and no outside transfer to
its interior. The single indirect call at 8004D5F8 is the 0x1111 sentinel
described in [the parser walk](omega-combo.md). Its target 8003E0DC
takes no arguments and ultimately restarts the controller. The existing
a0 still points to a record when that call is made.

The fixed mode of 1 and its comparison with 2 are both present in the
original. On the player path the timer loses three ticks before polling.
Each missed poll takes another three. The other path waits four and
retains the stock read of controller +0x71C without a fresh parser
write. The field persists in controller memory. A negative link selects
the next record list after a hit, otherwise its low half sets the final
wait. A strike miss adds 16 before the five-tick wait.

A back edge to a label keeps the outer constants local to their tests.
A for loop hoisted them and changed the saved registers. Keeping the
inner polling loop structured retains its shared 0x8000 comparison.

All four direct calls to 80052810 set a2 to zero, at 8000BFC4, 8000C06C,
8000C5CC and 8004D6A8 including delay slots. The first three maintained
callers already declare three arguments. Its definition now agrees and
continues to consume only the first two. No existing bytes are credited
again.

```sh
make census
python3 tools/workbench.py check global 8004D4C0 8004D764 src/n64/resident/combat/combo_parser.c --dir build/check-4d4
python3 tools/workbench.py check global 8004D764 8004D9A8 src/n64/resident/combat/combo_parser.c --dir build/check-4d7-both
python3 tools/workbench.py check global 80052810 80052898 src/n64/resident/unclassified/8005/segment_wp_80052810.c --dir build/check-52810b
```
