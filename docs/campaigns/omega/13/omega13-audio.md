# Omega XIII · Resident I/O and audio

## Pulse commands, scheduler and SI

Four USA Rev 0 library candidates, independently reconstructed from
resident instructions, add 2,308 matching bytes. Each has direct callers,
one contiguous extent, no shared bytes and no open exits in the
pre-promotion census. No external code supplied the bodies. The
[resident check](../../../../tools/traces/platform/trace_resident_io.py) rejects overlap with any
SDK catalogue. These independent library matches do not establish original
game symbols. In particular [Omega IX](../09/omega9-actors.md) found no full
profile I match for io/motor. Hardware identity remains provisional.

| Entry | Bytes | Calling instructions |
| --- | ---: | --- |
| 8008B430 pad_probe_once | 464 | 80001908 |
| 8008CFD0 pad_stop_pulse | 400 | 80001F50, 8000214C, 800021F8 |
| 8008D160 pad_start_pulse | 400 | 800020D4 |
| 8008D2F0 pad_prepare_pulses | 1,044 | 80001CD0, 80001F48, 800021F0 |

Boot sets the latch before reading time. Below half the unsigned 64-bit
clock value it creates a private one-slot queue, recomputes the threshold
and waits on a one-shot timer. Timer storage spans stack offsets 0x20–0x3F,
followed by the queue and its message. The pinned GCC swap build
needs empty register constraints to preserve the interval, timer base
and 64-bit subtraction order. The direct expression instead subtracts
into a2/a3, losing two instructions. The boot call queries four channels
using [the previous packet helpers](../12/omega12-pad.md), always waits after
both transfers, initializes two further queues and returns the **read**
submission status. Even an unsuccessful submission leaves the latch set.
The next call returns zero without probing. The game ignores the result
and selects one channel.

The [temporary stack probe](../11/omega11-process.md) forwards the setup
result through 80001CBC. The new [device view](../../../../src/n64/include/pad_device.h)
covers observed fields only. Setup stores queue, channel, zero at +0
and 0x80 at +0x65 **before** testing RAM block 0x400. It retries write
status 2 once. Other failures propagate, except read status 2 becomes 4.
A successful read with a final byte different from 0x80 returns 11.
Only success replaces the two command buffers. All observed game calls
choose channel zero. No guard protects an invalid channel.

Each 64-byte buffer starts with one zero per preceding channel. A
40-byte copy contains FF, the lengths 35 and 1, command 3, address
0xC01B, 32 equal bytes and an FF placeholder. The last copied byte
is structure padding. It precedes FE and is outside both lengths.
The stock address CRC routine at 800933F0 gives 1B for block 0x600.
The data CRC at 80093438 independently gives EB for 32 bytes of value
one and zero for 32 zero bytes. This explains both previously observed
response constants. Copying via the compiler builtin allows unaligned
channel offsets. No assumption about the value of padding is needed.

Each request acquires SI access, sets the command to 3, sends one
buffer, waits, reads into 802E8250, waits again and releases access.
The next ordinary controller read must repack because its cached
command is no longer 1. The pulse request returns the port error first
(bits 7–6 shifted right four), then 4 for CRC disagreement or zero.
Neither the transfer nor the wait result selects that status.

The [worker](../../../../src/n64/resident/platform/segment_wp_8000209c.c) sets active even on an
unsuccessful start and still waits through the off phase if the first
wait exhausts the duration. The final worker stop reissues setup and
submits stop even if setup fails. [Cancellation](../../../../src/n64/resident/mixed/controller_io.c)
does this only when 800A0318 is nonzero. Otherwise it clears the active
flag and returns. Old command storage therefore matters across a
failed reprobe. This does not prove an accessory actually responds or
a failed transfer ever generates a completion event.

## Reproduction

Run from the repository root with the verified private ROM.

```sh
python3 tools/trial.py "$ROM" io_8008B430 io_8008CFD0 io_8008D160 io_8008D2F0 controller_io segment_wp_8000209c pad_accessory queue_setup
python3 tools/run_trace.py pad_motor "$ROM"
python3 tools/run_trace.py pad_pif "$ROM"
python3 tools/run_trace.py resident_io "$ROM"
python3 tools/run_trace.py actor_contracts "$ROM"
```

