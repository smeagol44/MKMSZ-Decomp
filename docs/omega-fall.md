# Omega · Failure after a fall

Global 800361E4–800366B4 (exclusive) adds 1,232 bytes. The b2a03e3
census identifies a contiguous 1,200-byte loop and a 32-byte detached
return. At 8003668C the jump returns to the one-tick wait at 80036684.
The epilogue restores ra and s3 through s0, releases the 0x38-byte
frame and returns. All eight words pass the workpkg epilogue check.
Its reference scan over the delay slot and tail found no independent
entry. The occupied-range check found no overlap and the next root
at 800366B4. No external flow edge targets the interior.

The maintained Earth overlay 802F517C passes the mode in player
controller +0x714 and installs the resident entry. The Fortress
802F0C24, Prison 802F20D0 and Temple 802F1630 paths also install it.
The entry takes no argument registers. Mode -1 skips the 800360F0
helper and selects the alternate effect. The 80037C80 launch inherits
the actor sentinel 1 before the parent restores player_actor. Both
clone returns are discarded.

The four effects and controller swap follow the structure in 80069434.
The shifts use unsigned operands for the signed random offsets.
The stage-zero byte is the second entry in 801AE580, also addressed
as an array by 8004B71C and 80065428. Naming the array reproduced
the stage and player reloads, while a scalar label did not. Distinct
signed halfwords for the starting frame and loop counter recover
the copy in the branch delay slot. The final wait loop remains in
place after the life handler returns.

```sh
make census
python3 tools/workbench.py check global 800361E4 800366B4 src/n64/resident/world/fall_transition.c --dir build/check-361E4
python3 tools/trial.py "$ROM" fall_transition
```
