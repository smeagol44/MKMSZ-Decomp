# Omega II · Earth and resident processes

These are static USA Rev. 0 results. Each entry has one contiguous, closed
and unshared range in the starting census at 98372be. No other static
flow enters its interior. For each row below, run `make census`, inspect
`build/entries.tsv`, `build/process_entries.tsv` and `build/flow.tsv`,
then run `python3 tools/trial.py baserom.z64 UNIT` with the listed unit.
Ends are exclusive. All entries use GCC 2.7.2 -O2. Only 800665D0 also
uses the existing per-unit -g profile.

| Bank | Entry | End | Bytes | Unit |
|---|---|---|---:|---|
| Earth | 802EECF8 | 802EF0AC | 948 | earth_encounter_gate |
| Earth | 802F0B7C | 802F1368 | 2,028 | earth_first_lift |
| Global | 80056780 | 80056A8C | 780 | uppercut_particles |
| Global | 800665D0 | 80066A84 | 1,204 | encounter_overlap |
| Global | 80066A84 | 80066EB0 | 1,068 | earth_contact |
| Global | 80066F94 | 800672B0 | 796 | encounter_region |
| Global | 800672B0 | 80067754 | 1,188 | encounter_pose |
| Global | 80067754 | 80067BF4 | 1,184 | encounter_pose |
| Global | 80067DF0 | 8006881C | 2,604 | earth_approach |
| Global | 8006881C | 80068BB4 | 920 | earth_decision |
| Global | 8006B45C | 8006B824 | 968 | earth_recovery |
| Global | 8006B824 | 8006BCD0 | 1,196 | earth_encounter_end |
| Global | 8006C370 | 8006C954 | 1,508 | encounter_contact |
| Global | 8006D204 | 8006D388 | 388 | bridge_encounter_attacks |
| Global | 8006DCD4 | 8006E15C | 1,160 | encounter_walk |
| Global | 8006EB8C | 8006EEEC | 864 | bridge_encounter_attacks |
| Global | 8006EEEC | 8006F1CC | 736 | bridge_encounter_attacks |
| Global | 8006F9EC | 8006FFC8 | 1,500 | prison_encounter |
| Global | 8006FFC8 | 800701D8 | 528 | bridge_pose_swap |

## Earth 802F0B7C

The [Earth setup](../01/omega-earth.md) clones this process at Earth 802EFE10
after the fresh stage 3 load of file 9C. The [Earth stage catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Earth.md)
identifies the Square pickup. Bit 0 in stage_awards ends this loop
and releases the already matched 802F36C0. Both exits launch the
[next phase](../01/omega-earth-motion.md). Selector 3 and above advance four
records by 0x14FF at once. The other path advances by 5 at most 0x433
times. Both use the same 0x48 and 0x3C strides as 802F1368. The signed
comparison and floor clamp use the Y coordinate from record 13.

On the negative actor +E8 path at 802F0FD8, the complemented word
selects a 0xB8-byte record. The +94 flags word loses bit 0x800. The
Earth-only linker alias earth_player_reload preserves a second read
of player_actor at 802E73DC before clearing +E8. Both names refer to
the same slot. Reusing the first read in C lost two instructions.
The shared RecordB8 view exposes the word without changing the stride.
The sound follows the established 80111EB8 contract, with kind set to
zero and 80064EC8 called before any 80080D40 update. No clone result
is consumed.

## Resident 8006B45C

The direct call from 8002CAF8 enters 80066A84. At 80066E30–38 the
latter constructs this address and calls install_action with the
encounter controller. Both paths restart 8006A594 at 8006B7FC. The
first activation checks facing before applying five units through
8006AC7C. Subsequent activations select sound 3 or 4 and run 80068BB4.
Using both arms of the sound choice reproduced the original delay slot.

On frames 15 and 35 of stream 17, the actor word supplies a one-tick
delay to 80037C80. The second child 8006BCD0 clears that slot before
requesting an effect and checks it before writing through it. The
parent restores 802C1900 before the next frame. No clone result is
consumed. The boundary test agrees with 800664C0 on the signed region
index, 0x48 stride and 0xE0 scale. The prospective X check here includes
the step and uses an unsigned range comparison.

## Resident 8006B824

The maintained 8006AC7C installs this entry on the encounter controller
at 8006ADC4, or restarts at it via 8006AE34 if already current. The
[Earth setup](../01/omega-earth-encounter.md) assigns 800C11CC and starts
8006A594. The resident call at 8006BC8C therefore reaches the Earth
802EF0AC continuation on this route. The resident relocation keeps
the same bank-neutral convention as 80069164. The target, which advances
the stage selector to 5, retains its Earth identity.

