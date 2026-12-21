# Omega II · Shared reactions

USA Rev. 0 static evidence. The census on 98372be assigns each
resident entry one contiguous interval with zero shared bytes.
Each ends with a return and its delay slot. No other function has
a direct edge into either interior. Both link together as one
1,380-byte group.

| Entry | End (exclusive) | Bytes | Direct calls into entry | Indirect call inside |
|---|---|---:|---|---|
| 800321D0 | 80032580 | 944 | 77 resident and 13 overlay | 80032448 |
| 80032580 | 80032734 | 436 | Wind 802F2278 | 800326B8 |

Each has one open edge in the census. In both cases it is a guarded
jalr through controller +0x68C after the code copies +0x70C there.
The return lands at the next animation advance. This is the same
call form as [800341AC](../../../../src/n64/resident/unclassified/8003/segment_wp_800341ac.c) at 800341E8.
Neither is a computed jump to another part of the body. Both keep
the runtime callback load and null check on every pass.

The MKMSZ-Randomizer Wiki's Function Registry and Enemy Randomization
call inventory identify the fifth argument as the rate and the sixth
as the animation selector. Resident 80034298 passes 2 and -1 with
a zero callback. The Slide example 8004E260 passes 4 and 0x1E.
Wind 802F2278 (file A2, ROM 0xD45A8) uses 2 and -1. Its setup stores
8005DEF4 at +0x70C in the delay slot at 802F2254. That maintained
callback adjusts the floor and advances phase. The direct call is
static evidence only. The containing Wind 802F208C still has no
confirmed launch path and is excluded from this change.

* Preserve all three 13 sentinels for motion, the signed compare
  on the low rate halfword and the bank choice for a nonnegative
  selector. The fifth argument of 800321D0 stays a word in
  action_calls.h and narrows before the tests.
* The first entry updates +0x6B2 before waiting. Its player branch
  records the new facing word when flipping render bit 0x10,
  applies both input tests and clamps the paired +0x14 and +0x58
  words. The kind 8 test uses unsigned y before restarting at
  [Wind 802F5A98](../../../../src/n64/overlays/wind/wind_segment.c). For the bank and actor
  kind see [Wind push](../01/omega-wind-push.md). The original restart
  site at 800324E0 writes the entry and uses the one-argument call.
* The second entry sets +0x6B2 to 1 and performs 90 waits. A nonzero
  8009A8FC suppresses the callback and conditionally rewrites phase.
  Both paths retain the final signed floor comparison against 30000
  and the last halfword clear.
* Both bodies are register-constrained. The magnitude is bound to
  s3 in 800321D0. A separate loop local lets GCC lift its negative.
  In 80032580 it is bound to s5 and an empty input constraint keeps
  the unused magnitude calculation across animation setup. The
  iteration counter is s0. All of these have explicit initializers
  or assignments on every path before use.

```sh
make census
python3 tools/trial.py baserom.z64 reaction_motion
python3 tools/units.py
```
