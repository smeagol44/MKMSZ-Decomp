# Omega IV · One pickup, two machines

**After a successful award the manager skips the collected record on
return. After a capacity refusal the record stays active. With the button
held and the player back in idle, the manager can post another request
without a new button edge.** This is the manager's behavior under the
bounded player handshake below. Actual input sampling and animation
timing in a running level remain open.

## Replay from a clean checkout

Use Linux x86-64, GCC, Python 3.11+ and the repository research
dependencies. Run from the root. The command verifies a private USA
Rev. 0 ROM. Neither a prior build nor a PS1 image is needed.

```sh
python3 -m pip install -r requirements-research.txt
make pickup-replay ROM="/absolute/path/to/clean.z64"
```

For the host alone see [native prediction](../../../../experiments/pickup/README.md).
Run the six media-free tests with
`PYTHONPATH=tools python3 -m unittest discover -s tests -p 'test_pickup*.py'`.
Keep generated files under the ignored build directory. Neither command
enables the reserved PC target.

## What was predicted

The [plan](../../../../experiments/pickup/plan.md) fixed two families before running
the host. The prior [manager traces](../../../../tools/traces/inventory/trace_pickups.py) compared
MIPS with MIPS, typically stopping at the next manager wait after the first
interaction. Their optional substitutions were for nonmatching functions.
They used a PS1 callback spy and already exercised these records. The
unseen case here was Wind's **continuous trajectory** across repeated
opportunities. Its callback arithmetic was known.

The native executable uses only original synthetic fixtures. It enumerates
all six ordered pairs of distinct parameters from 0 to 2, three initial
occupancies and three callback families. Synthetic records carry host
pointers. No ROM data, entry address, trace, selected lane or expected
reward goes into that process. Every case starts in a fresh process of
the same executable. The driver closes the temporary program directory
and saves the full prediction bundle **before** reading the ROM.
It verifies the bytes of any existing receipt against the fresh output.

On the reference side [locations](../../../../tools/pickups.py) validates setup,
table extent, ownership and descriptor bounds. The comparator picks a
prediction by stage, parameter pair and initial occupancy alone. Two
records from the same table are copied unmodified into emulated RAM.
The manager receives that two-record slice, not a whole stage. Original
positions are retained. The two records share a callback within each
stage. The actor under the player determines the selected lane.

| Scope | A and B, zero-based | Stock callback | Initial conditions |
|---|---|---|---|
| Bridge | 0 and 1, arguments 0 and 1 | 802EF178, bridge_icon_award | Ordinary icons hidden by the high bit of the low halfword |
| Wind | 6 and 7, arguments 0 and 2 | 802F2D6C, wind_type8_award | Conditional type 8 records from the extended count |
| Temple | 4 and 5 | 802F1814, temple_type8_award | Reserved for a new prediction if Wind failed. Excluded from the default reference run |

