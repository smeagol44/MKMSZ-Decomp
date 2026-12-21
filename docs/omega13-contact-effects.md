# Omega XIII · The unreferenced contact reaction

## Independent boundary evidence

The [N64 implementation](../src/contact_effects.c) matches 752 bytes at
8004FA74. The name describes observed operations. **No gameplay caller
is known.** The `after_return` census hint alone would be insufficient.
This review follows the [cross-build precedent](omega7-paired.md)
and starts from the [existing panel](../ps1/panel.tsv) at 8004F7F8.
Addresses are resident. Ends are exclusive.

| N64 USA Rev. 0 | PS1 SLUS_004.76 | Frame bytes | Direct calls |
|---|---|---:|---:|
| 8004F7F8–8004FA74 | 80059EB0–8005A150 | 32 | 17 |
| 8004FA74–8004FD64 | 8005A150–8005A464 | 48 | 19 |
| 8004FD64–8004FF60 | 8005A464–8005A684 | 32 | 12 |

The [probe](../tools/trace_contact_effects.py) compares all three
ordered call sequences, numbering each distinct target at first use
and retaining that identity across boundaries. The predecessor is
a [separate reaction](omega-contact.md) with the two controller
requests. The successor reuses the four-call opening but passes
0x7851 to motion and clones from both directional paths. All six
functions save and restore their own frames and return once. Both
middle bodies have full contiguous control flow, no open transfers,
saved s0–s3 and a new return address. The N64 scan found no external
static reference to the entry or its interior. The PS1 code spans 788
bytes and uses controller +354, +3E0 and +418 in place of the N64
+654, +6E0 and +718. All field offsets below are hexadecimal.

Run `python3 tools/trace_contact_effects.py "$ROM" "$PS1_ZIP"`.
Four paired executions supply synthetic caller state, both directions
and both query outcomes. They exercise the real branching, argument
setup, slot swaps and restores, using stubs for direct callees on
both platforms. The return registers saved by the caller fixture
survive. No formal source prototype or reachability is inferred.

## Two ways of publishing an effect

When controller +654 is zero the first call to 800328FC passes the
original actor. The N64 fixture stops there. The main path uses
reaction preamble mode two and the signed halfword query at 8002B690.
The actor passed in a0 is ignored by that query. The original source
is saved before either operation.

* A nonzero +6B2 selects one effect, followed by airborne motion
  on the restored source with velocity 0x10333, phase −0x5A3D7,
  step 0x7851, rate five and animation 30.
* Zero selects horizontal velocity ±0xF4CC by the sign of +714 and
  plays sequence 32 twice. The alternating effect counter spans both
  runs. The paired fixture supplies three nonterminal steps then two.
  Steps one, three and five emit. A result of 0x4002 ends the phase
  before the four-tick wait test. The stream pointer is saved across
  each possible emission, unlike the single-effect path.

Each emission clears +6E0 to request a fresh [effect group](omega12-effects.md)
in mode three. Facing selects source X minus or plus 0x1E00.
The constructor receives +718 minus 0xA800 and itself adds 0xD800.
The caller ignores v0. It draws a horizontal velocity and performs
two word stores through the actor slot before restoring the source.

## Individual low-store review

| Path | Constructor call | Horizontal store | Vertical store | Vertical bits |
|---|---|---|---|---|
| Motion | 8004FB5C | 8004FB88 | 8004FB98 | FFFDE000 |
| Animation | 8004FCD8 | 8004FCF8 | 8004FD08 | FFFCE000 |

The N64 pass runs the stock query, random range reduction, constructor,
actor and controller pools, texture and list handling with file 49.
It supplies a fixed random word giving 2468 hex after reduction.
Sound, preamble, parent animation results, waits and downstream motion
are isolated. Each path has 16 cases. Success, a supplied negative
palette return, texture space failure and an empty actor list each
run with a writable low page and protection applied at either store.
The empty controller-list case adds a third possible stop. The
constructor first attempts its own previously reviewed owner store
at 8005F2EC to address 708, after removing the actor and clearing
+6E0. If that store completes, the caller still attempts both writes.

The probe decodes each issuing instruction against live registers,
checks address, width, value and order, rejects low reads, checks the
whole low page and observes source restoration at the next use.
On success it then runs 80 real dispatcher passes on the synthetic
list and verifies independent owner, actor and handle cleanup.
Owner allocation failure retains busy resources as in the constructor
review. No other use of the missing actor follows either pair of
writes in the caller. Keep the [target-only conditions](omega12-low-access.md)
and rerun `make target-access ROM="$ROM" PS1="$PS1_ZIP"`. Page
behavior does not establish a low mapping or hardware outcome.

The 16-bit step counter controls only parity. An int changed the
loop-invariant comparison, allocating another saved register. Keeping
the constructor inline and the velocity constants at each use also
avoids carrying those constants across calls in saved registers.
