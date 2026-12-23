# Sequence parameters, callbacks and queue

These 18 resident IDO -O2 entries add 2,728 bytes. The evidence is
static and compiler-based. The [queue probes](../../tasks/task13.md) and the
[sequence view](omega2-tracks.md) provide independent checks. No
inference about available heap space or a particular playback follows.

## Entry evidence

Each pre-promotion range is contiguous with no shared bytes. The
last instruction is a return delay slot. The right column gives a
stock direct call site unless otherwise indicated. For the four
command encoders, the caller materializes a2 in the delay slot of
the listed call to 80082B38. Its JALR at 80082B54 uses this value.
The after-return label alone would give no such evidence.

| Entry | Exclusive end | Entry reference |
|---|---|---|
| 80080D8C | 80080DC8 | Table word 800A807C, opcode 11 |
| 80080DC8 | 80080F4C | 80080DB0 |
| 80081760 | 800817C0 | 80081AA8 |
| 800817C0 | 80081860 | 800835BC |
| 80081A60 | 80081B78 | 80081B80 |
| 80081B98 | 80081C24 | 80081C2C |
| 800829C0 | 80082A24 | Callback at 80082C50 |
| 80082A24 | 80082A88 | Callback at 80082C8C |
| 80082A88 | 80082AE0 | Callback at 80082BD8 |
| 80082AE0 | 80082B38 | Callback at 80082C14 |
| 80082B38 | 80082B7C | 800835D4 |
| 80082DE8 | 80082F44 | 80081CE4 |
| 80083048 | 8008311C | 80083030 |
| 80083CC4 | 80083D38 | 80080CDC |
| 800845A0 | 800845D0 | 80084670 |
| 80084628 | 800846D4 | 8007F160 |
| 800846D4 | 80084718 | 8007F1F0 |
| 80084718 | 800847DC | 80083D9C |

The wrappers at 80081B78 and 80081C24 and the loop at 80081C44
contain direct calls but have weaker roots of their own. Their code
is excluded. The indirect calls above return to the enclosing function.
The stock driver tables from [the first batch](omega2-tracks.md)
supply offsets +1C, +24, +30, +34 and +44 for commands 7, 9, 12,
13 and 17. The +18 call in the original assembly at 80082B7C
is conditional on the mask.
The parameter callback loaded by opcode 4 is a separate word.
The corresponding receive path at 80083528 now passes it as a function
pointer, maintaining both previous bodies.

## Data flow

* 80084718 clears the full flag before processing. It rereads the
  count each iteration and resets count and write pointer under
  interrupt exclusion only at the end. The opcode array starts at
  800BC7A0. The separate payload spans 0x2000 bytes from 800BA7A0.
  When an append will not fit, a positive count drops by one and the
  flag is set. No rollback of earlier payload bytes occurs.
* 80080D8C reads a four-byte handle followed by a 20-byte record.
  80080DC8 walks active slots and non-FF indices. The assembly at
  80080ADC sends updates under the mask. The [field view](../../../../src/n64/include/track_params.h)
  distinguishes all eight bits. The original setup and update paths
  differ. For example 80080ADC does not issue command 7 for mask 4.
  The two signed halfword command encoders write the low byte first.
  The global command buffer at 800BA560 and the update's stack buffer
  have different lifetimes. The command pointer is restored after use.
  This does not establish initialization of Fire's first payload.
* 80081760 and 800817C0 test a positive, one-based ID and compare
  against the unsigned word before narrowing the index. Preserve the
  slot flag, unchecked subindex, FF sentinel and separate track flag.
* 80082DE8 returns selected fields. It drops mask 0x40 if the track
  lacks the limit flag, otherwise returning the unsigned difference.
  The 0x80 bit can also be removed. The setter clears both flags before
  the pointer check, even when no further fields can be updated.

## Selector shifts retained in assembly

> Status: both routines are exact C since [Omega XVII](../17/omega17-audio.md#the-shift-count). No bound was proven. The
> source spells the target's shift instead.

Both routines remain in the original assembly after
[review on #80](https://github.com/smeagol44/MKMSZ-Decomp/pull/80#issuecomment-7837210682).
The linker retains their entry addresses for the C callers.

| Entry | Exclusive end | Stock SLLV | Bytes excluded |
|---|---|---|---:|
| 80080ADC | 80080D40 | 80080C78 | 612 |
| 80082B7C | 80082DE8 | 80082CBC | 620 |

With flag 0x10 set, both load the full unsigned byte at payload
offset 10. SLLV uses its low five bits. In C, shifting a 32-bit
unsigned one by 32 or more is undefined. Both an explicit mask
with 31U and a remainder by 32U produced an additional ANDI
under the pinned IDO -O2 profile. The linked bodies grew to 616
and 624 bytes respectively.

* **Update.** Fire 802EF4C0 skips the 80064EC8 setup call at
  802EF4D0 if the status is 3. The delay slot of the send at
  802EF4E4 writes only payload byte 4. The flag word at sp+40 and
  the selector at sp+4A can retain their earlier contents. See the
  [Task 13 Fire probe](../../tasks/task13.md#fire-first-send-reachability).
  Opcode 11 transports all 20 bytes. The receiver calls 80080DC8
  at 80080DB0 and the slot walker calls 80080ADC at 80080EC4.
* **Setup.** Two wrappers clear the record pointer in the delay
  slots at 80081B84 and 80081C30. Those null records bypass the
  shift at the calls from 80081B18 and 80081C04. A third caller
  at 80081DD4 passes through the record received by 80081D34.
  It saves a1 in s6 at 80081D48 and restores it at 80081DC4.
  No caller contract has been established for this weaker entry.

Neither analysis supplies a universal bound or proves a shift count
of 32 or more occurs in play. To inspect the direct call sites after
`make census`, run the following.

```sh
awk -F '\t' '$4=="call" && ($5=="80080ADC" || $5=="80082B7C")' build/flow.tsv
```

## Division at 80083CC4

The three argument spills and signed halfword reloads precede two
calls to 8008E630 and two to 8008E5A4. The former combines the low
product with both cross products. The latter calls 80098210, which
branches solely on the high divisor word. The zero-high path at
80097FD4 uses DIVU. The other path at 80097ED8 compares high and low
words with SLTU, without sign normalization. The multiplications
keep the low 64 bits. Both divisions are unsigned, first by 60 and
then by the sign-extended first input. The returned word comes from
v1. No zero-divisor guard was added.

The IDO object for [the rate conversion](../../../../src/n64/resident/audio/wess/wess_compute_track_step.c)
independently requests two __ll_mul and two __ull_div relocations.
The linker labels describe that toolchain ABI. They give no matching
credit for the helper bodies. Inspect with
`mips-linux-gnu-objdump -dr build/c/func_80083CC4.o` after a mixed build.
