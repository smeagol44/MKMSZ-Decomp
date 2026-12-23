# Omega XVII · Endgame

**The current mapped-byte audit lists zero candidates.** What is not matching C is
24,272 bytes of identified external SDK code, 1,448 of maintained assembly and
1,216 of zeros, 112 of them unexplained.

That describes bytes. It does not establish how every original function is used
or whether it is reached: 317 reviews are partial, and the open limits
and stock quirks below remain open.

[Audio](omega17-audio.md) · [Game functions](omega17-game.md) ·
[Library](omega17-library.md) · [Empty entries and zeros](omega17-entries.md) ·
[Handoff](../../../omega-handoff.md)

## Result

| Measure | Main at 2da8c95 | Omega XVII |
| --- | ---: | ---: |
| Exact / maintained C functions | 2,284 / 2,284 | 2,374 / 2,374 |
| Matching bytes of 811,908 | 765,380 | 784,972 |
| Coverage | 94.27% | 96.68% |
| Candidates and residual regions in the audit | 125 | 0 |
| Bytes in them | 26,284 | 0 |
| Named functions | 1,596 | 1,634 |
| Reviewed as established / partial | 2,023 / 261 | 2,057 / 317 |

Where all mapped bytes now belong:

| Owner | Bytes | Share |
| --- | ---: | ---: |
| Matching C | 784,972 | 96.68% |
| SDK code, identified and rebuilt from the external library | 24,272 | 2.99% |
| Maintained assembly: startup, context switch, interrupt switch, 64-bit division | 1,448 | 0.18% |
| Zeros without an owner | 1,216 | 0.15% |
| Unresolved | 0 | 0% |

**Coverage will not reach 100%, and should not.** The SDK bytes stay outside the
C figure although they rebuild exactly, because that source is not ours. The
denominator is unchanged.

## What the 26,284 bytes were

