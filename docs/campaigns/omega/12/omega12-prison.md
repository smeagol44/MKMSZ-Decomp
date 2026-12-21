# Prison gate and Strength Urn

These three processes extend [the earlier Prison investigation](../10/omega10-prison.md).
All addresses below belong to the Prison overlay unless identified as global.

* 802F032C launches [802EFD54](../../../../src/n64/overlays/prison/prison_urn.c) after the facing,
  position and action tests in [802F02C0](../../../../src/n64/overlays/prison/prison_wp_802f02c0.c).
  The process initializes six playback records, waits ten ticks and
  tests the [Strength Urn count](../../../../src/n64/resident/inventory/status_callbacks.c) at 801AE47C.
  Zero animates four records for 20 iterations and releases the camera
  lock. Nonzero issues six effect requests, starts playback at frame 20,
  clears trigger 1 bit 0x200, fixes the camera, and installs 802EF918.
* At iteration 31 of that second path, it requests
  [802EFA80](../../../../src/n64/overlays/prison/prison_urn_burst.c). This performs 10, 5, 5 and 5
  independent requests. Only the third group changes the height range.
  There is no wait between groups two and three. The last five requests
  each wait a random even number of ticks from 2 through 8. The V0
  binding on scale keeps the last RNG argument load after the scale
  bias. The horizontal origin is the second inline argument, before Y.
  Reversing those two arguments swaps the hoisted saved registers.
* [The gate controller](../../../../src/n64/overlays/prison/prison_gates.c) requests
  [802F0D84](../../../../src/n64/overlays/prison/prison_capture.c) at 802F1554. The process polls X,
  +6B2 and two pairs of permitted actions. It passes its own address
  in +6F4 to [global 80070488](../../../../src/n64/resident/world/stage_opponents.c), which clears
  the parent's word on its twelfth iteration after reaching X 419CE0.
  If creation fails this path supplies no such signal. Preserve the
  wait and the independent request for 802F0754. That child's own
  actor assumptions remain open. The later request uses global
  8005ED88. Three empty memory constraints preserve the repeated action
  read and the order of two writes to the camera state. The last wait
  loop has no exit. Its detached restore at 802F1108 exactly unwinds
  the 0x20-byte frame, restoring ra and s0 before 802F111C.

## Which store can happen first?

The urn processes clear the current actor before each request. They
take the fresh owner branch of the [effect constructor](omega12-effects.md).
Exhausting actors or failing the texture request leaves the parent
with a zero actor. Exhausting controllers after actor allocation
can first issue a **different** word store at address 708 hex in the
constructor. The low velocity or scale stores then require that the
earlier access completes. The caller never checks the result.

| Path | Store PCs | Ordered operations |
|---|---|---|
| Six impacts | 802F0084, 802F00AC | Two random velocities at +14 and +18, in call and back-edge delay slots |
| Groups 1 and 2 | 802EFB30/38, 802EFBD0/D8 | Identical halfwords at +8A then +88. Second is in the loop branch slot |
| Groups 3 and 4 | 802EFC70/78, 802EFCF8 and 802EFD00 | Same pair. Last +88 is in the random limit call slot |
| Gate sequence | 802F1068 | Current player actor word at +6E0 of clone result |

These use the [reviewed address forms](omega12-low-access.md).
The scale is 0x101 through 0x280. The velocity draw is −99999
through 100000. Each caller overwrites or drops the result before
any further ordinary object use on the paths tested.

```sh
python3 tools/trial.py "$ROM" prison_urn prison_urn_burst prison_capture prison_gates prison_wp_802f02c0 effect_actor
python3 tools/run_trace.py prison_sequences "$ROM"
python3 tools/run_trace.py effect_constructor "$ROM"
```

[The probe](../../../../tools/traces/stages/trace_prison_sequences.py) uses file 49, actual
allocators, the real RNG and the stock effect constructor. It checks
the issuing instructions, width and order, next-instruction readback
or the protected-write event. Three clone cases, 17 six-impact cases
and 11 burst cases pass. Burst runs keep earlier jobs alive by skipping
the waits, stopping at process exit. They exercise all 25 successes
and first shortage after 0, 10, 15, 20 or 24 successes with writable
and protected synthetic low memory. The gate case starts at the last
request. The earlier choreography, available capacity in ordinary play,
TLB mapping and user-visible consequences are outside this test.
