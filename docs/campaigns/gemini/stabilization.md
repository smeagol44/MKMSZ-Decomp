# Gemini I · Combat stabilization

Continue from the latest checkpoint on `gemini/combat-stabilization`,
based on merged #218 (`3d7ee86`). The main input is the authorized N64
USA Rev. 0 file. Keep media, captures, user recordings and reports local.

The player dispatcher's high and low punch paths expect a pair of seven-phase
scripts. A first or second hit can repeat, recover or switch hands. An enemy
file may instead end after the opening or share a longer close combo script.
Only the incomplete player slots are adapted, leaving the originals for their
other consumers. In particular, an ordinary punch must never continue through
a different move or the next file table. The negative control repeats one
tick of HP and two ticks of release starting at tick 65. On the original
build Shinnok stops at tick 114 and Sareena remains in 101 after release.
After the change both recover and accept a jump and a fresh attack.

Training uses simulation 4 with a 1× default and more Temple floor to the
right. Keep simulation 3 playback on its original timing, data and bounds.
The next checkpoint adds private recovery phases, a native move list
and 35 standing commands. The first isolated sweep exposed unsupported
victim streams and the stationary Staff Monk transition. Long simultaneous
casts also exposed a lack of texture storage and a short reservation for
Quan Chi. Before review finish the full roster regression, extended
mirror, floor and camera checks, replay exchange and package verification.
Track forced ice shatter separately from ordinary damage and preserve
the original Water God exemption.
