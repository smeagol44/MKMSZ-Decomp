# Omega XII — Earth action contracts

## The player burst is a single unchecked store

The matched [platform process](../../../../src/n64/overlays/earth/earth_b.c) selects the crush
action on frame 31 after the inner horizontal and vertical tests.
At 802F2EA8 it calls [install_action](../../../../src/n64/resident/mixed/actors.c) with the
Earth entry 802F1BF4. The delay slot passes the current floor height
in player-controller +700. The [texture cycle](../../../../src/n64/overlays/earth/earth_omega_802f4aa4.c)
selects 802F4478 through 802F4FB8 after excluding the five named
floor IDs. Both installation sites load the **player** controller
at 802C1AC0. This resolves the address-only census entries within
the Earth bank. Each range is closed, unshared, has no external
transfer to its interior, and ends with a single return before a
matched successor.

| Earth action | Clone site | Store PC | Length |
|---|---|---|---:|
| [Crush and debris](../../../../src/n64/overlays/earth/earth_crush.c) | 802F1CB4 | 802F1CD4 | 740 |
| [Floor drop](../../../../src/n64/overlays/earth/earth_floor_drop.c) | 802F4968 | 802F4978 | 1,372 |

Both issue the same 32-bit store of the current player actor address
at the class-15 hex clone result plus 6E0, without testing it. Neither
uses the result again. As in the [target review](omega12-low-access.md),
the addition is on unsigned words. The one volatile store preserves
the submitted address and value, including address 000006E0 on
exhaustion. No allocation reserve, low mapping, exception or ordinary
exhaustion is assumed. This contract is specific to the N64 toolchain.

* The crush request passes count 25, a horizontal interval widened
  by 5000 hex on each side and two heights relative to +700. Its
  store precedes action 502 hex, health zero and the DEADBEEF word.
  The floor search uses zero width. A miss selects the player's floor.
  Five more [debris processes](../../../../src/n64/resident/unclassified/8005/debris_processes.c) are attempted
  before the 60-tick wait. These later results are ignored. Keeping
  locals for the player and current controller after the burst call
  retains both loads before the store.
* The floor drop sets the action and health first. It clamps predicted
  X on crossing, redirects the camera to the height of floor 20 and
  follows a second fall to −40000. The repeated left and right calls
  measure the burst interval. A positive palette result selects slot
  eight from the pickup resource. Otherwise the action uses secondary
  animation eight plus 1C hex. It requests the burst only on the
  first of 32 one-tick waits. Keep the two facing branches when
  positioning X. A conditional expression loses two words.

[The probe](../../../../tools/traces/stages/trace_earth_actions.py) starts each action at its
entry with synthetic bounds and player state. The original initialization
loop and allocator populate the list. Two player addresses distinguish
the values written. For each, one spare at the measured request,
zero with a writable first page, and zero with a protected first page
check the issuing PC, width, value, list insertion, count and relative
health-store order. One crush test starts with one free slot but enables
the [pulse process](../../../../src/n64/resident/mixed/controller_io.c). The real pulse allocation
consumes it **before** the burst. The exit of the installing controller
alone cannot prove capacity. The floor test supplies Y travel at two
waits and drives both palette routes. Sound, animation advancement,
palette acquisition and concurrent scheduling are outside this test.
The probe stops at 80035578 on completed trials. It makes no claim
about the later burst children.

```sh
python3 tools/run_trace.py low_access "$ROM"
python3 tools/run_trace.py earth_actions "$ROM"
python3 tools/trial.py "$ROM" earth_crush earth_floor_drop earth_b earth_omega_802f4aa4
```

## The launch record controls both steering and collision

[Earth 802F2F94](../../../../src/n64/overlays/earth/earth_platform.c) adds 1,836 bytes. Its
address-only root has a specific installer in 802F2038. At 802F2A54
the platform record goes to player controller +714. The 802F2A58
call passes the entry in a1 and stores it in +6F0 in the delay slot.
The closed interval ends at the [first award gate](../../../../src/n64/overlays/earth/earth_omega_802f36c0.c).
It has no shared bytes, open edges, interior root or incoming interior
transfer.

In file 9C, eight [setup](../../../../src/n64/overlays/earth/earth_omega_802efbe4.c) records and
two [later](../../../../src/n64/overlays/earth/earth_wp_802f42a0.c) [launches](../../../../src/n64/overlays/earth/earth_omega_802f4010.c)
can reach the platform process. Four records have word zero clear, the
frame-31 condition for installing this action. Their word 13 supplies
the initial vertical velocity. For the two regular records an input
step adds or subtracts 8000 hex from both velocities at actor +14 and
+58. Each sign has its own limit test against 60000 hex. A change
at 8009A8EC toggles render bit 10 hex. The two later records, 802F5BBC
and 802F5BF4, bypass steering and can redirect a high launch through
802F5E30/34. Landing from 802F5BF4 requests the command process,
writes selector eight and requests the pickup presentation.

