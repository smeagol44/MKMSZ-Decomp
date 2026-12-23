# Omega XVI · The last seven overlay functions

Every mapped code byte of the **eight stage overlays** now belongs to exact C.
The last seven functions are in production units, and no overlay has a residual
byte outside a matched function.

[Handoff](../../../omega-handoff.md) · [Record rule](../15/omega15.md#the-record-rule)
· [Probe](../../../../tools/traces/stages/trace_unchecked_overlay_records.py)

## Result

| Measure | Main at e76312e | Omega XVI |
| --- | ---: | ---: |
| Exact / maintained C functions | 2,277 / 2,277 | 2,284 / 2,284 |
| Matching bytes of 811,908 | 757,136 | 765,380 |
| Coverage | 93.25% | 94.27% |
| Matching bytes in the overlays, of 189,716 | 181,472 | 189,716 |

| Overlay | Bytes | Before | Now |
| --- | ---: | ---: | ---: |
| Water | 23,284 | 85.66% | 100% |
| Fortress | 17,656 | 89.19% | 100% |
| Prison | 21,436 | 92.83% | 100% |
| Wind | 36,352 | 95.98% | 100% |
| Temple, Bridge, Earth, Fire | 90,988 | 100% | 100% |

| Function | Bytes | Unit | What had held it |
| --- | ---: | --- | --- |
| Water 802EFD78 `water_run_flood` | 3,340 | [water_flood](../../../../src/n64/overlays/water/water_flood.c) | Unchecked actor, incoming s1, no close trial |
| Prison 802F0754 `prison_run_capture_attackers` | 1,536 | [prison_attackers](../../../../src/n64/overlays/prison/prison_attackers.c) | Two unchecked actors and a clone |
| Fortress 802ECF7C `fortress_run_exit_gate` | 1,056 | [fortress_exit_gate](../../../../src/n64/overlays/fortress/fortress_exit_gate.c) | Unchecked effect actor |
| Wind 802EFB68 `wind_pull_and_tear_actors` | 864 | [wind_draft](../../../../src/n64/overlays/wind/wind_draft.c) | Division by zero and a clone |
| Fortress 802F0DD8 `fortress_run_mirror_attacker` | 852 | [fortress_mirror_attacker](../../../../src/n64/overlays/fortress/fortress_mirror_attacker.c) | Unchecked actor |
| Wind 802F208C `wind_launch_source_debris` | 588 | [wind_source_debris](../../../../src/n64/overlays/wind/wind_source_debris.c) | No reference to the entry |
| Wind 802F2CAC `wind_802F2CAC` | 8 | [stubs](../../../../src/n64/multi_scope/stubs.c) | A bare return with no reference |

The Prison and Wind sizes include their detached 52 and 44-byte epilogues.
The names describe what the code does. They are not original symbols.

## Two entries without a reference

A scan of the whole image for calls, address pairs and address words found no
use of 802F208C or 802F2CAC. Both stay **partial** in the semantic ledger, and
their caller and return contracts are unproven. What
makes each a function of its own is evidence that does not depend on the
new C. It is the cross-build criterion of [Omega XI](../11/omega11-decisions.md).

* **802F208C.** It follows a complete return and has one closed frame.
  Prism III pairs it with PS1 80136800 between the same neighbours. It is
  also the only consumer of what the process before it prepares: 802F1D70
  acquires palette 802F69C4, clears the sixteen words at 802F69E0 and lists
  trigger indices at 802F6878. This function uses that palette, clears one of
  those words when it ends and starts at one of those triggers. Its launcher
  seems to have been removed from the game.
* **802F2CAC.** `jr ra; nop` after the finished return of the selector restore.
  - PS1 has an eight-byte bare return at 801374E0, between the counterparts of
    the same two functions. [Omega X](../10/omega10-stages.md#fortress) read both and
    held the entry because it had no caller.
  - Omega XI later accepted global 80008E74 on that same evidence.
  - Wind and Water keep these routines in one order: pickup reset, selector
    restore, **this place**, icon award. Water has `water_store_awards` there,
    itself without a reference, and an empty restore at 802F2428.
  - Neither neighbour can own the word. GCC 2.7.2 emits one return for each,
    and no path of the restore reaches it.

The [review](https://github.com/smeagol44/MKMSZ-Decomp/pull/191#issuecomment-7992730806)
checked both boundaries independently on the N64 and PS1 images: one closed
return in each, no branch leaving it and no entry from outside.

## Unchecked results

Six functions keep using an allocation that can be zero. All of those
accesses go through `TARGET_RECORD` or `TARGET_AT` and are in the
[catalog](../../../../config/target_access.tsv). The probe runs stock code with
the pool filled, a writable low page and a protected low page, 30 cases in
all. Each compares the **complete** set of low bytes read and written
with the fields named in C, and the first faulting instruction.

| Function | With an empty pool |
| --- | --- |
| Water flood | Writes 20 bytes of an actor at zero, first the bounds pointer in the delay slot of the insertion |
| Prison attackers | Either or both figures at zero. With both, they share one record and start at the second X. A failed clone receives the player at 0x6E0 after the capture is already released |
| Fortress exit gate | Reads flags and a controller link at zero, then releases the handles it finds there |
| Fortress attacker | Writes and reads the fighter at zero and still installs the reaction |
| Wind draft | Stores the burst's actor at 0x6E0. The torn player keeps going |
| Wind debris | Writes the actor at zero. With a protected page the busy word stays set |

This shows neither that a pool empties in play nor what a console does at
address zero. The approval of the record rule covers pinned N64 matching C
only. A native build must keep an explicit fallback for these paths and for
the zero divisor below. Today it interprets all six functions.

## Behavior the C preserves

* **A zero divisor.** The Wind pull divides by the distance to the right edge
  of trigger 29. The containment test includes that edge, so an actor at
  X 30184 gives zero and stock executes `break 7`. Plain C division
  produces the check. The probe reaches the trap at 30184 and passes it at 30183.
* **Water's palette.** The flood acquires a palette, then gives its actor the
  word that the caller left in s1, minus 128. The source captures that word
  explicitly and [the inventory](../../../register-constraints.md) lists it. It is
  the only constraint in the six new units.
* **Water's drift.** A value added to the trigger's X is never set to
  anything but zero.
* **Wind's discarded draw.** The debris asks for a random number and ignores
  it. A native version must keep the call, because the generator is shared.

## Source forms that settled them

| Symptom | Form |
| --- | --- |
| Frame eight bytes too small, everything else equal | A `short` screen row, `top = POSITIVE(top); y = top - 120;`. Combine removes the sign extension but leaves its reference count, so reload still reserves a slot. No padding or empty assembly is needed. `water_update_level_and_platforms` has the same unused slot and may lose its constraint this way |
| `li` and `addu` operands in the wrong order for a large offset | Set the variable to the constant, then add the base |
| Stores to the two scale halves in one register order | A structure of two halves, not an indexed cast |
| Increment moved out of a delay slot | Test the counter first and increment at the end of the loop |
| A value moves to another saved register | Assign it once. The scheduler treats registers with a single set differently |

## Verification

Run on this work merged with [Sigma VII](../../sigma/sigma7.md), which landed during
the campaign, unless a row says otherwise.

| Check | Result |
| --- | --- |
| `make n64-check` against the e76312e report | Assembly, mixed and external SDK ROMs all have SHA-256 `9c18254a…ffc6`. 2,284 of 2,284 match and all 2,277 earlier rows are kept, 123 of them under Sigma VII's reviewed names |
| `unchecked_overlay_records` | 30 record cases and both sides of the zero divisor pass on stock code |
| Target access inventory | 55 units and every site counted. All 75 functions in them are exact. 27 of 29 probes pass here. The [review](https://github.com/smeagol44/MKMSZ-Decomp/pull/191#issuecomment-7992768527) ran the full `make target-access`, with the two that need the PS1 archive, and it passed |
| `make quality` parts | 1,258 units. 99 signature and 59 object groups, as at e76312e, with none new. The portability part was measured just before the merge |
| Native build with lifting required | 16 of 16 CTests |
| Native runs | Temple `b1087c80`, solo `f33831c0`, duel `6d82f43a` and the five-stage route `7dc16d36`, as before |
| Strict lift comparison | Temple 814,720 and campaign 24,119,628 compared calls, 0 mismatches |
| Unit tests | On GitHub: 587 run in two shards, 580 pass and 7 are skipped. Here: the same 587, 3 skipped |

`wind_802F2CAC` is the only new function that the lifter can run natively. The
other six wait or capture a register, so the native build keeps interpreting
them, exactly as before.

**Snapshot, not current.** `ps1/prism3/correspondences.tsv`, `subsystems.tsv`
and `layers.tsv` are still the Sigma VII snapshot. Regenerating them needs the
PS1 archive, which was not available here. Their names and counts leave out
these seven functions and are not Omega XVI figures. Refresh them with
`tools/prism_report.py` where the archive is available.

**Not run.** The game was not run in an outside emulator or on a console. The
native window was not opened, because this machine has no display. No
probe shows how often any of these paths occurs in play.
