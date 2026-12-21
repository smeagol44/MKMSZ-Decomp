# Omega · Password screen

The resident handler at `[8007550C,80076088)` adds **2,940 exact bytes**
on NMYE Rev 0. In the `b2a03e3` census, the only direct caller was
800764A8, option 3 of the matched 800762C4. The interval is contiguous
with no shared bytes, open edges or external transfers into its interior.
The following observations are static and compiler-confirmed.

* The options controller arrives in a0. The screen reports selector 3,
  cursor and confirmation display state through offsets +6F8, +6F4 and
  +6FC respectively. The saved cursor is assigned on the only edge into
  confirmation. Each test reads the volatile pad, including the impossible
  comparison of its masked 0x800 bit to 1 at 80075578 and 8007591C.
* Six bytes beginning at 800AE940 are displayed and tested. Setting the
  cursor to 6 on a 0x4000 edge leaves the separate edit chain active for
  that frame. A simultaneous 0x10 or 0x40 edge can pass index 6 to
  80075488. This preserves stock behavior. The next text label is 800AE948.
* The difficulty checks branch to 80076088 before starting the selected
  stage. At 80075D00, the sole observed direct call to the empty 80017F70
  passes 320 in a0 in the delay slot. Its declaration now records that
  unused parameter. No role is assigned to the value.
* The NXCVSZ branch at 80075D80 fills the ten default slots in reverse
  order with item 5. This agrees with the Randomizer Wiki's
  Persistence-Inventory-and-Lifecycle account and the ten-word copy at
  8007AD4C. A stage selection calls that loader at 80076024 and starts
  8000D260 via 8002830C. The clone return value is ignored.

GCC 2.7.2 at the standard `-O2` profile reproduced the prologue store
order when the two-byte glyph buffer was zeroed by an array initializer.
Separate assignments moved the confirmation store after the pad read.
A local item ID before the reverse loop reproduced the immediate in
the final password comparison's delay slot for NXCVSZ. These two source
changes removed the last six differing instruction words.

```sh
make census
python3 tools/workbench.py check global 8007550C 80076088 src/n64/resident/ui/password_screen.c --dir build/omega/8007550C
python3 tools/workbench.py check global 80017F70 80017F78 src/n64/multi_scope/stubs.c --dir build/omega/80017F70
```

Clean workbench and manifest-driven relocation matched. All 30 entries
in the original stubs unit retained their exact bytes and SHA-256 digests.
