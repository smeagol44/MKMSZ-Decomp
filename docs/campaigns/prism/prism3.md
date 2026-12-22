# Prism III · Two platforms, one engine

**The N64 and PS1 games are one game program on two platform layers.** On the
N64 side, 627,760 bytes hold enemy decisions, stage start, actors, combat,
scenes, menus and the eight overlays. For 98.8% of them there is a PS1 routine
with the same place in the program. In the remaining 182,196 bytes (boot,
display, renderer, audio, libultra) only 20.3% have one.

The line between the two is narrow. Shared code reaches platform code through
**152 routines at 1,291 call sites**. That list is the interface a native
build has to supply, and the PS1 release already shows the game running on a
different body for 107 of them.

This was research only. No N64 source, build input, match status or native
file changed. None of these figures is a PS1 matching percentage. They measure
the mapped N64 program, not the PS1 executable.

| Label | Meaning here |
|---|---|
| **Paired** | Same place in the program, by the evidence in §1. Says nothing about equal behavior |
| **Bounded** | Both stock bodies were run on the same synthetic state |
| **Static** | Read from digest-checked images |
| **Hypothesis** | Not verified |

There is no emulator, console or gameplay evidence in this campaign.

## Reproduce

```sh
make census ROM="$ROM"                                              # build/entries.tsv
python3 tools/prism_report.py --rom "$ROM" --ps1 "$PS1"             # ~30 s, writes ps1/prism3
python3 tools/prism_report.py --rom "$ROM" --ps1 "$PS1" --check     # ~30 s, compares
python3 tools/prism_report.py --rom "$ROM" --ps1 "$PS1" --controls  # ~80 s, §2 controls
PYTHONPATH=tools python3 -m unittest tests.research.test_prism3     # media-free
```

`PS1` is the unpacked-files ZIP of [Task 1](../../../ps1/README.md). The
ledgers hold addresses, counts and scores, and no code.

| Ledger in [ps1/prism3](../../../ps1/prism3) | One row per |
|---|---|
| `correspondences.tsv` | Mapped N64 routine, with its PS1 partner, evidence and class |
| `layers.tsv`, `subsystems.tsv` | Region and subsystem totals |
| `interfaces.tsv` | Platform routine that shared code calls |
| `constants.tsv` | Literal that differs at the same call or field |
| `halves.tsv` | Sub-word view of a word, with its little-endian offset |
| `results.tsv` | Routine whose callers disagree on the result width |
| `resident-overlay.tsv` | Overlay routine that resident code reaches |

## 1. The map

[prism_atlas.py](../../../tools/prism_atlas.py) pairs 1,828 of 2,441 N64
routines. Five kinds of evidence are used, strongest first.

| Evidence | Pairs | Rule |
|---|---:|---|
| shape | 635 | Each body is the other's best match, with a clear gap to the runner-up |
| call | 646 | Paired callers reach both at the same instruction, by majority both ways |
| order | 519 | Alike, and between the same paired neighbours in link order |
| gap | 28 | The same with a weaker likeness. Used for nothing else |
| none | 613 | Unpaired |

Only bodies at least 60% alike may vote for their callees. Earlier campaigns'
pairs are not inputs, so they serve as a check. All 100 panel pairs, the 17
Wiki pairs and 123 Prism II pairs come out the same. Prism I and Task 3 differ in five places, and
all five are boundaries: 800310C0 and 800315F0 are inside a routine, and
80038A74, 80133500 and 801342EC start later than the sweep here does. Prism
II's four absent rows are too short to place.

## 2. Running both

[prism_pairs.py](../../../tools/prism_pairs.py) interprets both stock bodies.
Arguments, records, cleared variables and call results get the same numbers on
both sides, in each byte order. Calls are recorded and not entered. The one
exception is a helper that one compiler inlined. The comparison covers callee,
arguments, stores between calls, order and result.

