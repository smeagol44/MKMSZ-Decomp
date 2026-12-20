# Omega X — resident reactions and effects

## Global 80053028–800532B4

[Reaction preamble](../src/reaction_preamble.c) is a descriptive name from
[the analysis registry](https://github.com/smeagol44/MKMSZ-Ghidra/blob/main/analysis/functions.tsv).
The [Fire stumble](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
is one caller. The stock census records 103 distinct direct call sites,
99 in matched bodies at intake. Existing callers retain the numeric
linker label at this same address. Four o32 words enter, with only the low
halfwords of mode and subtype used. The query at 8002B690 reads
controller +6B2, ignoring the actor still passed in a0. A linkage alias
keeps this call view separate from the no-argument definition.

- Kind 8 clears six words spaced 0x80 apart and uses sound slots 0x77
  and 0x76. Kind 0x1B uses 0x1C9. The player uses 0x4A independently.
- Modes 0 and 2 set action 0x503 and use the same callback base
  800A13A4 after different preparations. Mode 1 suppresses the airborne
  hook, increments +6CA, clears +6CC and uses 800A132C. Both tables
  initially have 30 zero words each. No population mechanism is assumed.
- For kind 0x1D and nonzero subtype the second dispatch decrements +6CC
  and calls without a null check. The words at 800A1304 and 800A1308
  lead to 800592D8 and 8005938C. Subtype 4 occurs at e.g. 80050CAC,
  but its offset overlaps the [byte flags](../src/launch_reactions.c)
  starting at 800A130C. This is a raw indexed load, with no inferred
  fourth valid callback or proof that the combination occurs.
- Only kind 0x1D with tag 0x40 skips palette reset. The final hook is
  independent of the airborne test. All four indirect edges are calls.

The linked GCC trial matched all 652 bytes and 197 existing outputs
in the 44 units referencing the old label. A local bounded MIPS check
exercised 768 combinations of modes 0–3, kinds 1/8/27/29, subtypes 0–2,
tag 1/64, +6B2 clear/set, actor callbacks absent/present and player
identity. It checked call order, the six words, +6AA, +6CA and +6CC,
with high input halfwords set and calls intercepted except 8002B690.
This checks dispatch in synthetic states, without gameplay claims.

## Allocation review

The isolated 364-byte trial at 80058A3C matches but writes +680 and +684
through an unchecked result of the class 0x100 clone. No count is credited.
The [clone-store review](omega2-clone-stores.md) still applies.

## Global 8005BFB0–8005D9EC

[Gameplay HUD](../src/gameplay_hud.c) is the descriptive
[Wiki identification](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md).
Nine class 0x15 clone sites in the three stage-start units pass this
entry. It writes its own class to 0x12. The [stage comparison](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Flow-and-Selector.md)
distinguishes scheduling from visibility. No new gameplay test is claimed.

The old incoming-fp objection has a local answer. At 8005C4DC the
comparison reads fp before any assignment in this process. Its delay
slot updates the remembered health on **both** outcomes. Equality
stores 1 to sp+6C and copies sp+64 to sp+5C. On the first pass those
values already match, from 8005C2A0 and 8005C37C. At 8005C594 the
signed 8-bit shift replaces fp with the new integer Y. Subsequent
comparisons use the preceding Y. The [empty output](register-constraints.md)
retains the incoming register and leaves its initial value unspecified.
Keep the ordinary local copy. Binding the entire live Y variable directly
to fp let GCC 2.7.2 overlap it with an opacity constant.

The stock bank at file 87 provides six frame headers via three byte
offsets each. The sliding frame starts eight pixels above zero.
The display waits four ticks, then sleeps two ticks per pass. Each
fifth pass increments the actual Ice meter at player +656 up to 166,
independently of visibility. The displayed Ice value follows by one.
Displayed player and opponent health fall by at most three per pass
for ordinary meter values and snap up on increases. The word at
801AE548 gates the opponent display. The first 30 signed maxima at
800A5F54 for opponent actor kinds are positive, 41 to 498. The
unmodified division assumes a valid kind. The reverse clamp for
motion −1 exists in the machine code but has no observed local setter.

The final backedge at 8005D9B0, including its delay slot, ends 6,664
reachable bytes. The next 52 bytes restore the ten saved registers,
reverse the 0xB0 frame and return. The stock tail scan found no
reference into that interval. The complete 6,716 bytes matched with
the single-function GCC debug profile. Source boundaries between
loading the frame dimensions and multiplying the segment index retain
four hazard nops. Conversely the meter ratio and scaling belong together.

```sh
python3 tools/trial.py "$ROM" gameplay_hud stage_start stage_start_w1 fortress_start
python3 tools/register_constraints.py
python3 tools/trace_gameplay_hud.py "$ROM"
PYTHONPATH=tools python3 - <<'PY'
import os
from layout import read_rom
from workpkg import tail_references
print(tail_references(read_rom(os.environ["ROM"]), "global", 0x8005D9B8, 0x8005D9EC))
PY
```

The trial above checks nine existing functions plus the HUD. The
[bounded probe](../tools/trace_gameplay_hud.py) compares stub calls,
submitted node bytes and final RAM outside this stack frame across
five incoming fp values, including the equality case. With and without
the opponent, all twelve passes agreed. It also tests the hidden
threshold separately. These synthetic checks isolate the process and
make no assumptions about a scheduler's initial fp.

## Global 8005D9EC–8005DA5C

The [previous hold](held-boundaries.md) had neither a closed predecessor
nor a successor anchor. The HUD now supplies the complete preceding
epilogue and [Omega VII](omega7-scaling.md) established both following
scaling routines. A new cross-build check independently corroborates the
entry. In the SLUS-00476 resident image verified by
[ports.load_ps](../tools/ports.py), 8007A818–8007A880 immediately precedes
both known scaling counterparts in the same order. Calls at 80029BF0,
80029E88, 8002A0E4, 8002A374 and 8002A5A0 supply an unsigned halfword in
a1 and move the destination into a0 in their delay slots.

Both implementations scale just the three bytes at offsets 4, 5 and 6
using signed low-word products divided toward zero by 128. The same
conditional bias and final delay-slot store survive different load
scheduling and N64 branch-likely use. No N64 incoming call, full record
type or halfword bound on the N64 multiplier is claimed. The Task 8A
review found no interior transfer and the 112-byte leaf has no open edge.

Run `python3 tools/trial.py "$ROM" scale_triples` for the three N64
functions in [this unit](../src/scale_triples.c). A local bounded test
repeated the 48-byte Omega VII buffer check for this N64/PS1 pair with
all 256 offsets and the same factors plus −0x1234567, passing all 2,816
cases on each machine.

## Global 80054880–80054994 and two existing callees

The [N64 entry](../src/airborne_pair.c) occupies 276 unshared bytes
between the complete return of 8005480C and the stub at 80054994,
also called independently at 80054AF4. No direct stock entry use was
located. The independent PS1 resident interval 8005F288–8005F40C has
the same initial actor capture, helper call, displacement 0x1CCCC,
phase −0x10EB85, step 0x52B8, stream 30, rate 15 and wait loop.
Both pass the actor and five more words (13, 13, 0x8000, 5, −1) to
airborne motion. Both sign-extend the integer part of Y and install
the adjacent partner on the linked controller. The PS1 sound path
then differs. Each build has the same sequence of a stub, a four-word
helper and that partner after the return.

- The first call passes the incoming argument words through untouched.
  At N64 8005499C and PS1 8005F414, the [helper](../src/segment_wp_8005499c.c)
  saves those words and s4, calls masked removal and writes the words
  through the **incoming** s4. The stores in register order target
  +690, +69C, +698, +694 on N64, and +390, +39C, +398, +394 on PS1.
  This same 0x300 shift separates controller fields in the callers.
  The precondition is an aligned writable block still valid at the
  stores. No route proving the owner of that block is known. In
  particular the code does not load s4 from the current controller.
- The [partner](../src/segment_wp_80054a08.c), N64 80054A08 and PS1
  8005F480, compares signed low v1 against 160. It sets the integer
  part of X to 262 below that threshold or 57 otherwise, and Y to
  239. The caller installs this address rather than calling it
  directly. There is no evidence for a formal v1 parameter.

The [constraints](register-constraints.md) replace two uninitialized
C reads in existing matches. The [paired probe](../tools/trace_effect_pairs.py)
runs both caller prefixes through their actual four-word helpers,
intercepts masked removal and the motion callees, and stops at
installation. Two distinct synthetic s4 destinations and six v1 test
values passed on both builds. This verifies the register dependencies
and observable stores. It does not establish that gameplay supplies a
valid s4 or that either routine runs in a particular encounter.

```sh
python3 tools/trial.py "$ROM" airborne_pair segment_wp_8005499c segment_wp_80054a08 scale_triples
python3 tools/trace_effect_pairs.py "$ROM" "$PS1_ZIP"
python3 tools/register_constraints.py
```
