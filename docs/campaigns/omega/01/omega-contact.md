# Omega · Frame-dependent contact reaction

Global 8004F7F8–8004FA74 adds 636 bytes. The original b2a03e3 census
classifies the root as an address. It has a single closed unshared
region, with no external entry into the interior. At 8006F478 a direct
call enters 8006E82C. That routine loads 8004F7F8 at 8006E884–88 and
retains it in s4. In the contact path it passes the current frame via
player controller +0x718, saves s4 at +0x6F0 and supplies s4 and that
controller to 8002E078 at 8006E9BC. The adjacent s5 path selects the
different reaction 8004F468. The shown s4 path tests frames from 13 to
18. The branch below 13 is preserved without assuming it executes.

The maintained 8004F6A0 child interprets controller +0x6F4 and +0x6F8
as count and delay. The other clone gets player bounds and Z before
the restart to 8003B150. Neither clone result is consumed. Separate
velocity calls in each facing branch let the period compiler share
their call and reproduce the branch delay slots. A ternary argument
changed both branches.

```sh
make census
python3 tools/workbench.py check global 8004F7F8 8004FA74 src/n64/resident/combat/contact_reactions.c --dir build/check-4f7
```
