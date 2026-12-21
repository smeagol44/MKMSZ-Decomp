# Omega · Earth encounter setup

Resident 8006A9C8 adds **692 exact bytes** through exclusive end
8006AC7C on NMYE Rev 0. The `b2a03e3` census gives one contiguous
interval with no shared bytes, open edges or external transfers into its
interior. This is static and compiler evidence.

The Earth overlay creates this type 0x15 process at 802EF05C. Its
caller 802EECF8 is itself a clone entry at Earth 802EFF3C and 802F2604.
The new code creates the existing 8006A798 proximity process, reuses
the actor and pose data established by 8000E800, and resumes at 8006A594
via the restart at 8006AC64. Both clone results are ignored. The current
controller, player and encounter actor are inputs supplied by this scene.

* 8000E800 loads files 0x50 and 0x51 at startup for selector 4. Other
  selectors take the reload branch here, with a rewind to the payload
  in 802E72C4. The code keeps the waits before and after loading and
  does not add a retry or branch on either file result.
* A signed halfword view at player +EC preserves the -3 immediate.
  The two +88/+8A scale stores follow the partial actor view at 8006F870.
  Actor +78 receives 0x1E. The lookup at base 800A5F54 plus twice that
  index agrees with `character_spawn.c` and with 8006A594. Expressing
  this as the indexed table read let GCC fold it to 800A5F90 and fixed
  the last nine scheduling edits without an extra linker alias.
* The bare returns at 80064ABC and 80064AA4 ignore their arguments.
  The four observed direct calls to the first set a0 (8006AA70, 8006BC30,
  Fortress 802F02C4 and 802F06F8). The seven calls to the second set
  a0 and a1 (800657A8, 800657D4, 800657E0, 8006AA80, 8006BC40,
  Fortress 802F02E0 and 802F0708). 80065668 also uses the residual v0
  after some of those calls. The stub leaves it untouched. This caller
  ignores v0 and does not establish a C return value for that other path.

```sh
make census
python3 tools/workbench.py check global 8006A9C8 8006AC7C src/n64/resident/unclassified/8006/earth_encounter.c --dir build/omega/8006A9C8
python3 tools/workbench.py check global 80064AA4 80064AAC src/n64/multi_scope/stubs.c --dir build/omega/80064AA4
python3 tools/workbench.py check global 80064ABC 80064AC4 src/n64/multi_scope/stubs.c --dir build/omega/80064ABC
```

Clean workbench and manifest-driven relocation matched at GCC `-O2`.
All 30 original entries in the stubs unit retained their exact bytes
and SHA-256 digests.

## Frame 28 and the falling actor

The adjacent resident entries 80068DC4–80069164 (928 bytes) and
80069164–80069408 (676 bytes) add **1,604 exact bytes**, bringing this
Earth sequence to **2,296**. Both are contiguous, with no open edges,
shared bytes or external transfers to their interiors in the same census.

* **Overlay scope.** On the Earth route above, the 8006A594 restart
  target calls 80067DF0 and 8006881C at 8006A708 and 8006A710. These are
  the sources of the three observed direct calls to 80069164 (80068490,
  80068A9C, 80068B94). This establishes why the resident jumps at
  80069250, 80069338 and 800693C0 reach the matched Earth proximity
  test at 802EF288. It compares the player's pixel Y with the word at
  +7EC in the record addressed by 800C2568. The numeric overlay target
  label is a relocation for the resident code. The function remains
  owned by Earth. No semantics are inferred for other overlays.
* **Actor lifetime.** At frame 28, 80069164 uses the actor slot as a
  sentinel while cloning the existing 80037CA0 process. The two
  8006BCD0 children clear that slot before requesting an actor.
  The parent restores 802C1900 before the next frame. When the proximity
  test is false and the view scale equals 512, the loop at 80069274
  requests fifteen 80068DC4 children. No clone result is dereferenced.
  Each falling actor uses the checked 8005F368 constructor. It binds a
  new actor through 800281A0 or reports failure. The failure branch calls
  80028564, which resumes the scheduler or loops indefinitely. On the
  success branch, the process removes its actor from the active list
  and releases texture and palette before exiting.
* **Behavior.** The frame loop continues while the stream has more frames
  or the Earth proximity test still succeeds. The proximity test at
  80069338 and its action and controller guards are independent of the
  initial spawn decision. The two writes to D_802C1188 before 80064EC8
  follow the existing 8006A354 sequence. The change to the first word
  by 80064EC8 itself is preserved. See the sound contract in Task 12.
  The collision path branches on the damage halfword **after** 8002E1FC
  can modify it.
* **Compiler.** A short hit flag and a signed word temporary for
  difficulty plus two retained the move at loop exit and the signed load
  at 80068F70. Writing the player X argument before the saved callback
  kept GCC from hoisting the callback pointer into a ninth saved
  register. Both clean workbench checks and normal manifest relocation
  matched at `-O2`.

```sh
python3 tools/workbench.py check global 80068DC4 80069164 src/n64/resident/combat/earth_attack.c --dir build/omega/80068DC4
python3 tools/workbench.py check global 80069164 80069408 src/n64/resident/combat/earth_attack.c --dir build/omega/80069164
```

## Grab and release

Resident 80069A20–80069DBC adds **924 exact bytes**, bringing this Earth
sequence to **3,220**. The direct call at 80068B84 lies inside the
8006881C decision routine on the same Earth route. The interval is
contiguous and has no shared bytes, open edges or external transfers
to its interior in the baseline census.

* Stream 9 steps forward with 800672B0. While the player is uncaught,
  frame 19 switches to the reverse step at 80067754. Frames 15 through
  18 can catch the player, reset the direction, and install 80069408.
  At frame 44 the code sets player argument 6 to 1 and dispatches the
  matched release routine 80069730. The wait and direction-dependent
  exit checks are retained.
* The region descriptor at 800A4C50 begins with index 14. The already
  matched 80066EB0 indexes 0x48-byte records at 8010BCA0 and scales
  their X and Y offsets by 0xE0. For record 14 those fields are at
  0x41C and 0x420, the two offsets used here to move the player. The
  shift back to fixed-point uses unsigned arithmetic so negative offsets
  retain the target bit pattern.
* Binding the initialized direction flag to its observed callee-saved
  register s1 follows the existing `special.c` convention. Without the
  binding, GCC folds the nonzero conversion at the loop tail, losing
  one instruction word and changing both branch delay slots. No incoming
  register value is assumed and the binding emits no inline instructions.

```sh
python3 tools/workbench.py check global 80069A20 80069DBC src/n64/resident/unclassified/8006/earth_grab.c --dir build/omega/80069A20
```

Clean workbench and normal manifest relocation matched at GCC `-O2`.
