# Omega V · Does a pickup depend on its animation?

**Keep the timed pose and its reach together in gameplay. Let rendering
sample that pose.** In one right-facing pickup, changing only the frame
references changed whether the selected-item check reached the full-inventory
path. Merely counting images would miss this dependency. Both original
executables gave the results below in bounded MIPS execution.

## Reproduce

From the root with Python 3.11+ and `requirements-research.txt` installed,
supply either private input or both. Use the clean USA Rev. 0 ROM and
the unpacked SLUS-00476 ZIP containing SYSTEM.CNF, the EXE and CHARS2.
No build, emulator save, network or extracted output is needed.

```sh
python3 tools/pickup_timing.py --rom "$ROM" --ps1 "$PS1" --events
PYTHONPATH=tools python3 -m unittest discover -s tests -p test_pickup_timing.py
```

The [probe](../../../../tools/pickup_timing.py) checks each platform against the
ordered expectations separately. The unit tests exercise the oracle without
media, including deliberate time, order, truncation and false-idle errors.
All interventions are in fresh guest RAM. Only pose ordinals, branch
observations and scalar measurements leave the guest.

## What changed the timing?

The stock selector (1, 3) found five distinct references between zero
words on each side. In isolation the player applied poses 1 through 5,
consumed the end marker, waited, then applied 5 through 1 and consumed
the preceding zero. The advance results were 0x4001 for a pose and
0x4002 for a terminator. Both loops test the low two bits. Each reverse
step backs the already advanced cursor up eight bytes.

For the contact probes the harness samples the original **already selected**
manager branch once at each forward pose's yield. Player x is zero.
The live right edge in fixed coordinates is
`x + (width - dx) * 512`, using signed halfwords in the bounds record.
The observed edges were `3800, 4000, 6800, 7000, 7800` in hex. The
comparison is strict. On contact the guest counts a full inventory, calls
the full-sound entry and clears the interaction state. The player sees
that clear on resumption, requests one more wait, then reverses starting
one pose **before** the contacting pose. It has consumed no end marker.

| Probe | Item x (hex) | First contact at pose | Player wait(6) stores |
|---|---:|---:|---:|
| uninterrupted | — | unpolled | 11 |
| repeat first reference in all five slots | — | unpolled | 11 |
| insert end marker after three slots | — | unpolled | 7 |
| first | 37FF | 1 | 2 |
| below | 3FFF | 2 | 4 |
| equal | 4000 | 3 | 6 |
| above | 4001 | 3 | 6 |
| last | 77FF | 5 | 10 |
| outside | 7800 | none sampled | 11 |
| repeat first reference in all five slots | 4000 | none sampled | 11 |
| cleanup flag zero | — | unpolled | 11 |

These are 11 paired scenarios, 22 executions of the same inquiry.
The repeated-reference and shortened scripts are counterfactual controls.
At x = 4000 the repeated reference holds the edge at 3800. Changing
descriptors can change more than visible pixels. Nothing here measures
pixel identity or the number of images actually displayed.

## Evidence and boundaries

All addresses below are hex in the respective resident image. The
[canonical registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
and [script notes](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md)
identify the N64 selector, interpreter and file 87. Compare the matched
[N64 manager](../../../../src/n64/resident/inventory/manager.c) and [extent helpers](../../../../src/n64/resident/mixed/actors.c).
The PS1 sites come from its own manager, dispatcher and actor path.

| Observation | N64 | PS1 |
|---|---|---|
| Manager posts request 16 | 80038FA4 | 80054EB0 |
| Dispatch → case | 80028F3C → 80029D0C | 8003A674 → 8003B600 |
| Selector → bank-relative start | 8002FE54 → +E84 | 80041D78 → +E70 |
| Advance / sleep / switch | 800304C0 / 80028794 / 8007CAF8 | 8004253C / 800389B8 / 80038224 |
| Selected check → right edge | 800391CC → 80031540 | 800550A8 → 8004374C |
| Miss before wait / state-clear store | 80039224 / 80039350 | 80055118 / 8005526C |
| After player cleanup | 80032938 | 80045070 |

The PS1 loader at 8002B868 requests ID 90 into the buffer recorded at
800D7F2C. The 19 sizes from 80013264 + 4 × 90 match sorted CHARS2 BIN
entries. The first size (235144) uniquely selects MKSZ.BIN in this ZIP.
80040E00 passes that buffer through 80041BF0 and 800380A0 to actor +98
(store at 800380F4), with the actor saved at 800D7E04. This is static
linkage plus a digest-pinned bank in the experiment. Disc loading itself
was not executed.

* Seed the posted request, interaction state 30C and initial action 303.
  The dispatcher, selector, frame application, sleep store and cleanup
  execute as shipped. Other actors, lists and unseeded memory start zero.
  The harness clears the sleep field before each resume, bypasses the
  context switch and supplies the sampling order. A wait is a request
  in local units. No tick, video rate, elapsed duration or scheduling
  equality follows.
* On a sample, save the player CPU context and run the selected branch
  on the same RAM with one stationary ordinary record, ten occupied slots
  and a separate manager stack. Stub audio at entry. Stop on a miss before
  manager wait(2) or just after its state-clear store. Resume the player
  with guest memory changes intact. Selection, item motion, intervening
  manager ticks and the post-wait action-exit fallback are outside this test.
* A nonzero controller halfword (+654 N64, +354 PS1, seeded to 1) allowed
  cleanup to clear action and state to zero. With zero there, both remained
  30C in the unpolled control. Its live initialization is unresolved.
  Zero action is distinct from the manager's idle test (303).
  [Omega IV](../04/omega4.md) supplied that return. This test does not establish
  when a held button can retry, or whether a missed sample eventually
  produces a refusal. The first missing evidence is the actual interleaving
  of player and manager wakes through the handoff to idle.

For a future native design, keep a gameplay pose's bounds and events
available even when a draw is dropped or repeated. A different image set
needs a verified mapping to those poses. This result supports a common
rule for this branch only. It gives no reason to share console structures,
add profile switches or commit to a general scheduler.
