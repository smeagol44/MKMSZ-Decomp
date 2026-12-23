# Resident IDO private statics

IDO's code generation for an assignment to a function-local static can
differ from an external global. In the second audio driver, the compiler
keeps a pointer in a register across several tests and writes the pointer
back in multiple branch delay slots. A local static preserves storage
duration across calls and permits that register reuse.

For a single matching global IDO function, declare the evidenced statics
in ascending address order and add one tab-separated row to
`config/ido_bss.tsv`. The example below for the volume and track pointer in
`func_80087964` uses two words.

```c
    static unsigned volume;
    static SequenceTrack *track;
```

```tsv
name	start	layout
func_80087964	800BCD9C	0:4,4:4
```

The layout lists hexadecimal byte offsets from the block start and access
widths of 1, 2 or 4 bytes. The first offset is zero unless an explicit prefix is listed below. Here stores to
`800BCD9C` and `800BCDA0` both use words. Confirm the field addresses and
widths independently from the stock code. Verify that no other routine
shares the storage. Arrays and wider objects need further analysis and
tooling. Keep shared data as ordinary named symbols.

The loader uses the resident zero-fill range from `tools/build.py` and
`asm/startup.s`. IDO emits section-relative MIPS relocations for these
private statics. The native build checks the input NOBITS section,
relocation kinds, offsets and access widths. GNU ld places that section
at the listed address in the individual inspection ELF. The build checks
the linked address, section type and every high and low immediate. IDO's
16-byte section tail alignment adds no owned fields or ROM bytes.
Only the original function's complete compiled text enters the normal
matching and digest checks. A different legal base changes the generated
text and fails a stock comparison. The fixture exercises this case and
rejects missing, extra, overlapping and mis-sized placements.

```sh
PYTHONPATH=tools python3 -m unittest discover -s tests -p 'test_ido_bss.py'
```

## A first field inside a word

When splitting a unit leaves one to three leading bytes belonging to
the previous unit, use an aligned section address and an explicit
`pad1`, `pad2` or `pad3` before the field list. The first field must
begin exactly at that offset. The prefix has no owned storage, no
relocation may touch it and it contributes no ROM bytes. All fields
remain subject to the existing width, placement and overlap checks.
This is limited to private statics within an inspection ELF.

The [second driver's command 14](../../src/n64/resident/audio/wess/wess_change_sustain.c) begins its
accesses at 800BCD7F. The preceding function ends its byte field at
800BCD7E inclusive. IDO aligns the pointer after the next byte at
800BCD80 to 800BCD84. Reproduce that spacing with an unused three-byte
prefix in the isolated IDO unit. A plain pair of private bytes at
section offset zero would put the pointer one byte too early.

## 80087380–800874B8 · 312 bytes

The [interpreter](../campaigns/omega/02/omega2-events.md) at 80085E30 calls the entry selected
by driver and opcode, passing the track pointer in a0 at 80085E20.
Driver one at 800A7FD4 points to 800A81A0. Word 14 at 800A81D8 holds
80087380. It lies exactly between the matched handlers in slots 13 and
15, with one closed unshared body ending after the return delay slot.

A nonzero command argument clears bit zero. A zero sets it and checks
active voices on that track. Clear byte 7 before calling 8008789C only
for a marked voice that is not releasing. Decrement the remaining byte
only on that path. The scan count also uses a byte despite the source
word. This relies on the [N64 voice layout](../campaigns/omega/02/omega2-voice.md).

Stock byte accesses at 800873B8 and 8008744C/60 give 800BCD7F.
800873D8/E8 and 80087470/8C give 800BCD80. Word accesses at 800873D0/F0
and 8008743C/68/7C give 800BCD84. Checking mapped banks for CD7F–CD87
displacements found only four other memory references, all using
802F as the high part and addressing 802ECD80. No sharing of these
three fields was identified. This is static evidence.

```sh
python3 tools/trial.py "$ROM" wess_change_pan wess_change_sustain wess_change_control_15
PYTHONPATH=tools python3 -m unittest discover -s tests -p test_ido_bss.py
```

## Compiling with one known callee

A trailing `with=func_XXXXXXXX` on the BSS field list opts a caller into
extra compiler context at `-O2`. IDO can keep the private pointer in a register
across a direct call when it sees the callee body. Use this only with
evidence of a common compilation unit, and after testing the isolated form.

The normal build still compiles the callee separately at its own address.
For the caller only, the compiler sees an include of each existing C file,
caller first. The inspection object must contain exactly those two global
functions, with no interior gap. BSS references are restricted to the
caller. The linker script's existing absolute callee symbol resolves
each direct call to the standalone address. Verify the original zero-addend
R_MIPS_26 calls and the linked targets, the entire trailing callee against
its existing digest, and zero tail alignment. The build returns only the
caller text and credits the callee once in its original manifest row.
Non-O2 diagnostic profiles continue to use isolated compilation.
No object instructions are rewritten. The synthetic tests run without media.

```sh
PYTHONPATH=tools python3 -m unittest discover -s tests -p 'test_ido*.py'
```

## Passing a static record to a callee

After the field list, an optional `addr=10` declares one address
calculation for field offset 0x10. If present, `with=` still comes last.
All fields, including the one at that address, must also have direct
width-checked accesses. In relocation order the pair must be a BSS
R_MIPS_HI16 LUI followed by an R_MIPS_LO16 ADDIU to the same argument
register, with the listed offset and the LUI at an earlier instruction.
The linker checks still cover both immediates. An undeclared, missing or
second address calculation fails validation.

Check the consumer separately. The relocation verifies the address
calculation only. Before using this form, confirm the call target,
field widths and that no other code retains the pointer. Existing
blocks without `addr=` continue to require only direct field accesses.
