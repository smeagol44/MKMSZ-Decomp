# Omega XII — What an unchecked guest address establishes

[Omega II](omega2-clone-stores.md) found stores through an allocation
result even when it was zero. The relevant N64 contract is the **attempt**
at a particular effective address, at a specific instruction and in a
specific order. A null controller is never a C object. A hardware fault,
a visible hang and the reachability of exhaustion in play are separate
questions.

## The stock exception route

Run `python3 tools/trace_low_access.py "$ROM"` from the project root with
the research dependencies. This audit uses only the authenticated N64
image. It covers the startup code including IPL3 and every CPU region in
the [layout](../tools/layout.py).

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

The [resident I/O view](../src/resident_io.h) already uses volatile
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
