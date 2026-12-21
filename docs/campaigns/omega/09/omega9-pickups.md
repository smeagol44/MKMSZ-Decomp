# Inventory use, power display and image slots

These are descriptive names for the N64 USA Rev. 0 resident program. The
[function ledger](../../../../config/semantics/pickups.tsv) distinguishes the
contracts verified here from the remaining questions. Prior pickup work
established [record and callback layout](../../tasks/task2.md), the
[capacity and retry sequence](../04/omega4.md) and [paired N64 and PS1
inventory cases](../../../research/ports.md). The new probes run N64 code only. They do
not model the Randomizer's additional storage, persistence or progression.

## Pickup, item use and expiry are separate decisions

The [pickup manager](../../../../src/n64/resident/inventory/manager.c) decides whether to dispatch an
award. The [common awards](../../../../src/n64/resident/inventory/pickups.c) call the insertion helper
and still request a sound if that helper returns zero. At full capacity,
the ordinary manager path refuses before dispatch. The direct
[amulet path](../../../../src/n64/multi_scope/special.c) bypasses this check and proceeds to its
[Fortress continuation](../01/omega-fortress-boss.md) even if insertion fails.
Strength award ID 11 and presentation selector 11 coincide, but the
[stage callback](../../../../src/n64/resident/inventory/rewards.c) shows that IDs, selector values and
acquired bits are different state.

In the stock menu at 80073588, sp+10 holds a physical inventory index and
sp+14 the visible row. 8007371C loads the ten-slot base into s5.
800739CC–800739EC read the item from the physical slot and call the
corresponding word in the 47-entry table at 800A6268. The
[item-name loop](../../../../src/n64/resident/ui/inventory_panel.c) independently indexes
800A633C with the live item. These tables and the
[Wiki item catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Pickups-and-Item-Randomization.md)
support the ID names in [inventory.h](../../../../src/n64/include/inventory.h).

A zero callback result branches around removal. Otherwise the delay slot
at 80073A14 stores -1 before the menu sound request. The strength urn and
many stage keys apply their effect and return zero. The menu therefore
keeps them. This distinction also separates the immediate extra-life
pickup from the ID 10 urn that increases lives on use.

The [dispatch probe](../../../../tools/traces/inventory/trace_inventory_use.py) seeds a selected
slot and runs 800739CC to 80073A68, observing the sound argument, slot
and award flags at the stubbed sound entry. It covers all 47 IDs.
It confirms three details of the
[Wiki handler mapping](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md).

- Wind IDs 14, 15 and 16 use masks 1, 4 and 2. Earth and Water each use
  1, 2 and 4. The probe varies all eight low-bit gate combinations.
- Fire and Bridge require exactly three matching **slots**. Three copies
  of one eligible ID suffice in synthetic state, and four do not.
  Bridge writes 7 before the sound request and Fire writes it afterward.
  This does not establish that duplicates occur in normal play.
- The third Fortress crystal requires bits 3–5 to equal three before
  setting bit 5. Casting the shared unsigned award word to signed keeps
  the original arithmetic shift. Removing it changes one instruction.

Eye, Formula, Shield and Strength set masks 1, 2, 4 and 8 in two
halfwords. At 80073BD0 the menu consumes pending bits at 802ECCC6 and
requests class 0x100 processes. The [icon loop](../../../../src/n64/resident/ui/segment_wp_80072800.c)
reads 800A5FA0 instead. [Expiry routines](../../../../src/n64/resident/mixed/player_status.c) clear
that second mask. The probe stubs creation and waits, then executes each
routine separately up to process exit. Formula sees health reach zero on
the second synthetic wait. Tick requests do not measure elapsed frames.
Eye activation also changes an optional attached actor. The expiry code
restores only the player actor directly.

## Menu and experience

80073740, 80073754 and 80073764 pass the visible row, saved row and
power index respectively to three highlight builders. At 80073B80 the
[panel](../../../../src/n64/resident/mixed/segment_8007_w4.c) receives a slot, power index and page
selector. The [description helper](../../../../src/n64/resident/ui/inventory_panel.c) looks
up item descriptions through the live slot but indexes powers directly.
The menu uses [shared draw nodes](../../../../src/n64/include/draw_queue.h) for highlights
and bars. Its sprite path converts a CPU palette handle into the draw
selector. The displayed health and mana arguments come from controller
halfwords +654 and +656 respectively. The
[mana callback](../../../../src/n64/resident/inventory/pickups.c) and health recovery routines establish
these labels independently of the bar colors. The adjacent +658
halfword is also filled by the health urn. Its purpose remains open.

