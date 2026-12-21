# Collision geometry and the remaining compiler differences

**Global 8002BADC stays in assembly.** The revised
[comparison body](../../../../experiments/omega11/global_8002BADC.c) remains
excluded from the build and earns zero matching bytes. It still has
two unchecked clone results. [Omega XI](../11/omega11-collision.md) documents
the allocation failure under synthetic pressure and why the normal Fire
power gate matters.

| Linked comparison | Omega XI | Omega XII | Stock |
|---|---:|---:|---:|
| Body length | 9,140 | 9,496 | 9,520 |
| Stack frame | 0xD8 | 0xE0 | 0xE0 |
| Differing word positions | 2,332 | 2,077 | 0 |
| Workbench aligned edits | 801 | 201 | 0 |
| Ordered direct calls | 108 | 108 | 108 |

The earlier result reproduces on the Delta III baseline after the
single field spelling update for controller +688. The workbench edit
count is an alignment aid. It gives no partial credit. Branch distances
and shifted instruction positions still differ over most of this body.

## Two omissions in the prior model

On the class 1 / 0x700 path the attack and defense arrays each hold eight
transformed corners and their mean. Three more words immediately follow
each array. Stores at 8002D19C, 8002D1A4 and 8002D1AC write the attack
translation at 802C1108. Stores at 8002D61C, 8002D624 and 8002D62C write
the defense translation at 800EED68. Each stores the actor's X, Y and Z
shifted right by eight, with 216 subtracted from Y. The trial uses the
first three words of slot 9 to represent these addresses. This does not
establish a tenth vertex, a fourth word or an original array declaration.

On non-query contact, 8002DD30 loads the unsigned halfword at strike
+0xC into a2. The call at 8002DD38 supplies the target controller in
a0 and sp+0x34 in a1. The trial explicitly models the third argument.
The [maintained callee](../../../../src/n64/resident/mixed/combat.c) uses only two arguments.
An eventual production change must reconcile that declaration across
translation units. No interpretation of those flags by 80034964 follows
from the caller loading them. The separate bounds helper 8002E2C0
does consume bit zero of its fourth argument. Its two-word view and
32-bit flags now agree with the existing declaration in
[encounter_region.c](../../../../src/n64/resident/world/encounter_region.c).

## Differential checks

The [Fire probe](../../../../tools/traces/stages/trace_fire_freeze.py) still verifies the five
projectile placements, 260 opposing-controller queries and ten conditional
pressure runs described in Omega XI. Two new checks use class 1 against
the constructed type-12 opponent.

* The 140 query combinations vary facing, rotation, separation and
  vertical offset. The two actors have distinct nonzero depths. The
  test prefills both translation ranges, then observes the words on
  entry to the first corner transform of each hull. It also compares
  both bound pairs, both nine-point spans including the following
  translations, both plane tables and the return code. At vertical
  offset −108 there are 56 hits and 14 misses. At +8 there are 60 hits
  and 10 misses.
* Four fresh non-query cases set strike +0xC to 0, 1, 0xA581 or
  0x5242. Both the ROM and the linked trial reach 80034964 with all
  three observed arguments as above. The probe stops at callee entry.

These are synthetic slices in isolated CPUs. They leave subsequent
damage and reaction handling, untested actor kinds, overlay callbacks
and reachability under normal play open.

## Compiler lead

GCC 2.7.2 gives the four local point pairs the desired eight-byte
spacing when represented as unions with a 64-bit member. Only the
point member is used. Ordinary addressable structs and independent
scalar locals changed spills and frame size. The trial also uses
a big-endian halfword view of the two bounds. The non-player width
test compares the full subtraction before taking the difference of
the low halves, matching the loads at 8002BBF0 and 8002BBF4.

The a0 and s6 constraints model the early strike spill and the
class 1 / 0x700 transform scratch pointer. Empty input constraints
keep the source and selected Y coordinates live across scheduling
boundaries. They emit no instructions. These are trial compiler
choices. None establishes an original source type or variable name.

Four branch displacements differ before 8002BC28, where the first
register difference occurs. Study the pair spills around 8002BC68
and the second load of the source pointer at 8002BCF8 together with
their counterparts in the other direction. Forcing the source into
t2 moved unrelated temporaries. A second lead is the two Y values
at sp+0x70 and sp+0x78. Stock reloads both at 8002BFAC and 8002BFB0
and again at 8002D0D8 and 8002D0DC. The compiler keeps them live
in saved registers in the trial, changing the registers available
for vertex addresses through the transform and face calls. Simple
assignment permutations and unconditional memory barriers did not
resolve this. Also inspect the distinct constant-return blocks at
8002CB5C and 8002CB64 and the inverted action test at 8002DE6C.

## Reproduction

Run from the repository root with the native compiler and Unicorn.
The workbench comparison intentionally exits 1.

```sh
python3 tools/run_trace.py fire_freeze "$ROM" --compare
python3 tools/workbench.py --rom "$ROM" check global 8002BADC 8002E00C \
    experiments/omega11/global_8002BADC.c --ld experiments/omega11/collision.ld
```
