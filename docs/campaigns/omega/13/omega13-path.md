# Omega XIII · Wind paths and actor placement

Run these against the private USA Rev. 0 image with research dependencies.

```sh
python3 tools/run_trace.py stage_paths "$ROM"
python3 tools/run_trace.py frame_loop "$ROM"
python3 tools/run_trace.py script_contracts "$ROM"
```

## From the level to the actor

[Omega II](../02/omega2-combat.md) located the path table. The new test follows
the five counted sections after the scene magic through **all twelve**
geometry files in the [rope audit](../../../../tools/traces/stages/trace_rope_contact.py). The
remaining count and records account for the exact end of each decoded
file. Eleven have count zero, including Wind's alternate 86. File 7F has
three active paths with 4, 4 and 1 segments. The 48 points and 45 scales
in the C view measure storage between fields. They are not level counts.

The parser, both Wind writers and local displacement now share the same
[Path declaration](../../../../src/n64/include/stage_path.h) as collision, the camera and the
actor update. Offsets 4B8 and 74C are distinct operations. The probe replays
their changes on the decoded records, then runs the original solver.

* Zeroing record 1's active flag makes 80027878 return zero **without**
  clearing the actor's one-based link.
* Raising record 2's minimum from zero to 3C0 hex makes parameter 3BF
  detach the actor. Equality is accepted. In either rejection the outputs
  may remain untouched. See [frame-loop carry](../10/omega10-frame-loop.md).

## What attachment commits

80026D40 considers the active flag and exclusion bit 4000 before testing
a shared suppression counter. A positive counter is decremented per
eligible **test**, not per frame. Matching the actor's current one-based
index skips refinement. Otherwise a covered or crossed X range can start
the same search from either side. 8002732C evaluates the interval ends,
compares truncated distances in XZ and replaces one endpoint with the
midpoint. A tie advances low. The original post-decrement gives 17 rounds.
High is written to **both** actor +E0 and +E4. A late failure can therefore
change the parameter even though the new path number is never assigned.

The probe starts a synthetic actor at each of the nine stock segment
origins. It checks two endpoint evaluations and 34 refinement evaluations,
then none on the already-attached path. A separate high-Y case checks
the two retained writes. It does not establish reachability of any
particular movement or prove convergence on an arbitrary curve.

## Fixed point and animation

The basis from 80026C28 is the Catmull–Rom numerator in descending powers.
80026C90 accumulates column weights, then the caller halves them. 80026CFC
accumulates a weighted sample or derivative. Each product is shifted
**before** accumulation in both helpers. At fraction zero the solver
returns the second point of each four-point window plus the record origin.
A speed of 40000 hex advances by the selected scale with the low three
bits removed. All nine cases pass. The two preceding coefficient loaders
match the Bézier and uniform B-spline numerator forms independently
checked on [both platforms](../../../../tools/traces/actors/trace_resident_pairs.py). Their use
in play remains unknown.

80031208 selects the low byte of the integer segment (+E1). Its effective
scale address is table plus the one-based path number times 270 hex,
plus four times the segment, minus DC. This is exactly +194 within the
zero-based record. A negative displacement keeps the low product and
shifts **logically**. The interpreter's partner placement instead shifts
the signed input first and adds to the partner parameter. These paths
must stay distinct.

In the actor loop at 80018258, a positive path result updates +E4.
Y greater than the supplied floor clamps regardless of actor +F0. For
smaller Y the snap requires result one, zero step and zero +F0. The
script probe executes file 87 primary slot 38, optionally advances a
terminator to clear +F0, then enters the genuine post-solver slice with
controlled return value and floor. This connects token 10 to the
conditional snap. It does not establish that all callers keep an actor
attached until the next draw.
