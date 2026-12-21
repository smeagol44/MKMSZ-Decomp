# Task 11 large switches

All five targets used GCC 2.7.2 -O2 and the existing placement catalog. Only 80037CD0 required -g. On d7ce377 each had a single contiguous range with no shared bytes or open edges. The table lists one direct call per entry. All 105 ordered destinations are verified separately from the 6,476 bytes of text.

| Bank | Entry | Exclusive end | Call site | Text | Slots |
|---|---|---|---|---:|---:|
| Global | 80016080 | 80016300 | 80035FA8 | 640 | 12 |
| Global | 800762C4 | 800766BC | 80079408 | 1016 | 5 |
| Bridge | 802ED888 | 802EDDCC | 802ED7C4 | 1348 | 14 |
| Water | 802EDC0C | 802EE624 | 802EDB64 | 2584 | 65 |
| Global | 80037CD0 | 80038048 | 800654C0 | 888 | 9 |

## Reusable findings and open questions

* A flat conjunction of both button tests and the cursor bound caused GCC to combine the last comparisons. Nesting the bound restored the branches. In the stage dispatcher, moving the two flag stores apart with order_search restored the initial constant allocation.
* Both event dispatchers leave a 32-byte interval above the argument area. Its purpose is unknown. Bridge needed x before y in cases 3 and 5 and halfword accesses through the observed bases. Water needed the x store before the height subtraction. The upper bound of 65 matters even though slot 64 exits with the default.
* 800786C0 remains in assembly and is excluded from coverage. The save list indexes all four output arrays with the same counter. Explicitly walking the ID pointer changed strength reduction and register pressure. An unconstrained uninitialized label happened to match but was rejected. For an unhandled ID the binary retains s3. Capturing it once at entry changed six prologue words. Constraining it across the loop boundary preserved the prologue. The initial s3 value and reachability of an unhandled first ID remain unknown. Investigate caller and save-data invariants before promotion.
* 8005EF5C remains in assembly and is excluded from coverage. Its resource selector is a word. Reusing the index for its loaded offset restored the saved-register allocation. The original reloads the controller pointer and stores at +0x708 even after the allocation failure branch. A null result would target 0x708. No invariant rules out exhaustion at this call site.
* 80037CD0 groups records by slot. Compare 80002DA8 for the count and start pointer and 8001BC98 for the controller word and header accesses. Keep the two different low-bit tests in the producer. Giving each stage table its own symbol and cloning in each case restored the switch body. With -g the two inlined advances need consistent a1, a2 and v1 assignments. Moving the height multiplication onto a separate line adds two nops overall. Recheck the exact source after formatting.
* For larger dispatchers, inspect the load widths and aliasing of the indexed records before broad permutation. In particular, a generic draft can mistake a 0x48 record for a much shorter object or a word selector for a byte. Confirm the stride, all argument registers and the delay slots independently.

## Stock arena dependency in 80037CD0

The loop reads the next slot before checking the count. On the last iteration it reads two bytes at the exclusive decoded end plus 8 and discards the value. **A standalone buffer of exactly the decoded size cannot support this read.** The stock streams have no extra record.

* For packages 2A, 33, 38, 3F, 4C, 58, 63 and 72, the decoded length is 4 modulo 8. The allocator in `src/n64/resident/world/arena.c` rounds up by four bytes and writes an eight-byte backlink there. The final halfword lies inside that backlink.
* For 78, 7D and 84, the decoded end is already aligned. Stage setup in `src/n64/resident/world/stage_start.c` immediately allocates and loads package 87 after the backlink. The read lands in its first two bytes.
* Packages 46 and 6D have zero records and the count guard skips them. The only unguarded call, at 8006FB3C, uses package 58 with three records.

See the [reproducible package walk](https://github.com/smeagol44/MKMSZ-Decomp/pull/54#issuecomment-7809352622). Recheck the backing storage if the allocator or load order changes.

Recheck with `make census`, `python3 tools/switch_scan.py baserom.z64`, `make test verify verify-sdk` and `python3 tools/progress.py --census`.
