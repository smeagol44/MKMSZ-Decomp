# Omega XII · What can reach the player vector?

The stock player process at `80028F3C` uses a **pending request on the
controller**, independent of its installed entry. An entry change can
leave a request pending. Even the installer used after fatal damage
preserves it. Clearing it on every restart would change the game.

The evidence supports the unguarded 25-way dispatch under the
storage and input assumptions below. It does not prove
arbitrary memory safety. See [Delta I](../../delta/delta-dispatch.md) for the six
tables and control paths, [Delta III](../../delta/delta3.md) for the original writer
census and [the C recovery](omega12-dispatch.md) for compiler details.
Addresses and offsets are hexadecimal for N64 USA Rev. 0. Request
numbers and counts are decimal.

## What preserves the domain

1. Pool initialization links records. [Allocation](../../../../src/n64/resident/mixed/controller.c)
   clears `+6DC` on **every successful pop**, including reuse. The
   copied actor, stream and argument words exclude the request. The
   [fighter startup](../../../../src/n64/resident/mixed/process_launch.c) clears it again before
   resuming the player process. Releasing a record alone leaves the
   halfword untouched.
2. [Direct branch analysis](../../../../tools/selector_contract.py) over 202,871
   stock CPU words recovers the values feeding all 37 recognized `sh`
   sites. It walks direct predecessors through delay slots, including
   annulled fallthroughs, and respects call clobbers. This recovers
   **both** 20 and 21 at `80053B70` and 22 across the Earth loop at
   `802EF684`. The only variable source outside those constant sets is
   the load at `80015728` used by [input history](../../../../src/n64/resident/platform/input_history.c).
3. All 97 direct map calls supply one of the six bases, and all 34
   direct history calls supply an ID from 0 to 11. The ROM tables and
   constant stores together allow 0–18 and 20–24. This is a superset
   of observed inputs. Slot 19 remains an internal control-flow target.
   We found no raw pointer literals for these callees, the six bases,
   either pointer cell, the vector or the player entry anywhere in the
   image. Split immediates and computed addresses are separate questions.
