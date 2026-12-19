# The unguarded player dispatch

The 8,480-byte resident routine 80028F3C remains in assembly. This
[stock probe](../tools/trace_action_requests.py) narrows the
[earlier input question](task10-switches.md#next-work) to how callers
can reach the input maps and modify their contents, pointers or the
live controller. It extends [the pickup trace](omega5.md) beyond
request 22. Request values and counts here are decimal.

```sh
make census ROM="$ROM"
python3 tools/trace_action_requests.py "$ROM" --ps1 "$PS1" --trilogy "$TRILOGY"
PYTHONPATH=tools python3 -m unittest discover -s tests -p test_action_requests.py
```

The two comparison inputs are optional. Use the unpacked PS1 ZIP and
the original [Trilogy archive](midway-archive.md). Both are verified
before comparison. No work on a running console is implied.

## Analogous dispatchers, different bounds

Trilogy's MKJOY.O procedure at 8003C2AC is a probable relative. Both
routines read a controller halfword, clear the request and index
four-byte destinations. Both repeatedly install an input map chosen by
actor identity. The following call counts support a comparison of roles.
They are static call sites, independent of execution frequency.

| Role | Trilogy ELF | Calls | MKMSZ | Calls |
|---|---|---:|---|---:|
| Select input map | 8003D88C | 19 | 8002B05C | 27 |
| Process wait | 80059EB0 | 11 | 80028794 | 35 |
| Animation tick | 8000E174 | 3 | 8003174C | 7 |
| Advance stream | 8000D3F8 | 2 | 800304C0 | 13 |
| Set period | 8000E12C | 1 | 80031724 | 5 |

Trilogy loads and clears +410 at 8003C31C and 8003C320. An unsigned
comparison with 22 and a branch guard the indexed jump at 8003C33C.
The MKMSZ halfword is +6DC. The preceding branches check other state.
The jump at 80028FA4 uses the unguarded word table at 8009FA18.
Importing the older guard would suppress three valid entries.

In the PS1 US executable 8003A674 instead reads +3DC and clears it
at 8003A6C8. The jump at 8003A6DC uses 800ACC10. The 72 preceding
halfwords in the two ports agree after endian conversion. All 25
destinations in each table are distinct. Their relative order in
code matches. With both initial gate values zero, isolated executions
of each dispatcher reach the indexed destination after clearing
the request for every index 0–24. Stop before the first case instruction.
No common case-body semantics, PS1 load delay emulation or proof of
normal reachability follows.

## Where N64 requests come from

Start with the [canonical registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
and the [matched map setter](../src/motion.c). Scan all nine mapped
windows for JAL to that setter and [input history](../src/input_history.c)
and for SH with displacement +6DC. Preserve the bank in every site
key. Walk each owner's scoped control flow using the current census
vectors. Follow immediate constants through LUI and ADDIU, join up to
eight alternatives, discard unknown definitions and kill volatile
values after calls. A branch-likely slot runs only on the taken path.
All four open edges in the selected owners are indirect calls. The
analysis assumes ordinary register preservation on return. It makes
no claim about their memory effects.

| Map address | Direct installations | Nonzero values across the 12 halfwords |
|---|---:|---|
| 8009F988 | 77 | None |
| 8009F9A0 | 3 | 2, 3 |
| 8009F9B8 | 6 | None |
| 8009F9D0 | 1 | 4–8, 24 |
| 8009F9E8 | 6 | 9–13, 23 |
| 8009FA00 | 4 | 14, 15 |

* All 97 direct setter sites have a single map. Of 37 direct request
  stores, 23 write zero, 12 write one known nonzero and 80053B70
  writes 20 or 21 after a join. The combined constant set is 0, 1,
  16–18 and 20–22. The remaining site at 80015754 takes the map value.
* Execute the 34 [matched wrappers](../tools/trace_input_history.py)
  to their dispatcher argument boundary. The request path has 12
  possible events on side zero and ten on side one. Exercise all 132
  event/map pairs with synthetic controllers, input gates open and
  kind zero. The real setter, history and installation paths forward
  each nonzero request and select 80028F3C. Zero does neither.
* This accounts for **24 possible values inside 0–24**. No direct
  producer was found for 19. Its target at 800299E4 remains in the
  vector. Availability in a test fixture does not prove a case occurs
  in play.

## Remaining proof

No raw word naming 800155C0 or 8002B05C appeared in the stock image.
That cannot exclude computed calls. The Wind store at 802F1C48 uses
the same displacement as the second map pointer but addresses
[record 39](../src/wind_b.c) at stride 0xB8 through 800C2568.
Equal displacements do not prove a common destination. The next check
should watch 802E7DFC, 80291C08, 8009F988–8009FA17 and +6DC of each
live player process across allocation, input, restart and overlay
changes. Rule out aliases, partial or bulk copies, stale pointers
and computed stores before asserting a universal bound. Keep any
out-of-range trace as a counterexample. No guard or default case
has been added.