Stream 20 loops from frame 38 back to 10 once. Frames 66 and 69 set the
shake delay to one, launch 80037CA0 and prepare both 0x100-kind sound
messages. The first write to byte 11 uses the record base. The second
uses its address 802C1193. Keep both writes to this byte and both to
the kind word around 80064EC8, which can change the record. The next
child 8006D388 receives the table at 800A4C98 and count 13. Neither
clone result is read. The caller waits 80 ticks, steps stream 21, then
waits while the sequence query returns 3. The arena rewind precedes the
file 88 hex reload, consistent with the Earth catalog's MONK1 mapping.

## Resident 8006DCD4

The matched 8006F588 calls at 8006F6DC and leaves s1 untouched.
Before the first 800672B0 result, 8006DE5C tests s1 on the close
path and 8006DE78 and 8006DE80 test it for 17 and 33 on the sound
path. The [Wind precedent](../../tasks/task10-wind.md) captures the incoming
register via an empty GCC output constraint. This emits no code and
leaves the initial value unspecified. The local frame variable then
tracks 800672B0 results. The stock 0x30 stack frame includes an
untouched 0x10-byte gap before the saves.

Stream 2 loops to frame 5 after frame 37. The step at controller
+6F4 applies on frames 6–16 and 22–32, with directional clamps.
Either successful 80016008 test calls 8006E15C at 8006E060, then
restarts 8006F588. The local no-argument call alias preserves that
site. There is no a0 setup after 80016008. The matched 8006E15C
replaces a0 at 8006E160 before any read. Its separate short-argument
view for callers that pass a state remains unchanged.

## Resident 8006881C

The [Earth encounter](../01/omega-earth-encounter.md) establishes the direct
call at 8006A710 and the bank-neutral resident relocation for the Earth
802EF288 test. Player action 0x502 suppresses this decision. The sign
test reads pose 14 +2C, encounter facing and both actors' X values.
Both arms of the subsequent distance calculation read all four again.
Inlined subtraction with opposite argument order preserved the two
sets of reads. The pose offset here shifts left by eight directly,
unlike the scaled anchor used later in 80069A20.

The near test uses 0x4650 and action 0x210 or 0x215. Otherwise action
0x305 can select stream 1 and write its byte-swapped second word to
pose +44. Inlining the swap on the loaded word reproduced the store
in the 80067BF4 call's delay slot. The proximity and counter paths
clear controller +700 after 80069164. The remaining paths clear it
before their tests of distance, actions and 80016008.

## Resident 80067DF0

The direct call at 8006A708 immediately precedes 8006881C. The
caller at 8006A594 does not initialize s0 before that call. The
tests at 80068174, 800682B0 and 80068684 can observe the incoming
value before 800682D4 copies the first 800672B0 result to s0. As
with 8006DCD4 the empty output constraint preserves that input.
The separate v0 binding holds only the computed distance comparison
at 80067F44. It has no live range across calls.

The two tests of pose 14 share the exact sign and distance branches
with 8006881C through earth_anchor.h. Stream 2 uses the original
signed X delta for the repeated reaction check, even after moving.
It suppresses movement on frames 25–30 and 55–60. Crossing the
region check on a movement frame either invokes 80069164 and restarts
or returns after switching to stream 0. Spelling out both restart
sites lets GCC share the saved-entry code and hoist the target.
A single source-level jump to that code did not match.

Frames 24 and 55 pass one tick to 80037C80, then 6 or 11 through
controller +714 to 8006BCD0. Exiting the loop on frame 24 can
also trigger stream 19 and an 11-count child. All clone results
are ignored. Both branches use the same actor-slot restoration
and sound-message contract as 8006B824 above. Rechecked both
earth_decision and earth_approach after sharing the header.

## Resident 8006F9EC

The matched Prison process 802ED5C8 clones this type 0x15 entry at
802ED638. The [Prison catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Prison.md)
identifies the bank as file 9F. The call at 8006F9F8 reaches the
matching Prison 802F1D34, which toggles two trigger words and leaves
s1 unchanged. The empty output constraint captures s1 there for the
comparison with 37 at 8006FCB4. Its first local assignment is at
8006FCDC. No initial value is assumed.

Prison startup 8000FF28 calls 8006F870 at 800105B0. That is the
existing source of the encounter actor and pose pointer. Startup
also preloads files 54, 55 and 58 hex for selector 9. Other selectors
rewind and load all three here. Both paths assign actor ID 0x1F
and the corresponding table entry at 800A5F92. Stream 2 uses the
same movement windows as 8006DCD4 but changes Z here. Neither the
reload process nor 8006F76C has its clone result consumed. The
restart at 8006FFA8 selects 8006F588. The [bank dispatch analysis](../01/omega-water-banks.md)
explains why the later 0x21 test excludes this ID.

