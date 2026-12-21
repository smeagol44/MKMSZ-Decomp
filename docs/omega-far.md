# Omega · Resident reactions

Baseline `b2a03e3`, N64 USA Rev. 0, GCC 2.7.2 -O2. Both ranges are contiguous in
the baseline census. Neither has shared bytes, open edges or an external
transfer into its interior. All bounds are exclusive. Addresses refer to the
resident code, including the two process addresses stored in the player
controller. This is static and compiler evidence.

| Entry | End | Direct call | Bytes |
|---|---|---|---:|
| 8006F1CC | 8006F528 | 8006F6E4 in 8006F588 | 860 |
| 8006E82C | 8006EA34 | 8006F478 in 8006F1CC | 520 |

* 8006F1CC chooses a response based on player action, position, actor +0x78
  and random rolls. The PS1 Task 3 backlog points to 8008EFC4, but this
  reconstruction uses N64 instructions, calls and local types only. Keep the
  signed distance tests after 32-bit wrapping subtraction. The second bounds
  test samples a fresh X after a possible stream change. Repeating the player
  field accesses in the reaction list lets GCC form its unsigned range test
  for 0x107 and 0x108 with the original register assignment. A cached halfword
  differed in seven instructions. The maintained 80015F80 returns 1 through
  100 for the final roll, so the original strict 33 and 66 cutoffs matter.
* 8006E82C selects stream 11, gates a hit on frames 13 through 18, and
  selects between two 0x18-byte records at 800A4D98 and 800A4DB0 based on
  the render bit. Follow 8006C954 for the word index and 8002E1FC for the
  writable damage halfword. It delivers player X and a frame or literal 1
  through controller +0x714/+0x718 and sets +0x6F0 before 8002E078. Both
  paths initialize damage before its address escapes. The second frame
  comparison and the phase change at 18 are retained. The little-endian
  frame count is read from stream +4 after each wait, as in 8006EA34.

Recompile and compare each relocated function with the clean ROM.

```sh
python3 tools/workbench.py check global 8006F1CC 8006F528 src/n64/resident/world/scene_reactions.c --dir build/omega/8006F1CC
python3 tools/workbench.py check global 8006E82C 8006EA34 src/n64/resident/world/scene_reactions.c --dir build/omega/8006E82C
```
