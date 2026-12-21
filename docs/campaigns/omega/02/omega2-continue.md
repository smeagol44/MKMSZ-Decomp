# Omega II · Life and Continue presentation

USA Rev. 0 static evidence for 80035578–80035D34, 1,980 bytes.
The 98372be census has one closed range with no shared bytes.
Calls include the player process at 80029124 and the maintained
life and fall transitions at 80035EA4 and 8003667C. Clones include
800167B8 and Water 802F03E8. The routine saves its own frame and
returns at 80035D2C with the delay slot at 80035D30.

The MKMSZ-Randomizer Wiki Function Registry identifies 80035578 as
the life, Continue and terminal presentation owner. A nonzero life
count skips the reload and reaches the decrement at 80035CA0.
The accepted Continue path restores the stage after waiting for
class 0x101, decrements the halfword at 801AE45C and loads the
configured count before the same decrement. Preserve the store
at 80035C8C. The separate terminal path clears the stage state
and launches 800144E8. No clone result is dereferenced.

## Resolving the s4 hold

The incoming value is unknown. A direct caller supplies its saved
register. A fresh scheduler resume takes s4 from context +0x20
(controller +0x28), outside the fields written by controller_clone_alloc.
An empty GCC output binds the carried word to previous. The entry
saves s4 at 80035598 and restores it at 80035D14. Before the first
input comparison, the calls to palette_acquire, controller_remove_masked,
80001F0C, 8000D080 and 800615D8 obey the saved-register convention.
The direct bodies have no write to s4. The non-menu paths never use
its initial value for a decision.

On the menu path 800356F8 computes the change mask using s4. The
initial clear of 800BF2EE does not change s4. The timer starts at
299 so the first pass reaches this comparison even if bit 2 is
set. The volatile loads at 800356F0 and 800356F4 stay distinct.
800356FC replaces s4 with the zero-extended second sample. Later
passes use that sample from the preceding iteration. The two bit
tests independently toggle the choice. The frame index cycles over
0–17, so shifting by one selects only entries 0–8 in the 18-byte
local copy from 800AD490.

This is register-constrained C. The mode lives in s7. A tied empty
constraint on v1 keeps the second sample and its explicit halfword
mask. The scalar initial clear aliases the first entry of the
volatile pad array. This avoids hoisting the pointer into a saved
register. Both panel paths retain the original post-decrement
bounds and skips. No instructions are embedded in the constraints.

```sh
make census
python3 tools/trial.py baserom.z64 continue_panel
```