## Resident 8006EB8C, 8006EEEC and 8006D204

The matched 8006F1CC dispatches IDs 0x20 and 0x21 at 8006F4E4 and
8006F4FC. The tests at 8006F468, 8006F470, 8006F4DC and 8006F4F4
exclude the Prison actor above. The [bank analysis](../01/omega-water-banks.md)
traces both IDs to the [Bridge overlay](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Bridge.md).
The resident relocations retain that bank qualification. Bridge
802F0DF8 reads the player controller argument at index 6. Bridge
802F0D08 reads the word at 802F2204.

Both attacks select stream 15 and rewind it to frame 7 six times.
ID 0x20 tests frames 9 and 11 and takes the first of each four eligible
contacts. Its counters test s4 at 8006EC18 and s1 at 8006EDE4 before
the increments at 8006EDE0 and 8006EDEC respectively. The empty output
constraint preserves these two incoming values after stream selection.
Neither 8006F1CC nor 80067CD0 sets them. ID 0x21 tests frame 9 after
16 steps and takes the first of each two eligible contacts.

The frame 9 clone at 8006F10C starts 8006D204. It writes the record
at Bridge 802F1E40, including the same word at +24 cleared by its
parent. The horizontal shifts are asymmetric at -0xC800 and +0x7800.
The controller +6F8 word carries the raw scaled Y plus actor Y. No
clone result is read. The two adjacent attacks also match as a single
contiguous group through 8006F1CC under tools/units.py.

## Earth 802EECF8

The type 0x15 clones at Earth 802EFF3C and 802F2604 lead here.
The [encounter setup](../01/omega-earth-encounter.md) documents the
8006A9C8 child. Both paths reset record 0x40A with the same 0x48
stride as Earth 802F36C0. Selector 4 skips the movement. Otherwise
record 0x390 supplies its count to the forward loop and the current
position in record 32 of the 0x3C table is restored after reversing.

The first 800382DC result is ignored. Only the forward loop writes
s1 before 802EEF64 tests it for the reverse loop. A count of 2 or
less skips that write, so the non-selector-4 path captures the
incoming s1 with the same empty constraint as 8006DCD4. No clone
result is read. Both paths set the scene word at +2E4 after cloning
Earth 802EF3F0.

## Resident 80066A84

The call at 8002CAF8 forwards the word at sp+3C unchanged in a0.
The callee passes it through at 80066AE0. The loads in 800665D0
read signed halfwords at offsets 0, 2, 4 and 6. The other arguments
are -10 twice, pose 1 Y scaled by 0xE0 then shifted nine places,
and 20. A 0x4000 result returns immediately. The caller tests 0x8000
at 8002CB04 before trying the next encounter at 8002CB20.

The repeated contact cases keep their distinct tests and converge
on the same sound and reaction code. The explicit reload alias for
800C11CC preserves the load at 80066D9C–A0 on action 0x201. Action
0x200 skips that load. Both paths converge at 80066E30 to install
8006B45C unless encounter action 0x700 diverts them.

## Resident 8006FFC8

[Bridge event](../../../../src/n64/overlays/bridge/bridge_event.c) cases 4 and 6 call this entry
at 802EDAD4 and 802EDB88 before setting the next encounter position.
The three fixed-length copies exchange 0x48-byte pose records 9 and 31
via the original scratch pointer from 80112014. The first and third
copies include unaligned paths. The middle one copies between aligned
records. Two corresponding word tables exchange elements 9 and 31,
at offsets +24 and +7C. Binding only the two swap temporaries to a1
and a0 preserves the distinct final load and store pairs.

## Resident 8006C370

The next call from 8002BADC uses the same sp+3C word at 8002CB1C.
Here 800665D0 receives pose 12 X, pose 6 X and pose 1 Y scaled by
0x70 then shifted nine places. A nonzero encounter Z or failed test
returns 0x4000. The +654 test branches directly to the same sound
as the 0x201 response to action 0x700. Separate cases for 0x200 and
0x201 keep the original pair of equality comparisons.

The 0x101 counter at 802C1AB0 uses a 20-tick window from 800EEB84.
The other timed responses compare against 100 ticks from 800BF280.
Both words are initialized in 8006F9EC. The [Bridge catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Bridge.md)
identifies native stage ID 8. Only that ID and a set local reset flag
clear Bridge 802F1E64 and stop sound 0x211, as in stage_exits.c.

## Resident 80066F94