See the [Wiki field evidence](https://github.com/smeagol44/MKMSZ-Randomizer/blob/09c96fd6dbd3e73ce7c227c7ab6708040158d4a9/wiki/Data-Structures-and-Encodings.md)
and [Bridge catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/09c96fd6dbd3e73ce7c227c7ab6708040158d4a9/wiki/Stage-Catalog-Bridge.md).
The Bridge reveal is an explicit external write clearing bit 15 at +14
(hex). Nothing writes the collected word at +2C on behalf of the manager.
Wind's stage entry condition is assumed. We do not test reaching these
records through normal play or Randomizer persistence.

## Walkthrough for Mark

Start with nine occupied slots. Each row number here denotes the manager
interval, starting at zero. Wait calls request two ticks. These are not
display frames.

| Step | Observed decision |
|---|---|
| 0–1 | Far away, then at B. Bridge is hidden. Wind's button is up. No action posts. |
| 2 | Clear the reveal gate and hold the button. The manager posts request 16 hex, sets state 30C and installs the action. Both records remain live. |
| 3 | The player acknowledges 30C. The manager removes B and requests texture then palette release. The indirect callback sees state zero, B on the free list and its collected flag still zero. |
| 3, Bridge | Insert item 30 into the last slot, then request sound 59. The sound entry already sees the new item. |
| 3, Wind | Request sound 59 with the slot still empty, then insert item 41. Both paths set B's collected word after the callback. |
| 4–5 | Back in idle with contact held. Only A is scanned. |
| 6–9 | Leave, return to B and leave again. No new action is posted. |
| 10–12 | Approach A. Inventory is full, the manager requests the stage-specific full sound, and A stays active. Move away. |

Changing only the final slot from empty to occupied changes the first
capacity check at step 3. The call to inventory_item_count now returns
ten. The release branch is skipped, the full sound is requested and no
callback runs. Both actors stay active. Refusals recur at steps 5 and 8
for B, then 11 for A. Starting with eight occupied slots instead allows
both pickups. The free chain ends in A followed by B. In Wind this
predicts items 41 then 39.

**Negative control.** The driver builds a disposable native variant
omitting only the scan loop's collected check. Setup, removal and the
collected write remain intact. At zero-based row 19, step 4, the variant
scans B where the clean run waits. Inventory and the award still agree
at that point. This distinguishes active-list removal from suppression
of the next scan over the retained batch. It does not show a stock
double-award defect. The control compares against the clean host trace,
which must repeat exactly and independently match the ROM.

## Execution and limits

| Component | Evidence and substitution |
|---|---|
| [Manager](../../../../src/n64/resident/inventory/manager.c) 80038ACC | Original ROM instructions and maintained C. Lines 117–150 handle rescan, contact and selection. Lines 167–191 cover capacity, release, dispatch, collected write and waiting. Only stream address conversion differs in the host body. |
| [Awards](../../../../src/n64/multi_scope/awards.c) lines 20 and 102, [inventory](../../../../src/n64/resident/inventory/inventory.c) lines 5 and 32 | Original overlay and resident instructions against the corresponding native C. The reference checks callback return address 800393D4. Insertion and sound are observed on entry. |
| [Actor lists and bounds](../../../../src/n64/resident/mixed/actors.c) | Removal and right bound use matching C. Insertion uses the maintained nonmatching C on the host and original assembly on N64. The comparison covers the two-record sort and list transitions, without promoting insertion. Facing is fixed. |
| Player and clock | The original install_action executes on N64. Host installation retains the entry. Each side acknowledges a real posting for one interval and resumes idle. Neither side calls the player process or real scheduler. |
| Resources and presentation | Two successful actor provisions, texture and palette handles, camera acceptance and silent animation are supplied. Sound and resource release requests are observed. No mixer, renderer, capacity exhaustion, pooling beyond two slots or DMA is exercised. |

The [reference](../../../../tools/pickup_reference.py) permits only selected
function extents and service entries. An unexpected PC, unknown list node,
cycle, invalid service request, instruction bound, missing wait or
comparison error fails the command. A one-instruction reference limit was
also tested and stopped at step 0.

Raw coordinates differ. Both worlds have equal layers, A above B in
numeric Y, actors farther apart than the interaction range and equivalent
on-target or far placements. Actor identity and resource handles map to
lanes. The full sound is checked against each world's stage table before
normalization to the stage ID. The comparison covers ordered observations,
including snapshots at the first release or refusal and each manager wait.
It does not compare every instruction, internal register, descriptor
byte, stack location, unobserved transient write or animation stream.

### Reproduction receipt

The host bundle SHA-256 was
`0dc0c934bd06907a1d5d8bc6fe64fbb5d6324ebaecd323faa8b9ee0d922f38f9`.
The input fingerprint printed before the held-out run was
`cea1ff7160973ea8d69a4165fc69a164d1cae5687911fdf2b8f3a485057467f8`.
It covers the experiment sources and selected extraction inputs listed in
the reference driver. The clean ROM has a separate digest check.
The first Wind comparison passed without changing the prediction,
comparison rules or adapters.

| Occupied slots | Bridge observations | Wind observations | Wind trace SHA-256 prefix |
|---|---:|---:|---|
| 8 | 41 | 41 | d22506bf25df |
| 9 | 38 | 38 | e1f9d60c46a4 |
| 10 | 47 | 47 | 26abad254349 |

All 252 observations agreed. Each is a checkpoint in a stateful run.
These are six scenarios. GCC 14.2 and Clang 18.1.6 via Zig 0.13 produced
the same bundle both normally and with AddressSanitizer and UBSan.
For Clang the instrumented object was linked with the GCC sanitizer
runtimes because the local Zig driver lacked them. Recovery was disabled.
LeakSanitizer did not work under ptrace and was excluded. This experiment
does not establish portability across other ABIs or general C safety.

## Decision

Reuse the prediction-first workflow, scoped identity checks and
first-divergence reporting. Keep the host object layouts, successful
allocator and one-interval player acknowledgement local. The next
test should drive the same full-inventory case through the installed
player action and its real waits. Compare precisely when request eligibility
returns. If button history or a longer animation changes the retry,
revise the player boundary before extracting a shared scheduler.
