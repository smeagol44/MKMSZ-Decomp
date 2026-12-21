# Omega VII · Resident floor test

[8000BA60](../../../../src/n64/resident/ai/floor_margin.c) owns the 160 bytes between matched
8000B8A0 and 8000BB00. Its sole return is at 8000BAF8 with a nop
delay slot. Six matched calls at 8000484C, 80004948, 80004A18,
80004B14, 80005898 and 8000BD14 supply two words and branch on the
integer result. The first word is overwritten. Only a1 contributes
to the test, with observed margins 96 and 160.

The controller's signed halfword at +6D2 selects the 184-byte record.
[8004B71C](../../../../src/n64/resident/world/segment_wp_8004b71c.c) independently uses the same
table, count and signed first/last endpoint offsets. With actor
render bit 0x10 set, the test accepts X at or above the first endpoint
plus margin. Otherwise it accepts X at or below the last endpoint
minus margin. Equality passes. X uses an arithmetic shift by eight.
Guest address arithmetic and endpoint sums wrap as 32-bit words.
The routine assumes readable stock records. No bounds or count
checks have been added.

GCC 2.7.2 -O2 uses [register constraints](../../../register-constraints.md) and
an empty scheduling barrier for the final conditional return. Removing
any subset of the seven constraints in this source changes the linked
instructions. No incoming register state other than the arguments is
assumed.

```sh
python3 tools/trial.py "$ROM" floor_margin
python3 tools/register_constraints.py
```

## The input history dispatcher

[800155C0](../../../../src/n64/resident/platform/input_history.c) adds 728 bytes. The preceding
80015594 and following 80015898 already match. The only open edge
was the jalr at 80015864, with a nop slot and fallthrough at
8001586C. This is a callback call. Process removal follows, with a
complete epilogue and return at 80015890. The entry has 34 matched
callers in [menu_calls](../../../../src/n64/resident/ui/menu_calls.c) and four 80014xxx units.

* The [shared declarations](../../../../src/n64/include/input_history.h) describe low
  halfwords in a0, a2 and a3 and a history buffer in a1. No caller
  consumes a return. In turn 80015614 supplies four words to
  [800158DC](../../../../src/n64/resident/world/process_panels.c). That helper only reads the
  low half of a0. Its exit at 80028564 cannot resume here. The
  [record helper](../../../../src/n64/resident/unclassified/8001/segment_wp_80015898.c) uses word zero as
  the next slot and wraps 22 to 1.
* Mode 1 may forward a request to the selected controller.
  [8002B05C](../../../../src/n64/resident/actors/motion.c) supplies the side-dependent request
  base. [8004D764](../../../../src/n64/resident/combat/combo_parser.c) uses the second pointer
  column for button history. Keep both low-half timestamp writes
  with separate reads of the retrace counter. Preserve the existing
  [80028F3C](../06/omega6.md) hold. This code installs its address only.
* The two twelve-word tables at 800A09C4 and 800A0CC4 point at rows
  spaced by 0x78. In slots 0 through 29, the eight nonzero targets
  are the three [empty functions](../../../../src/n64/resident/mixed/segment_8003_b.c) at
  8003C7E0, 8003C7E8 and 8003C7F0 plus
  [8003C848, 8003C870, 8003C94C, 8003C984 and 8003C9B4](../../../../src/n64/resident/mixed/process_calls.c).
  Each matches a no-argument void callback. The code reloads the
  history process's actor for the lookup even in mode 1. No table
  data earns coverage.
* GCC 2.7.2 -O2 needs a 16-byte gap in the frame and the documented
  [bindings](../../../register-constraints.md). The seven rebuilt units
  produce 40 matches, including all 34 callers.

[The probe](../../../../tools/traces/combat/trace_input_history.py) executes the stock callers
with 802ECE18 set to 2, records their argument words, then runs
the stock dispatcher separately with those arguments. Mode 0 uses
IDs 0 through 5 on either side. Mode 1 uses 0 through 11 on side
zero and 0 through 9 on side one. The probe checks each tuple at
30 synthetic actor kinds, with enabled gates and synthetic controller,
input and request state. It checks history wrap, selected source,
action installation, both timestamps and the actual jalr destination.
It stops at callback entry or process removal. No callback effects,
game boot or natural reachability are inferred.

The selector is a guest address calculation without a bounds check.
[8002EE60](../../../../src/n64/resident/unclassified/8002/segment_wp_8002ee60.c) writes FFFF to the side-one
actor. An additional closed-gate case with 801AF410 zero exits through
800158DC before recording or looking up that value. This does not
prove which second-side states occur in gameplay. The test assumes
valid controller, actor and request pointers on the enabled paths.
It makes no safety claim for out-of-row values or invalid pointers.

```sh
python3 tools/trial.py "$ROM" input_history process_panels menu_calls \
    segment_wp_80014da8 segment_wp_80014e18 segment_wp_80014ee0 segment_wp_80014f50
python3 tools/run_trace.py input_history "$ROM"
```