The [XP evaluator](../../../../src/n64/resident/inventory/segment_wp_80074fbc.c) compares the global
experience word against the stage cap. Only a clamp replaces its input
argument. It stores the strip width and returns the tier. The probe tests
both sides of all nine
[documented thresholds](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/XP-and-Progression.md)
under stage IDs 0–10 and a separate case where the argument differs
from global XP. A separate loop counter in place of the reused divisor
changed five linked words under GCC 2.7.2. The
[award helper](../../../../src/n64/resident/inventory/segment_wp_8002e104.c) compares before and after
tiers and passes the increased tier to the [popup](../../../../src/n64/resident/inventory/segment_wp_80062ff0.c).
The popup uses the one-based table at 800A5FAC. The panel uses
zero-based indexes starting at the next word. The award helper retains
the unchecked allocation result and its existing halfword argument.
Caller declarations still disagree on the amount width.

## Texture and palette lifetimes

The [package walk](../../../../src/n64/resident/render/texture_table.c), [frame group
launcher](../../../../src/n64/resident/render/texture_groups.c), [frame indexer](../../../../src/n64/resident/render/segment_wp_80038048.c)
and [timed uploader](../../../../src/n64/resident/render/segment_wp_8001bc98.c) share a 12-byte
header. Preserve their different packing and remainder tests. The
package tests bit 31 and normalizes the width low byte. The frame
readers test nonzero and use the stored width. The launcher uses a
one-bit remainder test for packed frames. The timed uploader and
indexer test both low bits for both formats. The package probe covers
the loader only.

The [slot probe](../../../../tools/traces/render/trace_resource_slots.py) runs resident code
with synthetic inputs and no service stubs. The [allocation
routines](../../../../src/n64/resident/render/resources.c) and [queue consumer](../../../../src/n64/resident/render/upload_drain.c)
agree with the [Wiki slot layout](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md).
A fixed free slot may be reused without refreshing its draw dimensions.
Dynamic allocations descend from 80400000 and release only recovers
space when the top allocation goes away. Fixed backing grows from the
opposite end. Compare the two bounds in [arena reset](../../../../src/n64/resident/render/segment_wp_8001ca38.c).

The [linker addresses](../../../../config/symbols.ld) give two useful identities.
For a valid CPU handle h, the eight-byte record at 80290600 + 8h is
the same record the [renderer](../../../../src/n64/resident/render/draw_nodes.c) indexes at
80290A00 + 8(h − 0x80). Similarly 802E71E0 + 4h equals
802E73E0 + 4(h − 0x80). The separate cache at 800B7A50 compares
the source pointer alone for occupied entries. The probe changes the
source contents and length in place and observes a reference increment
with no new upload. Last release frees the handle while retaining the
backing pointer. No claim of safe resizing follows.

Queue suppression compares backing addresses, even across texture
and palette kinds. A synthetic alias tests this path. The single-entry
drain skips it. The full-byte path passes pixel count to the
[copy helper](../../../../src/n64/resident/math/segment_wp_800202cc.c), while the packed path
swaps the nibbles of each byte. Color transfer reverses three groups
of five bits and sets the low bit when the reloaded source is nonzero.
Malformed dimensions, queue overflow, overlapping copies and exhaustion
of every handle are outside this panel.

## Reproduction

Run from the repository root with the pinned research dependencies.
All media and generated predictions remain local.

```sh
python3 tools/run_trace.py inventory_use "$ROM"
python3 tools/run_trace.py resource_slots "$ROM"
python3 tools/run_trace.py texture_table "$ROM"
make pickup-replay ROM="$ROM"
make behavior ROM="$ROM" PS1="$PS1"
```

The replay fingerprint now includes [inventory.h](../../../../src/n64/include/inventory.h),
which the host picks up through inventory.c. Historical fingerprints in
the Omega IV report refer to its original inputs. The prediction bundle
is unchanged, including detection of the deliberately omitted collected
guard. These checks supplement the ordinary compiler, digest and ROM
comparisons.