The [stock probe](../../../../tools/traces/platform/trace_pad_motor.py) exercises six clock cases
including a low-word borrow, nine setup outcomes and channel combinations,
64 response cases and both teardown paths. It executes the stock clock
reader, divider, CRC helpers, packet code and worker. CP0, timer
submission, RAM transfers, SI operations and waits are synchronous
substitutes. Ports 1–3 and service failures are synthetic. No runtime
claim follows about arena capacity or the physical accessory.

## A Fire wall hit starts two different clocks

Fire 802ED38C starts the player wall process at 802EEF98. The 1,416-byte
loop and 24-byte detached epilogue together match 1,440 bytes. The
[Task 12](../../tasks/task12.md) trial supplied the initial C structure. The
[stock probe](../../../../tools/traces/stages/trace_fire_player.py) rechecks the back edge
802EF518 → 802EEFBC, the six restore/return words starting at 802EF520
and absence of other references to the delay word or tail before
the opponent scanner at 802EF538. This admission revisits both
[Task 13 holds](../../tasks/task13.md).

* **Collision.** Both scanners index the same seven 60-byte blocks
  in scene 3A using Fire table 802F10D0. The player scanner takes
  a snapshot of player bounds, subtracting twice the signed +D8
  term from vertical coordinates before the pixel conversion. Its
  horizontal edges are 24 pixels either side of player X. For each
  block it enables that index in 800C2458, the table consulted by
  [resident block resolution](../../../../src/n64/resident/combat/stage_collision.c). On an
  inclusive overlap with nonzero player health it clears that byte,
  applies damage through the same mutable halfword on every hit,
  installs input map 8009F988 and replaces the reaction. Covering the
  full vertical interval selects the delayed stumble. The second
  top comparison is retained even though the overlap gate excludes
  that alternative for stable inputs.
* **Scheduling.** The effect clone inherits the four fixed-point
  edges with 0xD800 added to Y, then zero and eight. Its entry is
  800604CC. The store of the current player actor to result +0x6E0
  at 802EF454 runs in the 60-tick wait delay slot, even for a zero
  result. The [linked caller replay](../../../../tools/clone_stores.py) checks
  success, a writable low page and a protected low page. Neither the
  N64 mapping nor real exhaustion follows. The continuation increments
  the stack index without retaining the effect pointer. It finishes
  the scan with the old box and running minimum. The next snapshot
  comes only after a separate two-tick wait. The disabled block is
  re-enabled when that index is next visited.
* **Audio.** Distance is the minimum absolute difference between left
  edges, with an initial cap of 28,000. Right shift by four, saturation
  at 127 and subtraction from 127 give level one at distance 2,031
  and zero at 2,032. Vertical separation and health do not suppress
  sound. Zero level stops descriptor 0x17A if active. Positive level
  starts it unless already active, then overwrites only byte four of
  the local packet and queues opcode 11 for tag 17.

The 0x70 frame keeps sound at sp+0x40 through +0x53, separate from
outgoing argument homes, the scan variables through +0x38, damage
at +0x58 and saved registers from +0x60. As in
[Water](../10/omega10-water.md), the empty memory output captures existing
bytes at the status boundary. It emits no initialization. On the
inactive path the constructor overwrites the mask, level, pan and bend.
On an initially active path even the mask comes from prior stack bytes.
A port must preserve this distinction explicitly.

The resident status query tests **sequence 0x1C1**. The receiver scans
**tag 17** independently. The probe gives the stock query a synthetic
loaded event and active slot, then runs the real queue writer, drain,
tag scan and 80080ADC. With mask 0x10, track mask 0x81 and selector
32, the MIPS shift selects bit zero and sets the track's deferred cleanup
flag. Selector 33 clears it. A different tag prevents that update even
with the same active sequence. A separate case queues a stop and gets
status 3 **before** draining, because stop-pending does not change the
status byte. These tests establish why a range assumption or a fresh
stack initializer would change the contract. They do not establish a
first active send during play. Both [selector shifts](../02/omega2-parameters.md)
remain in assembly.

```sh
python3 tools/trial.py "$ROM" fire_player_walls
python3 tools/clone_stores.py "$ROM" --compare
python3 tools/run_trace.py fire_player "$ROM"
```

