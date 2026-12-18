# Omega · Partner effects and airborne strikes

| Global entry | Exclusive end | Bytes | Incoming evidence |
|---|---|---:|---|
| 8003F3A4 | 8003F5FC | 600 | Partner installs in 8003F820 and 8003FA08, restart at 8003F7B8 |
| 8003F5FC | 8003F820 | 548 | Partner installs in the same two parents |
| 80041094 | 800412A0 | 524 | Callback stored at 80041310 and consumed at 80032448 |
| 800427A8 | 800429BC | 532 | Direct call 8000C184 |
| 80042DB8 | 80042FD4 | 540 | Partner install in 80042FD4, address loaded at 80043128–2C |

The b2a03e3 census has a single closed range for each with no shared
bytes or outside transfer to an interior. The five entries take no
argument registers. All evidence here is static.

In the first pair the existing 8003F228 process links its actor back
to its controller, publishes the actor in the parent's +0x648 and
retains the texture ID at actor +0x102. The two parents set the child's
+0x684 to zero or one and use the child's actor link when installing
the action. That selector chooses strikes 20 and 21 in 8003F5FC, as
well as the first effect's Y offset in 8003F3A4. The latter optionally
passes a newly acquired texture at +0x70C. It restores the old word
and starts twenty additional effects even if the acquisition failed.
These clone results are discarded. Random offsets shift as unsigned
words to keep negative displacements defined.

For 80041094, 80041ABC initially passes 800412A0 in +0x70C. The flight
routine copies that pointer into +0x68C at 800322C4 and calls it after
a non-null test at 80032448. The first callback can change that same
word at 80041310. The replacement tests strike 24 and clears +0x70C
before either new flight. Putting the 0x4000 arm first recovers the
original branch-likely slot and shared +0x718 write.

In 800427A8 the sound and strike checks run inside a two-tick loop.
Both strike tests preserve the bitwise conjunction. In 80042DB8 the
existing 80042BCC provides the partner and texture using the same
actor link convention. The callback only restarts at 80042C78 after
a successful strike 17. Earlier installations and allocations in the
parents are unchanged.

```sh
make census
python3 tools/trial.py "$ROM" partner_flight
python3 tools/trial.py "$ROM" airborne_strikes
```