The direct calls at 80066F70, 8006CA20, Bridge 802F1734 and Fortress
802ED538 pass a region pointer and computed X and Y. Region element
0 selects a pose in the callers. The callee consumes elements 1–4
as offsets and adds element 5 to X for one facing. Both player bounds
passes apply 8002E2C0 except during actions 0x210 and 0x215. The
first uses pixel queries and records the offsets from the player.
The second shifts fixed-point queries and supplies the overlap test.

GCC allocated each local corner to a register pair when the working
union also had a long long member. The low corner uses s2 and s3.
The high corner uses s4 and s5. A plain struct spilled both pairs
to the stack. No long long value is read. This models compiler
allocation only. The two word triples and two short views in the
header expose just the observed memory accesses.

## Resident 80056780

The [uppercut](../01/omega-strike-processes.md) saves and installs this
address at 80033648–54. The initial 760-byte reachable range ends
with a jump at 80056A70 back to 80056A68. The 20-byte detached
return at 80056A78 restores ra at +14 and s0 at +10, releases the
0x18-byte frame and returns with a nop. The workpkg closing jump,
epilogue word, tail reference and occupied-range checks found the
back edge above, five valid return words, no reference into the
delay slot or tail and no overlap. The next independently called
entry at 80056A8C remains outside this unit. Both the workbench
and the trial match all 780 bytes including the detached return.

The pending controller selected at 8004A514 belongs to actor ID
0x12 or 0x1C. The [ordinary encounter census](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Enemy-Randomization.md)
places these in Temple and Fortress respectively. Stage ID 0 calls
Temple 802ECEEC, which clears 800C245D. The other route reaches
Fortress 802EFD98, which clears 800C246F. Neither target reads an
argument. The resident references keep their neutral relocations.

The 80039564 clone receives 800A1458 as in the [previous callback
analysis](../../tasks/task8c-handoff.md). The +1E halfword is actor Y in pixels.
The +44 word starts at 10 and clears after two waits and sound 0x46.
The +30 word clears after launching 80056420 with the adjusted X,
raw Y and layer plus two. All three clone results are ignored.

## Resident 800672B0 and 80067754

The [Earth grab](../01/omega-earth-encounter.md) selects stream 9 and
calls these two entries at 80069A88 and 80069A98. The selector
80067CD0 reads a little-endian word offset and sets controller +6E4.
The two steps both read a count and a frame limit as little-endian
words there. They update +44 of the first pose through actor +7C.
The forward step wraps to 1 on reaching the limit. The reverse step
wraps to the limit when the decremented value is nonpositive. Both
return the stored frame. Those boundary values differ intentionally.

Each 18-byte source record follows the eight-byte header at index
frame + i × limit. The first 90 bits encode nine 10-bit signed
magnitudes, most significant bit first. The loop shifts them into
bits 15–6, handles bit 15 separately, then shifts the unsigned
result right by two before the halfword store. Six unused bits
remain in byte 11. The last six bytes supply three little-endian
signed halfwords stored as full words at pose +2C, +30 and +34.
The destination advances by 0x48.

This is a constrained reconstruction. The inline helper specializes
to one direction at each entry. Register bindings preserve the
stream, two byte swaps and unrolled coefficient loop. The empty
GCC input constraints retain the completed stream pointer and pose
base reads, the reverse-only order of the count and limit operations,
and the final coefficient store before the cursor advances to byte
12. The constraints introduce no instructions or memory accesses.
Both directions match separately and in source order as one group.

## Resident 800665D0

The calls at 80066AE0 and 8006C408 establish the first argument
and the different pose scales described above. The first four
signed halfwords hold the strike rectangle, consistent with the
[stock strike record](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Player-Actions-and-Special-Moves.md).
The X and Y scale factors are 90 and 94 percent. The halfword
outputs use those scaled quantities. The overlap calculation doubles
the inputs before division. The Y origin argument is doubled in
that calculation while the height argument is subtracted once.
Touching edges count as overlap, returning 0x8000.

The pointer at 802C1900 supplies both encounter position and facing.
The reload alias preserves a second read for the final facing test.
The short view starting at 802E727A writes the second and fifth
halfwords of the same box starting at 802E7278. Local a0 and v0
bindings reproduce the actor reload and the two signed offsets.
The four corners use the same paired representation as 80066F94.

Using the default profile lost one nop after each load of encounter
Y and Z in the two multiply sequences. The existing debug profile
restores both. Reproduce with the unit trial or run the following.

```sh
python3 tools/workbench.py check global 800665D0 80066A84 src/n64/resident/world/encounter_overlap.c --debug --dir build/overlap
```
