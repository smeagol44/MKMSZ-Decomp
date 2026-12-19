# Omega VII · Stage processes

## Wind 802EDC70–802EDCEC · 124 bytes

[Wind setup](omega-wind-encounter.md) passes the process address as a1
at 802EDA5C with class 0x50. The next-door 802EDCEC is a separate
process passed at 802EDA4C. The matched 802EDA98 ends at the entry.
The first 104 bytes form one closed loop without shared bytes or external
interior transfers. The final 20 bytes starting at 802EDCD8 are the
compiler epilogue after the back edge. They restore ra and s0 from
sp+0x14 and sp+0x10, undo this exact 0x18 frame and return. The full
function matches including that unreachable return, with no padding.

The void process reads no argument. The signed direction byte is set
to ±1 by the existing Wind event code. With a pending direction, the
process sets the flag before installing 802EDA98 on the player, then
waits twice for two ticks before clearing the direction. Both paths wait
two more ticks. The structured infinite loop lets GCC 2.7.2 -O2 hold
the constant one in s0 without a register constraint. A backward goto
changed the saved registers and timing of constant materialization.

```sh
python3 tools/trial.py "$ROM" wind_action_trigger wind_encounter wind_wp_802eda98 wind_wp_802edcec
```

## Fortress 802EF304–802EF564 · 608 bytes

[Initialization](omega-fortress-init.md) on the file 9E path registers
this class 0x15 process at 802EF2AC. At 802EF24C it registers the next
entry, 802EF564, independently. The maintained predecessor ends at
802EF304. The first pair loads stage_awards before frame setup. Starting
at the old 802EF30C label would lose that input. The closed, unshared
564-byte loop body has no external interior transfer. Its compiler
epilogue at 802EF538 restores ra and s6 through s0 from the exact stack
slots saved on entry, then releases 0x38 bytes and returns. All 44 of
those bytes match. No jump table or padding is included.

This is a void process. It starts with the three bits at 3..5 of
stage_awards. Pending bits use shift counts 2, 1, 0. The last decrement
clears pending and there is no path that sets it again. The live-change
sentinel -2 never enters the C shift. The compiler schedules a hardware
shift into the 802EF358 branch delay slot even for the other path, where
its result is discarded. The loop compares the prior masked word to the
**unmasked** signed shift. The tied output in prior_awards keeps the word
copy at 802EF368. Every incoming value of state at the loop head has
already been masked with 7 at initialization or at 802EF524, or carried
unchanged over the no-change path. Its high bits are zero. Using a u16
cast instead produces an extra mask in place of the copy.

Cases 1 and 2 assign x and y. In case 4 the assembly does not rewrite
s4 and s3 before the six-word call at 802EF510. On first dispatch
[context resume](../asm/context.s) loads s4 and s3 from controller
+0x28 and +0x24. The clone setup does not assign those slots. Later
dispatches can carry a prior pair through controller_wait. Empty GCC
outputs capture the two actual registers at case 4, including when
their initial values are unknown. The normal call convention preserves
them across [80035578](omega2-continue.md) and 80035F38 if they return.
A native simulation would need explicit carried state. There is no
runtime reachability claim for the return paths. The two controller
clone results are ignored. The [8005EF5C hold](task11.md) remains
unchanged, and the caller never dereferences an allocation result.

```sh
python3 tools/trial.py "$ROM" fortress_init fortress_lifts fortress_awards
python3 tools/register_constraints.py
```
