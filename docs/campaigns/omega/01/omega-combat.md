# Omega · Resident combat routines

The baseline is b2a03e3. All addresses are resident N64 USA Rev. 0. Each
interval has one contiguous range, zero open edges, no shared bytes and
no external transfer to an interior instruction in the baseline census.
The source checks use GCC 2.7.2 at -O2. Evidence here is static.

## Projectile rebounds

| Entry | End (exclusive) | Bytes | Class 0x800 clone sites |
|---|---|---:|---|
| 800432E0 | 80043514 | 564 | 80043208, 800432A8 |
| 80049668 | 800498A8 | 576 | 8004990C |

The first two launches in action_sequences.c set the child’s +0x698
to 0 or 0x3000. The first process adds this to the initial Y position.
The second process has a fixed adjustment of -0x1000. Both calls to
80047160 forward nonzero dimensions to 80046F74, which sets the facing
argument and writes the caller’s texture slot on the successful path.
Failure routes enter the existing process exit. Neither new process
allocates a controller or assumes its own clone call succeeded.

The hit condition survives waits. Both processes stop polling after the
first 0x8000 from 8004CF3C. They test 802ECD88 and the reversal flag with
a bitwise AND, quarter the signed horizontal velocity before negating it,
then apply the first +0xA000 phase change on the same iteration. The cues
have different periods. The teardown order is also reversed.

Reproduce with the standard toolchain and stock ROM from the repo root.

```sh
make census
python3 tools/workbench.py check global 800432E0 80043514 src/n64/resident/combat/projectile_rebounds.c --dir build/check-432
python3 tools/workbench.py check global 80049668 800498A8 src/n64/resident/combat/projectile_rebounds.c --dir build/check-496
```

## Two-phase controller action

The direct call at 8000CD1C in decision_checks.c enters 80046318,
ending at 800465E0 (712 bytes). The first loop launches 8004621C every
fourth tick and ends early on an unblocked hit. The second launches
8004611C every third tick. Both discard the nullable clone result. A
new hit in the second loop may start the player reaction but leaves the
20-tick loop running. Both phases read per-character word 0x17 and use
the maintained 8002BA04 declaration.

The word at player controller +0x680 receives the attacking controller
before 8002E078 installs 80045EFC. That address remains a linkage label
only. The final restart passes the target in a1 as well as writing it to
the controller, as in the existing RESUME_WITH_TARGET macro.

```sh
python3 tools/workbench.py check global 80046318 800465E0 src/n64/resident/combat/enemy_pulse_attack.c --dir build/check-463
```

## Ice projectile flight

8004B82C–8004BA4C (544 bytes) is the flight callback documented in
[Player Actions and Special Moves](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Player-Actions-and-Special-Moves.md).
At 8004B440–8004B444 the caller loads 8004B82C into a0 and calls
8004CBC4 at 8004B450. The bridge forwards that entry in a1 to the class
0x700 clone at 8004CBD0. On a successful launch the child actor comes
from the parent’s +0x714. The launcher's separate allocation failure
path is unchanged.

The dynamic stream offset at file 87 +0xFD0 reads 0xD90 in stock. The
three selectors are 0x13, 0x15 and 0x16. The angled paths set opposite
vertical signs using the horizontal speed. In the third branch a floor
candidate other than -1 triggers a class 0x15 clone with entry 8005F6D0
and two advance/wait cycles before the projectile exit. The result of
that clone is ignored. Each path into 8004CC50 clears the callback word
at +0x70C. Ordering stream setup before +0x69C and computing the signed
choice in a local before a single phase store reproduces the load order
and branch delay slots.

```sh
python3 tools/workbench.py check global 8004B82C 8004BA4C src/n64/resident/combat/ice_projectile.c --dir build/check-4b8
```

## Installed flight and follower processes

| Entry | End (exclusive) | Bytes | Evidence |
|---|---|---:|---|
| 800451B0 | 800453C8 | 536 | 8000CEFC calls 800453C8, which loads a1 at 80045630–34, jumps at 80045638 to install_action at 80045680 and passes the actor's controller in a0 |
| 80048604 | 8004889C | 664 | Clone at 8000B970 enters 8004889C. Its restart loads 80048604 at 80048A24–28, stores +0x6F0 and +8 and calls 8007CB84 at 80048A40 |

Flight samples per-character word 0x12. The result 0x8000 skips this
tick's animation and wait, then branches to the original restart choices.
The miss path removes the actor **before** reading its +0x102 texture
index. The maintained actor_list_remove only changes links and the list
heads, with no wait or intervening allocation before that read.

The follower obtains the owner from +0x694 and the source actor from
+0x698. It searches for class 0x700 before testing distance in each loop,
and stores the sentinel 1 at owner +0x684 after a hit. The signed halfword
views preserve the stock lh instructions without redefining amulet_flag.
Assigning the fixed-point difference and pixel distance to separate locals
and declaring the distance before the search result restored the register
allocation.

The last 52 bytes at 80048868 are detached restores, stack adjustment
and return after the unconditional jump to 80048654. The workpkg checks
for epilogue words, external references to the delay slot or tail, and
occupied extents passed. The next function starts at 8004889C.

```sh
python3 tools/workbench.py check global 800451B0 800453C8 src/n64/resident/combat/quan_chi_flying_effect.c --dir build/check-451
python3 tools/workbench.py check global 80048604 8004889C src/n64/resident/combat/shinnok_proximity.c --dir build/check-486
```
