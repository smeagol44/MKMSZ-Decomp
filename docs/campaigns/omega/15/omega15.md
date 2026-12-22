# Omega XV · Breaking the seven

All **seven game functions** that [Delta IX](../../delta/delta9.md) named as
blockers of the central dependency core now match and are in production C.
So do **fourteen more** that the same work made reachable. The project passes
the 90% matching milestone with every earlier match kept and all three ROM
builds identical to the original.

[Collision source form](omega15-collision.md) · [The other fourteen](omega15-shared.md)
· [Handoff](../../../omega-handoff.md)

## Result

| Measure | Main at 7ccbfe4 | Omega XV |
| --- | ---: | ---: |
| Exact / maintained C functions | 2,255 / 2,255 | 2,276 / 2,276 |
| Matching bytes of 811,908 | 723,444 | 753,908 |
| Coverage | 89.10% | 92.86% |
| Descriptive names | 1,285 | 1,288 |
| Established / partial / unclassified | 1,679 / 251 / 325 | 1,703 / 248 / 325 |

| Core blocker | Bytes | Unit | What had held it |
| --- | ---: | --- | --- |
| 800304C0 `animation_advance` | 2,520 | [animation_interpreter](../../../../src/n64/resident/actors/animation_interpreter.c) | Exact since Omega XIII, unchecked actor in commands 11 and 16 |
| 8002BADC `strike_test_volumes` | 9,520 | [strike_volumes](../../../../src/n64/resident/combat/strike_volumes.c) | 103 aligned edits |
| 80036964 `rope_run_motion` | 3,812 | [rope_motion](../../../../src/n64/resident/combat/rope_motion.c) | No exact trial, unchecked actor |
| 80047E10 | 876 | [partner_sequences](../../../../src/n64/resident/combat/partner_sequences.c) | Partner read after a wait |
| 80056A8C | 708 | [scripted_defeat](../../../../src/n64/resident/combat/scripted_defeat.c) | Nonmatching |
| 8005E1FC | 820 | [debris_processes](../../../../src/n64/resident/unclassified/8005/debris_processes.c) | Unchecked actor |
| 8005FB60 | 860 | [mirrored_effect](../../../../src/n64/resident/actors/mirrored_effect.c) | Two unchecked actors |

## The record rule