Only record **802F5A4C** has word 11 set among these four. This
removes class 53 hex and requests the [single monk encounter](../../../../src/n64/overlays/earth/earth_omega_802f029c.c)
at entry. Above numerical Y −80000, either horizontal separation
greater than 50 pixels or a nonzero 802F5E40 triggers the lethal
branch. It disables floor four, clears health and tries the burst at
802F3574. The +6E0 actor store at 802F3598 occupies the delay slot
of the [wait-action](../../../../src/n64/overlays/earth/earth_wait.c) installation. In a protected
failure the old action entry remains. Writable failure still installs
the wait action. Neither case assumes that the real TLB maps zero.

The same probe runs all four landing routes with synthetic floor height,
one tick and no concurrent controller activity. It stubs the later
800320A4 landing sequence and stops at 800328FC. For the burst, it
tests both separation 51 with a clear flag and 50 with a set flag,
using the same three allocation conditions. The preceding monk request
consumes a real controller. Execution is split at 80032CE8 and stops
after the selected entry is written. It does not establish which
conditions occur in play or whether the child can finish.

A volatile trial places the store before the call and adds four bytes.
Only this verified delay-slot store uses TARGET_DELAY_SLOT_AT. Both
forms compute a guest address without assuming a valid C object. The
initialized delta binding to a0 avoids fourteen changed words. The
second label for 802F5BF4 keeps GCC from carrying the address in an
extra saved register. Neither choice recovers an original source name.

```sh
python3 tools/trial.py "$ROM" earth_platform earth_b earth_wait
python3 tools/run_trace.py earth_actions "$ROM"
python3 tools/register_constraints.py
```

## Wall spikes at 802F071C

The [first lift](../../../../src/n64/overlays/earth/earth_first_lift.c), [later lift](../../../../src/n64/overlays/earth/earth_omega_802f1368.c)
and [restart](../../../../src/n64/overlays/earth/earth_omega_802f4010.c) all request class 53
hex with the same two region lists. At 802F5C2C and 802F5C58 these
have 20 and 11 entries respectively before a zero halfword. The
second request passes a 60-tick initial delay. The 1,068-byte cycle
ends in a jump back to 802F0800. The 52 bytes at 802F0B48 restore
the exact register set and 48 hex frame saved here. There is no
interior transfer or reference to this detached return and compiling
the infinite loop reproduces all 1,120 bytes through 802F0B7C exclusive.

The [Earth stage catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Earth.md)
reports a difficulty gate for horizontal climbing-wall spikes from
a 2 versus 4 comparison. The [process](../../../../src/n64/overlays/earth/earth_wall_spikes.c)
sets the first indexed vertex's X to 42 even on the exit below 3.
The [scene probe](../../../../tools/traces/stages/trace_earth_spikes.py) uses the [partial
linked scene](../../../../tools/traces/stages/trace_earth_rope.py) with both real lists,
a synthetic player, immediate waits and sound stubs. It confirms
that 2 exits and 3 extends by three increments of 48. With +6B0
zero the process scans for 60 ticks then retracts in nine steps
of 16 and waits 150. This test does not show the rendered effect.

A hit requires +6B0, adjusted actor bottom 22 through 226 below
the region Y numerically, separation strictly between 0 and 500
pixels and the render bit 10 hex corresponding to that side.
The first qualifying hit ends the scan. The probe places the player
one pixel to either side, matching the render bit, at vertical
offset 22. At difficulty 3 the unsuppressed damage is 16. Health
100 selects 802F05F4 and allows retraction after one exposure wait.
Health 16 selects 800361E4 and exits the spike process.

On both health paths the clone at 802F0A40 is followed by just one
use of its result, a word store of the player at +6E0 at 802F0A58.
Both lists and both health inputs run with one free slot, no free
slot and writable low memory, and no free slot with a protected low
page. Protection stops the store after damage but before either
player action. No other process runs and [target access limits](omega12-low-access.md)
apply. The probe stops at the exit call or at the cycle back edge.

```sh
python3 tools/trial.py "$ROM" earth_wall_spikes earth_platform earth_first_lift earth_omega_802f1368 earth_omega_802f4010
python3 tools/run_trace.py earth_spikes "$ROM"
```

## The monk delays the actual successor

Earth 802EDCB8–802EDF50 is the [664-byte defeat sequence](../../../../src/n64/overlays/earth/earth_monk_finish.c)
called at 802EE94C, 802EE9A4 and 802EEB68. These calls supply
the five-offset variant table, a flag selecting whether to continue
the current disappearance stream, and both palette handles. All
three sites are in the [monk](../../../../src/n64/overlays/earth/earth_monk.c) after acquisition
checks. Narrowing the two handles locally preserves both the word
parameters at the caller and the halfword releases. Declaring the
arguments as short instead adds 36 bytes to the caller. The shared
[emitter view](../../../../src/n64/include/triples.h) reproduces the mid-record address
at 802F5D36 and its subtraction by 1E hex without an extra label.