The last command checks 28 contacts across all seven original walls,
including one-subpixel misses, 13 queue drains, retained setup and
pending stop. It executes the original bounds helpers, damage, reaction
replacement and clone insertion. Player, slot and stack inputs are
synthetic. It returns from waits without advancing other processes,
stubs the separate hit sound, RNG, synchronization and slot claim,
and models no audio hardware.

## Descriptor indices, event IDs and track overrides

The [canonical SFX table](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Sounds-and-Music.md#sfx-descriptor-table)
and the [Task 13 census](../../tasks/task13.md) identify the ten-byte rows from
800A1730. Six resident units now share a [descriptor and trigger
view](../../../../src/n64/include/stage_sound.h). All new symbols are descriptive.
The old experiment field spellings remain available through a separate
union member. The active stage callers use named fields. The GCC trigger
prefix and IDO track overrides share [mask bits](../../../../src/n64/include/track_flags.h).
Neither an original C declaration nor a size for every opaque caller
buffer follows from the observed accesses.

Three constructors set exactly the same mask 0x0B. The default at
80064C18 and 80064DD0 use 802C1188, with the latter taking an explicit
level in a3. At 80064EC8 a3 is instead a writable record address.
The constructor stores the descriptor level plus variation at +4, pan
from a2 at +5 and the low half of base bend plus variation at +8.
The resolved sequence, caller tag and record go through 80080A88 to
[slot claim](../../../../src/n64/resident/audio/8007e/audio_8007EC4C.c). [Track setup](../../../../src/n64/resident/audio/8007e/audio_8007E90C.c)
reads those three overrides and takes unselected values from its header.
In particular, callers including the [Fortress boss](../../../../src/n64/overlays/fortress/fortress_boss.c)
set mask 0x100 and control 15 before the call. The control byte survives
but its override bit is gone by track setup. Preserve both writes.
The default wrapper already has the gameplay_sfx_wrapper linker alias.
Its definition keeps the existing numeric spelling.

All 564 stock rows have zero at +2, a level no higher than 127 at +3
and a zero variation limit at +4. The zero limit bypasses the random
product. For a positive limit N the [one-based helper](../../../../src/n64/resident/math/segment_wp_80015f80.c)
returns 1 through 2N before subtraction of N. This bounds the variation
at 1−N through N without assuming a uniform distribution. Bend limits
do vary. The Fire descriptor has level 110 and bend limit 300. The
[attenuator](../../../../src/n64/resident/audio/segment_wp_80065318.c) loads the whole halfword
at +2, applies a capped reduction and returns the signed low byte.
80036C50 calls it with actor X. The delay slot at 80036C6C passes that signed
result as the explicit level. The signed level reader at 80065388
instead uses LB at +3. A hardware meaning for +2 remains unknown.

Status and stop resolve by sequence at +0. The stop helper computes its
halfword index before the two synchronization calls, explaining the
separate aligned linker view. Fire's queued update subsequently selects
by tag as shown above. Distinct descriptors can therefore refer to the
same event while an update can target multiple events with a common tag.

```sh
python3 tools/run_trace.py sfx_descriptors "$ROM"
```

The [probe](../../../../tools/traces/audio/trace_sfx_descriptors.py) checks the entire table
with a substituted random product and intercepted slot claim. It then
runs all three constructors through the real claim, track setup,
stream binding and status query using synthetic one-track events for
descriptors 0x3B, 0xBB and 0x17A with two controlled random products.
The final 130 attenuation checks include modified private descriptor
bytes and signed boundary cases. These are software contracts. They
establish neither audible output nor ordinary reachability of the
synthetic inputs.

## Borrowed stack reuse can extend an accessory retry

The two additional library candidates are disjoint from the SDK
catalogues. 80001CA4 calls 8008CB60 (432 bytes). Its call at 8008CB8C
and both verified RAM helpers at 80093644 and 80093A44 identify
8008CED0 (244 bytes). The [new probe](../../../../tools/traces/platform/trace_pak_probe.py)
extends the [Omega XI stack experiment](../11/omega11-process.md) through
both services. Two distinct retained regions matter.

* **Port status.** 8008CED0 submits both transfers and waits for each.
  The verified parser at 80095040 drops the error byte into each
  four-byte output but writes status only on success. The caller tests
  whether both low status bits are set **first**. That pair returns 2
  even on a failed reply. Otherwise an error or absent low bit returns
  1, bit two returns 4, and the remaining path returns the SI read
  submission result.
* **Candidate ID.** After successful status and a bank-zero write,
  8008CB60 calls the checksum helper on 32 bytes already at sp+0x10.
  A match on both halfwords skips 80093FBC. A mismatch invokes that
  helper, which checks copies in blocks 1, 3, 4 and 6. Missing flag
  bit zero leads to a second candidate through 80093CDC. The selected
  record supplies version and bank count. With B banks, the layout
  has 16 directory slots, inode block 8, mirror block 8(B+1),
  directory block 8(2B+1) and first page 2B+3. After a successful
  block-seven read the caller sets state bit zero even if the checker
  returns an error. The checker itself calls 80094300, so passing an
  inherited checksum alone cannot establish final media acceptance.

The stock recursive caller parks its original stack pointer at the
borrowed top. The candidate ID starts at top−0x80 and the channel-zero
status at top−0xBE. With the arena cursor unchanged, the retry uses the
same bytes although its process frame is 32 bytes deeper. The probe
feeds one successful status 3, five error replies and a final clean
absent response. The five errors all take the recursive branch. Seven
entries reuse the same borrowed address before unwinding. This gives
a specific condition under which errors can prolong a retry chain.
It does not demonstrate this device response sequence, infinite
recursion or stack exhaustion in gameplay.

```sh
python3 tools/trial.py "$ROM" io_8008CB60 io_8008CED0 controller_io io_8008CFD0 io_8008D160 io_8008D2F0
python3 tools/run_trace.py pak_probe "$ROM"
```

The probe checks 256 combinations of retained and fresh status bits
and port errors, three retry chains and seven ID paths. Response data,
SI transfers, waits, lock calls, storage operations, ID recovery,
repair and checker results are synthetic. The request builder, parser,
checksum, bank selector and borrowed-stack transitions run stock code.

## Save transfers can refresh the mirror during a read

The [read](../../../../src/n64/resident/save/segment_wp_80001d08.c) and
[write](../../../../src/n64/resident/save/segment_wp_80001ed8.c) wrappers call 8008C260 at
80001D24 and 80001EF4. Each supplies an offset of zero and 0x800
bytes. This independently reconstructed 1,048-byte library candidate
has no SDK catalogue overlap. The compiler reproduces both divisions
by 32 with separate signed block variables. Overwriting the byte
arguments in place disrupted scheduling across the two loops.

The [transfer](../../../../src/n64/resident/platform/io_8008C260.c) requires a valid slot, positive
size, nonnegative offset, 32-byte alignment of both quantities and
state bit zero set. Only ID result 2 immediately returns here. The
initial directory read comes from bank zero. Bit one at +8 permits
reads. The combined page halfword at +6 must be at least the first
data page. Its upper byte must be below the bank count and its lower
byte between 1 and 127. These checks apply again after each link.
Halfword 1 reports error 5 where other invalid links report 3.

A page spans eight blocks. The local FF cache tag cannot equal a
validated bank. The first traversal therefore loads the inode table
before indexing it. The cached table bank and the selected hardware
bank are distinct. A transition can request a bank-zero selection for
metadata and a subsequent data-bank selection. Transfers are bounded
by requested length without checking for repeat pages. Errors can
leave earlier data transfers in place. Only mode one on an initially
unmarked entry writes the directory after the last successful data
block.

The [stock probe](../../../../tools/traces/platform/trace_pak_transfer.py) supplies a synthetic
two-bank chain with three inode loads for banks 0, 1 and 0. Each of
four full traversals runs the original wrapper and 800943C4 inode
helper. Even the read path attempts 24 mirror block writes in addition
to 64 data reads. With correct primary checksums the loop at
80094630–80094668 ignores the mirror write result. The injected mirror
errors leave the read result at zero. Shorter validation, offset and
partial transfer tests substitute the inode service too. All cases
substitute the device check, selection and block I/O. No physical
write, media fault or particular saved chain is claimed.

```sh
python3 tools/trial.py "$ROM" io_8008C260 segment_wp_80001d08 segment_wp_80001ed8 save_read save_write
python3 tools/run_trace.py pak_transfer "$ROM"
```
