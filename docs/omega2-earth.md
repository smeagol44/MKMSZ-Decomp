# Omega II · Earth and resident processes

These are static USA Rev. 0 results. Each entry has one contiguous, closed
and unshared range in the starting census at 98372be. No other static
flow enters its interior. For each row below, run `make census`, inspect
`build/entries.tsv`, `build/process_entries.tsv` and `build/flow.tsv`,
then run `python3 tools/trial.py baserom.z64 UNIT` with the listed unit.
Ends are exclusive. All entries use the standard GCC 2.7.2 -O2 profile.

| Bank | Entry | End | Bytes | Unit |
|---|---|---|---:|---|
| Earth | 802F0B7C | 802F1368 | 2,028 | earth_first_lift |
| Global | 8006881C | 80068BB4 | 920 | earth_decision |
| Global | 8006B45C | 8006B824 | 968 | earth_recovery |
| Global | 8006B824 | 8006BCD0 | 1,196 | earth_encounter_end |
| Global | 8006DCD4 | 8006E15C | 1,160 | encounter_walk |

## Earth 802F0B7C

The [Earth setup](omega-earth.md) clones this process at Earth 802EFE10
after the fresh stage 3 load of file 9C. The [Earth stage catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Earth.md)
identifies the Square pickup. Bit 0 in stage_awards ends this loop
and releases the already matched 802F36C0. Both exits launch the
[next phase](omega-earth-motion.md). Selector 3 and above advance four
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
[Earth setup](omega-earth-encounter.md) assigns 800C11CC and starts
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
path. The [Wind precedent](task10-wind.md) captures the incoming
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

The [Earth encounter](omega-earth-encounter.md) establishes the direct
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