**Approved by the owner on 2026-12-22, for pinned N64 matching C only**, from
the catalog and the forced cases below
([review](https://github.com/smeagol44/MKMSZ-Decomp/pull/176#issuecomment-7955359646)).
The approval does not make a low guest address ordinary memory for a native
build, and it is not proof that the case occurs in normal play. Native policy
is unchanged.

Twelve of these functions were already exact as trials, or became so quickly.
They were held because stock code keeps using an allocation result that can
be zero. Omega XII allowed single accesses of that kind in production when the
source spells the guest address and a probe covers the site. This campaign
extends that rule from one word to a whole record:

```c
#define TARGET_RECORD(type, base) ((type *)(unsigned)(base))
```

* **Every** member access after an unchecked allocation goes through the
  macro. None is an ordinary member of a pointer that the source treats as
  valid.
* The accesses are not volatile. The linked words show that each is issued.
* Each use has a probe on the stock instructions in three modes: pool filled,
  low page writable, low page protected. The probe compares **the complete
  set** of low bytes that the function reads and writes with the fields named
  in C, and the first faulting instruction.
* The [catalog](../../../../config/target_access.tsv) has a `record` column.
  `make target-access` rejects any uncounted use.

The probes are `trace_unchecked_records` (48 cases),
`trace_unchecked_stage_records` (15), `trace_unchecked_effects` (75) and the
earlier `trace_partner_reload` and `clone_stores`.

They do not show that an empty pool occurs in play, and they do not say what
a console does with address zero. The Omega XIV finding stands: inserting a
zero actor can detach the rest of the draw list. The C reproduces that
because it is what the game does.

## What the failure paths do

| Function | With no free actor or controller |
| --- | --- |
| 800304C0, command 11 | Fills the helper at address zero, publishes zero in +714 and inserts it |
| 800304C0, command 16 | Publishes zero in +650, then binds the companion there. The result is still 0x4001 |
| 80036964 | Inserts zero **before** its first field write. A protected page faults inside `actor_list_insert` |
| 80047E10 | Writes the child's parent and offset at 0x680 to 0x68B, then reads its partner from address 4 if +648 is zero |
| 8005E1FC | Writes the piece at address zero. Texture and palette stay held if that faults |
| 8005FB60 | Writes one or both actors at address zero. With both missing, the copy reads and writes the same record |

80056A8C makes no unchecked access. It ignores the result of its clone.

## Inherited state

Two functions read a register that they never set on one path. Both have
an explicit capture and a row in the [register
inventory](../../../register-constraints.md).

* **8005E1FC, s6.** Mode 1 assigns no vertical speed. Its second bounce
  halves whatever the caller left in s6. The probe varies it.
* **80036964, s7.** The reset height of the paired block is assigned only if
  the working record has flag 0x8000 when the process starts. If the flag were
  set later, the reset would use the incoming value. No writer of that kind
  was found or ruled out.

## Findings that change earlier records

* 80056A8C calls its two stage routines by address. On stage 0 the addresses
  resolve in Temple, otherwise in Fortress. The C keeps neutral names.
* The three kind 0x1B decision wrappers 8000CEA4, 8000CECC and 8000CEF4 had an
  unidentified callee. All three callees are now recovered, so the rows are
  established.
* Six register bindings of the monk, lift and Temple trials were unnecessary.
  Reusing the selector pointer for its offset replaced them.

## Remaining blockers

58,000 bytes are not yet C: 37,836 of unresolved game and audio code, 19,820
of SDK and 344 of context routines. No recovered function waits on the seven
any more. The gaps with the most value:

| Function | Bytes | State |
| --- | ---: | --- |
| 80025ED4, floor contact | 3,228 | Exact length, 81 words differ. Needs the debug profile |
| 8004BD28, full-mana special | 3,064 | No draft |
| 80073588 | 1,892 | A shift by a value that can exceed the word |
| Prison 802F0754 | 1,484 | Unchecked actor. The record rule should apply |
| 8006BE3C | 648 | [Near miss](../../../../experiments/omega15/global_8006BE3C.c), four bytes long. Needs captures of s1, s4 and s6 |
| 80080ADC, 80082B7C, 80083694, 80084C44 | 2,764 | Audio parameters, see the [handoff](../../../omega-handoff.md) |
| Water 802EFD78, Wind 802EFB68 | 3,340 and 820 | Clone and division reviews |

## What this means for a native build

The seven are gone from the dependency core. `tools/dependency_core.py` gives,
at both pointer widths:

| Measure | Delta IX | Now |
| --- | ---: | ---: |
| Game functions the core still needs | 7 | **0** |
| Functions in the core | 110 | 193 |
| Platform routines the core needs | 37 | 37 |
| Functions that close once the platform and runtime are supplied | 1,327 | **2,255** |
| Their bytes | 327,136 | 733,436 |
| Unrecovered game functions that any C still reaches | 30 | 9 |

The core grew because the new C is part of it. What closes with nothing
supplied is still 835, so none of this runs until the platform layer exists.
Closing means that every reference has a body. It is not a behavior test.

* **Matching C is not portable C.** `TARGET_RECORD` casts to a 32-bit
  address, and its approval covers the N64 build only. What a host does with a
  zero result is a separate decision that this campaign does not make. Skipping
  the access would differ from the original code.
* **The strike core can replace a stand-in.** The Temple encounter runs a
  flat specialization of 8002BADC. The stock function now exists as C with
  the same callees. This campaign changed one rule in
  [project.py](../../../../native/player/project.py) for the new name and
  left the stand-in alone.
* **`animation_advance` handles commands 1 to 16 itself.** Command 6
  calls through the callback table at 8009F95C. A host needs
  `actor_alloc` and the four `transform_*` routines for it, all recovered.
* **80056A8C stays a stage boundary.** A host must decide per stage what the
  two addresses mean.
* **Five objects now have two views.** 80111DD0, 802C1758, 802E71E8 and
  802E7278 are arrays in the strike core and records in `encounter_boxes.h`.
  Earth 802F5520 is signed in one unit and unsigned in another. The forms
  tried to unify them changed the instructions, so both stay. A host needs
  one definition for each.

## Verification

| Check | Result |
| --- | --- |
| `make n64-check` against the Sigma III report | All three ROMs have SHA-256 `9c18254a…ffc6`. 2,276 of 2,276 match. All 2,255 earlier rows are unchanged |
| `make target-access` | 49 units, 27 probes, every site counted |
| Record probes | 48, 15 and 75 cases pass on stock instructions |
| Unit tests by group | 478 run, 477 pass, 1 skipped because MinGW is not installed here |
| `make quality` | 99 signature groups, as before. 59 object groups, up from 54 for the reason above |
| `tools/dependency_core.py` | All 1,251 units compile under host profile v2. The full tree links at both widths |
| Native tests without the SDL application | 7 of 7 pass |

Not run: the game in a full-system emulator or on a console, and the native
application window, whose SDL download is blocked here. Every probe uses
supplied memory and supplied pool states.