| Class | Game side, bytes | Platform side, bytes | Meaning |
|---|---:|---:|---|
| same | 204,796 | 7,488 | Agreed, returned, and agreeing inputs covered at least half the body |
| partial | 177,596 | 1,452 | Agreed as far as it ran. Often a process that never returns |
| constants | 59,116 | 1,012 | Same steps, unequal numbers |
| changed | 69,440 | 3,000 | A different call or order |
| open | 65,292 | 3,924 | Alike, but the run settles nothing |
| replaced | 44,072 | 20,020 | Same role, body under 60% alike |
| unpaired | 7,448 | 145,300 | No partner found |

Classes use three inputs that stay inside stock tables. Five wilder ones are
in the `wide` column. Their extra differences are mostly table reads past the
end, which land on unrelated data.

**How far to trust it.**

* One-instruction edits to executed PS1 code were noticed in 78% of literals,
  83% of offsets, 84% of branches and 64% of add/subtract swaps. Agreement is
  good evidence, not proof.
* A wrong partner of similar size passed in 12 of 427 cases from 128 bytes up,
  and 55 of 630 below that. Do not cite `same` alone for a tiny routine.
* `changed` is a reading list, not a verdict. In the platform layer and in
  stage loaders it usually means another service call. 15 of its 71 rows make
  the same calls the same number of times. Others are one compiler's inlining:
  8002E978 calls `actor_prioritize_current_draw`, and PS1 has that body
  inline. Read both bodies before citing a row.
* `constants` can also mean that one linker swapped two neighbouring
  halfwords: 8003CD50 and 8002EAFC are known cases.
* Agreeing inputs executed about 259,000 of the 627,760 game-side bytes. The
  large state machines are mostly unexecuted: player dispatch 80028F3C at 19%
  and the contact core 8002BADC at 2%.
* Floating point, the PS1 geometry unit, real callees and timing are outside
  the model.

## 3. What is shared

**Records.** Of 17,862 aligned record accesses, every one has the same width
and direction. 9,817 have the same offset. 7,702 are controller words after
the private stack, all exactly 0x300 lower on PS1: N64 +638 to +71C are PS1
+338 to +41C. Another 143 read the other half of the same word (§5). The other
200 are unexplained alignments. So actor, controller, scene and trigger layouts are
one design, and only the controller stack size is a platform choice.

**Pools (static).** The free lists built at 80024520 and 80028280 give the N64 80 actors
and 65 controllers. PS1 builds 70 and 60. A claim that stock N64 play never
runs out cannot be borrowed from PS1, and a native build should keep the N64
counts.

**Control.** Outside the loaders and menus, few game routines make a different
sequence of calls. The clearest, checked by reading both bodies:

| N64 | Difference |
|---|---|
| 80063BB4 | N64 also clears process class 0x207, and 800572C4 creates that class where PS1 uses 0x15 |
| 8005EAD4, 800604CC | N64 waits two more ticks before it releases the effect texture |
| 800361E4, 800510D8, 8006D388, Prison 802EEF04 | N64 starts a rumble pulse, PS1 does not |
| 8004B1D0 | N64 advances the linked actor's animation at one extra point |
| 802F1ED8 (Water) | Wait of four ticks on N64, two on PS1 |

**Sound and character data.** Sounds from about 534 up are two higher on N64
(534 against 532, 578 against 576). Sub-Zero selectors past the extra N64
phase are 0x14 higher (3980 against 3960). File IDs differ per platform. A
native or Randomizer tool must translate each through `constants.tsv`, never
by one fixed offset.

## 4. What is platform-specific

| Seam | How N64 and PS1 differ |
|---|---|
| Files and memory | Nine stage-start routines hold most of the changed code. N64 loads overlays straight into place and unpacks packages from an arena. PS1 reads into a buffer, copies, and flushes the instruction cache inside a critical section |
| Textures, palettes, glyphs, menus | `texture_acquire` (40 shared callers), `palette_upload` (21), `draw_ui_texture` (16 callers, 178 sites). Same callers and arguments, new bodies |
| Drawing | Of the renderer's 54,172 bytes, 73% has no partner. The actor pass 80017F80 is 3,388 bytes against 6,624 |
| Audio | The WESS entry points pair by call. At the pause and resume sites N64 queues a command, and PS1 calls the body that applies it |
| Pads and saves | Accessory probing, rumble pulses and pak files are N64 bodies |
| Math | Rotation, projection, sine, square root and normalize. Rotation runs on the PS1 geometry unit |

