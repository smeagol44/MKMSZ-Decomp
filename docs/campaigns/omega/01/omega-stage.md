# Omega stage processes

All bounds below exclude the last address. Static and compiler evidence
uses USA Rev. 0 and GCC 2.7.2 at -O2. Rebuild the census at b2a03e3 to
inspect the original scope, entry, ownership and flow rows. No gameplay
execution is claimed.

## Prison 802F03A4–802F0754 (944 bytes)

The Prison process at 802F111C supplies 802F03A4 in a1 at the clone call
802F1570. The delay slot writes the loop index to the parent's +0x6F4,
a word inherited by the child (see [Task 13](../../tasks/task13.md)). Both accesses
are inside this bank. The loop ends at two slots (802F1614–802F1624).
The child has one contiguous range with no open edges or shared bytes,
bounded by the return at 802F074C and its delay slot.

Prison table 802F26A0 indexes records 102 and 106. The 0x48 stride and
word at +0x30 agree with prison_crusher.c. The two halfwords at 802F2712 are
runtime flags, beyond file 9F. The child sets its flag before reading
it. The parent can clear it on the path to 802F1610. Each position
update reloads the index and record after a wait. The last subtraction
leads directly to the flag check. Unsigned increments and decrements
preserve the low word even at wraparound.

```sh
python3 tools/workbench.py check overlay_prison 802F03A4 802F0754 src/n64/overlays/prison/prison_position.c --dir build/check-prison-position
```

## Temple 802EF9BC–802EFCC4 (776 bytes)

The Temple clone at 802EE8F0 passes this entry as its process. The
724 reachable bytes are contiguous, unshared and closed. The jump at
802EFC88 targets 802EFA0C. The other 52 bytes at 802EFC90 pass
`workpkg.epilogue_word` with one return and the matching frame release.
`tail_references` found no outside reference to the delay word or tail.
The next maintained entry starts at 802EFCC4.

The process requires trigger bit 0x80, active bounds, player render bit
0x10 and action 0x303 or 0x30C. It requests action 0x30C when appropriate.
On the latter path it saves the view coordinates, locks the window,
moves trigger 16 and scene records 296 and 330, then unlocks and restores
the saved coordinates. The clone result is ignored. The register layout
depends on using the horizontal coordinate local again as a counter and
a single view of the existing trigger_window at 80111E08 that reaches
80111E44 and 80111E48. Separate absolute symbols would change the address
loads. The assignments restore the limits to the saved coordinates,
without reading or restoring individual earlier limits.

```sh
python3 tools/workbench.py check overlay_temple 802EF9BC 802EFCC4 src/n64/overlays/temple/temple_trigger_move.c --dir build/check-temple-move
```

## Temple 802ECEFC–802ED55C and 802ED55C–802EDA3C (1,632 and 1,248 bytes)

The scan starts at 802ED55C, cloned in Temple at 802EE944. It calls
802ECEFC at 802ED6A0 and also clones it at 802ED980. Both ranges are
closed and unshared. The scan's last 36 bytes start at 802EDA18 after
a jump back to 802ED6B4. As above, all nine words are epilogue words,
there is one final return, the reference and overlap checks were empty
and the next entry starts at the extended bound.

* The four triples at 802F1A5C have stride six and supply the current
  record, frame source and byte flag index. Their record IDs are
  288, 289, 290 and 310. The last entry pairs 310 with 290.
  Compare the count at +0x3A and index at +0x44 in
  [func_800382DC](../../../../src/n64/resident/render/scene_frames.c). The reverse test
  reads the low half of the index at +0x46.
* 802ED55C uses signed differences for both 100-unit proximity tests.
  Slot three can restart the scan without waiting when controller 2 or
  3 is present. The index is also reused for the eight halfword resets
  before the process exits. There is no dereference of the clone result.
* 802ECEFC first decrements the step by calling 80038488 when the
  selector differs from three. The +900 at 802E729C's record 21,
  offset +0x10, pairs with the subtraction in
  [802ECE5C](../../../../src/n64/overlays/temple/temple_encounter.c). The controller selection
  checks each lookup result before testing its existing actor. Word
  800A1620 gets 1 and 0, consistent with the integer view in
  stage_start.c. This does not settle how all other users type it.
* A temporary for the stream offset, loaded before writing the rate
  and timer, recovered the schedule. At index zero the same unsigned
  word first holds the address and then the offset, reproducing both
  reads of 80291C10. An ordinary indexed load gave one read and eleven
  edits. No register constraints, added qualifiers or duplicate linker
  aliases are needed.

```sh
python3 tools/workbench.py check overlay_temple 802ECEFC 802ED55C src/n64/overlays/temple/temple_gates.c --dir build/check-temple-gate
python3 tools/workbench.py check overlay_temple 802ED55C 802EDA3C src/n64/overlays/temple/temple_gates.c --dir build/check-temple-scan
```
