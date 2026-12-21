# Omega VII · Fixed-range glyphs

[Global 8001D1BC–8001D3F0](../../../../src/n64/resident/render/glyph_text.c) adds 564 bytes.
The unshared, closed range follows matched 8001CA88 and ends at the
matched numeric formatter 8001D3F0. Sixty direct call sites in already
matched code include 8000D190 and 8000D1C4. The latter pass a string
address in a0. The formatter itself passes a terminated stack buffer.
The routine loads signed bytes through that pointer until zero. It uses
no further parameter or return value. The [shared declaration](../../../../src/n64/include/glyph_text.h)
keeps the byte pointer at every C call, including the loading labels
stored as 32-bit target addresses.

The adjacent routine supplies the glyph record stride, width and height
loads, kind 2 vertices and cursor convention. 8002018C returns the current
draw cursor and 8001EAE4 submits the node. The apostrophe uses
index 0x351. Unlike the separate HUD font
described in the [Wiki](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Native-HUD-and-UI.md),
this entry recognizes only uppercase letters, digits and apostrophe.
Other bytes advance by the first uppercase width without extra spacing.

GCC 2.7.2 -O2 needs the unsigned packed width in s0 and the shared cursor
store value in v0. Neither binding supplies state. The declarations and
casts retain the N64 address width. A native consumer would need its own
resource bindings. Verification is static and covers all 13 linked
outputs across the seven affected units.

```sh
python3 tools/trial.py "$ROM" glyph_text character_select process_panels \
  stage_loading_panel segment_wp_8001d3f0 continue_panel segment_wp_8000d0b8
```
