# Omega · Wind platform process

Wind 802EFEC8–802F0700 adds 2,104 matching bytes. Its stock census
entry is an address candidate with one range, no shared bytes and
no open edges. The launch site provides independent entry evidence.

* The maintained Wind process 802EE4D4 calls 802EE9FC at 802EE95C.
  Its dispatch at 802EEA34 uses the selector from trigger flags
  bits 4–11. Slot 4 at 802F66C0 + 16 targets 802EEBD0. That arm sets
  the class to 0x15 and builds 802EFEC8 in a1 at 802EEBE0–802EEBE4.
  It jumps to the shared 8002830C clone call at 802EEED0 with both
  arguments intact. The triggering record's +0x1C and its address are
  passed in +0x714 and +0x718, which the allocator copies on success.
  No return pointer is used by the launch arm.
* The process selects the platform and region pairs with a 10-slot
  switch at 802EFF14. The workbench verified all ordered destinations
  at 802F6818 separately from text. The source explicitly models the
  0x80 unused bytes below the saves in the 0xB0 frame.
* The default calls the maintained current-process removal at 80028564.
  No path returns to use an uninitialized pair or platform. It restores
  the scheduler context via 8007CA9C at 800285DC on removal. The list
  walk otherwise ends at a self-jump at 800285F0. The two early exits
  while waiting likewise reactivate the trigger before removing the
  process.
* Each of the ten lists at 802F5F24 + 0x14 × selector has four
  pairs and a -1 sentinel at +0x10 in the stock Wind bank. The
  region stride is 0x48. The offsets 0xA10 and 0x1E30 are records
  14 and 42 at stride 0xB8. Both special waits use a post-increment
  and a signed threshold. They can continue after the thirtieth
  wait based on the player's position. Preserve the asymmetric
  0x4B8 clear on the record 14 path only. The first, second and
  third coordinate updates each consume a separate random call.

```sh
make census
python3 tools/workbench.py check overlay_wind 802EFEC8 802F0700 src/n64/overlays/wind/wind_platform.c
```
