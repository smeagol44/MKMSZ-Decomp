"""Run any stock campaign stage in Unicorn, from its loader to its exit.

This extends the Temple lab to the other seven overlays. A stage starts
either from `dispatch_stage_loader` with the state that loading a saved game
leaves, or from a snapshot of the stage before it. The menus between stages,
the loaders, overlays, processes and transitions are the original code. The
services replaced are those of temple_lab.py plus the front-end drawing below.

This module is the shared harness. Run `tools/run_trace.py campaign_run`.
"""
from layout import require
from traces.combat.fight_lab import CLONE, CURRENT, SENTINEL
from traces.stages.temple_lab import LIVES, MODE, SELECTOR, SILENT, STAGE, Temple

DISPATCH_STAGE, SKIP_MENU, LOADED = 0x80016080, 0x80291C0C, 0x802E72C8
OPTION, DIFFICULTY, EXPERIENCE = 0x800A5FA8, 0x802E7DC8, 0x8011200C
STAGES = {0: "temple", 1: "wind", 3: "earth", 2: "water", 5: "fire", 4: "prison", 8: "bridge", 9: "fortress"}


# The inventory menu also talks to the controller pak and draws. Its cursor, items and awards stay original.
MENU = {0x80001F0C: "pad_cancel_pulses", 0x8003C5CC: "pad_probe_accessory", 0x800728B0: "draw_inventory_panel",
        0x800743A8: "menu selection quad", 0x80074520: "menu selection quad", 0x80074698: "menu selection quad"}


class Stage(Temple):
    """`stage` is the engine's stage number. `selector` 0 is the entry from the stage before."""

    def __init__(self, rom, stage, selector=0, difficulty=2, lives=2, skip_menu=True, experience=0):
        self.number, self.skip_menu, self.experience = stage, skip_menu, experience
        super().__init__(rom, selector, difficulty, lives)
        for address in MENU:
            self.on(address, self.leave)

    def call(self, entry, *args, **options):
        # The last call of the Temple setup starts its loader. Start the dispatcher instead.
        # A new game goes straight to the Temple loader and later shows the menu between stages.
        new_game = self.number == 0 and not self.skip_menu
        if entry == CLONE and args[1] == 0x8000E0E0 and not new_game:
            selector, difficulty, _ = self.options
            self.put(STAGE, self.number)
            self.put(SKIP_MENU, int(self.skip_menu), 1)
            self.put(EXPERIENCE, self.experience)
            args = 0x15, DISPATCH_STAGE
        return super().call(entry, *args, **options)