| Part | Functions | Bytes | Now |
| --- | ---: | ---: | --- |
| [Audio functions held since Omega II](omega17-audio.md) | 4 | 2,764 | C |
| [Game functions](omega17-game.md) | 3 | 5,604 | C |
| [Library C](omega17-library.md#c-routines) | 30 | 10,772 | C |
| [Empty returns](omega17-entries.md#empty-returns) | 52 | 416 | C |
| [Double helper](omega17-entries.md#a-double-helper) | 1 | 36 | C |
| [SDK assembly](omega17-library.md#assembly-by-nintendo) | 25 | 4,452 | SDK catalog |
| [Other assembly](omega17-library.md#assembly-kept-in-this-repository) | 10 | 1,024 | Commented source |
| [Zeros](omega17-entries.md#zeros) | 0 | 1,216 | Classified |

## Decisions and open points

Mark's [review](https://github.com/smeagol44/MKMSZ-Decomp/pull/192#issuecomment-7997157259)
records the owner's decision on the first two on 2026-12-23. It accepts their
scope. It does not settle how the code behaves in play.

1. **`TARGET_SHIFT_COUNT`.** Four functions shift by a count with no proven
   bound. The matching build passes the count through and every other compiler
   masks it. [Reasoning](omega17-audio.md#the-shift-count). One of the four,
   `wess_initialize_track`, was already in production with the bare shift.
   **Accepted for these four sites, only in the pinned N64 matching toolchain.**
2. **Two old holds were lifted without the evidence they asked for.** Omega VIII
   and Delta V wanted a caller of the [edit space](omega17-audio.md#the-edit-space)
   and a producer for the [marker callback](omega17-audio.md#the-marker-callback).
   Neither exists in the image. The C keeps both missing limits, says so in
   the source, and the callback is recorded as partial. **Accepted for matching C
   only.** Both stay on the interpreter in a native build until their runtime
   contracts, or equal evidence of native safety, are established.
3. **Inferred forms.** The test of the second item ID in the
   [inventory menu](omega17-game.md#inventory-menu), the signed divisor type of
   `s64_remainder`, and the shape of the inline queue setup.
4. **Empty returns.** 16 of the 52 have only
   [their N64 boundaries](omega17-entries.md#boundaries-without-the-new-rows) as evidence.

## What stays out of the native lift

An exact match makes a function eligible for the native lifter by default, so
the first version of this work bound `wess_create_edit_sequence` although its
limits and caller are open. [lift_holds.tsv](../../../../config/lift_holds.tsv)
now keeps it and `wess_notify_marker` on the interpreter, with the original
instructions and memory layout. The marker routine was refused before only because
of a static local, which was no lasting protection. `string_format` is on the list too,
because the Clang form of its argument cursor exists only for compile checks. The
list is applied before any limit of the lifter, and callers of a held function
still count as able to switch stacks when it does.
The review also led to a second case. Five of the
[64-bit operators](omega17-library.md#behavior-worth-knowing) would have
divided with the host's operator, which gives another result than stock for some
divisors above 32 bits. The lifter now refuses a 64-bit divisor.
The lift binds 1,035 functions and
interprets 1,339, against 972 and 1,312 on main. No binding from main was held, but
eight small callers went back to the interpreter: note_draw_list and seven sound
entry points around 80080D8C and 80081A60. Their callees are C now, so the
lifter sees an indirect call in them and applies its own rule that such a call
may switch stacks. On main it could not look inside the assembly.

## New tools

| Tool | Purpose |
| --- | --- |
| [sdk_asm.py](https://github.com/smeagol44/MKMSZ-Decomp/blob/be68e8c/tools/sdk_asm.py) | Rebuilds the SDK's assembly routines from the external sources and checks every bit |
| [contexts.py](../../../../tools/contexts.py) | Now checks any maintained assembly file listed in `config/context.tsv` |
| [empty_entries.py](../../../../tools/empty_entries.py) | Boundaries, references and PS1 places of the empty returns |
| [gap_audit.py](../../../../tools/gap_audit.py) | Separates object alignment from zeros it cannot explain |
| [trace_unchecked_boss_effects](../../../../tools/traces/actors/trace_unchecked_boss_effects.py) | Polar Blast and the dust line with and without free records |
| [trace_shift_counts](../../../../tools/traces/platform/trace_shift_counts.py) | Every reviewed variable shift with all 256 byte counts |
| [trace_c_library](../../../../tools/traces/platform/trace_c_library.py) | Text formatter and 64-bit arithmetic against Python |

## Source forms that settled them

| Symptom | Form |
| --- | --- |
| Library code a few words off, with returns and stack restores swapped | The swap assembler profile, one function per unit |
| A global's address loaded again before each call in a setup path | A static inline helper. It replaced a register binding |
| Arguments of a copy evaluated in the wrong order | Assign the length inside the last argument |
| A constant hoisted out of a loop that stock reloads | A `goto` loop. GCC only moves invariants out of loops it recognizes |
| Two saved registers swapped | Reuse a parameter as the write cursor |
| Halfword loads that address a union's bytes | A union of the word and its bank and page bytes |
| IDO keeps other registers in a search loop | A nested `if` instead of an early `continue` |

## Verification

Run on ce5e366, after Mark's first review, unless a row says otherwise. Later commits change
the hold list, its test, records and documents, not N64 source. The lifter output is
unchanged by them.

| Check | Result |
| --- | --- |
| `make n64-check` against the 2da8c95 report | Assembly, mixed and external SDK ROMs all have SHA-256 `9c18254a…ffc6`, the original. 2,374 of 2,374 match and all 2,284 earlier rows are kept |
| Mapped-byte audit | 0 candidates. SDK, maintained assembly and zeros account for all 26,936 bytes that are not C |
| Uncalled returns | 52 entries, all free in the manifest at 2da8c95. No branch, jump or address in the image leads into them. 26 have PS1 returns, 10 a PS1 place, 16 only N64 neighbours |
| `make target-access` | Passes with the PS1 archive on c73846c: 61 exact units, 30 site probes |
| New probes on stock code | 38 record cases, 5,120 shift pairs, 508 text, 1,670 integer and 18 scale cases pass. The three library quirks are the stock results |
| `make quality` parts | 1,296 units. 96 signature groups (99 before), 59 object groups, none new. 124 functions and 142,240 bytes use fixed registers |
| Host compile | 17 of 1,296 units rejected at 32 bits, 965 at 64 bits. Main had 17 and 962 of 1,258 |
| Native build with lifting required, no window | 12 of 12 CTests, with the holds above |
| Native runs | The five-stage route and Temple with retries match their pinned traces. 17 stage paths finish |
| Strict lift comparison | Temple 814,720 and campaign 24,119,628 compared calls, 0 mismatches |
| Unit tests | On GitHub: 596 run in two shards, 589 pass and 7 are skipped. Here: the same 596, 6 skipped |
| Full-tree links on other hosts | `platform-foundations` passes on GitHub. The seven 32-bit ABIs link all 1,296 units, the 64-bit ones do not link, as before. The first version failed here, because Clang lacks a GCC builtin that the text formatter used |

**Not run.** No outside emulator or console. The native window was not opened,
because this machine has no display. The disk drive routines were never
executed. No probe shows how often an empty pool or a large shift count occurs in play.