[Omega X](../10/omega10-stages.md#open-earth-successor-contract) correctly
left the store on hold. Returning zero from the clone at 802EDE04
does not imply a null successor. The load at 802EDE14 reads the
link on the *current* process. Its only use is the halfword store
of 12 at successor +6DA at 802EDE1C. There is no child-specific
access or call through the successor here. The [target contract](omega12-low-access.md)
makes the issued address explicit, including 000006DA when the
link is zero. No list-order invariant is assumed.

The [new probe](../../../../tools/traces/stages/trace_earth_successor.py) runs both variants
with file 24, real actor, controller, texture and palette allocation,
monk setup through 802EE230, then a separate defeat slice. It uses
the paired positions, fabricates pressure by head insertion and
skips flight. Waits return immediately and audio is stubbed. No
other controller runs during the parent test.

| Free before defeat | Preexisting successor | Receives delay |
|---:|---|---|
| 4 | none | new 802ECFE4 |
| 3 | none | 802EDC34 |
| 2 | none | 802EDBB0 |
| 1 | none | 802EDB14 |
| 0 | class 55 hex | recycled as 802ECFE4 |
| 0 | class 15 hex at 80039564 | that same controller |
| 0 | none | guest 000006DA |

The protected low page stops the null case before the last animation
phase. Writable cases complete 42 or 36 waits, remove the monk,
release texture 512 and palettes 140 and 141 hex, award 25 XP
from zero, and clear both countdowns with the emitter thresholds
already zero. These tests stop at controller exit. The XP award
stays below the first tier and cannot justify assumptions about
the separate popup allocation. [Actor removal](../../../../src/n64/resident/mixed/actors.c)
changes list links only. Neither [resource release](../../../../src/n64/resident/render/resources.c)
yields or allocates an actor before the experience routine reads
the same actor's type at +78.

**Separate lifetime caveat.** The [fade child](../../../../src/n64/overlays/earth/earth_wp_802edb14.c)
inherits the actor address and performs 52 channel updates with
two-tick waits. In the one-free case the probe deliberately takes
the released actor from the free list before running the child's
first tick. The child writes twelve bytes at the new actor's +A0.
This demonstrates aliasing under forced ordering. It does not
demonstrate that this scheduling or exhaustion occurs during play,
or that the original owner survives through the child. The parent
implementation preserves the stock order and makes no repair.

```sh
python3 tools/trial.py "$ROM" earth_monk_finish earth_monk
python3 tools/run_trace.py earth_successor "$ROM"
```

## An independent allocation in the award routine

The [XP path](../09/omega9-pickups.md#menu-and-experience) at resident
8002E104 requests class 100 hex at 8002E1D4 only when the new
tier exceeds the old. At 8002E1DC it immediately stores the new
tier word at result +680. The [popup](../../../../src/n64/resident/inventory/segment_wp_80062ff0.c)
uses this as a one-based index. There is no later use of the clone
result by the [award routine](../../../../src/n64/resident/inventory/segment_wp_8002e104.c). Its
existing exact match now expresses this as a target store even if
the result is zero. This contributes **zero new matching bytes**.

The [tier-crossing probe](../../../../tools/traces/inventory/trace_monk_experience.py)
keeps all four monk allocations successful. With the same file 24
setup as above, stage ID 3, type 19 hex and base reward 25, XP
80 becomes 105 and XP 240 becomes 265. The clone receives the
last free slot if five were available at defeat entry. With four
available, the earlier 802ECFE4 launch succeeds but the popup
request fails. The test verifies the actual 32-bit store of tier
1 or 2 to 00000680 in writable memory and a stop at that PC with
a protected page. Both XP counters already changed, but the emitter
countdowns are still live at the protected stop. No ordinary pool
exhaustion, guest mapping, popup rendering or scheduler timing
is established.

```sh
python3 tools/trial.py "$ROM" segment_wp_8002e104
python3 tools/run_trace.py monk_experience "$ROM"
```

### Award width and the controller tally

The [Omega IX width question](../09/omega9-pickups.md#menu-and-experience)
can be closed for the maintained call interface. The variable caller
at 80032D8C doubles unsigned controller +6CC and masks the result
with FFFE hex in the delay slot. The other maintained callers supply
positive constants fitting a halfword. The callee independently masks
a1 at 8002E144 with FFFF hex before multiplication. The [shared
declaration](../../../../src/n64/include/experience.h) specifies a controller and unsigned
halfword. No caller relies on a return value. This recovers an
interface for this target without attributing an original prototype.

[Controller.xp_tally](../../../../src/n64/include/actors.h) at +6C6 is loaded unsigned,
incremented with the scaled amount and stored as a halfword. The
[award caller](../../../../src/n64/resident/inventory/segment_wp_80032d28.c) forwards it to the
second [counter row](../../../../src/n64/resident/inventory/counter_rows.c) and clears it. The
[restart path](../../../../src/n64/resident/unclassified/8005/segment_wp_80053a98.c) also clears it. The
probe additionally supplies raw a1 words directly to 8002E104 with
type 19 hex, multiplier 256, stage ID 3, zero global XP and local
tally FFFD hex.

| Raw a1, hex | Global XP, decimal | New +6C6, hex | Distinction |
|---|---:|---|---|
| 10000 | 1 | FFFD | Global minimum only |
| 10005 | 5 | 0002 | Local halfword wraps |
| 18001 | 1425 | 7FFE | Unsigned reward, global stage cap |

These fabricated inputs test arithmetic, without implying that the
stock callers normally pass oversized rewards or reach a tally wrap.
The seven previously maintained units including the two former int
declarations passed comparison with the retained 61-entry report.
The new monk defeat caller also remains exact.

### Combo adjustment and display

There are six direct award sites in this review's maintained callers.
Use `build/flow.tsv` from a fresh census and filter column five for
8002E104. Keep resident collision calls 8002DE18 and 8002DF48 separate
when checking this set.

| Scope | Call PC | Amount |
|---|---|---:|
| Resident | 80032D8C | Double the hit count, low halfword |
| Resident | 8005AEA8 | 12 |
| Resident | 8006BB50 | 100 |
| Resident | 8006D6AC | 100 |
| Bridge | 802F0ADC | 100 |
| Earth | 802EDEC0 | 25 |

[80032D28](../../../../src/n64/resident/inventory/segment_wp_80032d28.c) runs after the
[uppercut recovery animation](../../../../src/n64/resident/combat/uppercut.c) and after
[clearing motion](../../../../src/n64/resident/combat/segment_wp_800328fc.c). With health zero
it skips the reset. Otherwise a player clears pickup state. A
nonplayer with at least two hits removes the prior class 4E hex
display and adds the scaled award. If still below the stage XP cap
the routine requests the [counter process](../../../../src/n64/resident/inventory/counter_rows.c)
at 80032DC8. It writes hits to child +718 at 80032DDC then the
updated XP tally to +714 at 80032DE4. Neither store checks allocation.
The hit and XP sources are cleared after the stores. The reset
also clears adjacent counters, preserves actions 700, 701 and 30F
hex, zeroes other actions and adjusts actor and controller flags.

[80062908](../../../../src/n64/resident/inventory/counter_rows.c) exposes the meaning of +6CC
in this path. It formats the two arguments as up to four decimal
digits each, suppressing leading zeroes. The words at 800A1608
and 800A160C point to the stock combo-hit and experience labels
respectively. The process submits four text calls each tick for
150 ticks, moving each row independently. The [test](../../../../tools/traces/combat/trace_combo_rows.py)
reads the label and number arguments at the first four text calls
with drawing stubbed, then stops at the first wait.

The same test uses the monk setup with synthetic counters. It
covers health zero, player, below-two and capped cases. A three-hit
input adds six to the initial tally 19. With four hits and initial
global XP 80 the tier popup can consume the last free slot before
the counter request. Both inputs run with successful, writable
empty and protected empty outcomes. The protected case stops at
the first store, before the second or either reset. Both stores
use unsigned guest addresses. Their order and widths are checked
by PC. No normal encounter frequency or low mapping is inferred.

```sh
python3 tools/trial.py "$ROM" segment_wp_8002e104 segment_wp_80032d28 \
    segment_wp_80053a98 segment_8005 stage_exits earth_encounter_end \
    bridge_action_end earth_monk_finish counter_rows
python3 tools/run_trace.py monk_experience "$ROM"
python3 tools/run_trace.py combo_rows "$ROM"
```

## Earth holds left open

The post-clone store method does not justify arbitrary reads.
On selector failure both Earth attacks 802ED05C and 802ED364
branch past actor removal to 802ED2F0 and 802ED730 respectively.
[actor_from_selector](../../../../src/n64/resident/mixed/actors.c) has written a zero actor.
Halfwords +9C and +9E now supply texture and palette releases.
No evidence bounds those handles for those paths. The
[rope replacement](../11/omega11-actors.md#earth-rope-replacement-under-the-scheduler)
at 802EF3F0 likewise has further actor accesses and list insertion
after the unchecked 802EF4D8 store. Keep the three routines on
hold pending evidence about live actor capacity or downstream
backing. A synthetic writable low page cannot establish either.
