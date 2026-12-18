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
widths of 1, 2 or 4 bytes. The first offset is zero. Here stores to
`800BCD9C` and `800BCDA0` both use words. Confirm the field addresses and
widths independently from the stock code. Verify that no other routine
shares the storage. An address taken, an array or a wider object needs
further analysis and tooling. Keep shared data as ordinary named symbols.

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
