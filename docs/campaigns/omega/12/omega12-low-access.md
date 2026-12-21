# Omega XII — What an unchecked guest address establishes

[Omega II](../02/omega2-clone-stores.md) found stores through an allocation
result even when it was zero. The relevant N64 contract is the **attempt**
at a particular effective address, at a specific instruction and in a
specific order. A null controller is never a C object. A hardware fault,
a visible hang and the reachability of exhaustion in play are separate
questions.

## The stock exception route

Run `python3 tools/run_trace.py low_access "$ROM"` from the project root with
the research dependencies. This audit uses only the authenticated N64
image. It covers the startup code including IPL3 and every CPU region in
the [layout](../../../../tools/layout.py).

* The entry calls `osInitialize` at 80000458. Its vector-copy sequence
  at 8008EEB8 installs the same four-word redirect to 80095DE0 at
  80000000, 80000080, 80000100 and 80000180. The probe executes the
  copies and all four redirects. Cache operations are outside the test.
* The only indexed or random TLB write found in these ranges is an
  indexed write at 80096858. The call at 8008EF74 sets up index 31
  with EntryHi C0000000 and PageMask zero. This does **not** establish
  a mapping for low addresses. Nor does the scan determine the initial
  contents of the other slots. A successful low-page write in a flat
  test fixture cannot establish an alias to physical address zero on
  original hardware.
* 80095E1C loads the running thread at 800A8FF0. The probe supplies
  this thread in k0. It supplies EPC, Cause and BadVAddr in the result
  registers of the three CP0 reads. The remainder runs from 80095F54
  through selection of the next thread at 800965B0 with FPU state absent.
  For exception codes 1, 2 and 3, with and without the branch-delay bit,
  the Cause mask at 80095FC0 selects 80096314. The former running
  thread is published at 800A8FF4, with state 1 at +10 and flags 2 at
  +12. EPC, Cause and BadVAddr survive at +11C, +120 and +124.
* The handler attempts event offset 60 hex (index 12). The probe
  supplies an empty queue slot at 802E7D80. All seven direct calls to
  8008F450 select other indices. At 8008F474 the index scales by eight
  relative to 802E7D20. The handler proceeds to 80096594, removes
  the next ready thread and publishes it with state 4. The probe stops
  before restoring registers. It does not predict future scheduling.

These are **conditional** results. The test supplies the exception inputs.
It does not simulate CP0, translate a low virtual address, or show that an
exception actually occurs at any specific game state. The scan covers
static words and direct transfers. It excludes injected code, external
boot state, indirect registrations and arbitrary writes to the event table.

## Review boundary

The [resident I/O view](../../../../src/n64/include/resident_io.h) already uses volatile
access through target words. A low effective address differs from its
uncached device registers because translation is conditional. An N64
reconstruction can express a word-sized unsigned addition followed by
a volatile access of the original width, without taking a field address
through a null object. This is a **pinned compiler and target contract**.
It gives no ISO C or host validity guarantee. Never reproduce a low
access by dereferencing a host pointer.

A site still needs evidence for the incoming base and value, the
complete linked bytes including delay slots, the successful allocation
and both writable and protected synthetic failure cases. Check which
side effects precede the access and whether the function uses the
result again. A test of the issued store cannot justify a later read
through a missing actor, a stale owner, or a successor inferred solely
from the allocator result. This research alone changes no coverage or
previous hold.

## Production review rule

This campaign proposes individual exceptions under the conditions in
[Mark's review of the Bridge pilot](https://github.com/smeagol44/MKMSZ-Decomp/pull/89#issuecomment-7837754888).
That review did not approve production inclusion. Each site below needs
independent review, including its own failure path. Credit is conditional
on retaining the exact N64 implementation. If the target, pinned compiler,
profile or relevant code changes, reverify the linked body and both
allocator outcomes or restore the original assembly.

[The access header](../../../../src/n64/include/target_access.h) forms effective addresses
modulo 2³². Use the volatile lvalue wherever it preserves scheduling.
For particular stores GCC 2.7.2 refuses to place a volatile access in
the original branch or call delay slot. The second form permits that
scheduling. It is **only** for the individually tested delay slots.
Both forms depend on this compiler generating the intended memory
operation. Neither is suitable as a general allocation API. There is no
null-member expression, fallback allocation or promise that the
instruction completes. A portable implementation would need to model
the guest access explicitly.

## Recheck every admitted unit

```sh
make target-access ROM="$ROM" PS1="$PS1_ZIP"
```

Use the project toolchains and research dependencies. The
[inventory](../../../../config/target_access.tsv) lists the scope, unit,
number of each source form, site probe and supporting evidence.
A macro or inline helper can have several machine-code sites.
A read-modify-write expression can have two operations. Do not use
these counts as functions, executions, or a separate byte partition.
Some entries also have [register constraints](../../../register-constraints.md).

The media-free test checks expression counts and file existence. A reviewer
needs to check that each probe still covers its assigned sites. The private command
recompiles every member of every listed unit, checks placement,
relocations and full instruction equality, then runs the corresponding
site probes against the identical original bytes. The particle test
also consumes the private PS1 archive. The probes document their own
stopping points. Include this check when changing any listed body,
caller contract, compiler or target access rule. A new expression needs
a separate site review even in an already listed unit.