4. No store displacement matches the signed low offsets of the resident
   map or vector ranges. The two map cells are written at `8002B070`
   and `8002B080`. Wind `802F1C48` also stores at displacement `1C08`,
   but relative to `*800C2568`, [floor record](https://github.com/smeagol44/MKMSZ-Randomizer/blob/6c86468c31f58911ebf3b47762cfb7ac0b5579c1/wiki/Data-Structures-and-Encodings.md)
   39 in [SYNC](../../../../src/n64/overlays/wind/wind_b.c). All five `addiu +638` controller
   fills write `[638,6D8)`, stopping before the type and request.
5. On the indexed path `80028F94` clears the field **after** the
   unsigned load. The jump uses the saved value. The global gate wins
   over the `+6B0` bypass. Neither bypass clears it or reads the vector.

Thus every step above either initializes, preserves or writes an
in-domain value. This conclusion assumes a valid controller record,
ordinary call and stack discipline, valid installed maps at the point
of lookup and no unrelated writes into that storage. Replacing a
published pointer with another allocated record changes **which**
request is inherited. This says nothing about whether it is the
intended recipient. Indirect transfers into the middle of the analyzed
blocks, arbitrary address arithmetic and writes by other devices are
outside the static argument.

## The nine apparent inherited entries

[The stock MIPS checks](../../../../tools/selector_contract.py) replay each
suffix for all 25 values. The cases are seeded independently of
whether gameplay produces that request there. For scheduled entries
the harness immediately selects the recipient, with no intervening
writer, and checks the exact vector word read and the clear.

| Scope and reference | What the selected path does |
|---|---|
| Global `8006F0C0`, Bridge `802F119C` | After [damage](../../../../src/n64/resident/combat/segment_wp_8002e1fc.c) returns `8000`, install `80028F3C` if `+6B2` is zero, otherwise `80053410`. |
| Fire `802EFD78`, `802EFF70`, `802F00E4`, `802F0258` | Same decision for the [center and three jets](../../../../src/n64/overlays/fire/fire_contact.c). The six damage tests include the real damage call, both alternatives and the installer. |
| Fire `802EE91C` | A nonzero `+654` and clear bit `4000` at `+6BC` permit a decrement. Reaching zero installs the player entry directly. |
| Wind `802EDC38` | [Restart the current process](../../../../src/n64/overlays/wind/wind_wp_802eda98.c) immediately through `8007CB84`. The test begins after the preceding animation helper. |
| Fire `802EE790` | **Normally unreachable continuation.** The isolated suffix preserves the request. The preceding stage change exits the process. |

The last distinction matters. [Fire event](../../../../src/n64/overlays/fire/fire_event.c)
subtype 2 sets the current argument to zero, calls `80035F38` at
`802EE77C` and reaches [stage dispatch](../../../../src/n64/resident/world/stage_dispatch.c)
through `80035FA8`. All ordinary exits go through `80028564` at
`800162E8`, restoring scheduler context or spinning on a missing
predecessor. The fallthrough installer belongs to the compiled text
but provides no normal restart edge from that call.

A separate synthetic run starts at Fire `802EE744` with two linked
jobs, player request 23, stage 5 and the optional extra clone disabled.
Only `80017F78` and the two palette helpers are stubbed. The former
player slot becomes the new class 0x15 stage loader, with entry
`800108FC` and request zero. At the scheduler cut the old player
pointer still names that slot. This demonstrates why a non-null
published pointer alone cannot establish current ownership.

## Full-system observations

The [trace](../../../../tools/traces/stages/trace_selector.py) uses the [Omega XI adapter](../../../../tools/traces/stages/trace_stage_lifetime.cpp)
with a fresh stock boot and ordinary inputs for each case. Its
[observer](../../../../tools/traces/stages/trace_selector.h) runs inside a temporary build
of the cached interpreter. It checks physical destinations and masks
after translated word and doubleword writes, including computed
addresses and CPU copy loops. It compares map reads to the installed
base and ROM value, checks each entry load against the last observed
writer on that record, then checks each vector address and destination.
It starts at the controller count reset in pool initialization.

| Boot route | Player record(s) | Entries using vector | Largest sampled stack depth |
|---|---|---:|---:|
| Temple | 800EFBC0 | 20 | 2E8 |
| Water, quit and reload | 800EFBC0 → 800F02E0 | 3 | 288 |
| Earth, quit and load Fire | 800EFBC0 → 800F02E0 | 4 | 2C8 |
| Wind | 800EFBC0 | 22 | 2E8 |
| Prison | 800F0A00 | 23 | 288 |
| Bridge | 800EFBC0 | 22 | 2F8 |
| Fortress | 800EFBC0 | 23 | 288 |
| Fire, hold Right through zero HP and reload | 800EFBC0 → 800F02E0 | 11 | 2B0 |

The eight runs cover all overlays in 26,643 calls to `retro_run`.
Both map cells were zero at the initial cut. We saw 277 first-side
and 42 second-side installations, 142 first-side history lookups and
29 nonzero posts. Second-side lookup was tested only in isolation.
The 1,740 observed request writes included 1,471 clone clears
and 11 fighter startup clears. Of 141 entries, 13 bypassed the vector
and 128 used it. Slots 0, 1, 9, 11, 13 and 23 accounted for 2, 97,
10, 10, 5 and 4 reads respectively. No unexpected writer, modified
table or out-of-range request was observed. All bypasses used the gate
and had request zero. None of these runs reached the nine inherited
sites.

The core DMA hooks saw 10,989 PI and 16,015 SI transfers to RDRAM
after initialization. None overlapped the pool, the tables or either
map cell. No core SP transfer was observed. Direct host writes by
graphics or RSP plugins are outside these hooks. Stack samples use
the record inferred from the last context restore, since the scheduler
cursor can change while still running on an older stack. Sampling
pool stores bounds only the observed depths. The previous selector is
`66C` below the `+628` top. The 65 linked slots span
`[800EED80,8010BCA0)`, correcting the end address in Delta III.

## Reproduce

Use the project research dependencies and a clean local checkout of
[Mupen64Plus-Next](https://github.com/libretro/mupen64plus-libretro-nx/tree/8623e490a8773fcb6c10f424cebbdb0ac44e88ea).
The live run was tested on Linux x86-64 with GCC, G++, make, NASM and
OpenGL development headers and libraries. It copies the core into a
temporary directory. No network access, ROM edits, memory dumps or
savestates are required.

```sh
make asm ROM="$ROM"
python3 tools/selector_contract.py "$ROM"
python3 tools/run_trace.py selector "$ROM" "$MUPEN_SOURCE" -j 3
```

Use `--case fire` for the zero-HP route alone. The shorter Unicorn
checks exercise 65 allocation and recycling pairs, startup classes
1–3 and 720 posting decisions (two sides, six maps, 12 IDs, five
conditions). The two history bookkeeping calls are stubbed. Further
checks cover the inherited paths and 100 combinations
of gate, held and request. The 75 bypasses are each followed by an
ungated consumption. For invalid requests 25 and 65535 the probe
stops before the out-of-range load and verifies the computed address.
The original has no clamp. No behavior is assigned to an invalid
computed goto in C.

The next useful trace is a real nonzero pending request at an inherited
installer or a side-1 input before the first map assignment. The current
sample cannot exclude either, establish arbitrary stack bounds or certify
every stage timing. Preserve these qualifications when reusing the result.