**N64 kept the PS1 calls as empty routines (static).** Shared code still calls
17 routines of eight bytes on N64. For 14 of them, a PS1 body with work to do
sits at the same site. 800008D4 and 800008DC are empty where PS1 enters and
leaves a critical section. 800707DC, 800707EC and 800707FC are empty where PS1
sets primitive length, code and transparency bits. 80064930 is empty where PS1
starts its sound driver in 2,728 bytes.

**N64 encounter data is still in PS1 byte order (static).** 35 N64 routines
turn little-endian words around while they read. Every paired one reads the
same word directly on PS1. [Omega XIII](../omega/13/omega13-collision.md) found the
file format. This gives the full reader list, marked `little-endian data`.
Together with the empty calls this fits an N64 version made from the PS1 code.
That direction is a **hypothesis**.

## 5. Help for native work

These are proposals for the owner, Astra and Duet. This campaign changed no
native file.

1. **Cut at `interfaces.tsv`, not at libultra.** Delta VIII's core needs 27
   libultra routines. Most sit under these 152. A host body for
   `texture_acquire` or `draw_ui_texture` removes the hardware beneath it.
2. **Keep numeric seams exact.** Not every platform routine is presentation.
   `angle_from_q12_slope` 80071394 looks up a table on N64 and iterates on PS1.
   Bounded runs differ by one or two units of 4096 per turn. Treat it, square
   root and normalize as simulation and use the N64 results.
3. **Leave encounter files little-endian.** On a little-endian host, the
   swaps in those 35 readers become plain loads.
4. **Use `halves.tsv` for byte order.** 105 routine and field rows name halves
   and bytes of whole words, mostly fixed-point positions at +2C, +30 and +4C
   and the controller arguments. Each row gives the offset PS1 uses.
5. **Do not force one return width.** Callers of 14 routines disagree about the
   result width, such as `fighter_wall_behind` and `controller_opponent_side`.
   PS1 cuts at the same sites, all 356 compared. The disagreement is part of
   the original source, so keep the cut in the caller. Three sound routines
   are different: N64 extends the byte by sign and PS1 does not.
6. **Presentation.** The empty drawing calls and paired interface give a
   PS1-style renderer its attachment points without touching shared code.

## 6. Help for N64 research

* **The unidentified library routines** in Delta VIII's core have readable
  roles from their own instructions. These are roles, not original names.

  | Routine | Role | On a host |
  |---|---|---|
  | 8008E880 | Format text into a buffer through 80095380 | A checked formatter |
  | 8008E910 | Read the CPU cycle counter | Host clock |
  | 8008E980 | Invalidate a data-cache range | Nothing |
  | 8008EA30 | Invalidate an instruction-cache range | Nothing |
  | 8008EC70 | Write back and invalidate the whole data cache | Nothing |

  The three stage-loader uses fit PS1, which copies the overlay and calls BIOS
  A0:44, the instruction-cache flush, at the same step.
* **Every unmatched game routine has a PS1 body**: 21 resident and 10 overlay.
  Water 802EFD78 is the only one with a different body. 800304C0 pairs with
  8004253C at 96%. These are second views of control flow and variable order,
  not matching sources.
* **Overlay identity.** A resident call into 802ECE30 names no overlay. The PS1
  call at the same site settles 39 routine pairs, including 8002BADC to Bridge
  802F1B00.
* **Contact pair.** 8002BA04 and 8003D6BC agree over 94% of the body, which
  closes Prism II's first pairing item. The core 8002BADC is paired by shape
  and only 2% executed. Its collision roadmap item stays open.

## 7. Next

1. Give 8002BADC, 80028F3C and the ledger's `open` rows real fixtures. The
   interpreter takes any starting state.
2. Compare the 107 replaced interface routines by contract, beginning with
   `texture_acquire`, `palette_upload` and `draw_ui_texture`.
3. Pair the rest of the audio library by its call structure. Behavior alone was
   tried and does not discriminate: most small routines had several partners.
4. The owner's cadence tests from [Prism II](prism2-runtime.md) are still the
   only route to timing evidence.

Tracker: no metric impact.
