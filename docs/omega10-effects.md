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
