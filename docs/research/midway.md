# Midway comparison after Task 6

Baseline 9d85b40. [Supplementary ledger](sources.md#supplementary-midway-evidence). No source or name from a different game enters the build. All addresses below are hexadecimal. No gameplay or emulator tests were performed.

## Evidence from two retail ROMs

Run `python tools/midway.py "$ROM" "$MKT"` with MKMSZ USA Rev 0 and MKT USA Rev 2. Both SHA-256 checks are mandatory. The search compares every word of the four maintained context routines against directly called resident MKT starts. It normalizes JAL destinations and OR versus ADDU copies with zero. The direct call requirement matters because resume is also a suffix of switch.

| Routine | MKMSZ | MKT | Different words |
|---|---|---|---|
| Save | 8007CA64 | 80080964 | 0 |
| Resume | 8007CA9C | 8008099C | 2 moves, 2 calls |
| Switch | 8007CAF8 | 800809F8 | 2 moves, 2 calls |
| Restart | 8007CB84 | 80080A84 | 1 move, 2 calls |

The 344 bytes share context mechanics. The MKT helpers at 80080AD0 and 80080AF8 call out and save/reload a word at 802AC748. MKMSZ 800008D4 and 800008DC are bare returns. Substitution would change behavior.

Direct callers give stronger leads than opcode similarity. Save has one resident caller in each pool initializer (80028280 / 8005A2C0). Resume has one in each self-removal routine (80028564 / 8005A69C). Switch has two calls in dispatch (80028610 / 8005A758) and one in wait (80028794 / 8005A88C). The initializer, allocator and dispatcher agree on a linked list and the +8 entry, +C stack and +10 frame slots. Halfword type/wait slots differ (+6D8/+6DA versus +40C/+40E). The MKT allocator at 8005A380 initializes +C/+10 from +3A0. The MKMSZ clone uses +628 and its common restart uses +620. The archived process_create, process_suicide, process_sleep and stack_jump are analogy labels only. A source-level list traversal suggested by insert_object still failed to reproduce the 32-byte frame at 80024650.

The checker verifies both six-word MKT directories (32 and 15 entries, A25 repeats at A26). No MKT overlay ownership is imported. The DMA loops at 80001530 / 80082EE0 both compare against 6001, cap at 6000 and subtract the transfer size. The 5000 limit in MKMSZ file_read_chunk is at a different layer. The audio text at ROM 98F40 / A0740 is identical for E20 bytes. The data prefixes at AA0D0 / FA330 agree for 2C0 bytes. Do not extend that conclusion to overlapping graphics data, graphics microcode or an SDK version.

## Applying this to gameplay

`make census` adds build/restart_sites.tsv and build/restart_large.tsv. The scanner requires the entire 11-word constant setup, including the signed low address part, controller reload, saved target, stack updates and delay-slot store. It rejects known interior joins. Of 173 calls, 120 have this form, including one unresolved bank. 41 of the 407 historical large cases call restart and 29 contain a recognized setup. These are review hints. The scanner never promotes a root.

The resident pointer at 800A11A0 identifies 800518AC. Three independent setups lead to 8004E2D4, 8004E3F0 and 80051B10. The last creates two processes for 80062448. Its x/y/z argument slots correspond to the child’s stores, including reuse of +6F8 for y. All five have private frames, contiguous census ranges and terminal returns. The [C implementations](../../src/n64/resident/mixed/combat_transitions.c) add 1,972 exact bytes. The palette offset in 80062448 requires a0 in this implementation. Removing the binding costs three edits in `make rtl`.

Replaying `make large` with the [Task 6 baseline setup](../campaigns/tasks/task6.md#reproduction) changes one frozen result. Splitting the merged call into the two arms restores GCC’s signed byte extension through v0 at 80051A14. 800518AC drops from two edits to zero with a 24-byte frame. Automated exact results rise from three to four of 407, with 263 linked. This is a targeted historical repair. No additional case over 1 KiB was solved.

Run `make test matrix verify verify-sdk coverage rtl` with the pinned dependencies. The O1/O2/O3 counts are 297/697/647 of 699. The three full builds match the original SHA-256. Maintained matching C covers 73,100 / 811,908 mapped CPU bytes. The SDK profile covers 87,320 unique C bytes. The two previous nonmatches remain in assembly.
