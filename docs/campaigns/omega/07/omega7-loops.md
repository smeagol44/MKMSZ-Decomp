# Three resident loops

| N64 global | Back edge | Reachable bytes | Detached epilogue | PS1 SLUS-00476 resident |
|---|---|---:|---:|---|
| 8005DDC4–8005DDF8 | 8005DDE0 to 8005DDCC | 36 | 16 | 8007AB90–8007ABC4 |
| 8005DDF8–8005DEF4 | 8005DEC8 to 8005DE70 | 216 | 36 | 8007ABC4–8007ACC8 |
| 80063388–8006352C | 80063500 to 800633B4 | 384 | 36 | 800817E0–800819A8 |

Ends exclusive. The 724 bytes include three complete compiler epilogues.
All three pass the [work package](../../../../tools/workpkg.py) final jump,
epilogue word, sole return, delay and tail reference and other-owner checks.
Each restores the same registers at the same offsets as its own prologue,
after jumping back into the loop. The complete outputs match under period
GCC -O2 with no register bindings.

## Boundaries and semantics

All three use [cross-build](../../tasks/task8c-handoff.md#evidence-standard-used)
corroboration. These were previously post-return candidates. No live
entry reference was established. No incoming argument registers supply
data, none returns, and each starts with its own distinct frame after a
full return. The evidence includes the same sequence of disjoint frames
and call patterns across adjacent independently compiled functions.

* 8005DDC4 follows the second byte scaler at 8005DC10, corresponding to
  PS1 8007AA08 with five direct callers. Both next frames are 0x20 bytes
  with a word store to sp+0x10 from a helper result and a six-tick wait.
  The N64 [helper](../../../../src/n64/multi_scope/stubs.c) returns zero. The PS1 helper differs.
  The array represents stack space only, with no second value inferred.
* The following 0x28-byte frames share the uncommon 0x114-byte per-tick
  copy excluding the list link, with offset words from +714/+718 on N64
  and +414/+418 on PS1. Both wait two ticks, then recopy. The successors
  at 8005DEF4/8007ACC8 both decrement the controller word at +69C/+39C.
  N64 requires a live source actor across waits. Word addition wraps.
  The N64 [allocator](../../../../src/n64/resident/mixed/actors.c) returns null on exhaustion. The
  explicit failure branch calls [80028564](../../../../src/n64/resident/mixed/controller.c), which
  transfers to scheduler context on unlink or loops. There is no return
  to actor_copy on failure.
* The 0x30-byte frames at 80063080/800814FC set a flag and compute a
  184-byte stride. Their complete restores immediately precede the
  0x28-byte frames at 80063388/800817E0. These clear the flag, poll every
  30 ticks, search for type 2, test the two horizontal offsets in facing
  order and pause 60 ticks after the attempt. Their successors at
  8006352C/800819A8 clear the flag and poll for type 3 after 60 ticks.
  **80063080 remains excluded** because equal positions can leave s4
  without a local definition before removal.
* N64 80063388 requires a current controller and an actor when the player
  exists. It checks [scene triggers](../../../../src/n64/resident/unclassified/8006/segment_wp_80063dc0.c) and
  passes a numeric value in the actor slot during cloning. The allocator
  copies this word on success. The caller ignores the result, including
  null. This does not prove an actor appears. The [child](../../../../src/n64/resident/actors/actor_spawn.c)
  calls 80028564 before the later spawn code.

## Replay

```sh
python3 tools/trial.py "$ROM" follow_actor slot_probe
python3 tools/loop_contracts.py "$ROM"
```

The [probe](../../../../tools/loop_contracts.py) supplies N64 entries and synthetic
records. It intercepts waits and the scheduler context restore. It tests
two six-tick yields, actor success and failure, both facings, zero to two
blocked positions and available or exhausted controller lists. Allocation,
copy, list and trigger code run from the original executable. The tests
do not run the child, simulate scheduling or establish game reachability.
